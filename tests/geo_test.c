// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the great-circle formulas and the locator on the PC (make test).
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/geo.h"
double m_sin(double x) { return sin(x); } double m_cos(double x) { return cos(x); } double m_sqrt(double x) { return sqrt(x); }
double m_atan2(double y, double x) { return atan2(y, x); } double m_asin(double x) { return asin(x); }

static int checks, fails;
#define NEAR(v, want, tol, what) do { checks++; double _v = (v); if (fabs(_v - (want)) > (tol)) { fails++; printf("FAIL %s: %.5f, want %.5f\n", what, _v, (double)(want)); } } while (0)
#define CHECK(c, what) do { checks++; if (!(c)) { fails++; printf("FAIL %s\n", what); } } while (0)

int main(void)
{
	// great circle: Madrid - Rota and a long one (JFK - LHR, 5540 km on this sphere), a degree of latitude, the equator
	NEAR(geo_distance_km(0, 0, 1, 0), 111.195, 0.001, "a degree of latitude");
	NEAR(geo_distance_km(0, 0, 0, 90), 6371.0088 * 3.14159265358979 / 2, 0.001, "a quarter of the equator");
	NEAR(geo_distance_km(40.6413, -73.7781, 51.4700, -0.4543), 5540.0, 3.0, "JFK - LHR");
	NEAR(geo_bearing(40.6413, -73.7781, 51.4700, -0.4543), 51.4, 0.2, "JFK - LHR initial bearing");
	NEAR(geo_bearing(0, 0, 1, 0), 0.0, 1e-9, "north"); NEAR(geo_bearing(0, 0, 0, 1), 90.0, 1e-9, "east");
	NEAR(geo_bearing(0, 0, -1, 0), 180.0, 1e-9, "south"); NEAR(geo_bearing(0, 0, 0, -1), 270.0, 1e-9, "west");
	CHECK(geo_metres_e5(3653000, -629000, 3653000, -629000) == 0, "no distance");
	NEAR(geo_metres_e5(3653000, -629000, 3654000, -629000), 1111.95, 1.0, "0.01 degrees north");
	CHECK(geo_bearing_e5(3653000, -629000, 3653000, -628000) == 90 && geo_bearing_e5(3653000, -629000, 3652000, -629000) == 180, "bearings from 1e-5 degrees");
	char t[9];
	geo_locator(3662000, -635000, 6, t); CHECK(!strcmp(t, "IM66to"), "locator Rota");
	geo_locator(4071280, -7400600, 8, t); CHECK(!strcmp(t, "FN20xr91"), "locator New York, 8"); geo_locator(4071280, -7400600, 4, t); CHECK(!strcmp(t, "FN20"), "locator, 4");
	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}
