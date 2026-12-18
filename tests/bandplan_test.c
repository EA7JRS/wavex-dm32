// Copyright (C) 2026 Manuel - EA7JRS. SPDX-License-Identifier: GPL-3.0-or-later
// The IARU band plan notes (bandplan.c): Region 1 against VHF Handbook 10.03 sections 7.4 and 7.5, Regions 2 and 3
#include <stdio.h>
#include <string.h>
#include "bandplan.h"
static int fails, n;
static void ok(int c, const char *what) { n++; if (c) printf("ok   %s\n", what); else { fails++; printf("FAIL %s\n", what); } }
int main(void)
{
	ok(!bandplan_note(1, 145500000, BP_FM, 0), "FM voice on 145.500 (FM calling)");
	ok(!bandplan_note(1, 145375000, BP_DV, 0), "digital voice on 145.375 (DV calling)");
	ok(bandplan_note(1, 145500000, BP_FM, 1) != 0, "FM wide on 145.500: the plan says 12 kHz");
	ok(bandplan_note(1, 144300000, BP_FM, 0) != 0, "FM on 144.300: the SSB segment");
	ok(bandplan_note(1, 144800000, BP_FM, 0) != 0, "FM voice on 144.800: the data segment");
	ok(!bandplan_note(1, 145600000, BP_FM, 0), "FM to a repeater output channel 145.600 (simplex may stay)");
	ok(!bandplan_note(1, 144600000, BP_DATA, 0), "data by hand on 144.600 (data centre)");
	ok(bandplan_note(1, 432200000, BP_FM, 0) != 0, "FM on 432.200: the SSB segment");
	ok(!bandplan_note(1, 433500000, BP_FM, 1), "FM wide on 433.500 (no bandwidth limit there)");
	ok(!bandplan_note(1, 433400000, BP_DATA, 0), "SSTV / image data on 433.400");
	ok(!bandplan_note(1, 438500000, BP_DV, 0), "digital voice on 438.500");
	ok(!bandplan_note(1, 430500000, BP_DV, 0), "430.500 (national planning)");
	ok(bandplan_note(2, 144300000, BP_FM, 0) != 0, "Region 2: FM on 144.300 (SSB calling)");
	ok(!bandplan_note(2, 146520000, BP_FM, 0), "Region 2: FM calling 146.520");
	ok(!bandplan_note(2, 146520000, BP_FM, 1), "Region 2: FM wide on 146.520 (12 kHz at -6 dB)");
	ok(bandplan_note(1, 145500000, BP_FM, 1) != 0, "Region 1: FM wide on 145.500 (12 kHz)");
	ok(!bandplan_note(2, 144490000, BP_FM, 0), "Region 2: FM to the ISS on 144.490 (note 2)");
	ok(bandplan_note(2, 145795000, BP_FM, 0) != 0, "Region 2: the guard band 145.790-145.800");
	ok(bandplan_note(2, 425000000, BP_FM, 0) != 0, "Region 2: 425 MHz is the ATV segment");
	ok(!bandplan_note(2, 446000000, BP_FM, 1), "Region 2: 446.000 (local option)");
	ok(bandplan_note(3, 144030000, BP_FM, 0) != 0, "Region 3: FM on 144.030 (EME / narrowband)");
	ok(!bandplan_note(3, 146500000, BP_FM, 1), "Region 3: FM wide on 146.500 (25 kHz)");
	ok(bandplan_note(3, 432000000, BP_DV, 0) != 0, "Region 3: DV on 432.000 (EME)");
	ok(!bandplan_note(3, 439000000, BP_DV, 0), "Region 3: DV on 439.000");
	ok(!bandplan_note(0, 144300000, BP_FM, 0), "region not known: not checked here");
	ok(!bandplan_note(1, 446006250, BP_FM, 0), "outside 144-146 / 430-440: not this plan's");
	// the note (a warning, nothing stopped): two lines, the segment and what it is not for
	const char *t = bandplan_note(1, 144300000, BP_FM, 0);
	ok(t && !strcmp(t, "CW / SSB / beacons segment\nNot for FM voice in Region 1"), "note: FM on 144.300");
	t = bandplan_note(1, 145000000, BP_DATA, 0);
	ok(t && !strcmp(t, "Repeater inputs (FM / DV)\nNot a data frequency in Region 1"), "note: APRS on 145.000");
	t = bandplan_note(1, 144800000, BP_DV, 0);
	ok(t && !strcmp(t, "Data segment (APRS 144.800)\nNot for digital voice in Region 1"), "note: DMR on 144.800");
	t = bandplan_note(1, 145500000, BP_FM, 1);
	ok(t && !strcmp(t, "FM wide (25 kHz)\n12 kHz channels here in Region 1"), "note: FM wide on 145.500");
	t = bandplan_note(2, 144300000, BP_FM, 0);
	ok(t && !strcmp(t, "CW / SSB / weak signal segment\nNot for FM voice in Region 2"), "note: Region 2, FM on 144.300");
	ok(!bandplan_note(1, 145500000, BP_FM, 0), "no note: FM on 145.500");
	ok(!bandplan_note(1, 144800000, BP_DATA, 0), "no note: APRS on 144.800");
	ok(!bandplan_note(1, 144600000, BP_DATA, 0), "no note: data by hand on 144.600 (only unattended stations are out)");
	ok(!bandplan_note(2, 146520000, BP_FM, 1), "no note: Region 2, FM wide on 146.520");
	ok(!bandplan_note(0, 144300000, BP_FM, 0), "no note: region not known");
	ok(!bandplan_note(1, 446006250, BP_FM, 0), "no note: outside the plan");
	printf("%d checks, %d failed\n", n, fails);
	return fails != 0;
}
