// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: analog receive DSP (adsp.h). Integer only, no 64-bit multiplies.
#include "adsp.h"
#include <string.h>

static uint8_t mode;
void adsp_set(int m) { mode = (uint8_t)(m >= 0 && m < ADSP_N ? m : 0); adsp_reset(); }
int adsp_mode(void) { return mode; }

// ---- the CW band pass: two biquads at 700 Hz, Q 2 each (RBJ band pass, 0 dB at the centre), Q14 ----
typedef struct { int32_t x1, x2, y1, y2; } bq_t;
static bq_t cw1, cw2, ssb_hp, ssb_lp;
// Butterworth 300 Hz HP and 2700 Hz LP at 8 kHz, Q12 (guaranteed zero 32-bit overflow)
static int32_t hp300(bq_t *f, int32_t x)
{
	int32_t y = (3467 * x - 6934 * f->x1 + 3467 * f->x2 + 6837 * f->y1 - 2935 * f->y2) >> 12;
	if (y > 32767) y = 32767; else if (y < -32768) y = -32768;
	f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
	return y;
}
static int32_t lp2700(bq_t *f, int32_t x)
{
	int32_t y = (1945 * x + 3891 * f->x1 + 1945 * f->x2 - 2670 * f->y1 - 1015 * f->y2) >> 12;
	if (y > 32767) y = 32767; else if (y < -32768) y = -32768;
	f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
	return y;
}
// (Settings > CW filter and CW pitch: the note at 700, 600 or 800 Hz; about 225, 100 or 500 Hz wide, Q 2, 4.5 or 0.9
// a section. b0, a1, a2)
static const int16_t cw_k[3][3][3] = {
	{ { 1893, 24711, 12598 }, { 899, 26406, 14586 }, { 3686, 21654, 9012 } },
	{ { 1670, 26221, 13044 }, { 787, 27794, 14810 }, { 3300, 23316, 9784 } },
	{ { 2099, 23113, 12186 }, { 1004, 24885, 14375 }, { 4033, 19984, 8318 } },
};
static const int16_t *cwk = cw_k[0][0];
void adsp_cw(int width, int pitch) { cwk = cw_k[pitch >= 0 && pitch < 3 ? pitch : 0][width >= 0 && width < 3 ? width : 0]; }
static int32_t lp2500(bq_t *f, int32_t x)	// Butterworth, as lp2700: the air band's 8.33 kHz channels
{
	int32_t y = (1713 * x + 3426 * f->x1 + 1713 * f->x2 - 1896 * f->y1 - 859 * f->y2) >> 12;
	if (y > 32767) y = 32767; else if (y < -32768) y = -32768;
	f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
	return y;
}
static int32_t bp(bq_t *f, int32_t x)
{
	int32_t y = (cwk[0] * (x - f->x2) + cwk[1] * f->y1 - cwk[2] * f->y2) >> 14;
	if (y > 32767) y = 32767; else if (y < -32768) y = -32768;
	f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
	return y;
}

// ---- the adaptive line enhancer: NLMS predictor of x[n] from x[n-D-k], k = 0..NT-1. Weights Q14; the inputs taken in
// at a quarter (>> 2), so a sum of 32 products stays in 32 bits for weights up to about 2 in all. The step is
// normalized by the power over the taps, as a shift (its leading bit): e x >> (log2 P - 14 + mu) ----
#define NT 32
#define DMAX 48
#define HL (NT + DMAX)
typedef struct { int16_t h[HL]; int32_t w[NT]; int32_t p; int pos; } ale_t;
static ale_t ln, lr;
static int ilog2(uint32_t v) { return v ? 31 - __builtin_clz(v) : 0; }
static int32_t ale(ale_t *a, int32_t x, int d, int mu, int keep_pred)
{
	int32_t xi = x >> 2;
	int32_t s = 0;
	for (int k = 0; k < NT; k++) s += a->w[k] * a->h[(a->pos + d - 1 + k) % HL];	// h[pos] is one sample old
	int32_t pred = s >> 14;
	int32_t e = xi - pred;
	int sh = ilog2((uint32_t)a->p + 1) - 14 + mu;		// normalized step
	if (sh < 1) sh = 1;
	for (int k = 0; k < NT; k++) {
		int32_t g = (e * a->h[(a->pos + d - 1 + k) % HL]) >> sh;
		int32_t w = a->w[k] + g;
		a->w[k] = w > 40000 ? 40000 : w < -40000 ? -40000 : w;	// (about +-2.4: kept bounded)
	}
	// the new input in: the ring moves back one, and the power over the taps follows
	int out = (a->pos + d + NT - 2) % HL;			// the oldest tap's sample, leaving the window
	a->p -= (int32_t)a->h[out] * a->h[out];
	a->pos = (a->pos + HL - 1) % HL;
	a->h[a->pos] = (int16_t)xi;
	int in = (a->pos + d - 1) % HL;				// the sample that now enters the window
	a->p += (int32_t)a->h[in] * a->h[in];
	if (a->p < 0) a->p = 0;
	int32_t y = (keep_pred ? pred : e) << 2;
	return y > 32767 ? 32767 : y < -32768 ? -32768 : y;
}

