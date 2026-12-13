// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: AIS sentences from the cable (src/ais.c), on the PC (make test). The type 1, 5, 18 and 24
// sentences are gpsd's AIVDM examples with the values its documentation gives; the others were built by a separate
// encoder (ITU-R M.1371 layouts) for these values.
#include <stdio.h>
#include <string.h>
#include "../src/ais.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static char buf[240];
static ais_asm_t a = { buf, sizeof buf, 0, 0, 0, 0 };
static int one(const char *s, ais_msg_t *m) { return ais_sentence(&a, s, m); }

int main(void)
{
	ais_msg_t m;
	CHECK(one("!AIVDM,1,1,,B,177KQJ5000G?tO`K>RA1wUbN0TKH,0*5C", &m), "type 1");
	CHECK(m.type == 1 && m.mmsi == 477553000 && m.navstat == 5 && m.has_pos && m.lat_e5 == 4758283 && m.lon_e5 == -12234583, "type 1: %u %d %d %d", m.mmsi, m.navstat, m.lat_e5, m.lon_e5);
	CHECK(m.has_mov && m.sog_kn10 == 0 && m.cog10 == 510 && m.hdg == 181, "type 1: course 51.0, heading 181");
	CHECK(!one("!AIVDM,2,1,1,A,55?MbV02;H;s<HtKR20EHE:0@T4@Dn2222222216L961O5Gf0NSQEp6ClRp8,0*1C", &m), "type 5: first part waits");
	CHECK(one("!AIVDM,2,2,1,A,88888888880,2*25", &m) && m.type == 5 && m.mmsi == 351759000, "type 5 whole");
	CHECK(!strcmp(m.name, "EVER DIADEM") && !strcmp(m.call, "3FOF8") && m.shiptype == 70, "type 5: '%s' '%s' %d", m.name, m.call, m.shiptype);
	CHECK(!one("!AIVDM,2,2,1,A,88888888880,2*25", &m), "a second part without its first is dropped");
	CHECK(one("!AIVDM,1,1,,B,B52K>;h00Fc>jpUlNV@ikwpUoP06,0*4C", &m) && m.type == 18 && m.mmsi == 338087471, "type 18");
	CHECK(m.lat_e5 == 4068454 && m.lon_e5 == -7407213 && m.sog_kn10 == 1 && m.cog10 == 796 && m.hdg == -1, "type 18: %d %d", m.lat_e5, m.lon_e5);
	CHECK(one("!AIVDM,1,1,,A,H42O55i18tMET00000000000000,2*6D", &m) && m.type == 24 && !strcmp(m.name, "PROGUY"), "type 24 A");
	CHECK(one("!AIVDM,1,1,,A,H42O55lti4hhhilD3nink000?050,0*40", &m) && !strcmp(m.call, "TC6163") && m.shiptype == 60, "type 24 B");
	CHECK(one("!AIVDM,1,1,,A,C3EgJ@00Nwpkk25>LC1uETg0V2HdNT00000000000000BP000020,1*40", &m) && m.type == 19 && m.mmsi == 224123456, "type 19");
	CHECK(!strcmp(m.name, "SALVOR") && m.shiptype == 37 && m.sog_kn10 == 123 && m.cog10 == 2005 && m.lat_e5 == 3653000 && m.lon_e5 == -628330, "type 19 fields");
	CHECK(one("!AIVDM,1,1,,A,E>jAVDPQPQ7h:90S0V3Pa000000Oj<7@:FQGP00000v000,5*18", &m) && m.type == 21 && !strcmp(m.name, "CABO TRAFALGAR") && m.lat_e5 == 3618250, "type 21: '%s'", m.name);
	CHECK(one("!AIVDM,1,1,,A,>>M;`h1<59B04=@UHD,2*39", &m) && m.type == 14 && !strcmp(m.text, "SART ACTIVE") && ais_sart(&m) == 1, "type 14 SART active");
	CHECK(one("!AIVDM,1,1,,A,>>OrM1Plt:1@E=@,2*5E", &m) && !strcmp(m.text, "MOB TEST") && ais_sart(&m) == 2, "type 14 MOB test");
	CHECK(one("!AIVDM,1,1,,A,1>M;`h>P00wS=>PDr8`00?v00000,0*59", &m) && m.navstat == 14 && ais_sart(&m) == 1 && m.lat_e5 == 3654000, "SART position, status 14");
	m.navstat = 15; CHECK(ais_sart(&m) == 2, "status 15: in test");
	m.mmsi = 224555666; CHECK(ais_sart(&m) == 0, "a ship is no SART");
	CHECK(!one("$GPRMC,083023.000,A,3631.9000,N,00617.0000,W,0.0,,111226,,,A", &m), "not AIS");
	CHECK(one("!AIVDO,1,1,,,B52K>;h00Fc>jpUlNV@ikwpUoP06,0*", &m) && m.mmsi == 338087471, "VDO (own ship), no channel");
	// closest point of approach: own 10 kn north, a ship 2 nm ahead 10 kn south: CPA 0 in 6 minutes
	CHECK(one("!AIVDM,1,1,,A,13F9jTPP1TwS?<8DrwD725`00000,0*7A", &m) && m.sog_kn10 == 100 && m.cog10 == 1800, "the ship ahead");
	uint32_t cpa; int32_t t;
	CHECK(ais_cpa(3653000, -628330, 100, 0, m.lat_e5, m.lon_e5, m.sog_kn10, m.cog10, &cpa, &t) && cpa < 20 && t > 350 && t < 370, "CPA %u m in %d s", (unsigned)cpa, (int)t);
	CHECK(ais_cpa(3653000, -628330, 100, 900, m.lat_e5, m.lon_e5, 0, 0, &cpa, &t) && cpa > 3600 && cpa < 3800, "own east, the ship still: CPA %u m (2 nm abeam)", (unsigned)cpa);
	CHECK(!ais_cpa(3653000, -628330, 0, 0, m.lat_e5, m.lon_e5, 0, 0, &cpa, &t), "neither moving");
	printf("ais_test: %d of %d checks passed\n", checks - fails, checks);
	return fails != 0;
}
