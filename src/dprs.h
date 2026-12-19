// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: D-PRS, APRS positions in D-STAR's slow data (the "GPS" blocks, mini-header 0x3n). An ICOM radio in GPS-A
// mode sends "$$CRCxxxx,CALL>APInnn,DSTAR*:!position..." and a carriage return, the CRC (CRC-CCITT as AX.25's FCS, four
// hex digits) over everything after the comma up to and including the CR; in GPS mode, NMEA sentences ($GPRMC,
// $GPGGA) with their XOR checksum, the callsign being the header's MY. (D-PRS: Pete Loveall AE5PL, aprs-is.net.)
#pragma once
#include <stdint.h>
// A GPS-A line (n characters, with or without its CR): 1 and the TNC2 packet in it (CALL>DEST,DSTAR*:info) when the CRC
// is right; 0 if not one, or damaged
int dprs_check(const char *line, int n, char *tnc2, int max);
// An NMEA RMC sentence ($GPRMC, $GNRMC) with a right checksum and a valid fix: 1 and the position (1e-5 degrees)
int dprs_rmc(const char *line, int n, int32_t *lat_e5, int32_t *lon_e5);
// The GPS-A line for a TNC2 packet: "$$CRCxxxx," the packet and a CR; its length (0 if it does not fit)
int dprs_make(const char *tnc2, char *out, int max);
