// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: this fork's own few settings that have no room in saved.x since WaveX 1.5 (its SAME county codes
// took x[178..187]): kept in their own flash sector (FLASH_XPLUS, the one the fork's SAME codes had), read once at
// power on and written when one changes (they change seldom: typed or toggled by hand).
#pragma once
#include <stdint.h>

enum { XP_MMSI1 = 0, XP_MMSI2 = 4, XP_APRSHZ = 12, XP_ROWS2 = 16, XP_SIDE = 24, XP_FSKHZ = 48, XP_N = 52, XP_N2 = 16, XP_N3 = 48 };	// Marine DSC's two MMSIs (LE u32), the custom APRS frequency (Hz, LE u32); 8-11: Settings rows 91-94 (EA7JRS: SSB filter, AM filter, FM narrow, RX DSP; ui.c slot); 16-23: rows 95 on (dual watch hold and TX side); 24-47: the other side's own settings (ui.c side_*). XP_N2: the size before (records of 16 bytes are read and taken over); 48-51: the APRS FSK 4800 frequency (Hz, LE u32); XP_N3: the size before that (LPS3)
uint8_t *xplus(void);			// the bytes (loaded on first use)
void xplus_save(void);			// after a change
void xplus_later(void);			// a change made often (the A/B swap): saved a few seconds later, one write for a run
void xplus_tick(uint32_t ms);		// (settings_tick)
void xplus_flush(void);			// now, if one is waiting (power off)
