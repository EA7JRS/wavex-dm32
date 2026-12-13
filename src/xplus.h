// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: a few settings that have no room in saved.x since 1.5 (the SAME county codes took x[178..187]): kept
// in their own flash record (FLASH_XPLUS / FLASH_XPLUS2, two sectors used in turn), read once on first use and written when one changes (they change seldom:
// typed by hand).
#pragma once
#include <stdint.h>

enum { XP_MMSI1 = 0, XP_MMSI2 = 4, XP_N = 16 };	// Marine DSC's two MMSIs (LE u32); the rest free for later
uint8_t *xplus(void);			// the bytes (loaded on first use)
void xplus_save(void);			// after a change
