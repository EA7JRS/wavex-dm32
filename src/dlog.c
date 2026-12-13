// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the debug log's ring (dlog.h)
#include <string.h>
#include "dlog.h"

static char ring[DLOG_N];
static uint32_t head;			// bytes written so far; the ring holds the last DLOG_N of them
static uint32_t (*clock_ms)(void);
void dlog_set_clock(uint32_t (*ms)(void)) { clock_ms = ms; }

char *dl_s(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
char *dl_u(char *p, uint32_t v) { char t[11]; int n = 0; do t[n++] = (char)('0' + v % 10); while (v /= 10); while (n) *p++ = t[--n]; *p = 0; return p; }
char *dl_i(char *p, int32_t v) { if (v < 0) { *p++ = '-'; return dl_u(p, (uint32_t)-v); } return dl_u(p, (uint32_t)v); }
static char *frac(char *p, uint32_t v, int digits) { char t[8]; for (int i = digits - 1; i >= 0; i--) { t[i] = (char)('0' + v % 10); v /= 10; } for (int i = 0; i < digits; i++) *p++ = t[i]; *p = 0; return p; }
char *dl_mhz(char *p, uint32_t hz) { p = dl_u(p, hz / 1000000u); *p++ = '.'; return frac(p, hz % 1000000u, 6); }
char *dl_tenths(char *p, uint32_t v) { p = dl_u(p, v / 10u); *p++ = '.'; return frac(p, v % 10u, 1); }

static void put(const char *s, int n) { for (int i = 0; i < n; i++) ring[head++ % DLOG_N] = s[i]; }
void dlog(const char *s)
{
	char t[16], *p = t;
	uint32_t ms = clock_ms ? clock_ms() : 0;
	// [   12.345] (seconds since power-on, right aligned to 6 digits: 11 days)
	char u[12]; char *e = dl_u(u, ms / 1000u); int n = (int)(e - u);
	*p++ = '[';
	for (int i = n; i < 6; i++) *p++ = ' ';
	p = dl_s(p, u); *p++ = '.'; p = frac(p, ms % 1000u, 3); *p++ = ']'; *p++ = ' ';
	put(t, (int)(p - t));
	int l = (int)strlen(s); if (l > 200) l = 200;
	put(s, l);
	put("\r\n", 2);
}
uint32_t dlog_head(void) { return head; }
uint32_t dlog_oldest(void) { return head > DLOG_N ? head - DLOG_N : 0; }
char dlog_at(uint32_t pos) { return pos < dlog_oldest() || pos >= head ? '.' : ring[pos % DLOG_N]; }
uint32_t dlog_fix(uint32_t from)
{
	if (from >= dlog_oldest()) return from;
	from = dlog_oldest();			// overwritten: from the first whole line kept
	if (from == 0) return 0;
	while (from < head && ring[from % DLOG_N] != '\n') from++;
	return from < head ? from + 1 : head;
}
int dlog_read(uint32_t from, char *out, int max)
{
	int n = 0;
	from = dlog_fix(from);
	while (from < head && n < max) out[n++] = ring[from++ % DLOG_N];
	return n;
}
