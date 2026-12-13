// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: AIS from the cable. The radio can't hear AIS itself (GMSK 9600 on 161.975 / 162.025 MHz needs a
// flat discriminator ±10 kHz wide; the FD6818 gives 8 kHz voice audio), but an AIS receiver (dAISy, the APRS LoRa+
// MAPRS transponder, a plotter...) sends what it hears as NMEA !AIVDM / !AIVDO sentences (IEC 61162-1, ITU-R M.1371):
// these are read here. Messages 1-3 (class A position), 5 (static and voyage), 14 (safety text), 18 / 19 (class B),
// 21 (aid to navigation) and 24 (class B static). Multi-sentence messages joined (one at a time, as receivers send them).
#pragma once
#include <stdint.h>

typedef struct {
	uint8_t type, navstat, shiptype;	// navstat: 15 not defined; shiptype 0 not given
	uint8_t has_pos, has_mov, has_name, has_call;
	uint32_t mmsi;
	int32_t lat_e5, lon_e5;		// degrees x 100000 (has_pos)
	int16_t sog_kn10, cog10, hdg;	// tenths of a knot, tenths of a degree, degrees; -1 not given (has_mov: sog and cog)
	char name[21], call[8], text[40];	// trailing spaces and @ gone
} ais_msg_t;

typedef struct { char *buf; int max, n; uint8_t parts, next, seq; } ais_asm_t;	// the payload of a message in parts

// a sentence "!AIVDM,..." (or VDO), checksum already checked, no CR LF: 1 when a whole message is decoded into m
int ais_sentence(ais_asm_t *a, const char *s, ais_msg_t *m);
int ais_decode(const char *pay, int nchars, ais_msg_t *m);	// the 6-bit payload: 1 if a message read here
int ais_sart(const ais_msg_t *m);	// 1 an active AIS-SART, MOB or EPIRB-AIS (MMSI 970 / 972 / 974); 2 one in test; 0 not one
// closest point of approach: own and the target (positions, speed in tenths of a knot, course in tenths of a degree):
// the distance at it in metres and the seconds to it (< 0: already past); 0 if neither is moving
int ais_cpa(int32_t la1, int32_t lo1, int sog1, int cog1, int32_t la2, int32_t lo2, int sog2, int cog2, uint32_t *cpa_m, int32_t *tcpa_s);
