// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the DMR GPS Info LC (ETSI TS 102 361-2 7.2.16): FLCO 8, FID 0, then 4 reserved bits, the position
// error (3 bits), the longitude (25 bits, two's complement, 360 / 2^25 degree) and the latitude (24 bits, 180 / 2^24)
#pragma once
#include <stdint.h>
void dmr_gps_lc_make(int32_t lat_e5, int32_t lon_e5, int error, uint8_t lc[9]);	// error: 0 < 2 m ... 6 > 200 km, 7 not known
int dmr_gps_lc_read(const volatile uint8_t *lc, int32_t *lat_e5, int32_t *lon_e5);	// 1 if a GPS Info LC with a position
