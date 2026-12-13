// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- AIS from a receiver on the cable (Cable = NMEA out; port.c reads the !AIVDM sentences, aprs.c keeps the ships
// in the APRS list): the alerts, from the tick, so they open with the same window as every other one:
//  - an active AIS-SART (970), MOB (972) or EPIRB-AIS (974): red, always
//  - collision risk: a ship whose closest point of approach comes under Settings > Scan & more > AIS alarm (0.5, 1 or
//    2 nm) within 20 minutes, from your GPS course and speed and its own (ais_cpa): orange
// Included by ui.c after alert.inc ----
static const station_t *ais_station(uint32_t mmsi)
{
	char k[10]; for (int i = 8; i >= 0; i--) { k[i] = (char)('0' + mmsi % 10); mmsi /= 10; } k[9] = 0;
	for (int i = 0; i < nstations; i++) if (!strcmp(stations[i].call, k)) return &stations[i];
	return 0;
}
static void alert_ais(const station_t *st, const char *title, int col, const char *l1)
{
	alert_t a; memset(&a, 0, sizeof a);
	a.kind = AL_AIS; a.col = (uint8_t)col;
	char *p = put_s(a.key, col ? "AISC" : "AISS"); put_s(p, st->call);
	put_s(a.title, title);
	int named = st->text[0] && !(st->text[0] == 'A' && st->text[1] == 'I' && st->text[2] == 'S');	// (not "AIS class A"...)
	strncpy(a.who, named ? st->text : st->call, sizeof a.who - 1);
	strncpy(a.l1, l1, sizeof a.l1 - 1);
	a.pos = 1; a.la = st->lat_e5; a.lo = st->lon_e5;
	p = put_coord(a.l2, st->lat_e5, 0); *p++ = ' '; put_coord(p, st->lon_e5, 1);
	p = put_s(a.l3, "MMSI "); p = put_s(p, st->call);
	if (st->speed >= 0) { p = put_s(p, "  "); p = put_u(p, (uint32_t)(st->speed * 10000 / 1852 + 5) / 10, 1, ' '); p = put_s(p, " kn "); p = put_u(p, (uint32_t)st->course, 3, '0'); }
	alert_push(&a);
}
static void ais_one(uint32_t mmsi);
static void ais_tick(void) { for (int i = 0; i < 4; i++) { uint32_t m = aprs_ais_new(); if (!m) break; ais_one(m); } }
static void ais_one(uint32_t mmsi)
{
	const station_t *st = ais_station(mmsi);
	if (!st || st->lat_e5 == 0x7FFFFFFF) return;
	uint32_t p3 = mmsi / 1000000u;
	if (st->flags & ST_EMERG) {
		led_emerg_rx = 1;
		alert_ais(st, p3 == 972 ? "AIS MAN OVERBOARD" : p3 == 974 ? "AIS EPIRB" : "AIS-SART ACTIVE", 0, "Survivor locating device");
		return;
	}
	int lim = settings[SET_AISALM].v;
	if (!lim || !gps.fix || st->speed < 0) return;
	static const uint16_t lim_m[4] = { 0, 926, 1852, 3704 };	// 0.5, 1, 2 nm
	int own_kn10 = gps.have_course ? (int)gps.speed_kmh10 * 1000 / 1852 : 0;	// km/h x 10 -> knots x 10
	uint32_t cpa; int32_t t;
	if (!ais_cpa(gps.lat_e5, gps.lon_e5, own_kn10, gps.have_course ? gps.course10 : 0, st->lat_e5, st->lon_e5,
		     st->speed * 10000 / 1852, st->course * 10, &cpa, &t)) return;
	if (cpa >= lim_m[lim] || t <= 0 || t > 1200) return;
	char l1[36], *p = put_s(l1, "CPA "); p = put_dist10(p, cpa / 100u); p = put_s(p, " in "); p = put_u(p, (uint32_t)(t + 30) / 60u, 1, ' '); put_s(p, " min");
	alert_ais(st, "AIS COLLISION RISK", 1, l1);
}
const char *ui_demo_alert(int *n) { *n = al_n; return al_n ? al_q[0].title : ""; }	// tests: the alerts waiting, the first one's title
