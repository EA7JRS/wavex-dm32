// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: this fork's own settings sector (xplus.h)
#include <string.h>
#include "xplus.h"
#include "flash.h"

#define XP_MAGIC 0x53554C50u	// "PLUS"
static struct { uint32_t magic; uint8_t b[XP_N]; uint32_t sum; } xp;
static uint8_t xp_read;
static uint32_t xp_sum(void) { uint32_t h = 2166136261u; for (unsigned i = 0; i < sizeof xp.b; i++) h = (h ^ xp.b[i]) * 16777619u; return h; }
uint8_t *xplus(void)
{
	if (!xp_read) {
		xp_read = 1;
		if (!flash_read(FLASH_XPLUS, &xp, sizeof xp) || xp.magic != XP_MAGIC || xp.sum != xp_sum()) memset(&xp, 0, sizeof xp);
	}
	return xp.b;
}
void xplus_save(void)
{
	xplus();
	xp.magic = XP_MAGIC; xp.sum = xp_sum();
	flash_save(FLASH_XPLUS, &xp, sizeof xp);	// (one sector erase: a typed MMSI or a skip put back is rare)
}
