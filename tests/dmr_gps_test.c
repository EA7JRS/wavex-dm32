// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The DMR GPS Info LC (src/dmr_gps.c): positions all over the world read back within the format's step (about 1e-5
// degree), the fields where TS 102 361-2 7.2.16 puts them, and not a GPS Info LC refused
#include <stdio.h>
#include <stdlib.h>
#include "../src/dmr_gps.h"
static int fails, n;
static void check(const char *what, int ok) { n++; if (!ok) { printf("FAIL %s\n", what); fails++; } }
int main(void)
{
	uint8_t lc[9]; int32_t la, lo;
	dmr_gps_lc_make(3653000, -628400, 1, lc);
	check("FLCO 8, FID 0", lc[0] == 0x08 && lc[1] == 0x00);
	check("reserved 0, error 1", (lc[2] >> 4) == 0 && ((lc[2] >> 1) & 7) == 1);
	check("Cadiz back", dmr_gps_lc_read(lc, &la, &lo) && abs(la - 3653000) <= 2 && abs(lo + 628400) <= 2);
	srand(5); int bad = 0;
	for (int k = 0; k < 20000; k++) {
		int32_t a = (rand() % 17999999) - 8999999, b = (rand() % 35999999) - 17999999;
		dmr_gps_lc_make(a, b, 1, lc);
		if (!dmr_gps_lc_read(lc, &la, &lo) || abs(la - a) > 2 || abs(lo - b) > 2) bad++;
	}
	check("20000 positions back within 2e-5 degree", bad == 0);
	dmr_gps_lc_make(-9000000, 17999999, 7, lc);
	check("the edges", dmr_gps_lc_read(lc, &la, &lo) && la <= -8999998 && lo >= 17999997);
	lc[0] = 0x00;
	check("a voice LC is not GPS Info", !dmr_gps_lc_read(lc, &la, &lo));
	if (fails) { printf("dmr_gps_test: %d of %d failed\n", fails, n); return 1; }
	printf("dmr_gps_test: all %d passed\n", n);
	return 0;
}