// ---- the impulse blanker (Settings > Blanker): a sample far above the level of the last 30 ms (ignition, a click) is
// replaced by the one before it, for 12 samples (1.5 ms) at most, so that the start of a word is not taken for one ----
static uint8_t nb_on, agc_on, nb_run, nb_quiet;
static int32_t nb_avg, nb_last, agc_env;
void adsp_opts(int blanker, int agc) { nb_on = blanker != 0; agc_on = agc != 0; }
static int32_t blank(int32_t x)
{
	int32_t a = x < 0 ? -x : x;
	if (a > 8 * (nb_avg >> 8) + 1200) {
		nb_quiet = 0;
		if (nb_run < 12) { nb_run++; return nb_last; }	// (longer than a click: it is the signal; the level follows it)
	} else if (nb_quiet < 40) nb_quiet++; else nb_run = 0;	// 5 ms without one: ready for the next click
	nb_avg += a - (nb_avg >> 8);
	nb_last = x;
	return x;
}
// ---- the audio AGC (Settings > DSP AGC; AM, SSB and CW, whose level follows the signal's strength): the peak, held
// and let go over half a second, brought to 8000; x0.25 .. x16 ----
static int32_t agc(int32_t x)
{
	int32_t a = x < 0 ? -x : x;
	if (a > agc_env) agc_env = a; else agc_env -= agc_env >> 12;
	int32_t e = agc_env < 500 ? 500 : agc_env;
	int32_t g = 8000 * 256 / e;		// x256: 16 at most (e 500), 0.25 at least (e 32000)
	int32_t y = x * g / 256;
	return y > 32767 ? 32767 : y < -32768 ? -32768 : y;
}

