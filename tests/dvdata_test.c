// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// D-RATS through D-STAR's slow data (dstar.c): what a DV data port sends (here a D-RATS-like block of every byte value,
// 0xC0 and 0xAB included) goes out in the data blocks (0x3n) of a transmission with silence in the voice (the mic left
// out), through 8 kHz audio into the receiver, and comes out of the data blocks the same, in order, none lost. The text
// still goes in the first superframe; a CR in the data gives no position (D-PRS and NMEA refuse the line).
#include <stdio.h>
#include <string.h>
#include "../src/dstar.h"
#include "../src/dprs.h"
static int fails, n;
static void check(const char *what, int ok) { n++; if (!ok) { printf("FAIL %s\n", what); fails++; } else printf("ok   %s\n", what); }
int voice_room(void) { return 1; }
void voice_out(const int16_t *p) { (void)p; }
static uint32_t tk; uint32_t board_ticks(void) { return tk; }
static uint8_t out[1200]; static int nout, oused;	// what the data port sends
static uint8_t got[1600]; static int ngot;		// what came out on the far side
static int tx_data(uint8_t *d, int max) { int k = 0; while (k < max && oused < nout) d[k++] = out[oused++]; return k; }
static void rx_data(const uint8_t *d, int m) { for (int i = 0; i < m && ngot < (int)sizeof got; i++) got[ngot++] = d[i]; }
static int lines, taken; static void gps_line(const char *l, int m) { char t[160]; int32_t a, o; lines++; if (dprs_check(l, m, t, sizeof t) || dprs_rmc(l, m, &a, &o)) taken++; }
int main(void)
{
	const char *head = "[SOB]D-RATS-like block: ";
	nout = (int)strlen(head); memcpy(out, head, (size_t)nout);
	for (int i = 0; i < 512; i++) out[nout++] = (uint8_t)(i * 37 + 11);	// every byte value, some twice
	out[nout++] = 0xC0; out[nout++] = 0xAB; out[nout++] = 0x66; out[nout++] = '\r';
	memcpy(out + nout, "[EOB]", 5); nout += 5;
	dstar_data_rx = rx_data; dstar_gps_line = gps_line;
	dstar_start();
	dstartx_start("EA7JRS", "CQCQCQ", "WaveX DM-32");
	dstartx_mute = 1; dstartx_data = tx_data;
	static int16_t pcm[160]; static uint8_t sym[900000]; int ns = 0, f;
	for (f = 0; f < 2000 && (oused < nout || f < 60); f++) {	// until the data is out (and the voice frames go on: silence)
		for (int i = 0; i < 160; i++) pcm[i] = (int16_t)(8000 * ((i / 10) & 1 ? 1 : -1));	// a loud mic: left out
		dstartx_pcm(pcm, 160);
		for (int k = 0; k < 4; k++) dstartx_poll();
		uint8_t c[36]; int r;
		while ((r = dstartx_chunk(c))) { for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) sym[ns++] = (c[i] >> (6 - 2 * j)) & 3; if (r == 2) break; }
	}
	for (int k = 0; k < 40; k++) { dstartx_poll(); uint8_t c[36]; while (dstartx_chunk(c)) for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) sym[ns++] = (c[i] >> (6 - 2 * j)) & 3; }
	dstartx_stop();
	for (int k = 0; k < 40; k++) { dstartx_poll(); uint8_t c[36]; while (dstartx_chunk(c)) for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) sym[ns++] = (c[i] >> (6 - 2 * j)) & 3; }
	static int16_t au[1600000]; int na = (int)((double)ns * 8000 / 4800);
	double y = 0; unsigned rnd = 1;
	for (int k = 0; k < na; k++) {
		int s = sym[(int)(k * 4800.0 / 8000)];
		double v = s == 1 ? 3 : s == 0 ? 1 : s == 2 ? -1 : -3;
		y += 0.6 * (v - y); rnd = rnd * 1103515245u + 12345u;
		au[k] = (int16_t)(y * 2500 + ((int)(rnd >> 16) % 600) - 300);
	}
	for (int k = 0; k < na; k += 80) { dstar_samples(au + k, na - k < 80 ? na - k : 80); tk += 840000; dstar_poll(); }
	char m[160];
	snprintf(m, sizeof m, "%d bytes in %.1f s on the air (%.0f bit/s), %d came out", nout, ns / 4800.0, nout * 8.0 / (ns / 4800.0), ngot);
	check(m, ngot == nout);
	check("the same bytes, in order", ngot == nout && !memcmp(got, out, (size_t)nout));
	check("the text message still there", !strncmp(dstar.text, "WaveX DM-32", 11));
	check("a CR in the data makes a line, but no position: D-PRS and NMEA refuse it", taken == 0);
	check("the voice was silence (the mic left out): no bad frames", dstar.bad_voice == 0);
	if (fails) { printf("dvdata_test: %d of %d failed\n", fails, n); return 1; }
	printf("dvdata_test: all %d passed\n", n);
	return 0;
}
