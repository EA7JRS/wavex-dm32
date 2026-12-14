// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// APRS FSK 4800 (src/fsk48.c) on the PC, with signals made here: the transmitter's symbols, shaped as the trackers'
// GFSK (BT 0.5) or as plain FSK, then what the DM-32's discriminator gives at 24 kHz (an amplitude, a DC offset from
// the carrier's error, the clock off by some ppm, noise), into the receiver. Also both ways against the APRS LoRa+
// tracker's own G3RUH code (ax25_g3ruh.cpp, written here again from it): the tracker's bits into this receiver, and
// this transmitter's bits into the tracker's descrambler, NRZI and HDLC.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "fsk48.h"
#include "ax25.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static ax25_fec_t fec;
static char got[8][200]; static int ngot, gotkind;
static void cb(const uint8_t *f, int len, int kind, int fixed, void *ctx)
{
	(void)fixed; (void)ctx;
	if (ngot < 8) ax25_to_tnc2(f, len, got[ngot++], 200);
	gotkind = kind;
}

// ---- the signal: symbols (+1 / -1) at 4800 a second, as the discriminator gives them at 24 kHz ----
static double gauss_rand(void) { double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0); return sqrt(-2 * log(u)) * cos(2 * M_PI * v); }
static double shape(double t, double bt)	// a +1 bit from t = 0 to 1 (in bits), Gaussian filtered (bt 0 = none)
{
	if (bt <= 0) return t >= 0 && t < 1 ? 1 : 0;
	double s = sqrt(log(2.0)) / (2 * M_PI * bt);	// the Gaussian's spread, in bits
	return 0.5 * (erf((t) / (sqrt(2.0) * s)) - erf((t - 1) / (sqrt(2.0) * s)));
}
static int16_t sig[400000];
static int make_signal(const int8_t *sym, int nsym, double bt, double amp, double dc, double ppm, double noise, double phase, int pre)
{
	int n = 0;
	for (int i = 0; i < pre; i++) sig[n++] = (int16_t)(dc + noise * gauss_rand());	// no carrier deviation before
	double step = (1.0 + ppm * 1e-6) * FSK48_BAUD / FSK48_FS;		// bits a sample
	for (double t = -phase; t < nsym + 2 && n < (int)(sizeof sig / sizeof sig[0]) - 2000; t += step) {
		double v = 0; int k0 = (int)floor(t) - 3;
		for (int k = k0; k <= k0 + 6; k++) if (k >= 0 && k < nsym) v += sym[k] * shape(t - k, bt);
		double s = dc + amp * v + noise * gauss_rand();
		sig[n++] = (int16_t)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
	}
	for (int i = 0; i < 1200; i++) sig[n++] = (int16_t)(dc + noise * gauss_rand());
	return n;
}
static int8_t syms[20000];
static int our_symbols(const uint8_t *f, int len, int fec_kind, int lead_ms)
{
	int q = fsk48_tx_build(f, len, fec_kind, lead_ms), n = 0;
	uint8_t c[36]; int r;
	while ((r = fsk48_chunk(c)) != 0) {
		for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) { int d = c[i] >> (6 - 2 * j) & 3; syms[n++] = (int8_t)(d == 1 ? 1 : d == 3 ? -1 : 0); }
		if (r == 2) break;
	}
	CHECK(n == q && n % 144 == 0, "the chunks hold every symbol: %d of %d", n, q);
	return n;
}
static int decode(const int8_t *sym, int nsym, double bt, double amp, double dc, double ppm, double noise, double phase, int invert)
{
	static int8_t s2[20000];
	for (int i = 0; i < nsym; i++) s2[i] = (int8_t)(invert ? -sym[i] : sym[i]);
	int n = make_signal(s2, nsym, bt, amp, dc, ppm, noise, phase, 2400);
	ngot = 0; gotkind = -1;
	fsk48_rx_start(&fec, cb, 0);
	for (int i = 0; i < n; i += 240) fsk48_samples(sig + i, n - i < 240 ? n - i : 240);
	return ngot;
}

