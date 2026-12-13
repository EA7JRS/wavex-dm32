// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the DMR GPS Info LC (see dmr_gps.h)
#include "dmr_gps.h"

void dmr_gps_lc_make(int32_t lat_e5, int32_t lon_e5, int error, uint8_t lc[9])
{
	int64_t la = ((int64_t)lat_e5 * 0x1000000 + (lat_e5 >= 0 ? 9000000 : -9000000)) / 18000000;	// rounded
	int64_t lo = ((int64_t)lon_e5 * 0x2000000 + (lon_e5 >= 0 ? 18000000 : -18000000)) / 36000000;
	if (la > 0x7FFFFF) la = 0x7FFFFF;
	if (lo > 0xFFFFFF) lo = 0xFFFFFF;
	uint64_t b = (uint64_t)(error & 7) << 49 | ((uint64_t)lo & 0x1FFFFFF) << 24 | ((uint64_t)la & 0xFFFFFF);
	lc[0] = 0x08; lc[1] = 0x00;
	for (int i = 8; i >= 2; i--) { lc[i] = (uint8_t)b; b >>= 8; }
}
int dmr_gps_lc_read(const volatile uint8_t *lc, int32_t *lat_e5, int32_t *lon_e5)
{
	if ((lc[0] & 0x3F) != 8 || lc[1] != 0) return 0;
	uint64_t b = 0;
	for (int i = 2; i < 9; i++) b = b << 8 | lc[i];
	int32_t lon = (int32_t)((b >> 24) & 0x1FFFFFF); if (lon & 0x1000000) lon -= 0x2000000;
	int32_t lat = (int32_t)(b & 0xFFFFFF); if (lat & 0x800000) lat -= 0x1000000;
	*lat_e5 = (int32_t)((int64_t)lat * 18000000 / 0x1000000); *lon_e5 = (int32_t)((int64_t)lon * 36000000 / 0x2000000);
	return 1;
}
