// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: great-circle distance and initial bearing on the mean sphere (they were flat-earth approximations)
// and the Maidenhead locator, with the formulas of the APRS LoRa+ project.
#pragma once
#include <stdint.h>

double geo_distance_km(double lat1, double lon1, double lat2, double lon2);	// haversine, R = 6371.0088 km
double geo_bearing(double lat1, double lon1, double lat2, double lon2);		// initial bearing, 0..360, north = 0
uint32_t geo_metres_e5(int32_t la1, int32_t lo1, int32_t la2, int32_t lo2);	// the same from 1e-5 degrees, in metres
int geo_bearing_e5(int32_t la1, int32_t lo1, int32_t la2, int32_t lo2);		// rounded, 0..359
void geo_locator(int32_t lat_e5, int32_t lon_e5, int chars, char *out);		// 4, 6 or 8 characters: IM66um52