// ---- spectral noise reduction (RX DSP > NR2): frames of 256 samples (32 ms), half overlapped, under a sine window
// both ways (they add up to one); each of the 129 frequencies is lowered by how far it stands above the noise there
// (a Wiener-like gain, 1 - (3 noise / level)^2, never below -18 dB); the noise at each frequency is the least its
// level has been lately: down at once, up slowly (twice in 3 s); the first 130 ms are taken for noise. A steady tone
// is noise to it (Notch and the CW filter are for those). The gain is smoothed in time (less of the "musical"
// residue). 32-bit only: each frame is scaled up to 17 bits and every FFT stage halves, so no product overflows.
// Its state (about 4 KB) is in the digital voice receivers' shared RAM (dvmem.h): they never run with this ----
#include "dvmem.h"
#define NF 256
#define DV_ADSP 9
#ifndef NR_BETA
#define NR_BETA 12	// the estimate taken away, in quarters (it sits near the least of the noise's level: x3)
#define NR_UP 8
#endif
typedef struct { int32_t re[NF], im[NF], nz[NF / 2 + 1], ps[NF / 2 + 1]; uint16_t g[NF / 2 + 1]; int16_t io[NF / 2], prev[NF / 2], ovl[NF / 2]; int pos, frames; } nr2_t;
_Static_assert(sizeof(nr2_t) <= DVMEM_N, "dvmem");
#define N2 ((nr2_t *)(void *)dvmem)
static const int16_t sn_t[NF / 2 + 1] = { 0, 201, 402, 603, 804, 1005, 1205, 1406, 1606, 1806, 2006, 2205, 2404, 2603, 2801, 2999, 3196, 3393, 3590, 3786, 3981, 4176, 4370, 4563, 4756, 4948, 5139, 5330, 5520, 5708, 5897, 6084, 6270, 6455, 6639, 6823, 7005, 7186, 7366, 7545, 7723, 7900, 8076, 8250, 8423, 8595, 8765, 8935, 9102, 9269, 9434, 9598, 9760, 9921, 10080, 10238, 10394, 10549, 10702, 10853, 11003, 11151, 11297, 11442, 11585, 11727, 11866, 12004, 12140, 12274, 12406, 12537, 12665, 12792, 12916, 13039, 13160, 13279, 13395, 13510, 13623, 13733, 13842, 13949, 14053, 14155, 14256, 14354, 14449, 14543, 14635, 14724, 14811, 14896, 14978, 15059, 15137, 15213, 15286, 15357, 15426, 15493, 15557, 15619, 15679, 15736, 15791, 15843, 15893, 15941, 15986, 16029, 16069, 16107, 16143, 16176, 16207, 16235, 16261, 16284, 16305, 16324, 16340, 16353, 16364, 16373, 16379, 16383, 16384 };	// sin(pi n / 256), Q14
static int32_t sn(int n) { return n <= NF / 2 ? sn_t[n] : sn_t[NF - n]; }	// n 0 .. 256
static void fft(int32_t *re, int32_t *im, int inv)	// in place; every stage halves: the result is the sum / 256
{
	for (int i = 1, j = 0; i < NF; i++) {
		int b = NF >> 1;
		for (; j & b; b >>= 1) j ^= b;
		j ^= b;
		if (i < j) { int32_t t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
	}
	for (int len = 2, st = NF / 2; len <= NF; len <<= 1, st >>= 1)
		for (int k = 0; k < len / 2; k++) {
			int a = 2 * k * st;				// the angle, in 1/256 of a half turn (0 .. 254)
			int32_t wr = (a <= NF / 2 ? sn(a + NF / 2) : -sn(a - NF / 2)) >> 2, wi = sn(a) >> 2;	// Q12
			if (!inv) wi = -wi;
			for (int i = k; i < NF; i += len) {
				int j = i + len / 2;
				int32_t tr = (re[j] * wr - im[j] * wi) >> 12, ti = (re[j] * wi + im[j] * wr) >> 12;
				re[j] = (re[i] - tr) >> 1; im[j] = (im[i] - ti) >> 1;
				re[i] = (re[i] + tr) >> 1; im[i] = (im[i] + ti) >> 1;
			}
		}
}
static int headroom(const int32_t *a, const int32_t *b, int n)	// the shift that brings the largest to 17 bits
{
	int32_t m = 1;
	for (int i = 0; i < n; i++) { int32_t v = a[i] < 0 ? -a[i] : a[i]; if (v > m) m = v; if (b) { v = b[i] < 0 ? -b[i] : b[i]; if (v > m) m = v; } }
	return 16 - ilog2((uint32_t)m);		// (negative: down)
}
static int32_t shl(int32_t v, int s) { return s >= 0 ? (int32_t)((uint32_t)v << s) : v >> -s; }
static void nr2_frame(nr2_t *s)
{
	int32_t *re = s->re, *im = s->im;
	for (int i = 0; i < NF / 2; i++) { re[i] = s->prev[i] * sn(i) >> 14; re[i + NF / 2] = s->io[i] * sn(i + NF / 2) >> 14; s->prev[i] = s->io[i]; }
	int s1 = headroom(re, 0, NF);
	for (int i = 0; i < NF; i++) { re[i] = shl(re[i], s1); im[i] = 0; }
	fft(re, im, 0);
	for (int k = 0; k <= NF / 2; k++) {
		int32_t a = re[k] < 0 ? -re[k] : re[k], b = im[k] < 0 ? -im[k] : im[k];
		int32_t mag = shl(a > b ? a + (b * 3 >> 3) : b + (a * 3 >> 3), 6 - s1);	// in the input's units, x64
		if (!s->frames) { s->ps[k] = mag; s->nz[k] = mag >> 1; s->g[k] = 2048; }
		mag = s->ps[k] = (s->ps[k] + mag) >> 1;		// (over two frames: the noise's own flutter halved)
		if (s->frames < 8) s->nz[k] += ((mag >> 1) - s->nz[k]) >> 1;	// the first 130 ms taken for noise
		else if (mag < s->nz[k]) s->nz[k] -= (s->nz[k] - mag) >> 1;
		else s->nz[k] += (s->nz[k] >> NR_UP) + 1;
		int32_t nz = s->nz[k], g;
		if (NR_BETA * nz >= 4 * mag) g = 512;
		else {
			int32_t r = (mag < (1 << 18) ? (nz << 12) / (mag + 1) : nz / ((mag >> 12) + 1)) * NR_BETA / 4;	// < 4096
			g = 4096 - (r * r >> 12);
			if (g < 512) g = 512;
		}
		g = g > s->g[k] ? (s->g[k] + 3 * g) >> 2 : (3 * s->g[k] + g) >> 2;	// up fast, down slowly
		s->g[k] = (uint16_t)g;
		re[k] = re[k] * g >> 12; im[k] = im[k] * g >> 12;
		if (k && k < NF / 2) { re[NF - k] = re[k]; im[NF - k] = -im[k]; }
	}
	if (s->frames < 255) s->frames++;
	int s2 = headroom(re, im, NF);
	for (int i = 0; i < NF; i++) { re[i] = shl(re[i], s2); im[i] = shl(im[i], s2); }
	fft(re, im, 1);
	for (int i = 0; i < NF / 2; i++) {		// back to the input's units (x256 for the first FFT's halvings), windowed, added
		int32_t y = (shl(re[i], 8 - s1 - s2) * sn(i) >> 14) + s->ovl[i];
		s->ovl[i] = (int16_t)(shl(re[i + NF / 2], 8 - s1 - s2) * sn(i + NF / 2) >> 14);
		s->io[i] = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
	}
}
static int32_t nr2(int32_t x)	// one sample in, the one of 128 samples before out
{
	nr2_t *s = N2;
	if (dvmem_owner != DV_ADSP) { memset(s, 0, sizeof *s); dvmem_owner = DV_ADSP; }	// (a digital receiver had the RAM)
	int32_t y = s->io[s->pos];
	s->io[s->pos] = (int16_t)x;
	if (++s->pos == NF / 2) { s->pos = 0; nr2_frame(s); }
	return y;
}

void adsp_reset(void) { memset(&cw1, 0, sizeof cw1); memset(&cw2, 0, sizeof cw2); memset(&ssb_hp, 0, sizeof ssb_hp); memset(&ssb_lp, 0, sizeof ssb_lp); memset(&ln, 0, sizeof ln); memset(&lr, 0, sizeof lr);
	nb_avg = 0; nb_last = 0; nb_run = 0; nb_quiet = 0; agc_env = 0; if (dvmem_owner == DV_ADSP) dvmem_owner = DV_NONE; }

void adsp_run(int16_t *x, int n, int cw)
{
	if (mode == ADSP_OFF) return;
	for (int i = 0; i < n; i++) {
		int32_t v = x[i];
		if (nb_on) v = blank(v);
		if (cw == 1) v = bp(&cw2, bp(&cw1, v));
		else {
			if (cw == 2) v = lp2700(&ssb_lp, hp300(&ssb_hp, v));	// SSB 300-2700 Hz voice bandpass
			else if (cw == 3) v = hp300(&ssb_hp, v);		// AM / airband 300 Hz highpass
			else if (cw == 4) v = lp2500(&ssb_lp, hp300(&ssb_hp, v));	// AM on 8.33 kHz channels: 300-2500 Hz
			if (mode == ADSP_NOTCH || mode == ADSP_BOTH || mode == ADSP_BOTH2) v = ale(&ln, v, DMAX, 4, 0);	// 6 ms: speech decorrelates, tones do not
			if (mode == ADSP_NR || mode == ADSP_BOTH) v = ale(&lr, v, 10, 3, 1);	// (1.25 ms: noise the receiver band-limited is not predicted)
			if (mode == ADSP_NR2 || mode == ADSP_BOTH2) v = nr2(v);
		}
		if (agc_on && cw) v = agc(v);
		x[i] = (int16_t)v;
	}
}
