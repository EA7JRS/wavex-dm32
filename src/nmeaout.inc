// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- NMEA out (Cable = NMEA out): the radio's own sentences between the GPS's, as APRS radios and marine radios give
// them to a chart plotter or a GPS navigator (nmea_gen.c):
//  - Settings > Scan & more > NMEA waypoints = GPWPL or Kenwood: each APRS station or object with a position (DSC ships
//    and DMR / D-STAR / C4FM stations are in that list too) and each 406 MHz beacon with one, as a waypoint, when it
//    is heard with a new position; all of them again every 5 minutes and when the cable is set to NMEA out, for a
//    plotter plugged in later
//  - every DSC call heard, as $CDDSC, each time it is heard (also its repeats)
//  - with a GO TO destination and a GPS fix, $GPRMB every 2 s: range, bearing and the speed closing on it
// One sentence every 200 ms at most, so the GPS's own lines are never held up. Included by ui.c after alert.inc ----
#include "nmea_gen.h"

static uint32_t no_sent[32]; static int no_n;	// the waypoints sent (a key of the name and position), newest last
static int no_has(uint32_t k) { for (int i = 0; i < no_n; i++) if (no_sent[i] == k) return 1; return 0; }
static void no_add(uint32_t k) { if (no_n == 32) { memmove(no_sent, no_sent + 1, sizeof no_sent[0] * 31); no_n--; } no_sent[no_n++] = k; }
static uint32_t no_dsc[NDSC];			// the DSC calls: their key and count
static uint32_t no_key(const char *s, int32_t a, int32_t b)
{
	uint32_t h = 2166136261u;
	while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; }
	h ^= (uint32_t)a; h *= 16777619u; h ^= (uint32_t)b; h *= 16777619u;
	return h ? h : 1;
}
static int no_one(char *o)	// the next sentence waiting (0: none)
{
	int wp = settings[SET_NMEAWP].v;
	for (int i = 0; i < ndsc; i++) {	// DSC first: a distress call is what a plotter must have
		uint32_t k = dsc_list[i].key * 31u + dsc_list[i].count;
		if (no_dsc[i] != k) { no_dsc[i] = k; return nmea_dsc(o, &dsc_list[i].c); }
	}
	if (!wp) return 0;
	for (int i = 0; i < nstations && i < NSTATIONS; i++) {
		const station_t *s = &stations[i];
		if (s->lat_e5 == 0x7FFFFFFF || (s->flags & ST_KILLED) || s->kind == RXK_AIS) continue;	// (AIS ships: the plotter has them already)
		uint32_t k = no_key(s->call, s->lat_e5, s->lon_e5);
		if (no_has(k)) continue;
		no_add(k);
		if (wp == 1) return nmea_wpl(o, s->call, s->lat_e5, s->lon_e5);
		return nmea_kwd_wpl(o, s->call, s->lat_e5, s->lon_e5, gps.hour, gps.minute, gps.second, gps.day, gps.month, gps.year,
				    s->speed, s->course, s->alt, s->sym_t, s->sym_c);
	}
	for (int i = 0; i < nb406 && i < NB406; i++) {
		const b406_msg_t *m = &b406_list[i].m;
		if (!m->has_pos || m->selftest) continue;	// (a self-test is no place to go)
		char name[10] = "406";		// "406" and six of the Hex ID's (its end is the default position, the same in many)
		for (int k = 0; k < 6; k++) name[3 + k] = m->hexid[2 + k] ? m->hexid[2 + k] : '0';
		name[9] = 0;
		uint32_t k = no_key(name, m->lat_e5, m->lon_e5);
		if (no_has(k)) continue;
		no_add(k);
		if (wp == 1) return nmea_wpl(o, name, m->lat_e5, m->lon_e5);
		return nmea_kwd_wpl(o, name, m->lat_e5, m->lon_e5, gps.hour, gps.minute, gps.second, gps.day, gps.month, gps.year,
				    -1, -1, -32768, '\\', '!');
	}
	return 0;
}
static void nmeaout_tick(uint32_t ms)
{
	static uint32_t gap, all, rmb; static int was;
	int on = port_mode() == PORT_NMEA;
	if (!on) { was = 0; return; }
	if (!was || (all += ms) >= 300000u) { was = 1; all = 0; no_n = 0; }	// all again
	if ((gap += ms) < 200) return;
	rmb += gap; gap = 0;
	char o[96]; int n = 0;
	if (rmb >= 2000 && nav_kind && gps.fix) {
		rmb = 0;
		uint32_t m = geo_metres_e5(gps.lat_e5, gps.lon_e5, nav_la, nav_lo);
		int brg = geo_bearing_e5(gps.lat_e5, gps.lon_e5, nav_la, nav_lo);
		int vmg = 0;	// the speed closing on it, tenths of a knot: the speed times the cosine of the angle off
		if (gps.speed_kmh10 && gps.have_course) {
			int off = ((int)gps.course10 / 10 - brg + 540) % 360 - 180;
			vmg = (int)((double)gps.speed_kmh10 * 1000.0 / 1852.0 * m_cos(off * 3.14159265358979 / 180.0));
		}
		n = nmea_rmb(o, nav_name, nav_la, nav_lo, m, brg * 10, vmg, m < 60);
	} else n = no_one(o);
	if (n) port_nmea_out(o, n);
}
