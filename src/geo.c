// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: distance and bearing on the great circle and the Maidenhead locator (geo.h), the formulas of the
// APRS LoRa+ project (Geo.kt of its app's core) in C. Reference values in tests/geo_test.c.
#include "geo.h"
#include "fmath.h"

#define RAD (M_PI_D / 180.0)
#define R_KM 6371.0088

double geo_distance_km(double lat1, double lon1, double lat2, double lon2)
{
	double p1 = lat1 * RAD, p2 = lat2 * RAD, sp = m_sin((p2 - p1) / 2), sl = m_sin((lon2 - lon1) * RAD / 2);
	double a = sp * sp + m_cos(p1) * m_cos(p2) * sl * sl;
	double s = m_sqrt(a);
	return 2 * R_KM * m_asin(s > 1.0 ? 1.0 : s);
}
double geo_bearing(double lat1, double lon1, double lat2, double lon2)
{
	double p1 = lat1 * RAD, p2 = lat2 * RAD, dl = (lon2 - lon1) * RAD;
	double y = m_sin(dl) * m_cos(p2), x = m_cos(p1) * m_sin(p2) - m_sin(p1) * m_cos(p2) * m_cos(dl);
	double b = m_atan2(y, x) / RAD;
	return b < 0 ? b + 360.0 : b >= 360.0 ? b - 360.0 : b;
}
uint32_t geo_metres_e5(int32_t la1, int32_t lo1, int32_t la2, int32_t lo2)
{
	return (uint32_t)(geo_distance_km(la1 / 1e5, lo1 / 1e5, la2 / 1e5, lo2 / 1e5) * 1000.0 + 0.5);
}
int geo_bearing_e5(int32_t la1, int32_t lo1, int32_t la2, int32_t lo2)
{
	return (int)(geo_bearing(la1 / 1e5, lo1 / 1e5, la2 / 1e5, lo2 / 1e5) + 0.5) % 360;
}
void geo_locator(int32_t lat_e5, int32_t lon_e5, int chars, char *t)
{
	uint32_t lo = (uint32_t)(lon_e5 + 18000000), la = (uint32_t)(lat_e5 + 9000000);	// 1e-5 degrees from 180 W, 90 S
	if (lo >= 36000000) lo = 35999999;
	if (la >= 18000000) la = 17999999;
	t[0] = (char)('A' + lo / 2000000); t[1] = (char)('A' + la / 1000000);
	t[2] = (char)('0' + lo % 2000000 / 200000); t[3] = (char)('0' + la % 1000000 / 100000);
	if (chars >= 6) { t[4] = (char)('a' + lo % 200000 * 24 / 200000); t[5] = (char)('a' + la % 100000 * 24 / 100000); }
	if (chars >= 8) { t[6] = (char)('0' + lo % 200000 * 24 % 200000 * 10 / 200000); t[7] = (char)('0' + la % 100000 * 24 % 100000 * 10 / 100000); }
	t[chars >= 8 ? 8 : chars >= 6 ? 6 : 4] = 0;
}
