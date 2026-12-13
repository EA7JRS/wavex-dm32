// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: AIS sentences from the cable (ais.h). The bit layout of ITU-R M.1371-5, as gpsd's AIVDM
// documentation (Eric S. Raymond) sets it out; written here
#include "ais.h"
#include "fmath.h"

static int sixbit(char c) { int v = (uint8_t)c - 48; if (v > 40) v -= 8; return v >= 0 && v < 64 ? v : -1; }
static const char *g_pay; static int g_n;
static uint32_t bits(int start, int len)	// bits start .. start + len - 1 of the payload, the first bit 0
{
	uint32_t v = 0;
	for (int i = start; i < start + len; i++) {
		int c = i / 6 < g_n ? sixbit(g_pay[i / 6]) : 0;
		v = v << 1 | (uint32_t)(c < 0 ? 0 : (c >> (5 - i % 6)) & 1);
	}
	return v;
}
static int32_t sbits(int start, int len) { uint32_t v = bits(start, len); if (v & (1u << (len - 1))) v |= ~0u << len; return (int32_t)v; }
static void text(char *o, int start, int chars, int max)	// 6-bit ASCII; @ ends it, trailing spaces gone
{
	int k = 0;
	for (int i = 0; i < chars && k < max - 1 && start + i * 6 + 6 <= g_n * 6; i++) {
		int c = (int)bits(start + i * 6, 6);
		if (!c) break;			// '@'
		o[k++] = (char)(c < 32 ? c + 64 : c);
	}
	while (k && o[k - 1] == ' ') k--;
	o[k] = 0;
}
static void pos(ais_msg_t *m, int lon_at, int lat_at)	// longitude (28 bits) and latitude (27 bits), 1/10000 minute
{
	int32_t lo = sbits(lon_at, 28), la = sbits(lat_at, 27);
	if (lo == 108600000 || la == 54600000 || lo < -108000000 || lo > 108000000 || la < -54000000 || la > 54000000) return;	// 181, 91: not given
	m->lon_e5 = lo / 6; m->lat_e5 = la / 6;		// (1/10000 min = 1/600000 degree)
	m->has_pos = 1;
}
static void mov(ais_msg_t *m, int sog_at, int cog_at, int hdg_at)
{
	uint32_t sog = bits(sog_at, 10), cog = bits(cog_at, 12), hdg = bits(hdg_at, 9);
	m->sog_kn10 = (int16_t)(sog == 1023 ? -1 : (int)sog);
	m->cog10 = (int16_t)(cog >= 3600 ? -1 : (int)cog);
	m->hdg = (int16_t)(hdg >= 360 ? -1 : (int)hdg);
	m->has_mov = m->sog_kn10 >= 0 && m->cog10 >= 0;
}

int ais_decode(const char *pay, int nchars, ais_msg_t *m)
{
	for (int i = 0; i < (int)sizeof *m; i++) ((char *)m)[i] = 0;
	m->navstat = 15; m->sog_kn10 = m->cog10 = m->hdg = -1;
	g_pay = pay; g_n = nchars;
	if (nchars < 7) return 0;
	m->type = (uint8_t)bits(0, 6);
	m->mmsi = bits(8, 30);
	switch (m->type) {
	case 1: case 2: case 3:
		if (nchars < 23) return 0;		// (only as far as the heading: some receivers cut the rest)
		m->navstat = (uint8_t)bits(38, 4);
		pos(m, 61, 89); mov(m, 50, 116, 128);
		return 1;
	case 18:
		if (nchars < 23) return 0;
		pos(m, 57, 85); mov(m, 46, 112, 124);
		return 1;
	case 19:
		if (nchars < 46) return 0;
		pos(m, 57, 85); mov(m, 46, 112, 124);
		text(m->name, 143, 20, sizeof m->name); m->has_name = m->name[0] != 0;
		m->shiptype = (uint8_t)bits(263, 8);
		return 1;
	case 5:
		if (nchars < 40) return 0;
		text(m->call, 70, 7, sizeof m->call); m->has_call = m->call[0] != 0;
		text(m->name, 112, 20, sizeof m->name); m->has_name = m->name[0] != 0;
		m->shiptype = (uint8_t)bits(232, 8);
		return 1;
	case 24:
		if (nchars < 22) return 0;
		if (bits(38, 2) == 0) { text(m->name, 40, 20, sizeof m->name); m->has_name = m->name[0] != 0; }
		else { m->shiptype = (uint8_t)bits(40, 8); text(m->call, 90, 7, sizeof m->call); m->has_call = m->call[0] != 0; }
		return 1;
	case 21:
		if (nchars < 37) return 0;
		m->shiptype = (uint8_t)bits(38, 5);		// (the aid's type)
		text(m->name, 43, 20, sizeof m->name); m->has_name = m->name[0] != 0;
		pos(m, 164, 192);
		return 1;
	case 14:
		text(m->text, 40, (nchars * 6 - 40) / 6, sizeof m->text);
		return 1;
	}
	return 0;
}

