// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: the NMEA sentences the radio writes itself (nmea_gen.h)
#include "nmea_gen.h"

static const char hexd[] = "0123456789ABCDEF";
static int hexv(int c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }

int nmea_check(const uint8_t *s, int n)
{
	if (n < 9 || n > NMEA_MAX || (s[0] != '$' && s[0] != '!') || s[n - 1] != '\n' || s[n - 2] != '\r') return 0;
	uint8_t x = 0; int i = 1;
	for (; i < n && s[i] != '*'; i++) { if (s[i] < 0x20 || s[i] > 0x7E) return 0; x ^= s[i]; }
	if (i + 5 != n) return 0;			// "*hh\r\n" to end it
	int a = hexv(s[i + 1]), b = hexv(s[i + 2]);
	return a >= 0 && b >= 0 && x == (uint8_t)(a << 4 | b);
}

int nmea_to_gp(uint8_t *s, int n)
{
	static const char *const pos[5] = { "RMC", "GGA", "GLL", "VTG", "ZDA" };
	if (n < 9 || s[0] != '$' || s[1] != 'G' || s[2] == 'P') return 0;
	int k = 0; while (k < 5 && !(s[3] == pos[k][0] && s[4] == pos[k][1] && s[5] == pos[k][2])) k++;
	if (k == 5) return 0;
	int i = 1; uint8_t x = 0;
	s[2] = 'P';
	for (; i < n && s[i] != '*'; i++) x ^= s[i];
	if (i + 2 >= n) return 0;
	s[i + 1] = (uint8_t)hexd[x >> 4]; s[i + 2] = (uint8_t)hexd[x & 15];
	return 1;
}

int nmea_finish(char *o, int n)
{
	uint8_t x = 0;
	for (int i = 1; i < n; i++) x ^= (uint8_t)o[i];
	o[n++] = '*'; o[n++] = hexd[x >> 4]; o[n++] = hexd[x & 15]; o[n++] = '\r'; o[n++] = '\n'; o[n] = 0;
	return n;
}

static char *puts_(char *p, const char *s) { while (*s) *p++ = *s++; return p; }
static char *putu(char *p, uint32_t v, int w)	// at least w digits
{
	char t[12]; int n = 0;
	do t[n++] = (char)('0' + v % 10); while ((v /= 10) || n < w);
	while (n) *p++ = t[--n];
	return p;
}
static char *putd1(char *p, int32_t v10)	// tenths: "12.3", "-0.4"
{
	if (v10 < 0) { *p++ = '-'; v10 = -v10; }
	p = putu(p, (uint32_t)v10 / 10, 1); *p++ = '.'; *p++ = (char)('0' + v10 % 10);
	return p;
}
static char *putcoord(char *p, int32_t e5, int lat)	// ddmm.mmmm,N / dddmm.mmmm,E (minutes x 10000 = the fraction x 6: exact)
{
	uint32_t a = (uint32_t)(e5 < 0 ? -e5 : e5), m4 = a % 100000u * 6u;
	p = putu(p, a / 100000u, lat ? 2 : 3); p = putu(p, m4 / 10000u, 2); *p++ = '.'; p = putu(p, m4 % 10000u, 4);
	*p++ = ','; *p++ = lat ? (e5 < 0 ? 'S' : 'N') : (e5 < 0 ? 'W' : 'E');
	return p;
}
char *nmea_name(char *p, const char *name, int max)
{
	for (int i = 0; name[i] && i < max; i++) {
		char c = name[i];
		if (c == ',') c = '|'; else if (c == '*') c = '~'; else if (c == '$' || c == '!' || c == '\\' || c == '^' || c == '~' || c < 0x20 || c > 0x7E) c = '_';
		*p++ = c;
	}
	return p;
}

int nmea_wpl(char *o, const char *name, int32_t lat_e5, int32_t lon_e5)
{
	char *p = puts_(o, "$GPWPL,");
	p = putcoord(p, lat_e5, 1); *p++ = ','; p = putcoord(p, lon_e5, 0); *p++ = ',';
	p = nmea_name(p, name, 9);
	return nmea_finish(o, (int)(p - o));
}

