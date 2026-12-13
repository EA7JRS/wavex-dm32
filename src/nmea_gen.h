// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: NMEA 0183 sentences the radio writes itself on the cable (Cable = NMEA out), besides the GPS's:
// waypoints for the stations and beacons heard ($GPWPL, or Kenwood's $PKWDWPL as the TH-D74 / TM-D710 send them, which
// Dire Wolf's waypoint.c documents), the GO TO destination ($GPRMB) and the marine DSC calls heard ($CDDSC, as a marine
// VHF radio gives them to a chart plotter). Also the checks on the GPS's own lines: checksum, length, talker.
#pragma once
#include <stdint.h>
#include "dsc.h"

#define NMEA_MAX 82			// characters in a sentence, $ to LF (IEC 61162-1)

int nmea_check(const uint8_t *s, int n);	// a whole line, $ or ! to LF: 1 if its checksum is right and it fits NMEA_MAX
int nmea_to_gp(uint8_t *s, int n);	// RMC, GGA, GLL, VTG, ZDA from GN / GL / GB / BD / GA...: as GP, checksum again; 1 if changed
int nmea_finish(char *o, int n);	// o[0..n) is "$...": adds "*hh\r\n"; the length
char *nmea_name(char *p, const char *name, int max);	// a waypoint name: ',' -> '|', '*' -> '~', no controls
// a waypoint: name (a call, an object), position in degrees x 100000
int nmea_wpl(char *o, const char *name, int32_t lat_e5, int32_t lon_e5);
// Kenwood's: utc hhmmss and date ddmmyy of now, speed km/h (-1 none), course (-1 none), altitude m (-32768 none)
int nmea_kwd_wpl(char *o, const char *name, int32_t lat_e5, int32_t lon_e5, int hh, int mi, int ss, int dd, int mo, int yy,
		 int speed_kmh, int course, int alt_m, char sym_t, char sym_c);
// the destination: range m, bearing (tenths of a degree, true), closing speed in tenths of a knot, arrived
int nmea_rmb(char *o, const char *name, int32_t lat_e5, int32_t lon_e5, uint32_t range_m, int bearing10, int vmg_kn10, int arrived);
int nmea_dsc(char *o, const dsc_call_t *c);	// a DSC call heard
