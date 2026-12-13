// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: D-PRS lines (see dprs.h)
#include "dprs.h"

static uint16_t crc(const char *p, int n)	// CRC-CCITT as AX.25's FCS: reflected 0x8408, from FFFF, inverted
{
	uint16_t c = 0xFFFF;
	for (int i = 0; i < n; i++) { c ^= (uint8_t)p[i]; for (int k = 0; k < 8; k++) c = (uint16_t)(c & 1 ? (c >> 1) ^ 0x8408 : c >> 1); }
	return (uint16_t)~c;
}
static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }

int dprs_check(const char *s, int n, char *tnc2, int max)
{
	if (n < 16 || s[0] != '$' || s[1] != '$' || s[2] != 'C' || s[3] != 'R' || s[4] != 'C' || s[9] != ',') return 0;
	int end = n;
	while (end > 10 && (s[end - 1] == '\r' || s[end - 1] == '\n')) end--;
	uint16_t want = 0;
	for (int i = 5; i < 9; i++) { int v = hexv(s[i]); if (v < 0) return 0; want = (uint16_t)(want << 4 | v); }
	// the CRC covers the packet and its CR: the line as received may have lost the CR (it ended the line); put it back
	char t[160]; int m = end - 10;
	if (m <= 0 || m + 1 > (int)sizeof t || m + 1 > max) return 0;
	for (int i = 0; i < m; i++) t[i] = s[10 + i];
	t[m] = '\r';
	if (crc(t, m + 1) != want) return 0;
	int gt = -1, colon = -1;
	for (int i = 0; i < m; i++) { if (t[i] == '>' && gt < 0) gt = i; if (t[i] == ':' && colon < 0) colon = i; }
	if (gt < 1 || colon < gt || colon >= m - 1) return 0;
	for (int i = 0; i < m; i++) { char c = t[i]; if ((unsigned char)c < 32 || (unsigned char)c > 126) return 0; tnc2[i] = c; }
	tnc2[m] = 0;
	return 1;
}

static int nmea_ok(const char *s, int n)	// "$...*hh": the XOR of what is between
{
	int star = -1;
	for (int i = 1; i < n; i++) if (s[i] == '*') { star = i; break; }
	if (s[0] != '$' || star < 0 || star + 2 >= n) return 0;
	uint8_t x = 0; for (int i = 1; i < star; i++) x ^= (uint8_t)s[i];
	int h = hexv(s[star + 1]), l = hexv(s[star + 2]);
	return h >= 0 && l >= 0 && (uint8_t)(h << 4 | l) == x;
}
static int32_t coord(const char *f, int deg_digits)	// "3631.80" (ddmm.mm...) or "00617.04" (dddmm.mm...), 1e-5 degrees
{
	int32_t d = 0; int i = 0;
	for (; i < deg_digits; i++) { if (f[i] < '0' || f[i] > '9') return -1; d = d * 10 + (f[i] - '0'); }
	int32_t mi = 0, frac = 0, scale = 1;
	for (int k = 0; k < 2; k++, i++) { if (f[i] < '0' || f[i] > '9') return -1; mi = mi * 10 + (f[i] - '0'); }
	if (f[i] == '.') for (i++; f[i] >= '0' && f[i] <= '9' && scale < 100000; i++) { frac = frac * 10 + (f[i] - '0'); scale *= 10; }
	if (mi > 59) return -1;
	return d * 100000 + (int32_t)(((int64_t)mi * scale + frac) * 100000 / (60 * (int64_t)scale));
}
int dprs_rmc(const char *s, int n, int32_t *lat_e5, int32_t *lon_e5)
{
	if (n < 20 || s[0] != '$' || s[3] != 'R' || s[4] != 'M' || s[5] != 'C' || !nmea_ok(s, n)) return 0;
	const char *f[13]; int nf = 0;
	for (int i = 0; i < n && s[i] != '*' && nf < 13; i++) if (s[i] == ',') f[nf++] = s + i + 1;
	if (nf < 6 || f[1][0] != 'A') return 0;				// fields: time, status, lat, N/S, lon, E/W
	int32_t la = coord(f[2], 2), lo = coord(f[4], 3);
	if (la < 0 || lo < 0 || la > 9000000 || lo > 18000000) return 0;
	if (f[3][0] != 'N' && f[3][0] != 'S') return 0;
	if (f[5][0] != 'E' && f[5][0] != 'W') return 0;
	*lat_e5 = f[3][0] == 'S' ? -la : la; *lon_e5 = f[5][0] == 'W' ? -lo : lo;
	return 1;
}

int dprs_make(const char *tnc2, char *out, int max)
{
	int m = 0; while (tnc2[m]) m++;
	if (m < 5 || 10 + m + 2 > max) return 0;
	out[0] = '$'; out[1] = '$'; out[2] = 'C'; out[3] = 'R'; out[4] = 'C'; out[9] = ',';
	for (int i = 0; i < m; i++) out[10 + i] = tnc2[i];
	out[10 + m] = '\r';
	uint16_t c = crc(out + 10, m + 1);
	static const char hx[] = "0123456789ABCDEF";
	for (int i = 0; i < 4; i++) out[5 + i] = hx[(c >> (12 - 4 * i)) & 15];
	out[11 + m] = 0;
	return 11 + m;
}
