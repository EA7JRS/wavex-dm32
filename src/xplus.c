// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: this fork's own settings sector (xplus.h). Two sectors used in turn, as WaveX's settings and the
// APRS ones: each save goes to the other one with the count up, so a power cut in the middle of a save (the sector
// erased, not yet written) leaves the last good copy in the other; the newest good one is read. A record from before
// (one sector, "PLUS", no count) is read as count 0
#include <string.h>
#include "xplus.h"
#include "flash.h"

#define XP_MAGIC 0x53554C50u	// "PLUS": the one-sector record before
#define XP_MAGIC2 0x3253504Cu	// "LPS2": with its count (16 bytes)
#define XP_MAGIC3 0x3353504Cu	// "LPS3": 48 bytes (EA7JRS: the two sides' settings)
#define XP_MAGIC4 0x3453504Cu	// "LPS4": 52 bytes (EA7JRS: the APRS FSK 4800 frequency)
typedef struct { uint32_t magic, seq; uint8_t b[XP_N]; uint32_t sum; } xp_rec_t;
static xp_rec_t xp;
static uint8_t xp_read, xp_due;
static uint32_t xp_wait;
static uint32_t xp_hash(uint32_t h, const uint8_t *b, int n) { for (int i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; return h; }
static uint32_t xp_sum(const xp_rec_t *r) { return xp_hash(2166136261u ^ r->seq, r->b, XP_N); }
static int xp_get(uint32_t addr, xp_rec_t *r)	// 1: a good record there
{
	if (!flash_read(addr, r, sizeof *r)) return 0;
	if (r->magic == XP_MAGIC4) return r->sum == xp_sum(r);
	if (r->magic == XP_MAGIC3) {	// 48 bytes: taken over, the rest zero
		struct { uint32_t magic, seq; uint8_t b[XP_N3]; uint32_t sum; } o;
		if (!flash_read(addr, &o, sizeof o) || o.sum != xp_hash(2166136261u ^ o.seq, o.b, XP_N3)) return 0;
		memset(r, 0, sizeof *r); r->magic = XP_MAGIC4; r->seq = o.seq; memcpy(r->b, o.b, XP_N3); r->sum = xp_sum(r);
		return 1;
	}
	if (r->magic == XP_MAGIC2) {	// 16 bytes, with its count: taken over, the rest zero
		struct { uint32_t magic, seq; uint8_t b[XP_N2]; uint32_t sum; } o;
		if (!flash_read(addr, &o, sizeof o) || o.sum != xp_hash(2166136261u ^ o.seq, o.b, XP_N2)) return 0;
		memset(r, 0, sizeof *r); r->magic = XP_MAGIC4; r->seq = o.seq; memcpy(r->b, o.b, XP_N2); r->sum = xp_sum(r);
		return 1;
	}
	if (addr != FLASH_XPLUS) return 0;
	struct { uint32_t magic; uint8_t b[XP_N2]; uint32_t sum; } o;	// before: no count
	if (!flash_read(addr, &o, sizeof o) || o.magic != XP_MAGIC || o.sum != xp_hash(2166136261u, o.b, XP_N2)) return 0;
	memset(r, 0, sizeof *r); r->magic = XP_MAGIC4; r->seq = 0; memcpy(r->b, o.b, XP_N2); r->sum = xp_sum(r);
	return 1;
}
uint8_t *xplus(void)
{
	if (!xp_read) {
		xp_read = 1;
		xp_rec_t a, b; int ga = xp_get(FLASH_XPLUS, &a), gb = xp_get(FLASH_XPLUS2, &b);
		if (ga && (!gb || a.seq >= b.seq)) xp = a; else if (gb) xp = b; else memset(&xp, 0, sizeof xp);
	}
	return xp.b;
}
void xplus_save(void)
{
	xplus();
	xp_due = 0;
	xp.magic = XP_MAGIC4; xp.seq++; xp.sum = xp_sum(&xp);
	flash_save(xp.seq & 1 ? FLASH_XPLUS2 : FLASH_XPLUS, &xp, sizeof xp);	// (one sector erase each: changes are rare)
}
void xplus_later(void) { xp_due = 1; xp_wait = 0; }
void xplus_tick(uint32_t ms) { if (xp_due && (xp_wait += ms) >= 3000) xplus_save(); }	// 3 s after the last change
void xplus_flush(void) { if (xp_due) xplus_save(); }
#ifdef XPLUS_TEST
void xplus_test_reload(void) { xp_read = 0; }	// (tests/xplus_test.c: a restart)
#endif