// ---- the tracker's G3RUH code (ax25_g3ruh.cpp), written again: its encoder and its decoder's front ----
typedef struct { uint8_t bits[8000]; int n; uint32_t lfsr; uint8_t level, ones; } tw_t;
static void t_raw(tw_t *w, int x) { w->bits[w->n++] = (uint8_t)x; }
static void t_line(tw_t *w, int bit) { if (!bit) w->level ^= 1; int x = (w->level ^ (int)(w->lfsr >> 16) ^ (int)(w->lfsr >> 11)) & 1; w->lfsr = ((w->lfsr << 1) | (uint32_t)x) & 0x1FFFF; t_raw(w, x); }
static void t_flag(tw_t *w) { for (int i = 0; i < 8; i++) t_line(w, (0x7E >> i) & 1); w->ones = 0; }
static void t_data(tw_t *w, uint8_t v) { for (int i = 0; i < 8; i++) { int b = (v >> i) & 1; t_line(w, b); if (b) { if (++w->ones == 5) { t_line(w, 0); w->ones = 0; } } else w->ones = 0; } }
static int tracker_encode(const uint8_t *f, int len, int lead, int trailing, int8_t *out)
{
	static tw_t w; memset(&w, 0, sizeof w);
	for (int i = 0; i < lead; i++) t_flag(&w);
	for (int i = 0; i < len; i++) t_data(&w, f[i]);
	uint16_t c = ax25_fcs(f, len);
	t_data(&w, (uint8_t)c); t_data(&w, (uint8_t)(c >> 8));
	for (int i = 0; i < trailing; i++) t_flag(&w);
	while (w.n & 7) t_line(&w, (0x7E >> (w.n & 7)) & 1);
	for (int i = 0; i < w.n; i++) out[i] = (int8_t)(w.bits[i] ? 1 : -1);
	return w.n;
}
static int tracker_decode(const int8_t *sym, int n)	// its descrambler and NRZI, then HDLC (here ax25_rx on the plain bits)
{
	static ax25_rx_t r; ax25_rx_init(&r, 0, cb, 0); ngot = 0;
	uint32_t lfsr = 0;
	for (int i = 0; i < n; i++) {
		int in = sym[i] > 0, d = (in ^ (int)(lfsr >> 16) ^ (int)(lfsr >> 11)) & 1;	// its descrambler
		lfsr = ((lfsr << 1) | (uint32_t)in) & 0x1FFFF;
		ax25_rx_bit2(&r, d, d);		// its NRZI (no change = 1) and HDLC: ax25_rx's on the level
	}
	return ngot;
}