int nmea_kwd_wpl(char *o, const char *name, int32_t lat_e5, int32_t lon_e5, int hh, int mi, int ss, int dd, int mo, int yy,
		 int speed_kmh, int course, int alt_m, char sym_t, char sym_c)
{
	char *p = puts_(o, "$PKWDWPL,");
	p = putu(p, (uint32_t)hh, 2); p = putu(p, (uint32_t)mi, 2); p = putu(p, (uint32_t)ss, 2);
	p = puts_(p, ",V,");		// (Kenwood's radios always send V, Dire Wolf says)
	p = putcoord(p, lat_e5, 1); *p++ = ','; p = putcoord(p, lon_e5, 0); *p++ = ',';
	if (speed_kmh >= 0) p = putd1(p, (speed_kmh * 1000 * 10 + 926) / 1852);	// knots
	*p++ = ',';
	if (course >= 0) p = putd1(p, course * 10);
	*p++ = ',';
	p = putu(p, (uint32_t)dd, 2); p = putu(p, (uint32_t)mo, 2); p = putu(p, (uint32_t)yy, 2); *p++ = ',';
	if (alt_m != -32768) p = putd1(p, alt_m * 10);
	*p++ = ',';
	p = nmea_name(p, name, 9); *p++ = ',';
	char st[2] = { sym_t ? sym_t : '/', sym_c ? sym_c : '/' };	// table and code, as Dire Wolf: only ',' and '*' replaced
	for (int i = 0; i < 2; i++) *p++ = st[i] == ',' ? '|' : st[i] == '*' ? '~' : st[i] < 0x21 || st[i] > 0x7E ? '/' : st[i];
	return nmea_finish(o, (int)(p - o));
}

int nmea_rmb(char *o, const char *name, int32_t lat_e5, int32_t lon_e5, uint32_t range_m, int bearing10, int vmg_kn10, int arrived)
{
	char *p = puts_(o, "$GPRMB,A,0.00,L,,");	// no route: no origin, no cross-track error
	p = nmea_name(p, name, 9); *p++ = ',';
	p = putcoord(p, lat_e5, 1); *p++ = ','; p = putcoord(p, lon_e5, 0); *p++ = ',';
	uint32_t nm100 = (range_m * 100u + 926u) / 1852u;	// hundredths of a nautical mile
	if (nm100 > 99999u) nm100 = 99999u;
	p = putu(p, nm100 / 100u, 1); *p++ = '.'; p = putu(p, nm100 % 100u, 2); *p++ = ',';
	bearing10 = (bearing10 % 3600 + 3600) % 3600;
	p = putd1(p, bearing10); *p++ = ',';
	p = putd1(p, vmg_kn10); *p++ = ',';
	*p++ = arrived ? 'A' : 'V'; p = puts_(p, ",A");	// arrival status; mode (NMEA 2.3): autonomous
	return nmea_finish(o, (int)(p - o));
}

// $CDDSC: format, the calling station (10 digits), category, nature of distress or the first telecommand, the
// communication asked for or the second telecommand, the position (quadrant, ddmm, dddmm), the time hhmm, and in a
// distress relay the ship in distress and its nature; then R (acknowledgement asked), B (an acknowledgement) or S.
// The layout of the APRS LoRa+ app's Dsc.nmea (IEC 61162-1 not read: to check against a marine radio's output)
static char *put2(char *p, int v) { if (v >= 100) p = putu(p, (uint32_t)(v - 100), 2); return p; }
static char *putmmsi(char *p, uint32_t m) { if (m) { p = putu(p, m, 9); *p++ = '0'; } return p; }
int nmea_dsc(char *o, const dsc_call_t *c)
{
	int relay = c->fmt != DSC_FMT_DISTRESS && c->cat == DSC_CAT_DISTRESS;
	char *p = puts_(o, "$CDDSC,");
	p = put2(p, c->fmt); *p++ = ',';
	p = putmmsi(p, c->self); *p++ = ',';
	p = put2(p, c->fmt == DSC_FMT_DISTRESS ? DSC_CAT_DISTRESS : c->cat); *p++ = ',';
	p = put2(p, c->fmt == DSC_FMT_DISTRESS ? c->nature : c->tc1); *p++ = ',';
	p = put2(p, c->fmt == DSC_FMT_DISTRESS || !c->tc2 ? c->sub : c->tc2); *p++ = ',';
	if (c->has_pos) {
		int q = (c->lat_e5 >= 0 ? 0 : 2) + (c->lon_e5 >= 0 ? 0 : 1);	// 0 NE, 1 NW, 2 SE, 3 SW
		uint32_t la = (uint32_t)(c->lat_e5 < 0 ? -c->lat_e5 : c->lat_e5), lo = (uint32_t)(c->lon_e5 < 0 ? -c->lon_e5 : c->lon_e5);
		*p++ = (char)('0' + q);
		p = putu(p, la / 100000u, 2); p = putu(p, la % 100000u * 60u / 100000u, 2);
		p = putu(p, lo / 100000u, 3); p = putu(p, lo % 100000u * 60u / 100000u, 2);
	}
	*p++ = ',';
	if (c->utc >= 0) p = putu(p, (uint32_t)c->utc, 4);
	*p++ = ',';
	if (relay) p = putmmsi(p, c->distress);
	*p++ = ',';
	if (relay) p = put2(p, c->nature);
	*p++ = ',';
	*p++ = c->eos == DSC_EOS_REQ ? 'R' : c->eos == DSC_EOS_ACK ? 'B' : 'S';
	*p++ = ',';		// (no expansion sentence)
	return nmea_finish(o, (int)(p - o));
}