static int fld(const char *s, int i, const char **b)	// field i (0: "!AIVDM"): its start and length
{
	while (i && *s) { if (*s++ == ',') i--; }
	if (i) return -1;
	*b = s; int n = 0;
	while (s[n] && s[n] != ',' && s[n] != '*') n++;
	return n;
}
int ais_sentence(ais_asm_t *a, const char *s, ais_msg_t *m)
{
	const char *b;
	if (s[0] != '!' || s[1] != 'A' || s[2] < 'A' || s[3] != 'V' || s[4] != 'D' || (s[5] != 'M' && s[5] != 'O')) return 0;
	int n;
	if ((n = fld(s, 1, &b)) != 1 || *b < '1' || *b > '9') return 0;
	int parts = *b - '0';
	if ((n = fld(s, 2, &b)) != 1 || *b < '1' || *b > '9') return 0;
	int num = *b - '0';
	int seq = (n = fld(s, 3, &b)) == 1 ? *b : 0;
	if ((n = fld(s, 5, &b)) <= 0) return 0;
	if (num == 1) { a->n = 0; a->parts = (uint8_t)parts; a->next = 1; a->seq = (uint8_t)seq; }
	else if (num != a->next || parts != a->parts || seq != a->seq) { a->n = 0; a->next = 0; return 0; }	// a part missing
	if (a->n + n > a->max) { a->n = 0; a->next = 0; return 0; }
	for (int i = 0; i < n; i++) a->buf[a->n++] = b[i];
	a->next = (uint8_t)(num + 1);
	if (num < parts) return 0;
	a->next = 0;
	return ais_decode(a->buf, a->n, m);
}

int ais_sart(const ais_msg_t *m)
{
	uint32_t p = m->mmsi / 1000000u;		// 970xxyyyy SART, 972xxyyyy MOB, 974xxyyyy EPIRB-AIS
	if (p != 970 && p != 972 && p != 974) return 0;
	if (m->type <= 3 && m->navstat == 15) return 2;	// (M.1371: navigational status 14 active, 15 in test)
	if (m->type == 14) for (const char *t = m->text; *t; t++) if (t[0] == 'T' && t[1] == 'E' && t[2] == 'S' && t[3] == 'T') return 2;	// "SART TEST"
	return 1;
}

int ais_cpa(int32_t la1, int32_t lo1, int sog1, int cog1, int32_t la2, int32_t lo2, int sog2, int cog2, uint32_t *cpa_m, int32_t *tcpa_s)
{
	// a flat patch round own position (the targets that matter are a few miles off): x east, y north, metres
	double k = m_cos(la1 * 1e-5 * 3.14159265358979 / 180.0);
	double x = (lo2 - lo1) * 1e-5 * 111320.0 * k, y = (la2 - la1) * 1e-5 * 111320.0;
	double v1 = sog1 < 0 ? 0 : sog1 * 0.1 * 1852.0 / 3600.0, v2 = sog2 < 0 ? 0 : sog2 * 0.1 * 1852.0 / 3600.0;	// m/s
	double a1 = (cog1 < 0 ? 0 : cog1) * 0.1 * 3.14159265358979 / 180.0, a2 = (cog2 < 0 ? 0 : cog2) * 0.1 * 3.14159265358979 / 180.0;
	double vx = v2 * m_sin(a2) - v1 * m_sin(a1), vy = v2 * m_cos(a2) - v1 * m_cos(a1);	// the target relative to own
	double vv = vx * vx + vy * vy;
	if (vv < 1e-4) return 0;
	double t = -(x * vx + y * vy) / vv;
	double cx = x + vx * t, cy = y + vy * t;
	*cpa_m = (uint32_t)m_sqrt(cx * cx + cy * cy);
	*tcpa_s = (int32_t)t;
	return 1;
}
