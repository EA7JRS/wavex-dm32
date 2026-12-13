// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: the NMEA sentences the radio writes (src/nmea_gen.c), checked against sentences built by hand
// with their checksums worked out apart (Python), and the checks on the GPS's own lines (make test).
#include <stdio.h>
#include <string.h>
#include "../src/nmea_gen.h"

static int checks, fails;
static void is(const char *what, const char *got, const char *want) { checks++; if (strcmp(got, want)) { fails++; printf("FAIL %s:\n  got  %s  want %s", what, got, want); } }
static void ok(const char *what, int c) { checks++; if (!c) { fails++; printf("FAIL %s\n", what); } }

int main(void)
{
	char o[128]; uint8_t l[128];
	nmea_wpl(o, "KD2FX-5", 4071280, -7400600);
	is("WPL", o, "$GPWPL,4042.7680,N,07400.3600,W,KD2FX-5*6F\r\n");
	nmea_kwd_wpl(o, "KD2FX-5", 4071280, -7400600, 12, 30, 0, 13, 12, 26, 14, 228, 35, '/', '>');
	is("Kenwood WPL", o, "$PKWDWPL,123000,V,4042.7680,N,07400.3600,W,7.6,228.0,131226,35.0,KD2FX-5,/>*0F\r\n");
	nmea_kwd_wpl(o, "OBJ,1*X", 0, 0, 0, 0, 0, 1, 1, 27, -1, -1, -32768, '\\', '*');
	ok("Kenwood WPL: no speed, course or altitude; ',' and '*' replaced", strstr(o, ",,,010127,,OBJ|1~X,\\~*") != 0 && nmea_check((const uint8_t *)o, (int)strlen(o)));
	nmea_rmb(o, "EA7SOS-9", 4076000, -7396667, 7778, 290, 35, 0);
	is("RMB", o, "$GPRMB,A,0.00,L,,EA7SOS-9,4045.6000,N,07358.0002,W,4.20,29.0,3.5,V,A*22\r\n");
	ok("RMB checksum", nmea_check((const uint8_t *)o, (int)strlen(o)));
	dsc_call_t c; memset(&c, 0, sizeof c);
	c.fmt = DSC_FMT_DISTRESS; c.self = 224123456; c.nature = 106; c.sub = 100; c.has_pos = 1; c.lat_e5 = 4069000; c.lon_e5 = -7385000; c.utc = 1230; c.eos = DSC_EOS;
	nmea_dsc(o, &c);
	is("DSC distress alert", o, "$CDDSC,12,2241234560,12,06,00,1404107351,1230,,,S,*29\r\n");
	memset(&c, 0, sizeof c);
	c.fmt = DSC_FMT_ALL; c.cat = DSC_CAT_DISTRESS; c.self = 2241000; c.tc1 = 112; c.distress = 224987650; c.nature = 104; c.utc = -1; c.eos = DSC_EOS;
	nmea_dsc(o, &c);
	ok("DSC relay: the ship in distress and its nature", strstr(o, "$CDDSC,16,0022410000,12,12,") == o && strstr(o, ",,2249876500,04,S,*") != 0);
	c.eos = DSC_EOS_REQ; nmea_dsc(o, &c); ok("DSC acknowledgement asked: R", strstr(o, ",R,*") != 0);
	// the GPS's own lines
	const char *rmc = "$GNRMC,083023.000,A,3631.9000,N,00617.0000,W,0.0,,111226,,,A*4F\r\n";
	strcpy((char *)l, rmc);
	ok("a good line passes", nmea_check(l, (int)strlen(rmc)));
	l[20] ^= 1; ok("a bad checksum is held back", !nmea_check(l, (int)strlen(rmc)));
	ok("a line without its CR LF is held back", !nmea_check((const uint8_t *)rmc, (int)strlen(rmc) - 2));
	char longl[100]; memset(longl, 'A', sizeof longl); longl[0] = '$'; longl[90] = '*'; longl[91] = '0'; longl[92] = '0'; longl[93] = '\r'; longl[94] = '\n';
	ok("more than 82 characters is held back", !nmea_check((const uint8_t *)longl, 95));
	strcpy((char *)l, rmc);
	ok("GNRMC to GPRMC", nmea_to_gp(l, (int)strlen(rmc)) && !strcmp((char *)l, "$GPRMC,083023.000,A,3631.9000,N,00617.0000,W,0.0,,111226,,,A*51\r\n"));
	strcpy((char *)l, "$GNGSA,A,3,02,05,,,,,,,,,,,1.6,0.9,1.3,1*3A\r\n");
	ok("GSA keeps its talker", !nmea_to_gp(l, (int)strlen((char *)l)) && l[2] == 'N');
	printf("nmea_gen_test: %d of %d checks passed\n", checks - fails, checks);
	return fails != 0;
}
