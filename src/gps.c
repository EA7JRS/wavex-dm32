// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 GPS: an NMEA reader for RMC, GGA and GSV from any constellation (GP, GL, GB/BD, GA, GN).
#include "gps.h"
#include "mini.h"

gps_t gps;

static char line[96];
static int len;
static gps_sat_t pend[GPS_MAX_SATS];	// GSV satellites gathered for the current cycle
static int npend;

static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

// field i of the sentence (0 = the talker and type), copied into out
static int field(const char *s, int i, char *out, int n)
{
	while (i && *s) { if (*s++ == ',') i--; }
	int k = 0;
	while (*s && *s != ',' && *s != '*' && k < n - 1) out[k++] = *s++;
	out[k] = 0;
	return k;
}

static int32_t num(const char *s, int *frac_digits)	// "123.45" -> 12345, 2
{
	int32_t v = 0; int neg = 0, f = -1;
	if (*s == '-') { neg = 1; s++; }
	for (; *s; s++) {
		if (*s == '.') { f = 0; continue; }
		if (*s < '0' || *s > '9') break;
		v = v * 10 + (*s - '0');
		if (f >= 0) f++;
	}
	if (frac_digits) *frac_digits = f < 0 ? 0 : f;
	return neg ? -v : v;
}

static int32_t scale(const char *s, int digits)	// a decimal number times 10^digits
{
	int f;
	int32_t v = num(s, &f);
	while (f < digits) { v *= 10; f++; }
	while (f > digits) { v /= 10; f--; }
	return v;
}

// "4042.1234" and "N" -> degrees x 100000
static int32_t coord(const char *s, const char *hemi, int deg_digits)
{
	if (!*s) return 0;
	int32_t d = 0;
	for (int i = 0; i < deg_digits && s[i]; i++) d = d * 10 + (s[i] - '0');
	int32_t min_e5 = scale(s + deg_digits, 5);		// minutes x 100000
	int32_t v = d * 100000 + min_e5 / 60;
	return (*hemi == 'S' || *hemi == 'W') ? -v : v;
}

static void parse(void)
{
	// checksum
	char *star = 0;
	uint8_t x = 0;
	for (char *p = line + 1; *p; p++) { if (*p == '*') { star = p; break; } x ^= (uint8_t)*p; }
	if (!star || hexv(star[1]) < 0 || hexv(star[2]) < 0 || x != (hexv(star[1]) << 4 | hexv(star[2]))) return;
	gps.sentences++;
	const char *type = line + 3;	// after "$GP"
	char f[16], g[8];
	if (!memcmp(type, "RMC", 3)) {
		field(line, 1, f, sizeof f);
		if (strlen(f) >= 6) {
			gps.hour = (uint8_t)((f[0] - '0') * 10 + f[1] - '0');
			gps.minute = (uint8_t)((f[2] - '0') * 10 + f[3] - '0');
			gps.second = (uint8_t)((f[4] - '0') * 10 + f[5] - '0');
		}
		field(line, 9, f, sizeof f);
		if (strlen(f) == 6) {
			gps.day = (uint8_t)((f[0] - '0') * 10 + f[1] - '0');
			gps.month = (uint8_t)((f[2] - '0') * 10 + f[3] - '0');
			gps.year = (uint8_t)((f[4] - '0') * 10 + f[5] - '0');
			gps.have_time = gps.year >= 24;
		}
		field(line, 2, g, sizeof g);
		gps.fix = g[0] == 'A';
		if (gps.fix) {
			field(line, 3, f, sizeof f); field(line, 4, g, sizeof g); gps.lat_e5 = coord(f, g, 2);
			field(line, 5, f, sizeof f); field(line, 6, g, sizeof g); gps.lon_e5 = coord(f, g, 3);
			field(line, 7, f, sizeof f); gps.speed_kmh10 = (uint16_t)(scale(f, 1) * 1852 / 1000);	// knots -> km/h
			field(line, 8, f, sizeof f); gps.course10 = (uint16_t)scale(f, 1);
		}
	} else if (!memcmp(type, "GGA", 3)) {
		field(line, 7, f, sizeof f); gps.used = (uint8_t)num(f, 0);
		field(line, 9, f, sizeof f); gps.alt_dm = scale(f, 1);
	} else if (!memcmp(type, "GSV", 3)) {
		uint8_t sys = line[2] == 'P' ? 0 : line[2] == 'L' ? 1 : (line[2] == 'B' || line[2] == 'D') ? 2 : 3;
		field(line, 2, f, sizeof f);
		int msg = (int)num(f, 0);
		if (msg == 1 && sys == 0) npend = 0;		// a new cycle starts with the first GPS message
		for (int k = 0; k < 4; k++) {
			char prn[6], el[6], az[6], snr[6];
			if (!field(line, 4 + k * 4, prn, sizeof prn)) break;
			field(line, 5 + k * 4, el, sizeof el);
			field(line, 6 + k * 4, az, sizeof az);
			field(line, 7 + k * 4, snr, sizeof snr);
			if (npend < GPS_MAX_SATS) {
				gps_sat_t *s = &pend[npend++];
				s->prn = (uint8_t)num(prn, 0); s->elev = (uint8_t)num(el, 0);
				s->az = (uint16_t)num(az, 0); s->snr = (uint8_t)num(snr, 0); s->sys = sys;
			}
		}
		field(line, 1, f, sizeof f);
		if (msg == (int)num(f, 0)) {			// the last message of this system: publish
			memcpy(gps.sat, pend, sizeof pend);
			gps.nsat = (uint8_t)npend;
			gps.in_view = (uint8_t)npend;
		}
	}
}

void gps_byte(char c)
{
	if (c == '$') { len = 0; }
	if (c == '\r' || c == '\n') {
		if (len > 6 && line[0] == '$') { line[len] = 0; parse(); }
		len = 0;
		return;
	}
	if (len < (int)sizeof line - 1) line[len++] = c;
}
