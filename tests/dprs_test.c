// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// D-PRS (src/dprs.c): the GPS-A line's CRC is AX.25's FCS; a line made reads back; a damaged one does not; NMEA RMC.
// Then over the air: a D-STAR transmission (dstartx) with our D-PRS line in its slow data, through 8 kHz audio into
// the receiver (dstar.c): the line comes out of the GPS blocks and checks.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/dprs.h"
#include "../src/dstar.h"
#include "../src/ax25.h"
static int fails, n;
static void check(const char *what, int ok) { n++; if (!ok) { printf("FAIL %s\n", what); fails++; } }
int voice_room(void) { return 1; }
void voice_out(const int16_t *p) { (void)p; }
static uint32_t tk; uint32_t board_ticks(void) { return tk; }
static char got[160]; static int ngot;
static void gps_line(const char *l, int len) { if (len < (int)sizeof got) { memcpy(got, l, (size_t)len); got[len] = 0; ngot++; } }
int main(void)
{
	char line[120], t[120]; int32_t la, lo;
	const char *pkt = "EA7JRS-9>APZWVX,DSTAR*:!3631.80N/00617.04W[WaveX DM-32";
	int m = dprs_make(pkt, line, sizeof line);
	check("made", m == (int)strlen(pkt) + 11 && !memcmp(line, "$$CRC", 5) && line[9] == ',' && line[m - 1] == '\r');
	// the CRC is AX.25's FCS over the packet and its CR
	{ char tmp[120]; int k = (int)strlen(pkt); memcpy(tmp, pkt, (size_t)k); tmp[k] = '\r';
	  char hx[5]; snprintf(hx, sizeof hx, "%04X", ax25_fcs((const uint8_t *)tmp, k + 1));
	  check("the CRC is AX.25's FCS", !memcmp(line + 5, hx, 4)); }
	check("reads back", dprs_check(line, m, t, sizeof t) && !strcmp(t, pkt));
	check("reads back without its CR", dprs_check(line, m - 1, t, sizeof t) && !strcmp(t, pkt));
	line[30] ^= 1;
	check("a changed character: refused", !dprs_check(line, m, t, sizeof t));
	check("not a GPS-A line", !dprs_check("$GPRMC,1,2,3", 12, t, sizeof t));
	// NMEA: the classic example sentence (checksum 6A), 48 07.038 N 11 31.000 E
	const char *rmc = "$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A\r";
	check("RMC read", dprs_rmc(rmc, (int)strlen(rmc), &la, &lo) && la == 4811730 && lo == 1151666);
	const char *rmc2 = "$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6B\r";
	check("RMC with a bad checksum: refused", !dprs_rmc(rmc2, (int)strlen(rmc2), &la, &lo));
	const char *rmc3 = "$GPRMC,123519,V,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*7D\r";
	check("RMC without a fix (V): refused", !dprs_rmc(rmc3, (int)strlen(rmc3), &la, &lo));
	const char *rmc4 = "$GNRMC,101010.00,A,3631.800,N,00617.040,W,0.0,0.0,131226,,,A*69\r";
	{ char s2[100]; strcpy(s2, rmc4); unsigned x = 0; for (int i = 1; s2[i] != '*'; i++) x ^= (unsigned char)s2[i]; char *st = strchr(s2, '*'); snprintf(st + 1, 4, "%02X\r", x);
	  check("GNRMC, south of nothing, west", dprs_rmc(s2, (int)strlen(s2), &la, &lo) && la == 3653000 && lo == -628400); }

	// over the air
	dstar_gps_line = gps_line;
	m = dprs_make(pkt, line, sizeof line);
	dstar_start();
	dstartx_start("EA7JRS", "CQCQCQ", "WaveX DM-32");
	dstartx_gps(line);
	static int16_t pcm[160]; static uint8_t sym[600000]; int ns = 0;
	for (int f = 0; f < 420; f++) {	// (about 20 superframes: the line goes in superframes 1-2, 9-10 and 17-18)
		for (int i = 0; i < 160; i++) pcm[i] = (int16_t)(6000 * sin(2 * M_PI * 400 * (f * 160 + i) / 8000.0));
		dstartx_pcm(pcm, 160);
		if (f == 416) dstartx_stop();
		for (int k = 0; k < 4; k++) dstartx_poll();
		uint8_t c[36]; int r;
		while ((r = dstartx_chunk(c))) { for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) sym[ns++] = (c[i] >> (6 - 2 * j)) & 3; if (r == 2) break; }
	}
	for (int k = 0; k < 20; k++) { dstartx_poll(); uint8_t c[36]; while (dstartx_chunk(c)) for (int i = 0; i < 36; i++) for (int j = 0; j < 4; j++) sym[ns++] = (c[i] >> (6 - 2 * j)) & 3; }
	static int16_t au[1100000]; int na = (int)((double)ns * 8000 / 4800);
	double y = 0; unsigned rnd = 1;
	for (int k = 0; k < na; k++) {
		int s = sym[(int)(k * 4800.0 / 8000)];
		double v = s == 1 ? 3 : s == 0 ? 1 : s == 2 ? -1 : -3;
		y += 0.6 * (v - y); rnd = rnd * 1103515245u + 12345u;
		au[k] = (int16_t)(y * 2500 + ((int)(rnd >> 16) % 600) - 300);
	}
	for (int k = 0; k < na; k += 80) { dstar_samples(au + k, na - k < 80 ? na - k : 80); tk += 840000; dstar_poll(); }
	char msg[200]; snprintf(msg, sizeof msg, "over the air: %d lines, the last '%.60s'", ngot, got);
	check(msg, ngot >= 1 && dprs_check(got, (int)strlen(got), t, sizeof t) && !strcmp(t, pkt));
	check("the text still there", !strncmp(dstar.text, "WaveX DM-32", 11));
	if (fails) { printf("dprs_test: %d of %d failed\n", fails, n); return 1; }
	printf("dprs_test: all %d passed (%d D-PRS lines over the air)\n", n, ngot);
	return 0;
}
