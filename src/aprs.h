// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: APRS on 1200 baud AFSK (Bell 202). Receive: the demodulator on the HR_C7000's receive audio, AX.25
// frames, positions. Transmit: position beacons from the GPS.
#pragma once
#include <stdint.h>

#define NSTATIONS 16
typedef struct {
	char call[10];
	char text[28];		// the comment or status, cut
	int32_t lat_e5, lon_e5;	// 0x7FFFFFFF = no position
	uint8_t hour, minute;
	uint16_t count;
} station_t;
extern station_t stations[NSTATIONS];
extern int nstations;
extern uint32_t aprs_frames, aprs_bad;	// frames decoded, frames with a bad checksum

void aprs_samples(const int16_t *s, int n);	// feed 8 kHz receive audio
int aprs_beacon(const char *call, int ssid, int32_t lat_e5, int32_t lon_e5, const char *comment);	// 1 sent (blocks ~1 s)
int aprs_send_raw(const uint8_t *frame, int len);	// an AX.25 frame without FCS (KISS); the caller keys
int aprs_new(void);				// stations changed since the last call
void aprs_set_path(int sel);		// 1.2: 0 WIDE1-1,WIDE2-1  1 WIDE2-1  2 WIDE2-2  3 WIDE1-1  4 none
