// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the extra settings (xplus.h), in two sectors used in turn like the settings: each save goes to the
// other one with the count up, so a power cut in the middle of a save (the sector erased, not yet written) leaves
// the last good copy in the other; the newest good one is read
#include <string.h>
#include "xplus.h"
#include "flash.h"

#define XP_MAGIC 0x3253504Cu	// "LPS2"
typedef struct { uint32_t magic, seq; uint8_t b[XP_N]; uint32_t sum; } xp_rec_t;
static xp_rec_t xp;
static uint8_t xp_read;
static uint32_t xp_sum(const xp_rec_t *r) { uint32_t h = 2166136261u ^ r->seq; for (unsigned i = 0; i < sizeof r->b; i++) h = (h ^ r->b[i]) * 16777619u; return h; }
static int xp_get(uint32_t addr, xp_rec_t *r) { return flash_read(addr, r, sizeof *r) && r->magic == XP_MAGIC && r->sum == xp_sum(r); }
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
	xp.magic = XP_MAGIC; xp.seq++; xp.sum = xp_sum(&xp);
	flash_save(xp.seq & 1 ? FLASH_XPLUS2 : FLASH_XPLUS, &xp, sizeof xp);	// (one sector erase each: changes are rare)
}
#ifdef XPLUS_TEST
void xplus_test_reload(void) { xp_read = 0; }	// (tests/xplus_test.c: a restart)
#endif
