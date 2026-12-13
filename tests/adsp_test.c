// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// adsp.c on the PC: the CW band pass (700 Hz in, 1.5 kHz out), the notch (a steady whistle under changing "speech"
// taken away) and the noise reduction (a note in white noise comes out cleaner).
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "../src/adsp.h"
static int fails;
static void check(const char *w, int ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", w); if (!ok) fails++; }
static unsigned rs = 1;
static double gauss(void) { double s = 0; for (int i = 0; i < 12; i++) { rs = rs * 1103515245u + 12345u; s += (rs >> 16) / 65536.0; } return s - 6; }
static double tone_gain(double hz)
{
	static int16_t b[160]; double ph = 0, si = 0, so = 0;
	adsp_set(ADSP_CLEAN);
	for (int f = 0; f < 50; f++) {
		for (int i = 0; i < 160; i++) { b[i] = (int16_t)(8000 * sin(ph)); ph += 2 * M_PI * hz / 8000; if (f >= 20) si += (double)b[i] * b[i]; }
		adsp_run(b, 160, 1);
		if (f >= 20) for (int i = 0; i < 160; i++) so += (double)b[i] * b[i];
	}
	return 10 * log10(so / si);
}
int main(void)
{
	double g700 = tone_gain(700), g500 = tone_gain(500), g1k5 = tone_gain(1500), g300 = tone_gain(300);
	printf("     CW band pass: 700 Hz %.1f dB, 500 Hz %.1f dB, 1.5 kHz %.1f dB, 300 Hz %.1f dB\n", g700, g500, g1k5, g300);
	check("CW: the 700 Hz note passes (within 1 dB)", fabs(g700) < 1);
	check("CW: 1.5 kHz at least 20 dB down", g1k5 < -20);
	check("CW: 300 Hz at least 20 dB down", g300 < -20);
	check("CW: 500 Hz down at least 6 dB (about 225 Hz wide)", g500 < -6);

	// notch: "speech" (coloured noise in bursts) plus a steady 1 kHz whistle; the whistle measured in the output as
	// its own frequency's component (in phase and quadrature), the speech kept measured as what is left
	{
		static int16_t b[160]; double ph = 0, lp = 0, ci = 0, si = 0, co = 0, so = 0, sp_in = 0, sp_left = 0;
		adsp_set(ADSP_NOTCH);
		for (int f = 0; f < 400; f++) {
			static int16_t sp[160]; static double cs[160], sn[160];
			for (int i = 0; i < 160; i++) {
				double n = gauss() * 2000; lp += 0.5 * (n - lp);
				double env = ((f / 10) % 2) ? 1 : 0.2;
				sp[i] = (int16_t)(lp * env); cs[i] = cos(ph); sn[i] = sin(ph); ph += 2 * M_PI * 1000 / 8000;
				b[i] = (int16_t)(sp[i] + 3000 * sn[i]);
				if (f >= 300) { ci += b[i] * cs[i]; si += b[i] * sn[i]; }
			}
			adsp_run(b, 160, 0);
			if (f >= 300) for (int i = 0; i < 160; i++) { co += b[i] * cs[i]; so += b[i] * sn[i]; sp_in += (double)sp[i] * sp[i]; double d = b[i]; sp_left += d * d; }
		}
		double red = 10 * log10((co * co + so * so) / (ci * ci + si * si)), keep = 10 * log10(sp_left / sp_in);
		printf("     notch: the whistle %.1f dB, the speech around it %.1f dB\n", red, keep);
		check("notch: the steady whistle at least 15 dB down", red < -15);
		check("notch: the speech kept (within 4 dB, the voice band filter takes its lowest part)", keep > -4 && keep < 4);
	}
	// noise reduction: an 800 Hz note in white noise; in and out, the note's power (its own frequency's component) against
	// everything else (the voice band filter of Clean is in both: measured on Clean's output and on NR's)
	{
		double snr[2];
		for (int pass = 0; pass < 2; pass++) {
			static int16_t b[160]; double ph = 0, c = 0, sn = 0, tot = 0; int cnt = 0; rs = 7;
			adsp_set(pass ? ADSP_NR : ADSP_CLEAN);
			for (int f = 0; f < 300; f++) {
				for (int i = 0; i < 160; i++) b[i] = (int16_t)(2000 * sin(ph + 2 * M_PI * 800 / 8000 * i) + gauss() * 1500);
				adsp_run(b, 160, 0);
				if (f >= 200) for (int i = 0; i < 160; i++) { double t = ph + 2 * M_PI * 800 / 8000 * i; c += b[i] * cos(t); sn += b[i] * sin(t); tot += (double)b[i] * b[i]; cnt++; }
				ph += 2 * M_PI * 800 / 8000 * 160;
			}
			double tone = 2 * (c * c + sn * sn) / cnt;	// the note's power over the samples
			snr[pass] = 10 * log10(tone / (tot - tone));
		}
		printf("     noise reduction: SNR %.1f dB with Clean, %.1f dB with NR\n", snr[0], snr[1]);
		check("noise reduction: at least 4 dB better than Clean", snr[1] - snr[0] > 4);
	}
	{	// Off: nothing touched
		int16_t b[4] = { 100, -200, 300, -400 }; adsp_set(ADSP_OFF); adsp_run(b, 4, 0);
		check("Off: the audio as it came", b[0] == 100 && b[3] == -400);
	}
	printf("adsp_test: %s\n", fails ? "FAILED" : "all passed");
	return fails != 0;
}
