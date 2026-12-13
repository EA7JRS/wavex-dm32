// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: this fork's own few settings that have no room in saved.x since WaveX 1.5 (its SAME county codes
// took x[178..187]): kept in their own flash sector (FLASH_XPLUS, the one the fork's SAME codes had), read once at
// power on and written when one changes (they change seldom: typed or toggled by hand).
#pragma once
#include <stdint.h>

enum { XP_MMSI1 = 0, XP_MMSI2 = 4, XP_APRSHZ = 12, XP_N = 16 };	// Marine DSC's two MMSIs (LE u32), the custom APRS frequency (Hz, LE u32); 8-11: Settings rows 91-94 (EA7JRS: SSB filter, AM filter, FM narrow, RX DSP; ui.c slot)
uint8_t *xplus(void);			// the bytes (loaded on first use)
void xplus_save(void);			// after a change