int main(void)
{
	static const char *const pk[] = {
		"EA7JRS-9>APZWVX,WIDE1-1:!3630.00N/00600.00W>WaveX FSK 4800 test",
		"EA7ABC-7>APLJRT,EA7URC-3*,WIDE2-1:=3643.12N/00412.34W[APRS LoRa+ tracker, FSK 4800 to the DM-32",
		"EA7XYZ>APRS::EA7JRS-9 :Hello from the tracker{12",
	};
	uint8_t f[AX25_MAX]; int fl[3];
	static uint8_t frames[3][AX25_MAX];
	for (int i = 0; i < 3; i++) { fl[i] = ax25_from_tnc2(pk[i], frames[i], AX25_MAX); CHECK(fl[i] > 0, "frame %d", i); }
	srand(4800);
	static const int fecs[] = { FEC_AX25, FEC_FX25_16, FEC_FX25_32, FEC_IL2P };
	static const char *const fname[] = { "AX.25", "FX.25 16", "FX.25 32", "IL2P" };
	static const int fkind[] = { RXK_AX25, RXK_FX25, RXK_FX25, RXK_IL2P };
	// clean, then with an offset, the clock off, the other polarity and the plain FSK shape
	for (int fi = 0; fi < 4; fi++) for (int i = 0; i < 3; i++) {
		memcpy(f, frames[i], (size_t)fl[i]);
		int ns = our_symbols(f, fl[i], fecs[fi], 200);
		int ok = decode(syms, ns, 0.5, 6000, 0, 0, 0, 0.3, 0);
		CHECK(ok == 1 && !strcmp(got[0], pk[i]) && gotkind == fkind[fi], "%s %d, clean: %d %s (kind %d)", fname[fi], i, ok, ok ? got[0] : "", gotkind);
		ok = decode(syms, ns, 0.5, 6000, 2500, 120, 700, 0.71, 1);
		CHECK(ok == 1 && !strcmp(got[0], pk[i]), "%s %d, DC 2500, +120 ppm, inverted, noise: %d", fname[fi], i, ok);
		ok = decode(syms, ns, 0, 6000, -1800, -150, 700, 0.1, 0);
		CHECK(ok == 1 && !strcmp(got[0], pk[i]), "%s %d, plain FSK, DC -1800, -150 ppm: %d", fname[fi], i, ok);
	}
	// how far down: 50 frames each at falling signal to noise (per sample, 24 kHz)
	printf("frames read out of 50 (AX.25 / FX.25 32 / IL2P), Eb/N0 in dB:\n");
	for (double snr = 14; snr >= 4; snr -= 2) {
		int okn[3] = { 0, 0, 0 };
		for (int k = 0; k < 3; k++) {
			int fe = k == 0 ? FEC_AX25 : k == 1 ? FEC_FX25_32 : FEC_IL2P;
			for (int t = 0; t < 50; t++) {
				int i = t % 3; memcpy(f, frames[i], (size_t)fl[i]);
				int ns = our_symbols(f, fl[i], fe, 150);
				double noise = 6000.0 * sqrt(5.0 / 2.0) / pow(10.0, snr / 20.0);	// Eb/N0 over the 5 samples of a bit
				if (decode(syms, ns, 0.5, 6000, 900, 60, noise, (t % 10) / 10.0, t & 1) == 1 && !strcmp(got[0], pk[i])) okn[k]++;
			}
		}
		printf("  %4.0f dB: %2d %2d %2d\n", snr, okn[0], okn[1], okn[2]);
		if (snr == 12) { CHECK(okn[0] >= 40, "AX.25 at 12 dB: %d of 50", okn[0]); CHECK(okn[1] >= 48, "FX.25 at 12 dB: %d of 50", okn[1]); CHECK(okn[2] >= 45, "IL2P at 12 dB: %d of 50", okn[2]); }
		if (snr == 10) CHECK(okn[1] >= 45, "FX.25 at 10 dB: %d of 50", okn[1]);
	}
	// the tracker's transmitter into this receiver (AX.25: its g3ruhEncode with lead flags and one closing flag)
	for (int i = 0; i < 3; i++) {
		int n = tracker_encode(frames[i], fl[i], 24, 1, syms);
		int ok = decode(syms, n, 0.5, 5000, 400, 80, 600, 0.4, i & 1);
		CHECK(ok == 1 && !strcmp(got[0], pk[i]), "the tracker's frame %d into the DM-32: %d", i, ok);
	}
	// this transmitter into the tracker's decoder (the symbols as they are, the bits it would take from its chip)
	for (int i = 0; i < 3; i++) {
		memcpy(f, frames[i], (size_t)fl[i]);
		int ns = our_symbols(f, fl[i], FEC_AX25, 150);
		CHECK(tracker_decode(syms, ns) == 1 && !strcmp(got[0], pk[i]), "the DM-32's frame %d into the tracker: %d", i, ngot);
		for (int k = 0; k < ns; k++) syms[k] = (int8_t)-syms[k];
		CHECK(tracker_decode(syms, ns) == 1 && !strcmp(got[0], pk[i]), "  and inverted: %d", ngot);
	}
	// the same scrambled line as the tracker's, bit for bit (the same lead; until the closing flag)
	{
		memcpy(f, frames[0], (size_t)fl[0]);
		int ns = our_symbols(f, fl[0], FEC_AX25, 40);	// 40 ms: 24 flags
		static int8_t tb[8000]; int tn = tracker_encode(frames[0], fl[0], 24, 1, tb);
		int same = 0, upto = tn - 8; while (same < upto && same < ns && syms[same] == tb[same]) same++;
		// (the line starts at level 1 here, 0 there: the same once the scrambler has taken 17 bits of flags)
		int diff = 0; for (int k = 40; k < upto; k++) if (syms[k] != tb[k]) diff++;
		CHECK(diff == 0, "the line as the tracker sends it after the first flags: %d bits differ of %d", diff, upto - 40);
	}
	// nothing out of noise alone, and the busy watch
	{
		int n = 0; for (int i = 0; i < 48000; i++) sig[n++] = (int16_t)(3000 * gauss_rand());
		ngot = 0; fsk48_rx_start(&fec, cb, 0);
		for (int i = 0; i < n; i += 240) fsk48_samples(sig + i, 240);
		CHECK(ngot == 0, "noise: no frame (%d)", ngot);
		CHECK(!fsk48_busy(), "noise: not busy");
		memcpy(f, frames[0], (size_t)fl[0]);
		int ns = our_symbols(f, fl[0], FEC_AX25, 300);
		n = make_signal(syms, 900, 0.5, 6000, 0, 0, 300, 0.2, 0);	// the lead only: flags
		fsk48_rx_start(&fec, cb, 0);
		for (int i = 0; i < n - 1200; i += 240) fsk48_samples(sig + i, 240);
		CHECK(fsk48_busy() && ns > 900, "flags heard: busy");
	}
	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}

