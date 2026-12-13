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
static bq_t cw1, cw2, vhp, vlp;
// the voice band: high pass 250 Hz and low pass 3.5 kHz, Butterworth, Q12 (the sums fit 32 bits)
static int32_t bq12(bq_t *f, int32_t x, int32_t b0, int32_t b1, int32_t b2, int32_t a1, int32_t a2)
{
	int32_t y = (b0 * x + b1 * f->x1 + b2 * f->x2 - a1 * f->y1 - a2 * f->y2) >> 12;
	if (y > 32767) y = 32767; else if (y < -32768) y = -32768;
	f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
	return y;
}
static int32_t bp(bq_t *f, int32_t x)
{
	int32_t y = (1893 * (x - f->x2) + 24711 * f->y1 - 12598 * f->y2) >> 14;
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

void adsp_reset(void) { memset(&cw1, 0, sizeof cw1); memset(&cw2, 0, sizeof cw2); memset(&vhp, 0, sizeof vhp); memset(&vlp, 0, sizeof vlp); memset(&ln, 0, sizeof ln); memset(&lr, 0, sizeof lr); }

void adsp_run(int16_t *x, int n, int cw)
{
	if (mode == ADSP_OFF) return;
	for (int i = 0; i < n; i++) {
		int32_t v = x[i];
		if (cw) v = bp(&cw2, bp(&cw1, v));
		else {
			v = bq12(&vlp, bq12(&vhp, v, 3565, -7130, 3565, -7061, 3103), 3101, 6202, 3101, 5957, 2351);
			if (mode == ADSP_NOTCH || mode == ADSP_BOTH) v = ale(&ln, v, DMAX, 4, 0);	// 6 ms: speech decorrelates, tones do not
			if (mode == ADSP_NR || mode == ADSP_BOTH) v = ale(&lr, v, 10, 3, 1);	// (1.25 ms: noise the band filter coloured is not predicted)
		}
		x[i] = (int16_t)v;
	}
}
