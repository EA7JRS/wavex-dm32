// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 GPS: NMEA from the radio's GPS module (UART1, 9600 baud).
#pragma once
#include <stdint.h>

#define GPS_MAX_SATS 32

typedef struct { uint8_t prn, elev, snr, sys; uint16_t az; } gps_sat_t;	// sys: 0 GPS, 1 GLONASS, 2 BeiDou, 3 Galileo

typedef struct {
	uint8_t fix;			// 0 none, 1 2D/3D fix
	uint8_t used;			// satellites used in the fix
	uint8_t in_view;		// satellites seen (all systems)
	int32_t lat_e5, lon_e5;		// degrees x 100000, + north / + east
	int32_t alt_dm;			// altitude, decimetres
	uint16_t speed_kmh10;		// km/h x 10
	uint16_t course10;		// degrees x 10
	uint8_t hour, minute, second;	// UTC
	uint8_t day, month, year;	// UTC, year since 2000
	uint8_t have_time;
	uint8_t nsat;
	gps_sat_t sat[GPS_MAX_SATS];
	uint32_t sentences;		// good sentences parsed
} gps_t;

extern gps_t gps;

void gps_byte(char c);		// feed one received character
void gps_power(int on);
void gps_poll(void);		// read whatever the module has sent
