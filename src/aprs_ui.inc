// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS (the map: WaveX 1.1.3)
#include "afsk.h"
// WaveX DM-32, the APRS app (included by ui.c): the stations heard, a station's card, messages, the map, Setup.
//   List: OK a station's card  1 messages  9 Setup  0 map  P2 beacon now  # beacon timer  * your callsign
//   Card: OK or 1 a message to it  Up/Down the next station  Back the list
//   Messages: digits type  # delete  * who to  Up/Down the stations that take messages  P1/P2 quick texts  OK send
//   Setup: Up/Down a row  OK/P2 the next value  P1 the one before  Back saves; Symbol: a grid to pick from;
//          Emergency: OK twice starts Mic-E Emergency beacons every minute, OK stops them

static const char *const v_beacon[] = { "Off", "5 min", "10 min", "30 min", "After TX", "Smart" };
static int call_edit, call_len, tap_key, tap_n;
static uint32_t tap_ms;
enum { AV_LIST, AV_INFO, AV_MSGS, AV_SETUP, AV_EDIT, AV_SYM, AV_GROUP, AV_BEACON, AV_PKT, AV_SUB };	// AV_SUB (EA7JRS): a page of APRS setup (positions, paths, kinds...)	// AV_BEACON (1.5): My beacon; AV_PKT (EA7JRS): a station's last packet
static int aprs_v, aprs_back = AV_LIST;	// the view; where AV_EDIT goes back to
static int aprs_map_team;		// the map with only the group's stations: the GM radar
static int aprs_map, aprs_range;	// 1.1.3: the map (0); aprs_range: index into map_km (0: automatic)
static int aprs_info_i;			// the station on the card
static char aprs_to[10], aprs_comp[68];
static int aprs_clen;
static char *aed_buf; static int aed_max, aed_kind;	// AV_EDIT: 0 a text (comment, status), 1 a callsign
static const char *aed_title;
static int aed_tapkey = -1, aed_tapi;

static char *aprs_put_dist(char *p, const station_t *st)		// "12.3 km" / "6.6 nm" / "7.6 mi"
{
	return put_dist10(p, miles10(st->lat_e5, st->lon_e5) * 1609 / 1000);
}
static int aprs_bearing(const station_t *st)				// degrees from you, 0..359 (great circle, geo.h)
{
	int32_t mla, mlo; aprs_my_pos(&mla, &mlo);	// (EA7JRS: or the position typed in APRS setup)
	return geo_bearing_e5(mla, mlo, st->lat_e5, st->lon_e5);
}
static const char *aprs_compass(int d) { static const char *const c[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" }; return c[((d + 22) % 360) / 45]; }
static char *aprs_put_hm(char *p, int h, int m) { if (h > 23) return put_s(p, "--:--"); if (!settings[SET_HOURS].v) h = h % 12 ? h % 12 : 12; p = put_u(p, (uint32_t)h, 1, ' '); *p++ = ':'; return put_u(p, (uint32_t)m, 2, '0'); }
static char *put_ago(char *p, uint16_t at_min)	// 1.5: "now", "12 min ago", "3 h ago" (from minutes since power-on)
{
	uint16_t a = (uint16_t)(aprs_now_min() - at_min);
	if (!a) return put_s(p, "now");
	if (a < 120) { p = put_u(p, a, 1, ' '); return put_s(p, " min ago"); }
	p = put_u(p, (uint32_t)a / 60, 1, ' '); return put_s(p, " h ago");
}
// 1.5 (GitHub #75): when heard: the local time, or how long ago when the radio had no time then
static char *aprs_put_when(char *p, int h, int m, uint16_t at_min) { return h > 23 ? put_ago(p, at_min) : aprs_put_hm(p, h, m); }

// ---- the APRS symbols (EA7JRS: the standard pictures, the aprs.fi set by OH7LZB, github.com/hessu/aprs-symbols;
// aprs_syms.h, tools/gen_aprs_syms.py): the primary or the alternate table, and an overlay character drawn on top ----
#include "aprs_syms.h"
static void circle(int cx, int cy, int d, color_t c, color_t bg);
static int aprs_sym(int x, int y, char t, char c, color_t bg)	// top left corner; 0 if the station sent no symbol
{
	if (c < '!' || c > '~' || x < 0 || y < 0 || x + APRS_SYM_N > SAFE_W || y + APRS_SYM_N > 310) return 0;
	int alt = t != '/';				// the alternate table, or an overlay character in its place
	int ov = (t >= '0' && t <= '9') || (t >= 'A' && t <= 'Z');
	uint8_t si = aprs_sym_index[alt][c - '!'], oi = ov ? aprs_sym_index[2][t - '!'] : 255;
	const aprs_symbol_t *s = si < APRS_SYMS ? &aprs_symbols[si] : 0, *o = oi < APRS_SYMS ? &aprs_symbols[oi] : 0;
	color_t px[APRS_SYM_N];
	for (int r = 0, i = 0; r < APRS_SYM_N; r++) {
		for (int k = 0; k < APRS_SYM_N; k++, i++) {
			color_t v = bg;
			if (s) { unsigned q = s->px[i >> 1] >> (4 * (i & 1)) & 15; v = gfx_blend(s->c[q], v, s->a[q]); }
			if (o) { unsigned q = o->px[i >> 1] >> (4 * (i & 1)) & 15; v = gfx_blend(o->c[q], v, o->a[q]); }
			px[k] = v;
		}
		disp_window(SAFE_X + x, SAFE_Y + y + r, APRS_SYM_N, 1);
		disp_push(px, APRS_SYM_N);
	}
	char ch[2] = { c, 0 };
	if (!s) {	// no picture for this code (the set's brand logos are left out): the code itself on a grey disc
		circle(x + APRS_SYM_N / 2, y + APRS_SYM_N / 2, APRS_SYM_N - 2, RGB(142, 142, 147), bg);
		gfx_text_c(&f_tiny, x + APRS_SYM_N / 2, y + 5, ch, RGB(255, 255, 255), RGB(142, 142, 147));
	}
	return 1;
}

// ---- the list ----
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the list filtered by kind (3 in the list), as the APRS LoRa+ app's lists:
// all, moving, weather, digipeaters and iGates, objects
static uint8_t flt, flt_n; static int8_t flt_ix[NSTATIONS]; static int8_t flt_sel = -1;
static const char *const flt_name[5] = { "APRS", "APRS moving", "APRS weather", "APRS digis", "APRS objects" };
static int flt_pass(const station_t *s)
{
	switch (flt) {
	case 1: return !(s->flags & ST_OBJ) && s->speed > 0;
	case 2: return (s->flags & ST_WX) != 0;
	case 3: return !(s->flags & ST_OBJ) && (s->sym_c == '#' || s->sym_c == '&' || s->sym_c == 'r');
	case 4: return (s->flags & ST_OBJ) != 0;
	default: return 1;
	}
}
static void flt_build(void) { flt_n = 0; for (int i = 0; i < nstations; i++) if (flt_pass(&stations[i])) flt_ix[flt_n++] = (int8_t)i; }
static int flt_st(int i) { return flt ? (i < flt_n ? flt_ix[i] : 0) : i; }	// the station on list row i
static int flt_row(int st) { if (!flt) return st; for (int i = 0; i < flt_n; i++) if (flt_ix[i] == st) return i; return 0; }
static void aprs_row(int i, char *a, char *b)
{
	const station_t *st = &stations[flt_st(i)];
	char *p = a;
	if (st->flags & ST_EMERG) *p++ = '!';
	strcpy(p, st->call);
	if (st->lat_e5 != 0x7FFFFFFF && aprs_has_pos()) aprs_put_dist(b, st);
	else aprs_put_when(b, st->hour, st->minute, st->up_min);
}
static void aprs_row_icon(int i, int x, int y, color_t bg) { if (i < (flt ? flt_n : nstations)) { int s = flt_st(i); aprs_sym(x, y, stations[s].sym_t, stations[s].sym_c, bg); } }

// ---- the map (1.1.3): the stations heard around you, north up, with range rings ----
static void circle(int cx, int cy, int d, color_t c, color_t bg);	// (calls.inc)
static void nav_goto(int kind, const char *name, int32_t la, int32_t lo);	// (nav.inc)
static const uint16_t map_km[] = { 0, 1, 2, 5, 10, 20, 50, 100, 200, 500 };
#define MAP_CX (SAFE_W / 2)
#define MAP_CY 166
#define MAP_R 96
static void aprs_map_draw(void)
{
	char t[80], *p;
	app_title(aprs_map_team ? "Group radar" : "APRS map");
	gfx_fill(0, 52, SAFE_W, 268, C_BG);
	int have = aprs_has_pos() || saved.last_lat != 0x7FFFFFFF;
	int32_t mla = saved.last_lat, mlo = saved.last_lon;
	if (aprs_has_pos()) aprs_my_pos(&mla, &mlo);	// (EA7JRS: or the position typed in APRS setup)
	if (!have) { empty_card(IC_GPS, C_BLUE, "No position yet", "The map needs a GPS fix"); gfx_text_c(&f_tiny, SAFE_W / 2, 288, "0: the list", C_DIM, C_BG); return; }
	double kx = 111.32 * m_cos(mla / 1e5 * M_PI_D / 180.0), ky = 111.32;	// km per degree
	int km = aprs_range ? map_km[aprs_range] : 0;
	if (!km) {				// automatic: the farthest station with a position, rounded up
		double far = 0;
		for (int i = 0; i < nstations; i++) {
			if (stations[i].lat_e5 == 0x7FFFFFFF || (aprs_map_team && aprs_team_slot(stations[i].call) < 0)) continue;
			double dx = (stations[i].lon_e5 - mlo) / 1e5 * kx, dy = (stations[i].lat_e5 - mla) / 1e5 * ky, d = m_sqrt(dx * dx + dy * dy);
			if (d > far) far = d;
		}
		km = 500;
		for (int i = 1; i < (int)(sizeof map_km / sizeof map_km[0]); i++) if (map_km[i] >= far) { km = map_km[i]; break; }
	}
	for (int r = 1; r <= 2; r++) {		// the rings: full range and half; a cross through you
		int rad = MAP_R * r / 2, px = MAP_CX + rad, py = MAP_CY;
		for (int k = 1; k <= 32; k++) {
			double a = k * 2.0 * M_PI_D / 32.0;
			int x = MAP_CX + (int)(rad * m_cos(a)), y = MAP_CY - (int)(rad * m_sin(a));
			line(px, py, x, y, 1, C_SEP); px = x; py = y;
		}
	}
	line(MAP_CX - MAP_R, MAP_CY, MAP_CX + MAP_R, MAP_CY, 1, C_GROUP);
	line(MAP_CX, MAP_CY - MAP_R, MAP_CX, MAP_CY + MAP_R, 1, C_GROUP);
	gfx_text_c(&f_tiny, MAP_CX, MAP_CY - MAP_R - 14, "N", C_RED, C_BG);
	{ int u = ui_units(); uint32_t v = u == 2 ? (uint32_t)km * 621 / 1000 : u == 1 ? (uint32_t)km * 540 / 1000 : (uint32_t)km;
	  p = put_u(t, v ? v : 1, 1, ' '); put_s(p, unit_dist[u]); }
	gfx_text(&f_tiny, MAP_CX + MAP_R - 30, MAP_CY + 4, t, C_DIM, C_BG);
	circle(MAP_CX, MAP_CY, 7, C_CYAN, C_BG);	// you
	int shown = 0;
	for (int i = nstations - 1; i >= 0; i--) {	// the selected one last, on top
		int j = i == 0 ? lst_i : (i == lst_i ? 0 : i);
		const station_t *st = &stations[j];
		if (st->lat_e5 == 0x7FFFFFFF || (aprs_map_team && aprs_team_slot(st->call) < 0)) continue;
		double dx = (st->lon_e5 - mlo) / 1e5 * kx, dy = (st->lat_e5 - mla) / 1e5 * ky;
		int x = MAP_CX + (int)(dx * MAP_R / km), y = MAP_CY - (int)(dy * MAP_R / km);
		if (x < 4 || x > SAFE_W - 4 || y < 44 || y > 266) continue;
		color_t c = st->flags & ST_EMERG ? C_RED : j == lst_i ? C_ORANGE : C_GREEN;
		int h = APRS_SYM_N / 2;
		if (st->sym_c && x - h >= 0 && x + h <= SAFE_W && y - h >= 44) {	// its symbol; the chosen one (or an emergency) on a disc
			color_t bg = C_BG;
			if (j == lst_i || st->flags & ST_EMERG) { circle(x, y, APRS_SYM_N + 10, c, C_BG); bg = c; }
			aprs_sym(x - h, y - h, st->sym_t, st->sym_c, bg);
			h += j == lst_i || st->flags & ST_EMERG ? 4 : 0;
		} else { circle(x, y, j == lst_i ? 8 : 6, c, C_BG); h = 4; }
		char cs[80]; strncpy(cs, st->call, 7); cs[7] = 0;
		int w = gfx_text_w(&f_tiny, cs), tx = x + h + 2 + w > SAFE_W ? x - h - 2 - w : x + h + 2;	// the call beside it, on the side with room
		gfx_text(&f_tiny, tx, y - 6, cs, j == lst_i ? C_TEXT : C_DIM, C_BG);
		shown++;
	}
	for (int i = 0; i < nb406; i++) {		// EA7JRS: the 406 MHz beacons heard, a red (alert) or grey diamond
		const b406_msg_t *m = &b406_list[i].m;
		if (!m->has_pos) continue;
		double dx = (m->lon_e5 - mlo) / 1e5 * kx, dy = (m->lat_e5 - mla) / 1e5 * ky;
		int x = MAP_CX + (int)(dx * MAP_R / km), y = MAP_CY - (int)(dy * MAP_R / km);
		if (x < 8 || x > SAFE_W - 8 || y < 48 || y > 262) continue;
		color_t c = b406_distress(m) ? C_RED : C_DIM;
		for (int k = -6; k <= 6; k++) { int w = 6 - (k < 0 ? -k : k); gfx_fill(x - w, y + k, 2 * w + 1, 1, c); }
		char hx[8]; strncpy(hx, m->type[0] ? m->type : "406", 7); hx[7] = 0;
		gfx_text(&f_tiny, x + 9, y - 6, hx, c, C_BG);
		shown++;
	}
	if (nstations && lst_i < nstations) {
		const station_t *st = &stations[lst_i];
		p = put_s(t, st->call);
		if (st->lat_e5 != 0x7FFFFFFF && aprs_has_pos()) { p = put_s(p, "  "); aprs_put_dist(p, st); }
		gfx_text_c(&f_small, SAFE_W / 2, 270, t, C_TEXT, C_BG);
	} else if (!shown) gfx_text_c(&f_small, SAFE_W / 2, 270, "No positions heard yet", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 292, aprs_range ? "P1 P2: station  Up Dn: range  0: list" : "P1 P2: station  Up Dn: range (auto)", C_DIM, C_BG);
}

// ---- a station's card ----
static void aprs_info_line(int *y, const char *a, const char *b)
{
	gfx_text(&f_tiny, 14, *y, a, C_DIM, C_CARD);
	text_fit(&f_small, 74, *y - 2, b, C_TEXT, C_CARD, 208);
	*y += 22;
}
// APRS QSY (EA7JRS): the voice frequency a station or object announces ("146.940MHz T100 -060"); 0 on its card tunes
// the VFO there in FM, with the offset and tones as Settings rows (so they stay and show), as the APRS LoRa+ tracker does
static int aprs_qsy_of(const station_t *st, aprs_qsy_t *q) { return aprs_qsy(st->flags & ST_OBJ ? st->call : 0, st->text, q); }
static char *aprs_put_qsy(char *p, const aprs_qsy_t *q)	// "146.940 -0.6 T100.0"
{
	p = put_freq(p, q->hz, 3);
	if (q->offset) { int32_t o = q->offset < 0 ? -q->offset : q->offset; p = put_s(p, q->offset < 0 ? " -" : " +"); p = put_u(p, (uint32_t)o / 1000000u, 1, ' '); if (o % 1000000) { *p++ = '.'; p = put_u(p, (uint32_t)o / 100000u % 10, 1, ' '); } }
	if (q->tone & 0x8000) { p = put_s(p, " D"); p = put_u(p, (uint32_t)((q->tone >> 6 & 7) * 100 + (q->tone >> 3 & 7) * 10 + (q->tone & 7)), 3, '0'); }
	else if (q->tone) { p = put_s(p, q->rtone ? " C" : " T"); p = put_u(p, q->tone / 10u, 1, ' '); }	// (as the beacon writes it: T100, C141)
	if (q->burst) p = put_s(p, " 1750");
	if (q->narrow) p = put_s(p, " N");
	*p = 0; return p;
}
static void qsy_row(int i, int v) { settings[i].v = (uint8_t)v; *slot(i) = (uint8_t)v; settings_apply(i); }
static int qsy_dcs_row(uint16_t t) { if (!(t & 0x8000)) return 0; for (int i = 0; i < 104; i++) if (dcs_codes[i] == (t & 0x1FF)) return i + 1 + (t & 0x4000 ? 104 : 0); return 0; }
static int qsy_ctcss_row(uint16_t t) { if (!t || (t & 0x8000)) return 0; for (int i = 1; i < (int)(sizeof ctcss / sizeof ctcss[0]); i++) if (ctcss[i] == t) return i; return 0; }
static void aprs_qsy_tune(const aprs_qsy_t *q)
{
	if (rv.scan) radio_scan(0);
	settings[SET_MODE].v = 0; settings_apply(SET_MODE);	// FM
	radio_vfo(q->hz);
	int o = OFFS_CUSTOM;
	for (int i = 0; i < OFFS_CUSTOM; i++) if (offs_hz[i] == q->offset) { o = i; break; }
	if (o == OFFS_CUSTOM) memcpy(&saved.x[126], &q->offset, 4);	// (the typed offset's bytes)
	settings[SET_OFFS].v = (uint8_t)o; *slot(SET_OFFS) = (uint8_t)o; radio_set_offset(q->offset);
	qsy_row(SET_DCS, 0); qsy_row(SET_TONE, qsy_ctcss_row(q->tone)); if (q->tone & 0x8000) qsy_row(SET_DCS, qsy_dcs_row(q->tone));
	qsy_row(SET_RDCS, 0); qsy_row(SET_RTONE, qsy_ctcss_row(q->rtone)); if (q->rtone & 0x8000) qsy_row(SET_RDCS, qsy_dcs_row(q->rtone));
	qsy_row(SET_BW, !q->narrow);
	settings_dirty();
	char t[40]; aprs_put_qsy(put_s(t, "QSY "), q); toast(t);
}
static void aprs_info_draw(void)
{
	if (aprs_info_i >= nstations) { aprs_v = AV_LIST; return; }
	const station_t *st = &stations[aprs_info_i];
	char t[80], *p;
	app_title(st->call);
	gfx_fill(0, 50, SAFE_W, 270, C_BG);
	gfx_round(CARD_X, 52, CARD_W, 226, 14, C_CARD, C_BG);
	int y = 60;
	p = put_s(t, aprs_sym_name(st->sym_t, st->sym_c));
	if (st->flags & ST_OBJ) p = put_s(p, st->flags & ST_KILLED ? "  (object, gone)" : "  (object)");
	int sx = aprs_sym(14, y + (APRS_SYM_N > 20 ? -4 : 1), st->sym_t, st->sym_c, C_CARD) ? 14 + APRS_SYM_N + 6 : 14;
	gfx_text(&f_small, sx, y, t, st->flags & ST_EMERG ? C_RED : C_CYAN, C_CARD);
	gfx_text_r(&f_tiny, CARD_X + CARD_W - 10, y + 3, "2: packet", C_DIM, C_CARD);	// (EA7JRS) its last packet
	y += APRS_SYM_N > 20 ? 28 : 24;
	if (st->lat_e5 != 0x7FFFFFFF) {
		if (aprs_has_pos()) { int d = aprs_bearing(st); p = aprs_put_dist(t, st); p = put_s(p, "  "); p = put_u(p, (uint32_t)d, 1, ' '); p = put_s(p, " "); put_s(p, aprs_compass(d)); }
		else put_s(t, "(no GPS fix here)");
		aprs_info_line(&y, "Where", t);
	}
	if (st->speed > 0 || st->alt != -32768) {
		p = t; *p = 0;
		// (1.3: in the units chosen on the GPS screen, as the distances are)
		if (st->speed > 0) { p = put_speed(p, (uint32_t)st->speed * 10); if (st->course > 0) { p = put_s(p, " "); p = put_s(p, aprs_compass(st->course % 360)); } }
		if (st->alt != -32768) {
			int a = ui_units() == 2 ? st->alt * 328 / 100 : st->alt;
			if (p != t) p = put_s(p, "  ");
			if (a < 0) { *p++ = '-'; a = -a; }
			p = put_u(p, (uint32_t)a, 1, ' '); put_s(p, ui_units() == 2 ? " ft" : " m");
		}
		aprs_info_line(&y, "Moving", t);
	}
	if (st->flags & ST_WX && st->wx_temp != APRS_NOTEMP) {
		int tc = st->wx_temp, fh = ui_units() == 2; p = t;
		if (fh) tc = tc * 9 / 5 + 320;		// (1.3: Fahrenheit with the imperial units)
		if (tc < 0) { *p++ = '-'; tc = -tc; }
		p = put_u(p, (uint32_t)tc / 10, 1, ' '); *p++ = '.'; p = put_u(p, (uint32_t)tc % 10, 1, '0'); p = put_s(p, fh ? " F" : " C");
		if (st->wx_hum >= 0) { p = put_s(p, "  "); p = put_u(p, (uint32_t)st->wx_hum, 1, ' '); put_s(p, " %"); }
		aprs_info_line(&y, "Weather", t);
		if (st->wx_wind != 255) {
			int w = st->wx_wind; p = t;
			if (st->wx_dir >= 0) { p = put_s(p, aprs_compass(st->wx_dir % 360)); p = put_s(p, " "); }
			put_speed(p, (uint32_t)w * 10);
			aprs_info_line(&y, "Wind", t);
		}
	}
	if (st->tl_n & 7) {		// telemetry: the analog channels, then the digital ones
		p = t;
		for (int i = 0; i < (st->tl_n & 7); i++) { if (i) *p++ = ' '; p = put_u(p, st->tl[i], 1, ' '); }
		*p = 0;
		aprs_info_line(&y, "Telem", t);
		if (st->tl_n & 8) { for (int i = 0; i < 8; i++) t[i] = st->tl_bits & (0x80 >> i) ? '1' : '0'; t[8] = 0; aprs_info_line(&y, "Bits", t); }
	}
	if (st->phg_km) {		// PHG: the range the station says it has
		int km = st->phg_km; p = put_s(t, "about ");
		{ int u = ui_units(); p = put_u(p, (uint32_t)(u == 2 ? (km * 621 + 500) / 1000 : u == 1 ? (km * 540 + 500) / 1000 : km), 1, ' '); put_s(p, unit_dist[u]); }
		aprs_info_line(&y, "Range", t);
	}
	{ aprs_qsy_t q;
	  if (aprs_qsy_of(st, &q)) {
		aprs_put_qsy(t, &q); aprs_info_line(&y, "QSY", t);
		if (q.range_km && !st->phg_km) { int u = ui_units(), km = q.range_km; p = put_s(t, "about "); p = put_u(p, (uint32_t)(u == 2 ? (km * 621 + 500) / 1000 : u == 1 ? (km * 540 + 500) / 1000 : km), 1, ' '); put_s(p, unit_dist[u]); aprs_info_line(&y, "Range", t); }
	  } }
	p = put_s(t, st->via[0] ? st->via : "direct"); p = put_s(p, "  "); put_s(p, st->kind == RXK_FX25 ? "FX.25" : st->kind == RXK_IL2P ? "IL2P" : st->kind == RXK_C4FM ? "C4FM" : st->kind == RXK_DSTAR ? "D-STAR" : st->kind == RXK_DMR ? "DMR" : st->kind == RXK_DSC ? "DSC" : st->kind == RXK_AIS ? "AIS" : st->kind == RXK_M17 ? "M17" : "AX.25");
	aprs_info_line(&y, "Heard", t);
	p = aprs_put_when(t, st->hour, st->minute, st->up_min); p = put_s(p, "  x"); put_u(p, st->count, 1, ' ');
	aprs_info_line(&y, "Last", t);
	if (st->dev) aprs_info_line(&y, "Radio", st->dev);
	if (st->text[0]) {
		char ln[3][52];
		int n = text_wrap(st->text, ln);
		for (int l = 0; l < n && y < 262; l++) { gfx_text(&f_tiny, 14, y, ln[l], C_TEXT, C_CARD); y += 16; }
	}
	aprs_qsy_t qq; int qsy = aprs_qsy_of(st, &qq), grp = aprs_team_slot(st->call) >= 0;
	gfx_text_c(&f_tiny, SAFE_W / 2, 288, st->flags & ST_OBJ ? (qsy ? "0: QSY  #: GO TO  Up Dn: next" : "#: GO TO   Up Dn: next   Back")
		: qsy ? (grp ? "OK msg  0 QSY  # GO TO  * ungroup" : "OK msg  0 QSY  # GO TO  * group") : grp ? "OK: msg  #: GO TO  *: out of group" : "OK: msg  #: GO TO  *: to the group", C_DIM, C_BG);
}

// ---- a station's last packet (EA7JRS, Copyright (C) 2026 Manuel - EA7JRS; as the APRS LoRa+ app's card): the frame
// as heard (TNC2), what it says, and how it got here: who sent it, the digipeaters that repeated it, who you heard ----
static const char *const ssid_means[16] = { "Home station", "Extra station", "Digipeater", "Extra station", "Extra station",
	"Phone, other network", "Special, satellite", "Handheld", "Boat, RV", "Car", "Internet, iGate", "Balloon, aircraft",
	"One-way tracker", "Weather station", "Truck", "Extra station" };
static const char *pk_chr(const char *s, char c) { for (; *s; s++) if (*s == c) return s; return 0; }	// (no strchr here)
static int ssid_of(const char *call) { const char *d = pk_chr(call, '-'); int v = 0; if (!d) return 0; for (d++; *d >= '0' && *d <= '9'; d++) v = v * 10 + (*d - '0'); return v & 15; }
static int pkt_wrap(int y, const char *s, int n, color_t c, int maxl)	// a long text in lines of the card's width
{
	char ln[56]; int l = 0;
	while (n > 0 && l < maxl) {
		int k = 0; ln[0] = 0;
		while (k < n && k < 54) { ln[k] = s[k]; ln[k + 1] = 0; if (gfx_text_w(&f_tiny, ln) > CARD_W - 22) { ln[k] = 0; break; } k++; }
		if (!k) break;
		gfx_text(&f_tiny, 14, y, ln, c, C_CARD); y += 15; s += k; n -= k; l++;
	}
	return y;
}
static int is_alias(const char *a, int n)	// WIDEn-N, TRACE, RELAY, ECHO, TEMP, ARISS...: not a station
{
	static const char *const al[] = { "WIDE", "TRACE", "RELAY", "ECHO", "TEMP", "ARISS", "SGATE", "GATE", "NOGATE", "SAR" };
	for (unsigned i = 0; i < sizeof al / sizeof al[0]; i++) { int m = (int)strlen(al[i]); if (n >= m && !memcmp(a, al[i], (size_t)m)) return 1; }
	return 0;
}
static void aprs_pkt_draw(void)
{
	if (aprs_info_i >= nstations) { aprs_v = AV_LIST; return; }
	const station_t *st = &stations[aprs_info_i];
	char t[64], *p;
	p = put_s(t, st->call); put_s(p, "  Packet"); app_title(t);
	gfx_fill(0, 50, SAFE_W, 270, C_BG);
	gfx_round(CARD_X, 52, CARD_W, 226, 14, C_CARD, C_BG);
	int type = 0, y = 58; const char *raw = aprs_raw_of(st->call, &type);
	gfx_text(&f_tiny, 14, y, "LAST PACKET", C_GREEN, C_CARD); y += 15;
	if (!raw) { gfx_text(&f_tiny, 14, y, "Not kept (the last 6 stations)", C_DIM, C_CARD); y += 18; }
	else {
		const char *colon = pk_chr(raw, ':');
		int hn = colon ? (int)(colon - raw) + 1 : (int)strlen(raw);
		y = pkt_wrap(y, raw, hn, C_CYAN, 2);
		if (colon) y = pkt_wrap(y, colon + 1, (int)strlen(colon + 1), C_TEXT, 2);
	}
	y += 3;
	gfx_text(&f_tiny, 14, y, "DECODED", C_GREEN, C_CARD); y += 15;
	static const char *const tn[] = { "?", "Position", "Mic-E", "Object", "Item", "Status", "Message", "Ack", "Rej", "Bulletin", "Weather", "Telemetry", "Query", "Other" };
	p = put_s(t, raw ? tn[type < (int)(sizeof tn / sizeof tn[0]) ? type : 0] : (st->flags & ST_OBJ ? "Object" : st->flags & ST_WX ? "Weather" : "Position"));
	p = put_s(p, "  "); p = put_s(p, st->kind == RXK_FX25 ? "FX.25" : st->kind == RXK_IL2P ? "IL2P" : st->kind == RXK_C4FM ? "C4FM" : st->kind == RXK_DMR ? "DMR" : st->kind == RXK_M17 ? "M17" : st->kind == RXK_DSTAR ? "D-STAR" : "AX.25");
	gfx_text(&f_tiny, 14, y, t, C_TEXT, C_CARD); y += 15;
	p = put_s(t, aprs_sym_name(st->sym_t, st->sym_c)); p = put_s(p, "  "); *p++ = st->sym_t ? st->sym_t : ' '; *p++ = st->sym_c ? st->sym_c : ' '; *p = 0;
	gfx_text(&f_tiny, 14, y, t, C_TEXT, C_CARD); y += 15;
	if (!(st->flags & ST_OBJ)) { p = put_s(t, "SSID "); p = put_u(p, (uint32_t)ssid_of(st->call), 1, ' '); p = put_s(p, ": "); put_s(p, ssid_means[ssid_of(st->call)]); gfx_text(&f_tiny, 14, y, t, C_TEXT, C_CARD); y += 15; }
	if (st->dev) { p = put_s(t, "Radio: "); put_s(p, st->dev); gfx_text(&f_tiny, 14, y, t, C_TEXT, C_CARD); y += 15; }
	y += 3;
	gfx_text(&f_tiny, 14, y, "HOW IT GOT HERE", C_GREEN, C_CARD); y += 15;
	int n = 1; char last[12] = "";
	p = put_u(t, (uint32_t)n++, 1, ' '); p = put_s(p, "  ");
	{ const char *w = raw ? raw : st->call; for (int m = 0; w[m] && w[m] != '>' && m < 9; m++) *p++ = w[m]; }
	put_s(p, "  sent it"); gfx_text(&f_tiny, 14, y, t, C_TEXT, C_CARD); y += 15;
	if (raw) {		// the path: each station with a * repeated it
		const char *a = pk_chr(raw, ','), *end = pk_chr(raw, ':');
		while (a && end && a < end && y < 262) {
			const char *b = a + 1, *q = b; while (q < end && *q != ',') q++;
			int len = (int)(q - b), star = len && b[len - 1] == '*';
			if (star && !is_alias(b, len - 1)) {
				p = put_u(t, (uint32_t)n++, 1, ' '); p = put_s(p, "  "); { int m = len - 1 < 10 ? len - 1 : 10; memcpy(p, b, (size_t)m); p += m; } p = put_s(p, "  digipeated");
				if (q < end && q[1] && is_alias(q + 1, 4)) { const char *r = q + 1; int m = 0; while (r[m] && r[m] != ',' && r[m] != ':' && m < 8) m++; if (r[m - 1] == '*') { p = put_s(p, " ("); memcpy(p, r, (size_t)(m - 1)); p += m - 1; *p++ = ')'; } }
				*p = 0; gfx_text(&f_tiny, 14, y, t, C_TEXT, C_CARD); y += 15;
				memcpy(last, b, (size_t)(len - 1 < 11 ? len - 1 : 11)); last[len - 1 < 11 ? len - 1 : 11] = 0;
			}
			a = q;
		}
	}
	p = put_s(t, last[0] ? "You heard it from " : "You heard it direct"); put_s(p, last);
	if (y < 266) gfx_text(&f_tiny, 14, y, t, last[0] ? C_ORANGE : C_GREEN, C_CARD);
	gfx_text_c(&f_tiny, SAFE_W / 2, 288, "Up Dn: next station   2 / Back: the card", C_DIM, C_BG);
}

// ---- messages ----
static const char *aprs_msg_cap(const aprs_msg_t *m, char *t)
{
	char *p = t;
	if (m->state == MS_BULLETIN) { p = put_s(p, m->call); p = put_s(p, " "); put_s(p, m->id); return t; }
	if (m->state == MS_GOT) { p = put_s(p, "From "); p = put_s(p, m->call); p = put_s(p, " "); aprs_put_hm(p, m->hour, m->minute); return t; }
	p = put_s(p, "To "); p = put_s(p, m->call); p = put_s(p, " ");
	if (m->state == MS_SENDING) { p = put_s(p, "sending "); p = put_u(p, m->tries, 1, ' '); put_s(p, "/5"); }
	else put_s(p, m->state == MS_ACKED ? "delivered" : m->state == MS_REJECTED ? "rejected" : m->state == MS_GROUP ? "sent (group)" : "not delivered");
	return t;
}
static void aprs_msgs_draw(int full)
{
	char t[80];
	if (full) {
		app_title("APRS messages");
		gfx_text_c(&f_tiny, SAFE_W / 2, 294, "OK send  # del  * to  Up Dn: who", C_DIM, C_BG);
	}
	gfx_fill(0, 50, SAFE_W, 204, C_BG);
	if (!aprs_nmsgs) empty_card_at(60, IC_CHAT, C_GREEN, "No messages yet", "Messages to you and bulletins", "show here; acks go by themselves");
	int y = 246;
	for (int i = aprs_nmsgs - 1; i >= 0 && y > 60; i--) {
		const aprs_msg_t *m = &aprs_msgs[i];
		int mine = m->state != MS_GOT && m->state != MS_BULLETIN;
		char ln[3][52];
		int lines = text_wrap(m->text, ln), w = 0;
		for (int l = 0; l < lines; l++) { int lw = gfx_text_w(&f_tiny, ln[l]); if (lw > w) w = lw; }
		w += 16;
		int h = lines * 16 + 8;
		color_t cc = m->state == MS_FAILED || m->state == MS_REJECTED ? C_RED : C_DIM;
		if (mine) gfx_text_r(&f_tiny, 214, y - 12, aprs_msg_cap(m, t), cc, C_BG); else gfx_text(&f_tiny, 10, y - 12, aprs_msg_cap(m, t), C_DIM, C_BG);
		y -= 14 + h;
		if (y < 64) break;
		int x = mine ? 214 - w : 6;
		color_t bg = mine ? C_BLUE : m->state == MS_BULLETIN ? C_SEP : C_GROUP;
		gfx_round(x, y, w, h, 10, bg, C_BG);
		for (int l = 0; l < lines; l++) gfx_text(&f_tiny, x + 8, y + 4 + l * 16, ln[l], mine ? C_WHITE : C_TEXT, bg);
		y -= 6;
	}
	gfx_round(CARD_X, 256, CARD_W, 32, 12, C_CARD, C_BG);
	char *p = put_s(t, aprs_to[0] ? aprs_to : "(to?)"); put_s(p, ":");
	int x = 12 + gfx_text_w(&f_tiny, t);
	gfx_text(&f_tiny, 10, 266, t, C_CYAN, C_CARD);
	if (aprs_clen) {
		const char *s = aprs_comp;
		while (*s && gfx_text_w(&f_small, s) > 200 - x) s++;
		gfx_text(&f_small, x + 2, 262, s, C_TEXT, C_CARD);
		gfx_fill(x + 3 + gfx_text_w(&f_small, s), 263, 2, 17, C_BLUE);
	} else gfx_text(&f_small, x + 2, 262, "Type a message", C_DIM, C_CARD);
}
static void aprs_next_to(int dir)	// the next call that takes messages: the ones written with, then stations heard
{
	const char *c[NMSGS + NSTATIONS]; int n = 0;
	for (int i = aprs_nmsgs - 1; i >= 0; i--) if (aprs_msgs[i].state != MS_BULLETIN) {
		int dup = 0; for (int k = 0; k < n; k++) if (!strcmp(c[k], aprs_msgs[i].call)) dup = 1;
		if (!dup) c[n++] = aprs_msgs[i].call;
	}
	for (int i = 0; i < nstations; i++) if ((stations[i].flags & ST_MSG) && !(stations[i].flags & ST_OBJ)) {
		int dup = 0; for (int k = 0; k < n; k++) if (!strcmp(c[k], stations[i].call)) dup = 1;
		if (!dup) c[n++] = stations[i].call;
	}
	if (!n) { toast("No stations that take messages yet"); return; }
	int at = -1;
	for (int k = 0; k < n; k++) if (!strcmp(c[k], aprs_to)) at = k;
	at = at < 0 ? 0 : (at + dir + n) % n;
	strcpy(aprs_to, c[at]);
}

// ---- typing (phone keys): a text, or a callsign ----
static void aprs_edit_draw(void)
{
	app_title(aed_title);
	gfx_fill(0, 50, SAFE_W, 270, C_BG);
	gfx_round(CARD_X, 70, CARD_W, 40, 12, C_CARD, C_BG);
	const char *s = aed_buf;
	while (*s && gfx_text_w(&f_small, s) > 196) s++;
	gfx_text(&f_small, 12, 80, s[0] || aed_buf[0] ? s : "(empty)", s[0] ? C_TEXT : C_DIM, C_CARD);
	if (aed_buf[0]) gfx_fill(13 + gfx_text_w(&f_small, s), 81, 2, 17, C_BLUE);
	char t[80], *p = put_u(t, (uint32_t)strlen(aed_buf), 1, ' '); *p++ = '/'; put_u(p, (uint32_t)aed_max, 1, ' ');
	gfx_text_r(&f_tiny, 212, 116, t, C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 150, "Keys type letters like a phone:", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 168, "2 = A B C 2, press again to cycle", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 196, aed_kind ? "1: -   # or Back: delete" : "0: space   1: . , ? ! - /   # or Back: delete", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 214, "OK: done", C_DIM, C_BG);
}
static void aprs_edit_open(const char *title, char *buf, int max, int kind, int back)
{
	aed_title = title; aed_buf = buf; aed_max = max; aed_kind = kind; aed_tapkey = -1; aprs_back = back; aprs_v = AV_EDIT;
	aprs_edit_draw();
}
static int aprs_type(int k, char *buf, int *len, int max, int call)	// 1 if the key typed
{
	if (k < K_0 || k > K_9) return 0;
	int d = k - K_0;
	const char *set = call ? (d == 0 ? "0" : d == 1 ? "-1" : taps[d]) : taps[d];
	int n = (int)strlen(set);
	if (d == aed_tapkey && tap_ms < 1000 && *len) { aed_tapi = (aed_tapi + 1) % n; buf[*len - 1] = set[aed_tapi]; }
	else if (*len < max) { aed_tapi = 0; buf[(*len)++] = set[0]; buf[*len] = 0; }
	aed_tapkey = d; tap_ms = 0;
	return 1;
}

// ---- Setup ----
enum { ASU_MODEM, ASU_AFSKHZ, ASU_FSKHZ, ASU_PATH, ASU_PATHS, ASU_HEARD, ASU_POPK, ASU_RINGK, ASU_LISTK, ASU_MYPOS, ASU_POSITIONS, ASU_AMB, ASU_SPDCSE,
       ASU_UNITS, ASU_COORD, ASU_BEACON, ASU_SB, ASU_SBC, ASU_FMT, ASU_FEC, ASU_SYM, ASU_ALT, ASU_DAO, ASU_MICE, ASU_DIGI, ASU_STATUS, ASU_QUERY, ASU_CHIME, ASU_QUIET, ASU_TXD,
       ASU_COMMENT, ASU_STATTXT, ASU_STATSEL, ASU_STATS, ASU_STD, ASU_GRPS, ASU_CALL, ASU_EMERG, ASU_EAISIG, ASU_MANDOWN, ASU_EAI, ASU_EAICODE, ASU_EAIMIN, ASU_TOUT, ASU_TKM, ASU_TPOLL, N_ASU };	// (EA7JRS: EAI by message, its code)
static const char *const asu_name[N_ASU] = { "Modem", "AFSK 1200", "FSK 4800", "Path", "Own paths", "Heard", "Notice kinds", "Sound kinds", "List kinds", "My position", "Positions",
	"Ambiguity", "Speed/course", "Units", "Coordinates", "Beacon", "Smart profile", "SB custom", "Format", "FEC", "Symbol", "Altitude",
	"DAO precision", "Mic-E status", "Digipeater", "Status beacon", "Answer queries", "Message chime", "Packet sound", "TX delay",
	"Comment", "Status text", "Status sent", "Status 2-5", "Std messages", "Msg groups", "Callsign", "Emergency", "Emerg. signal", "Man down", "EAI by message", "EAI code", "Emerg. lasts",
	"Group: OUT after", "Group: max dist.", "Group: poll" };
static const char *const aprs_fmt_names[FMT_N] = { "Plain", "Compressed", "Mic-E" };
// EA7JRS: every APRS setting here: the modem (AFSK 1200, FSK 4800, Off), each one's frequency, the path and the heard
// notice are Settings rows (kept as before), shown and changed from this list
static uint8_t nument_to_aprs;		// the number entry opened from here: back to this list
static int asu_ret_row;
static void nument_open(int kind);
static void asu_row(int i, char *a, char *b);
static void aprs_setup_draw(void);
static void asu_number(int kind, int row) { nument_want = 0; nument_to_aprs = 1; asu_ret_row = row; nument_open(kind); }
static void asu_setting(int id, int dir)
{
	int n = settings[id].n;
	settings[id].v = (uint8_t)(((int)settings[id].v + dir + n) % n);
	settings_dirty(); settings_apply(id);
}
static void aprs_setup_back(void)	// from the number entry
{
	nument_to_aprs = 0; screen = S_APP; app_id = A_APRS; aprs_v = AV_SETUP;
	list_set(N_ASU, asu_ret_row, asu_row); lst_small = 1; aprs_setup_draw();
}
static void asu_row(int i, char *a, char *b)
{
	strcpy(a, asu_name[i]);
	char *p;
	switch (i) {
	case ASU_MODEM: strcpy(b, v_aprsmodem[settings[SET_APRSMODEM].v % 3]); break;
	case ASU_AFSKHZ: put_freq(b, aprs_hz_now(settings[SET_APRSF].v), 3); break;
	case ASU_FSKHZ: if (aprs_fsk_hz()) put_freq(b, aprs_fsk_hz(), 3); else strcpy(b, "(none)"); break;
	case ASU_PATH: { int v = settings[SET_APATH].v % 9; if (v < 5) strcpy(b, v_apath[v]); else if (aprs_cfg.path[v - 5][0]) { strncpy(b, aprs_cfg.path[v - 5], 13); b[13] = 0; if (strlen(aprs_cfg.path[v - 5]) > 13) strcpy(b + 11, ".."); } else { p = put_s(b, "Own "); put_u(p, (uint32_t)(v - 4), 1, ' '); } break; }
	case ASU_PATHS: case ASU_POPK: case ASU_RINGK: case ASU_LISTK: case ASU_POSITIONS: case ASU_SBC: case ASU_STATS: case ASU_STD: case ASU_GRPS: strcpy(b, ">"); break;
	case ASU_HEARD: strcpy(b, v_aprspop[settings[SET_APRSPOP].v % 3]); break;
	case ASU_MYPOS: if (!aprs_cfg.pos_src) strcpy(b, "GPS"); else if (aprs_cfg.pos_src == 1) strcpy(b, "Typed"); else { *b = 'P'; put_u(b + 1, aprs_cfg.pos_src - 1u, 1, ' '); }
		if (aprs_cfg.pos_src && aprs_cfg.pos[aprs_cfg.pos_src - 1][0] == 0x7FFFFFFF) put_s(b + strlen(b), " (none)");
		break;
	case ASU_AMB: if (aprs_cfg.amb) { p = put_u(b, aprs_cfg.amb, 1, ' '); put_s(p, aprs_cfg.amb > 1 ? " digits" : " digit"); } else strcpy(b, "Off"); break;
	case ASU_SPDCSE: strcpy(b, aprs_cfg.no_spdcse ? "Off" : "On"); break;
	case ASU_UNITS: { static const char *const u[3] = { "Metric", "Nautical", "Imperial" }; strcpy(b, u[ui_units()]); break; }
	case ASU_COORD: { static const char *const c[3] = { "DD.ddddd", "DD MM.mmm", "DD MM SS" }; strcpy(b, c[saved.x[135] % 3]); break; }
	case ASU_STATSEL: *b = '#'; put_u(b + 1, aprs_cfg.stat_sel + 1u, 1, ' '); break;
	case ASU_BEACON: strcpy(b, saved.beacon < 6 ? v_beacon[saved.beacon] : "Off"); break;
	case ASU_SB: strcpy(b, aprs_sb_names[aprs_cfg.sb]); break;
	case ASU_FMT: strcpy(b, aprs_fmt_names[aprs_cfg.fmt]); break;
	case ASU_FEC: strcpy(b, aprs_fec_name(aprs_cfg.fec)); break;
	case ASU_SYM:
		if (aprs_cfg.sym) strcpy(b, aprs_sym_name(aprs_syms[aprs_cfg.sym - 1][0], aprs_syms[aprs_cfg.sym - 1][1]));
		else { char t, c; aprs_sym_for_ssid(saved.ssid, &t, &c); strcpy(a, "Symbol (SSID)"); strncpy(b, aprs_sym_name(t, c), 10); b[10] = 0; }
		break;
	case ASU_ALT: strcpy(b, aprs_cfg.alt ? "On" : "Off"); break;
	case ASU_DAO: strcpy(b, aprs_cfg.dao ? "On" : "Off"); break;
	case ASU_MICE: strcpy(b, aprs_mice_names[aprs_cfg.mice]); break;
	case ASU_DIGI: strcpy(b, aprs_cfg.digi ? "WIDE1-1" : "Off"); break;
	case ASU_STATUS: { static const char *const n[N_STATUS_EVERY] = { "Off", "Each one", "1 in 3", "1 in 6" }; strcpy(b, n[aprs_cfg.status_n]); break; }
	case ASU_QUERY: strcpy(b, aprs_cfg.queries ? "On" : "Off"); break;
	case ASU_CHIME: strcpy(b, aprs_cfg.alert ? "On" : "Off"); break;
	case ASU_QUIET: strcpy(b, aprs_cfg.quiet ? "Off" : "On"); break;	// 1.5: packets on the speaker (Off: muted)
	case ASU_TXD: p = put_u(b, aprs_txd_ms[aprs_cfg.txd], 1, ' '); put_s(p, " ms"); break;
	case ASU_COMMENT: case ASU_STATTXT: {
		const char *s = i == ASU_COMMENT ? aprs_cfg.comment : aprs_cfg.status;
		if (!s[0]) { strcpy(b, i == ASU_STATTXT ? "(WaveX)" : "(none)"); break; }
		strncpy(b, s, 11); b[11] = 0; if (strlen(s) > 11) strcpy(b + 10, "..");
		break;
	}
	case ASU_CALL: aprs_my_call(b); if (!b[0]) strcpy(b, "(none)"); break;
	case ASU_EMERG:
		if (!aprs_emergency_on()) strcpy(b, "Off");
		else if (aprs_emergency_left_s()) { uint32_t l = aprs_emergency_left_s(); p = put_s(b, "ON "); p = put_u(p, l / 60, 1, ' '); *p++ = ':'; *put_u(p, l % 60, 2, '0') = 0; }
		else strcpy(b, "SENDING");
		break;
	case ASU_EAISIG: { static const char *const n[3] = { "Off", "Beeps", "Open mic" }; strcpy(b, n[aprs_cfg.eai_local % 3]); break; }
	case ASU_MANDOWN: if (aprs_cfg.mandown % N_MANDOWN) { p = put_u(b, aprs_mandown_min[aprs_cfg.mandown % N_MANDOWN], 1, ' '); put_s(p, " min"); } else strcpy(b, "Off"); break;
	case ASU_EAI: strcpy(b, aprs_cfg.eai ? "On" : "Off"); break;
	case ASU_EAICODE: strcpy(b, strlen(aprs_cfg.eai_code) >= 4 ? "(set)" : "(none)"); break;
	case ASU_EAIMIN: p = put_u(b, aprs_eai_min[aprs_cfg.eai_min % N_EAI_MIN], 1, ' '); put_s(p, " min"); break;
	case ASU_TOUT: p = put_u(b, aprs_team_out_min[aprs_cfg.team_out % N_TEAM_OUT], 1, ' '); put_s(p, " min"); break;
	case ASU_TKM: if (aprs_cfg.team_km % N_TEAM_KM) { p = put_u(b, aprs_team_km[aprs_cfg.team_km % N_TEAM_KM], 1, ' '); put_s(p, " km"); } else strcpy(b, "Any"); break;
	case ASU_TPOLL: if (aprs_cfg.team_poll % N_TEAM_POLL) { p = put_u(b, aprs_team_poll_min[aprs_cfg.team_poll % N_TEAM_POLL], 1, ' '); put_s(p, " min"); } else strcpy(b, "Off"); break;
	}
}
// EA7JRS: the pages of APRS setup, as the FT5DE's APRS menu: your positions, your own paths, the notice, sound and list
// by kind of packet, SmartBeaconing Custom, status texts 2-5, standard messages, message groups
enum { SUB_POS, SUB_PATHS, SUB_POP, SUB_RING, SUB_LIST, SUB_SBC, SUB_STATS, SUB_STD, SUB_GRPS };
static int sub_k, sub_from;
static int pe_i; static int32_t pe_lat;	// the position being typed (0 typed, 1..10 P1..P10), its latitude
static const char *const sub_title[9] = { "Positions", "Own paths", "Notice kinds", "Sound kinds", "List kinds", "SB custom", "Status 2-5", "Std messages", "Msg groups" };
static const char *const sbc_name[7] = { "Low speed", "High speed", "Slow rate", "Fast rate", "Turn angle", "Turn slope", "Turn time" };
static int sub_count(void)
{
	static const uint8_t n[9] = { APRS_NPOS, 4, N_APK, N_APK, APK_OTHER + 1, 7, 4, APRS_NSTD, 8 };
	return n[sub_k];
}
static void sub_row(int i, char *a, char *b)
{
	char *p;
	*b = 0;
	switch (sub_k) {
	case SUB_POS:
		if (!i) strcpy(a, "Typed"); else { *a = 'P'; put_u(a + 1, (uint32_t)i, 1, ' '); }
		if (aprs_cfg.pos[i][0] == 0x7FFFFFFF) strcpy(b, "(none)");
		else { p = put_fix(b, aprs_cfg.pos[i][0] / 100, 3); *p++ = ' '; put_fix(p, aprs_cfg.pos[i][1] / 100, 3); }
		if (aprs_cfg.pos_src == i + 1) { p = a + strlen(a); put_s(p, " *"); }
		break;
	case SUB_PATHS: p = put_s(a, "Own "); put_u(p, (uint32_t)i + 1, 1, ' '); strncpy(b, aprs_cfg.path[i][0] ? aprs_cfg.path[i] : "(none)", 15); b[15] = 0; break;
	case SUB_POP: case SUB_RING: case SUB_LIST: {
		uint16_t m = sub_k == SUB_POP ? aprs_cfg.pop_on : sub_k == SUB_RING ? aprs_cfg.ring_on : aprs_cfg.list_on;
		strcpy(a, aprs_kind_names[i]);
		strcpy(b, sub_k == SUB_RING && i == APK_MSG ? (aprs_cfg.alert ? "On (chime)" : "Off (chime)") : m >> i & 1 ? "On" : "Off");
		break; }
	case SUB_SBC: {
		static const char *const u[7] = { " km/h", " km/h", " min", " s", " deg", "", " s" };
		strcpy(a, sbc_name[i]); p = put_u(b, aprs_cfg.sbc[i], 1, ' '); put_s(p, u[i]); break; }
	case SUB_STATS: p = put_s(a, "Status "); put_u(p, (uint32_t)i + 2, 1, ' '); strncpy(b, aprs_cfg.stat2[i][0] ? aprs_cfg.stat2[i] : "(none)", 14); b[14] = 0; break;
	case SUB_STD: p = put_s(a, "Text "); put_u(p, (uint32_t)i + 1, 1, ' '); strcpy(b, aprs_cfg.stdmsg[i][0] ? aprs_cfg.stdmsg[i] : "(none)"); break;
	case SUB_GRPS:
		if (i < 5) { *a = 'G'; put_u(a + 1, (uint32_t)i + 1, 1, ' '); strcpy(b, aprs_cfg.grp[i][0] ? aprs_cfg.grp[i] : "(none)"); }
		else { *a = 'B'; put_u(a + 1, (uint32_t)i - 4, 1, ' '); strcpy(b, aprs_cfg.bln[i - 5][0] ? aprs_cfg.bln[i - 5] : "(none)"); }
		break;
	}
}
static void aprs_sub_draw(void)
{
	list_draw(sub_title[sub_k], "");
	lst_small = 1;
	gfx_fill(0, 268, SAFE_W, 42, C_BG);
	static const char *const h[9] = { "OK type  # GPS here  * use it  0 clear", "OK: type the path (WIDE1-1,WIDE2-1)", "OK: on / off", "OK: on / off",
		"OK: on / off (what is kept in the list)", "OK P2: up  P1: down", "OK: type", "OK: type (16 letters)", "OK: type   G: groups  B: bulletins" };
	gfx_text_c(&f_tiny, SAFE_W / 2, 272, h[sub_k], C_CYAN, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 290, "Back: APRS setup", C_DIM, C_BG);
}
static void sub_open(int k, int sel) { sub_k = k; aprs_v = AV_SUB; list_set(sub_count(), sel, sub_row); lst_small = 1; aprs_sub_draw(); }
static void sub_key(int k)
{
	int i = lst_i;
	if (k == K_OK || k == K_P1 || k == K_P2) {
		switch (sub_k) {
		case SUB_POS:
			if (k != K_OK) break;
			pe_i = i; nument_want = 0; nument_to_aprs = 2; nument_open(6); return;
		case SUB_PATHS: if (k == K_OK) { aprs_edit_open("Own path", aprs_cfg.path[i], 31, 0, AV_SUB); return; } break;
		case SUB_STATS: if (k == K_OK) { aprs_edit_open("Status text", aprs_cfg.stat2[i], 43, 0, AV_SUB); return; } break;
		case SUB_STD: if (k == K_OK) { aprs_edit_open("Standard message", aprs_cfg.stdmsg[i], 16, 0, AV_SUB); return; } break;
		case SUB_GRPS: if (k == K_OK) { aprs_edit_open(i < 5 ? "Message group" : "Bulletin group", i < 5 ? aprs_cfg.grp[i] : aprs_cfg.bln[i - 5], 9, 0, AV_SUB); return; } break;
		case SUB_POP: aprs_cfg.pop_on ^= (uint16_t)(1u << i); break;
		case SUB_RING: if (i == APK_MSG) aprs_cfg.alert = !aprs_cfg.alert; else aprs_cfg.ring_on ^= (uint16_t)(1u << i); break;
		case SUB_LIST: aprs_cfg.list_on ^= (uint16_t)(1u << i); break;
		case SUB_SBC: aprs_sbc_step(i, k == K_P1 ? -1 : 1); break;
		}
		aprs_cfg_dirty(); list_row(i); return;
	}
	if (sub_k == SUB_POS && i < APRS_NPOS) {
		if (k == K_HASH) {
			if (!gps.fix) { toast("No GPS fix to keep"); return; }
			int32_t la = gps.lat_e5, lo = gps.lon_e5; gps_best(&la, &lo);
			aprs_cfg.pos[i][0] = la; aprs_cfg.pos[i][1] = lo; aprs_cfg_dirty(); list_row(i); toast("This position kept"); return;
		}
		if (k == K_STAR) {
			if (aprs_cfg.pos[i][0] == 0x7FFFFFFF) { toast("Nothing kept there yet"); return; }
			aprs_cfg.pos_src = (uint8_t)(aprs_cfg.pos_src == i + 1 ? 0 : i + 1); aprs_cfg_dirty();
			list_set(sub_count(), i, sub_row); lst_small = 1; aprs_sub_draw(); toast(aprs_cfg.pos_src ? "Beacons send this position" : "Beacons send the GPS position"); return;
		}
		if (k == K_0) { aprs_cfg.pos[i][0] = 0x7FFFFFFF; aprs_cfg.pos[i][1] = 0; if (aprs_cfg.pos_src == i + 1) aprs_cfg.pos_src = 0; aprs_cfg_dirty(); list_row(i); return; }
	}
	if (list_key(k)) aprs_sub_draw();
}
static void aprs_sub_back(void)		// from typing (the number entry, a text)
{
	nument_to_aprs = 0; screen = S_APP; app_id = A_APRS;
	sub_open(sub_k, sub_k == SUB_POS ? pe_i : lst_i);
}
static uint32_t emerg_arm;		// ms left for the second OK on Emergency (Setup)
// ---- your symbol: a grid to pick from (the first cell: the one that goes with your SSID) ----
static int sym_i;
#define SYM_COLS 4
#define SYM_CELL 50
static void sym_pair(int i, char *t, char *c) { if (i) { *t = aprs_syms[i - 1][0]; *c = aprs_syms[i - 1][1]; } else aprs_sym_for_ssid(saved.ssid, t, c); }
static void aprs_symgrid_draw(void)
{
	char t[80], st, sc, *p;
	app_title("Your symbol");
	gfx_fill(0, 50, SAFE_W, 260, C_BG);
	for (int i = 0; i <= NSYMS; i++) {
		int x = 10 + (i % SYM_COLS) * SYM_CELL, y = 56 + (i / SYM_COLS) * SYM_CELL;
		color_t bg = i == sym_i ? C_TEXT : C_CARD;	// (the chosen one on white: a disc of any colour shows on it)
		gfx_round(x, y, SYM_CELL - 4, SYM_CELL - 4, 10, bg, C_BG);
		sym_pair(i, &st, &sc);
		aprs_sym(x + (SYM_CELL - 4 - APRS_SYM_N) / 2, y + (SYM_CELL - 4 - APRS_SYM_N) / 2, st, sc, bg);
	}
	sym_pair(sym_i, &st, &sc);
	p = put_s(t, aprs_sym_name(st, sc)); if (!sym_i) put_s(p, "  (by your SSID)");
	gfx_text_c(&f_small, SAFE_W / 2, 262, t, C_TEXT, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 290, "Up Dn P1 P2: move   OK: choose", C_DIM, C_BG);
}

static void aprs_setup_draw(void)
{
	char t[80], *p;
	list_draw("APRS setup", "");
	lst_small = 1;
	gfx_fill(0, 268, SAFE_W, 42, C_BG);
	p = put_s(t, "AX.25 "); p = put_u(p, afsk_stats.frames[RXK_AX25], 1, ' ');
	p = put_s(p, " FX.25 "); p = put_u(p, afsk_stats.frames[RXK_FX25], 1, ' ');
	p = put_s(p, " IL2P "); p = put_u(p, afsk_stats.frames[RXK_IL2P], 1, ' ');
	p = put_s(p, " RS "); put_u(p, afsk_stats.fixed, 1, ' ');
	gfx_text_c(&f_tiny, SAFE_W / 2, 272, t, C_CYAN, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 290, "OK P2: next  P1: back  Back: save", C_DIM, C_BG);
}
static void asu_change(int dir)
{
	#define CYC(v, n) v = (uint8_t)(((int)(v) + dir + (n)) % (n))
	switch (lst_i) {
	case ASU_BEACON: CYC(saved.beacon, 6); settings_dirty(); return;
	case ASU_MYPOS: CYC(aprs_cfg.pos_src, APRS_NPOS + 1); break;	// (EA7JRS: GPS, typed, P1..P10)
	case ASU_AMB: CYC(aprs_cfg.amb, 5); break;
	case ASU_SPDCSE: aprs_cfg.no_spdcse = !aprs_cfg.no_spdcse; break;
	case ASU_STATSEL: CYC(aprs_cfg.stat_sel, 5); break;
	case ASU_SB: CYC(aprs_cfg.sb, N_SB); break;
	case ASU_FMT: CYC(aprs_cfg.fmt, FMT_N); break;
	case ASU_FEC: CYC(aprs_cfg.fec, FEC_N); break;
	case ASU_SYM: CYC(aprs_cfg.sym, NSYMS + 1); break;
	case ASU_ALT: aprs_cfg.alt = !aprs_cfg.alt; break;
	case ASU_DAO: aprs_cfg.dao = !aprs_cfg.dao; break;
	case ASU_MICE: CYC(aprs_cfg.mice, MICE_M6 + 1); break;	// (Emergency is not on this list: no beacon by mistake)
	case ASU_DIGI: aprs_cfg.digi = !aprs_cfg.digi; break;
	case ASU_STATUS: CYC(aprs_cfg.status_n, N_STATUS_EVERY); break;
	case ASU_QUERY: aprs_cfg.queries = !aprs_cfg.queries; break;
	case ASU_CHIME: aprs_cfg.alert = !aprs_cfg.alert; break;
	case ASU_QUIET: aprs_cfg.quiet = !aprs_cfg.quiet; break;
	case ASU_TXD: CYC(aprs_cfg.txd, N_TXD); break;
	case ASU_EAISIG: CYC(aprs_cfg.eai_local, 3); break;
	case ASU_MANDOWN: CYC(aprs_cfg.mandown, N_MANDOWN); break;
	case ASU_EAI: aprs_cfg.eai = !aprs_cfg.eai; break;
	case ASU_EAIMIN: CYC(aprs_cfg.eai_min, N_EAI_MIN); break;
	case ASU_TOUT: CYC(aprs_cfg.team_out, N_TEAM_OUT); break;
	case ASU_TKM: CYC(aprs_cfg.team_km, N_TEAM_KM); break;
	case ASU_TPOLL: CYC(aprs_cfg.team_poll, N_TEAM_POLL); break;
	}
	#undef CYC
	aprs_cfg_dirty();
}

// ---- the group: who is in range (as the tracker's GROUP page, after Yaesu's ARTS and GM) ----
static int grp_i, grp_q;
static void aprs_draw(void);
static const char *const grp_quick[5] = { "QSL", "73", "TNX", "QRX", "WHERE ARE YOU?" };
static const station_t *grp_station(int i) { for (int k = 0; k < nstations; k++) if (aprs_team_slot(stations[k].call) == i) return &stations[k]; return 0; }
static void aprs_group_draw(int full)
{
	char t[48], *p;
	if (full) { app_title("Group"); gfx_fill(0, 50, SAFE_W, 270, C_BG); }
	for (int i = 0; i < APRS_TEAM; i++) {
		int y = 52 + i * 42;
		int sel = i == grp_i;
		color_t bg = sel ? (SEL_ON ? C_SELBG : C_GROUP) : C_CARD;
		const aprs_team_t *m = &aprs_team[i];
		const station_t *st = grp_station(i);
		gfx_round(CARD_X, y, CARD_W, 39, 10, bg, C_BG);
		if (!aprs_cfg.team[i][0]) { gfx_text(&f_small, 16, y + 10, "(free)", SEL_TX(C_DIM, sel), bg); continue; }
		t[0] = (char)('1' + i); t[1] = 0;
		circle(22, y + 19, 18, m->state == TEAM_IN ? C_GREEN : C_SEP, bg); gfx_text_c(&f_tiny, 22, y + 13, t, m->state == TEAM_IN ? C_BG : C_TEXT, m->state == TEAM_IN ? C_GREEN : C_SEP);
		gfx_text(&f_small, 38, y + 2, st ? st->call : aprs_cfg.team[i], SEL_TX(C_TEXT, sel), bg);
		gfx_text_r(&f_small, 206, y + 2, m->state == TEAM_IN ? "IN" : m->state == TEAM_OUT ? "OUT" : "--", SEL_TX(m->state == TEAM_IN ? C_GREEN : m->state == TEAM_OUT ? C_RED : C_DIM, sel), bg);
		p = t;
		if (!m->ever) p = put_s(p, "not heard yet");
		else {
			if (st && st->lat_e5 != 0x7FFFFFFF && aprs_has_pos()) { int d = aprs_bearing(st); p = aprs_put_dist(p, st); p = put_s(p, " "); p = put_u(p, (uint32_t)d, 1, ' '); p = put_s(p, " "); p = put_s(p, aprs_compass(d)); p = put_s(p, "  "); }
			if (m->heard_s < 90) { p = put_u(p, m->heard_s, 1, ' '); p = put_s(p, " s"); } else { p = put_u(p, m->heard_s / 60, 1, ' '); p = put_s(p, " min"); }
		}
		*p = 0;
		gfx_text(&f_tiny, 38, y + 22, t, SEL_TX(C_DIM, sel), bg);
	}
	gfx_fill(0, 264, SAFE_W, 50, C_BG);
	if (aprs_emergency_on()) { p = put_s(t, "EMERGENCY ON"); if (aprs_eai_by[0]) { p = put_s(p, " by "); p = put_s(p, aprs_eai_by); } *p = 0; gfx_text_c(&f_tiny, SAFE_W / 2, 264, t, C_RED, C_BG); }
	else { p = put_s(t, "1: \""); p = put_s(p, grp_quick[grp_q]); put_s(p, "\" to all IN  (P1 P2)"); gfx_text_c(&f_tiny, SAFE_W / 2, 264, t, C_CYAN, C_BG); }
	gfx_text_c(&f_tiny, SAFE_W / 2, 280, "OK card  # radar  * ping  0 ping all", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 296, "Add or remove: * on a station's card", C_DIM, C_BG);
}
static void aprs_group_key(int k)
{
	char t[40], *p;
	if (k == K_UP || k == K_DOWN) grp_i = (grp_i + (k == K_DOWN ? 1 : APRS_TEAM - 1)) % APRS_TEAM;
	else if (k == K_P1 || k == K_P2) grp_q = (grp_q + (k == K_P2 ? 1 : 4)) % 5;
	else if (k == K_HASH) { aprs_map_team = 1; aprs_map = 1; aprs_draw(); return; }
	else if (k == K_OK) {
		const station_t *st = grp_station(grp_i);
		if (!st) { toast(aprs_cfg.team[grp_i][0] ? "Not heard yet" : "Free: add from a station's card"); return; }
		aprs_info_i = (int)(st - stations); aprs_v = AV_INFO; aprs_draw(); return;
	}
	else if (k == K_STAR || k == K_0 || k == K_1) {
		if (!saved.call[0]) { toast("Set your callsign first (9: Setup)"); return; }
		int n = k == K_1 ? aprs_team_say(grp_quick[grp_q]) : aprs_team_ping(k == K_0 ? -1 : grp_i);
		p = put_s(t, k == K_1 ? "Sent to " : "Ping to "); p = put_u(p, (uint32_t)n, 1, ' '); *p = 0;
		toast(n ? t : k == K_1 ? "Nobody in range" : "Nobody to ping");
		return;
	}
	else return;
	aprs_group_draw(0);
}

// ---- your emergency on the channel, and the man down (as the tracker's EAI, after Yaesu's) ----
// While your emergency is on (Setup, "EAI <code>" by message, or man down) the APRS beacons go out as before, and, if
// "Emerg. signal" says so, the channel you are on gets a half-second beep every 2.5 s, or the microphone open for 50 s
// of every 60; and your callsign in Morse at the start and every 10 minutes. Man down: no key for the time set starts
// the emergency for "Emerg. lasts", with a warning 30 s before; any key cancels the warning.
static int cwb_wait(uint32_t ms); static int cwb_key(const char *s); static void cwb_expand(char *out, int max, const char *in);	// (cwb.inc)
static uint32_t eai_ms, eai_id_ms; static uint8_t eai_was, eai_mic, md_warned, md_fired;
static void aprs_note_banner(const char *head, const char *text, color_t bg, int chimes)
{
	gfx_round(2, 2, SAFE_W - 4, 76, 16, bg, C_BG);
	gfx_text(&f_tiny, 14, 12, head, C_WHITE, bg);
	text_fit(&f_med, 14, 32, text, C_WHITE, bg, SAFE_W - 14);
	toast_ms = 6000;
	while (chimes-- > 0) chime();
}
static void eai_tick(void)		// every 100 ms
{
	int on = aprs_emergency_on();
	// man down
	uint32_t lim = (uint32_t)aprs_mandown_min[aprs_cfg.mandown % N_MANDOWN] * 60000u;
	if (idle_key_ms < 2000) { md_warned = 0; md_fired = 0; }
	if (lim && !on && !md_fired && saved.call[0]) {
		if (idle_key_ms >= lim) { md_fired = 1; aprs_emergency_for(aprs_eai_min[aprs_cfg.eai_min % N_EAI_MIN], ""); aprs_note_banner("MAN DOWN", "Emergency on", C_RED, 2); on = 1; }
		else if (idle_key_ms + 30000 >= lim && !md_warned) { md_warned = 1; aprs_note_banner("MAN DOWN in 30 s", "Press any key", C_ORANGE, 3); }
	}
	// the signal on the channel
	if (on && !eai_was) { eai_ms = 0; eai_id_ms = 600000; }
	if (!on && eai_was && eai_mic) { radio_ptt(0); eai_mic = 0; }
	eai_was = (uint8_t)on;
	if (!on || !aprs_cfg.eai_local) return;
	if (!radio_ham_tx()) { if (eai_mic) { radio_ptt(0); eai_mic = 0; } return; }	// on an amateur band only (as the CW beacon)
	eai_ms += 100; if (eai_id_ms < 600000) eai_id_ms += 100;
	if (rv.tx && !eai_mic) return;			// (a beacon going out, or you on the PTT)
	if (eai_id_ms >= 600000 && !eai_mic) {		// who it is, in Morse
		if ((radio_tx_kind(0, 0), radio_ptt(1))) { char t[24]; eai_id_ms = 0; cwb_expand(t, sizeof t, "SOS DE {CALL}"); if (cwb_wait(300)) cwb_key(t); c7_tone(0); radio_ptt(0); }
		else eai_id_ms = 590000;		// (refused: a digital channel, or busy; again in 10 s)
		return;
	}
	if (aprs_cfg.eai_local == 1) {			// beeps
		if (eai_ms < 2500) return;
		eai_ms = 0;
		if ((radio_tx_kind(0, 0), radio_ptt(1))) { delay_ms(120); c7_tone(1000); delay_ms(500); c7_tone(0); delay_ms(60); radio_ptt(0); }
	} else {					// the microphone open: 50 s on, 10 s to listen (and for the APRS beacon)
		if (eai_ms >= 60000) eai_ms = 0;
		if (eai_ms < 50000 && !eai_mic) eai_mic = (uint8_t)((radio_tx_kind(0, 0), radio_ptt(1)) != 0);	// (EA7JRS: an emergency: no band plan)
		else if (eai_ms >= 50000 && eai_mic) { radio_ptt(0); eai_mic = 0; }
	}
}

// ---- the app ----
static void aprs_list_set(void) { flt_build(); list_set(flt ? flt_n : nstations, flt_row(aprs_info_i < nstations ? aprs_info_i : 0), aprs_row); lst_small = 1; lst_icon = aprs_row_icon; lst_icon_w = APRS_SYM_N; }
// 1.5 (GitHub #75: APRS sent only sometimes, positions off): My beacon (2 on the list). How the position goes out (on a DMR
// channel it goes over DMR to BrandMeister's APRS gateway, else on the APRS frequency), the GPS fix, the position as
// sent, when the last one went, what the last try said, whether a digipeater was heard repeating it, and what holds the
// next. Each line is one panel (it is drawn again every second)
static void bk_line(int i, const char *lab, const char *val, color_t c)
{
	int y = 56 + i * 21, w = CARD_W - 16;
	const font_t *f = gfx_text_w(&f_small, val) + gfx_text_w(&f_small, lab) + 10 <= w ? &f_small : &f_tiny;
	gfx_item_t it[2] = { { &f_small, (int16_t)(CARD_X + 10), (int16_t)y, C_DIM, lab }, { f, (int16_t)(CARD_X + 8 + w - gfx_text_w(f, val)), (int16_t)(y + (f == &f_tiny ? 3 : 0)), c, val } };
	if (!lab[0]) it[1].x = (int16_t)(CARD_X + 8 + (w - gfx_text_w(f, val)) / 2);	// no name: the value in the middle
	gfx_text_panel(CARD_X + 8, y, w, 21, C_CARD, lab[0] ? it : it + 1, lab[0] ? 2 : 1);
}
static char *bk_age(char *p, uint32_t s)	// "45 s ago", "12 min ago", "2 h ago"
{
	if (s < 60) { p = put_u(p, s, 1, ' '); return put_s(p, " s ago"); }
	if (s < 7200) { p = put_u(p, s / 60, 1, ' '); return put_s(p, " min ago"); }
	p = put_u(p, s / 3600, 1, ' '); return put_s(p, " h ago");
}
static void aprs_beacon_draw(int full)
{
	char t[64], *p;
	if (full) {
		app_title("My beacon");
		gfx_fill(0, 50, SAFE_W, SAFE_H - 50, C_BG);
		gfx_round(CARD_X, 52, CARD_W, 9 * 21 + 10, 14, C_CARD, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 270, "P2: send now   #: beacon mode", C_DIM, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 288, "*: callsign   Back: the list", C_DIM, C_BG);
	}
	aprs_my_call(t); bk_line(0, "Callsign", t[0] ? t : "none: * sets it", t[0] ? C_TEXT : C_ORANGE);
	int mode = aprs_emergency_on() ? 6 : saved.beacon;
	bk_line(1, "Beacon", mode == 6 ? "EMERGENCY" : mode < 6 ? v_beacon[mode] : "?", mode == 6 ? C_RED : mode ? C_TEXT : C_ORANGE);
	if (rv.mode == 1) put_s(t, "DMR, to BrandMeister");
	else if (radio_aprs_off()) put_s(t, "nothing: modem off");	// (EA7JRS: APRS setup > Modem)
	else { p = put_freq(t, radio_aprs_hz(), 3); put_s(p, radio_aprs_fsk() ? " FSK 4800" : " FM"); }
	bk_line(2, "Goes out", t, rv.mode == 1 ? C_ORANGE : C_TEXT);
	if (!gps.fix) put_s(t, "no fix");
	else { p = put_s(t, gps.alt_ok ? "3D fix  HDOP " : "2D fix  HDOP "); p = put_u(p, gps.hdop10 / 10, 1, ' '); *p++ = '.'; *put_u(p, gps.hdop10 % 10, 1, '0') = 0; }
	bk_line(3, "GPS", t, !gps.fix ? C_ORANGE : gps.hdop10 > 50 ? C_ORANGE : C_GREEN);
	if (gps.fix) { p = put_coord(t, gps.lat_e5, 0); p = put_s(p, "  "); put_coord(p, gps.lon_e5, 1); } else put_s(t, "--");
	bk_line(4, "", t, C_TEXT);
	uint32_t try_s, ok_s; int by_dmr;
	const char *last = radio_beacon_last(&try_s, &ok_s, &by_dmr);
	if (ok_s == 0xFFFFFFFFu) put_s(t, "none yet"); else { p = bk_age(t, ok_s); if (by_dmr) put_s(p, ", DMR"); }
	bk_line(5, "Last sent", t, ok_s == 0xFFFFFFFFu ? C_DIM : C_TEXT);
	if (!last) put_s(t, "--"); else if (try_s == ok_s) put_s(t, "sent"); else { p = put_s(t, last); p = put_s(p, ", "); bk_age(p, try_s); }
	bk_line(6, "Last try", t, !last || try_s == ok_s ? C_DIM : C_ORANGE);
	uint16_t dmin = (uint16_t)(aprs_now_min() - aprs_digi_min);
	if (aprs_digi_by[0] && ok_s != 0xFFFFFFFFu && (uint32_t)dmin * 60 <= ok_s + 60) { p = put_s(t, aprs_digi_by); p = put_s(p, ", "); put_ago(p, aprs_digi_min); }
	else put_s(t, ok_s == 0xFFFFFFFFu || by_dmr ? "--" : "not heard yet");
	bk_line(7, "Repeated", t, t[0] == '-' || t[0] == 'n' ? C_DIM : C_GREEN);
	uint32_t next_s; const char *hold = aprs_beacon_hold(&next_s);
	if (hold) put_s(t, hold);
	else if (next_s == 0) put_s(t, "due now");
	else { p = put_s(t, "in "); p = put_u(p, next_s / 60, 1, ' '); *p++ = ':'; put_u(p, next_s % 60, 2, '0'); }
	bk_line(8, "Next", t, hold ? C_ORANGE : C_TEXT);
}
static void aprs_draw(void)
{
	char t[80], *p;
	if (call_edit) {
		app_title("Your callsign");
		gfx_round(CARD_X, 70, CARD_W, 60, 14, C_CARD, C_BG);
		p = put_s(t, saved.call); p = put_s(p, "-"); put_u(p, saved.ssid, 1, ' ');
		gfx_text_c(&f_big, SAFE_W / 2, 84, saved.call[0] ? t : "(none)", C_TEXT, C_CARD);
		gfx_text_c(&f_small, SAFE_W / 2, 150, "Keys type letters like a phone:", C_DIM, C_BG);
		gfx_text_c(&f_small, SAFE_W / 2, 172, "2 = A B C 2, press again to cycle", C_DIM, C_BG);
		gfx_text_c(&f_small, SAFE_W / 2, 204, "Back: delete    P1/P2: SSID", C_DIM, C_BG);
		gfx_text_c(&f_small, SAFE_W / 2, 226, "OK: done", C_DIM, C_BG);
		return;
	}
	if (aprs_map) { aprs_map_draw(); return; }	// 1.1.3
	if (aprs_v == AV_INFO) { aprs_info_draw(); return; }
	if (aprs_v == AV_PKT) { aprs_pkt_draw(); return; }	// (EA7JRS)
	if (aprs_v == AV_MSGS) { aprs_msgs_draw(1); return; }
	if (aprs_v == AV_SETUP) { aprs_setup_draw(); return; }
	if (aprs_v == AV_SUB) { aprs_sub_draw(); return; }	// (EA7JRS)
	if (aprs_v == AV_EDIT) { aprs_edit_draw(); return; }
	if (aprs_v == AV_SYM) { aprs_symgrid_draw(); return; }
	if (aprs_v == AV_GROUP) { aprs_group_draw(1); return; }
	if (aprs_v == AV_BEACON) { aprs_beacon_draw(1); return; }
	list_draw(flt_name[flt % 5], "");
	lst_small = 1;
	if (flt && !flt_n) { static const char *const em[5] = { "", "No station moving", "No weather station", "No digipeater or iGate", "No object" }; empty_card(IC_APRS, C_GREEN, em[flt % 5], "3: the next filter"); }
	else if (!nstations && radio_aprs_off()) empty_card(IC_APRS, C_GRAY, "APRS modem off", "9: setup > Modem");	// (EA7JRS)
	else if (!nstations) { char lt[80], *q = put_s(lt, "Listening on "); q = put_freq(q, radio_aprs_hz(), 3); if (radio_aprs_fsk()) put_s(q, " FSK"); empty_card(IC_APRS, C_GREEN, lt, "Stations show here when heard"); }
	gfx_fill(0, 268, SAFE_W, 42, C_BG);
	// 1.5: "2:" opens My beacon; the call, the beacon mode and the last one sent (or what holds it)
	p = put_s(t, "2: "); aprs_my_call(p); if (!*p) strcpy(p, "No callsign");
	p = t + strlen(t); p = put_s(p, "  "); p = put_s(p, saved.beacon && saved.beacon < 6 ? v_beacon[saved.beacon] : "no beacon");
	{ uint32_t ts, os, ns; int dm; radio_beacon_last(&ts, &os, &dm); const char *h = aprs_beacon_hold(&ns);
	  if (saved.beacon && h && (h[0] == 'W' || h[0] == 'P')) p = put_s(p, h[0] == 'W' ? "  no GPS fix" : "  poor fix");
	  else if (os != 0xFFFFFFFFu) { p = put_s(p, "  sent "); if (os < 60) p = put_s(p, "now"); else { p = put_u(p, os < 7200 ? os / 60 : os / 3600, 1, ' '); p = put_s(p, os < 7200 ? "m ago" : "h ago"); } }
	  else { p = put_s(p, "  "); put_s(p, aprs_fec_name(aprs_cfg.fec)); } }
	if (aprs_emergency_on()) gfx_text_c(&f_tiny, SAFE_W / 2, 270, "EMERGENCY ON   9: Setup stops it", C_RED, C_BG);
	else gfx_text_c(&f_tiny, SAFE_W / 2, 270, t, C_CYAN, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 288, "1 msg 3 filter 5 group 9 setup 0 map", C_DIM, C_BG);
}
// 1.1.3: the APRS app puts the radio back where it was when it closes (GitHub #67: the VFO stayed on 144.390)
static int aprs_moved, aprs_pv, aprs_pz, aprs_pi; static uint32_t aprs_ph;
// 1.4: APRS is FM. The app put the VFO on the APRS frequency in the VFO's own mode, so a VFO left on DMR heard no
// packets and P2 sent the position as DMR on 144.390: FM while the app has the VFO there, the VFO's own mode after
static int aprs_pm = -1;
static void aprs_vfo_mode(int m)	// the VFO's mode (a Settings > Mode value) set without moving the radio
{
	settings[SET_MODE].v = (uint8_t)m; *slot(SET_MODE) = (uint8_t)m; settings_dirty();
	radio_set_dmr(m, settings[SET_CC].v, settings[SET_TS].v + 1, TG_OF(settings[SET_TG].v));
}
static void aprs_restore(void)
{
	if (aprs_v == AV_SETUP || aprs_v == AV_EDIT) aprs_cfg_dirty();
	aprs_v = AV_LIST;
	if (!aprs_moved) return;
	aprs_moved = 0;
	if (rf.hz == radio_aprs_hz()) { if (aprs_pv) radio_vfo(aprs_ph); else radio_select(aprs_pz, aprs_pi); }	// (tuned elsewhere meanwhile: left there)
	if (aprs_pm >= 0) { aprs_vfo_mode(aprs_pm); aprs_pm = -1; }
}
static void aprs_show_card(int i)	// a station's card, from elsewhere (the Weather app)
{
	open_app(A_APRS);
	if (i < 0 || i >= nstations) return;
	aprs_info_i = i; aprs_map = 0; aprs_v = AV_INFO; aprs_draw();
}
static void aprs_open(void)
{
	call_edit = 0; aprs_v = AV_LIST;
	if (rf.hz != radio_aprs_hz()) {			// the APRS frequency (Settings > APRS frequency)
		if (!aprs_moved) { aprs_moved = 1; aprs_pv = radio_is_vfo(); aprs_pz = radio_zone(); aprs_pi = radio_index(); aprs_ph = rv.hz; }
		radio_vfo(radio_aprs_hz());
		if (settings[SET_MODE].v != 0 && aprs_pm < 0) { aprs_pm = settings[SET_MODE].v; aprs_vfo_mode(0); }
	}
	radio_decoders(DEC_APRS);
	aprs_list_set();
}
static void call_type(int k)		// phone-style letters on the digit keys
{
	static const char *const keys[10] = { "0", "1", "ABC2", "DEF3", "GHI4", "JKL5", "MNO6", "PQRS7", "TUV8", "WXYZ9" };
	int d = k - K_0;
	if (k == tap_key && tap_ms < 1200 && call_len > 0) { tap_n++; call_len--; }
	else tap_n = 0;
	if (call_len >= 9) return;
	const char *c = keys[d];
	saved.call[call_len++] = c[tap_n % (int)strlen(c)];
	saved.call[call_len] = 0;
	tap_key = k; tap_ms = 0;
}
static int aprs_back_key(void)		// Back inside the app: 1 if it stayed in the app
{
	if (call_edit) { if (call_len) { saved.call[--call_len] = 0; tap_key = 0; } aprs_draw(); return 1; }
	if (aprs_v == AV_EDIT) {
		int n = (int)strlen(aed_buf);
		if (n) { aed_buf[n - 1] = 0; aed_tapkey = -1; aprs_edit_draw(); return 1; }
		aprs_v = aprs_back; aprs_cfg_dirty();
		if (aprs_v == AV_SUB) { sub_open(sub_k, lst_i); return 1; }	// (EA7JRS)
		if (aprs_v == AV_SETUP) list_set(N_ASU, aed_kind ? ASU_CALL : ASU_COMMENT, asu_row);
		aprs_draw(); return 1;
	}
	if (aprs_v == AV_SYM) { aprs_v = AV_SETUP; list_set(N_ASU, ASU_SYM, asu_row); lst_small = 1; aprs_draw(); return 1; }
	if (aprs_v == AV_SUB) { aprs_cfg_dirty(); aprs_v = AV_SETUP; list_set(N_ASU, sub_from, asu_row); lst_small = 1; aprs_draw(); return 1; }	// (EA7JRS)
	if (aprs_v == AV_SETUP) { aprs_cfg_dirty(); aprs_v = AV_LIST; aprs_list_set(); aprs_draw(); return 1; }
	if (aprs_map && aprs_map_team) { aprs_map = 0; aprs_map_team = 0; aprs_v = AV_GROUP; aprs_draw(); return 1; }
	if (aprs_v == AV_PKT) { aprs_v = AV_INFO; aprs_draw(); return 1; }	// (EA7JRS) the packet: back to its card
	if (aprs_v != AV_LIST || aprs_map) { aprs_v = AV_LIST; aprs_map = 0; aprs_list_set(); aprs_draw(); return 1; }
	return 0;
}
static void aprs_key(int k)
{
	if (call_edit) {
		if (k >= K_0 && k <= K_9) call_type(k);
		else if (k == K_P1 || k == K_P2) saved.ssid = (uint8_t)((saved.ssid + (k == K_P2 ? 1 : 15)) % 16);
		else if (k == K_OK) { call_edit = 0; settings_dirty(); if (aprs_v == AV_SETUP) list_set(N_ASU, ASU_CALL, asu_row); }
		aprs_draw();
		return;
	}
	if (aprs_v == AV_EDIT) {
		int n = (int)strlen(aed_buf);
		if (aprs_type(k, aed_buf, &n, aed_max, aed_kind)) { aprs_edit_draw(); return; }
		if (k == K_HASH && n) { aed_buf[n - 1] = 0; aed_tapkey = -1; aprs_edit_draw(); return; }
		if (k == K_OK) {
			if (aed_kind) { char c[8]; int s; if (aed_buf[0] && !ax25_parse_call(aed_buf, n, c, &s)) { toast("Not a callsign (CALL-SSID)"); return; } }
			aprs_v = aprs_back;
			if (aprs_v == AV_SUB) { aprs_cfg_dirty(); sub_open(sub_k, lst_i); return; }	// (EA7JRS)
			if (aprs_v == AV_SETUP) { aprs_cfg_dirty(); list_set(N_ASU, lst_i, asu_row); }
			aprs_draw();
		}
		return;
	}
	if (aprs_map) {
		if (k == K_0 || k == K_BACK) { aprs_map = 0; if (aprs_map_team) { aprs_map_team = 0; aprs_v = AV_GROUP; } else aprs_list_set(); aprs_draw(); return; }
		if (k == K_UP || k == K_DOWN) { int n = (int)(sizeof map_km / sizeof map_km[0]); aprs_range = (aprs_range + (k == K_UP ? 1 : n - 1)) % n; aprs_draw(); return; }
		if ((k == K_P1 || k == K_P2) && nstations) { lst_i = (lst_i + (k == K_P2 ? 1 : nstations - 1)) % nstations; aprs_draw(); return; }
		if (k == K_OK && nstations) { aprs_info_i = lst_i; aprs_map = 0; aprs_map_team = 0; aprs_v = AV_INFO; aprs_draw(); }
		return;
	}
	if (aprs_v == AV_GROUP) { aprs_group_key(k); return; }
	if (aprs_v == AV_BEACON) {		// 1.5: My beacon
		if (k == K_P2) { const char *w = radio_beacon(); aprs_beacon_draw(0); toast(w); }
		else if (k == K_HASH) { saved.beacon = (uint8_t)((saved.beacon + 1) % 6); settings_dirty(); aprs_beacon_draw(0); }
		else if (k == K_STAR) { call_edit = 1; call_len = (int)strlen(saved.call); tap_key = 0; aprs_v = AV_LIST; aprs_list_set(); aprs_draw(); }
		return;
	}
	if (aprs_v == AV_PKT) {		// (EA7JRS) a station's last packet
		if ((k == K_UP || k == K_DOWN) && nstations) { aprs_info_i = (aprs_info_i + (k == K_DOWN ? 1 : nstations - 1)) % nstations; aprs_pkt_draw(); return; }
		if (k == K_2) { aprs_v = AV_INFO; aprs_info_draw(); }
		return;
	}
	if (aprs_v == AV_INFO) {
		if ((k == K_UP || k == K_DOWN) && nstations) { aprs_info_i = (aprs_info_i + (k == K_DOWN ? 1 : nstations - 1)) % nstations; aprs_info_draw(); return; }
		if (k == K_2) { aprs_v = AV_PKT; aprs_pkt_draw(); return; }	// (EA7JRS) its last packet
		if (k == K_HASH && aprs_info_i < nstations) {		// GO TO: the compass, pointing at this station
			const station_t *st = &stations[aprs_info_i];
			if (st->lat_e5 == 0x7FFFFFFF) toast("Station has no position"); else nav_goto(1, st->call, st->lat_e5, st->lon_e5);
			return;
		}
		if (k == K_0 && aprs_info_i < nstations) {		// QSY: to the frequency it announces
			aprs_qsy_t q;
			if (!aprs_qsy_of(&stations[aprs_info_i], &q)) toast("No frequency announced");
			else if (q.hz < 16000000 || q.hz > rf_rx_max()) toast("Out of this radio's range");
			else aprs_qsy_tune(&q);
			return;
		}
		if (k == K_STAR && aprs_info_i < nstations && !(stations[aprs_info_i].flags & ST_OBJ)) {	// into the group, or out of it
			int was = aprs_team_slot(stations[aprs_info_i].call) >= 0, n = aprs_team_toggle(stations[aprs_info_i].call);
			aprs_info_draw();
			toast(n < 0 ? "The group is full (5)" : was ? "Out of the group" : "In the group: 5 on the list shows it");
			return;
		}
		if ((k == K_OK || k == K_1) && aprs_info_i < nstations && !(stations[aprs_info_i].flags & ST_OBJ)) {
			strcpy(aprs_to, stations[aprs_info_i].call); aprs_v = AV_MSGS; aprs_msgs_draw(1);
		}
		return;
	}
	if (aprs_v == AV_MSGS) {
		if (aprs_type(k, aprs_comp, &aprs_clen, 67, 0)) { aprs_msgs_draw(0); return; }
		aed_tapkey = -1;
		if (k == K_HASH && aprs_clen) { aprs_comp[--aprs_clen] = 0; aprs_msgs_draw(0); return; }
		if (k == K_STAR) { aprs_edit_open("Message to", aprs_to, 9, 1, AV_MSGS); return; }
		if (k == K_UP || k == K_DOWN) { aprs_next_to(k == K_DOWN ? 1 : -1); aprs_msgs_draw(0); return; }
		if (k == K_P1 || k == K_P2) {
			static int qi = -1; int nq = APRS_NSTD, tries = 0;	// (EA7JRS: the standard messages of APRS setup, as the FT5DE's)
			do { qi = k == K_P2 ? (qi + 1) % nq : (qi + nq - 1) % nq; } while (!aprs_cfg.stdmsg[qi][0] && ++tries < nq);
			if (!aprs_cfg.stdmsg[qi][0]) { toast("No standard messages: 9 setup"); return; }
			strcpy(aprs_comp, aprs_cfg.stdmsg[qi]); aprs_clen = (int)strlen(aprs_comp);
			aprs_msgs_draw(0); return;
		}
		if (k == K_OK) {
			if (!aprs_to[0]) { toast("Who to? Press *"); return; }
			if (!aprs_clen) return;
			if (!saved.call[0]) { toast("Set your callsign first (9: Setup)"); return; }
			if (aprs_msg_send(aprs_to, aprs_comp)) { aprs_clen = 0; aprs_comp[0] = 0; aprs_msgs_draw(0); }
			else toast("Not a callsign: press *");
		}
		return;
	}
	if (aprs_v == AV_SYM) {
		int n = NSYMS + 1;
		if (k == K_P2) sym_i = (sym_i + 1) % n;
		else if (k == K_P1) sym_i = (sym_i + n - 1) % n;
		else if (k == K_DOWN) sym_i = sym_i + SYM_COLS < n ? sym_i + SYM_COLS : sym_i % SYM_COLS;
		else if (k == K_UP) sym_i = sym_i >= SYM_COLS ? sym_i - SYM_COLS : sym_i;
		else if (k == K_OK) { aprs_cfg.sym = (uint8_t)sym_i; aprs_cfg_dirty(); aprs_v = AV_SETUP; list_set(N_ASU, ASU_SYM, asu_row); lst_small = 1; aprs_draw(); return; }
		else return;
		aprs_symgrid_draw();
		return;
	}
	if (aprs_v == AV_SUB) { sub_key(k); return; }	// (EA7JRS)
	if (aprs_v == AV_SETUP) {
		if (k == K_OK || k == K_P2 || k == K_P1) {
			if (lst_i == ASU_SYM) { sym_i = aprs_cfg.sym <= NSYMS ? aprs_cfg.sym : 0; aprs_v = AV_SYM; aprs_symgrid_draw(); return; }
			if (lst_i == ASU_EMERG) {
				if (k != K_OK) return;
				if (aprs_emergency_on()) { aprs_emergency(0); toast("Emergency off"); }
				else if (!saved.call[0]) toast("Set your callsign first");
				else if (emerg_arm) { emerg_arm = 0; aprs_emergency(1); toast(gps.fix ? "EMERGENCY beacons on" : "EMERGENCY: no GPS fix yet"); }
				else { emerg_arm = 5000; toast("OK again: EMERGENCY on"); }
				list_row(lst_i);
				return;
			}
			if (lst_i == ASU_EAICODE) { aprs_edit_open("EAI code (4 to 12)", aprs_cfg.eai_code, 12, 0, AV_SETUP); return; }
			if (lst_i == ASU_EAI && !aprs_cfg.eai && strlen(aprs_cfg.eai_code) < 4) { toast("Set the EAI code first"); return; }
			if (lst_i == ASU_COMMENT) { aprs_edit_open("Comment", aprs_cfg.comment, 40, 0, AV_SETUP); return; }
			if (lst_i == ASU_STATTXT) { aprs_edit_open("Status text", aprs_cfg.status, 40, 0, AV_SETUP); return; }
			if (lst_i == ASU_CALL) { call_edit = 1; call_len = (int)strlen(saved.call); tap_key = 0; aprs_draw(); return; }
			if (lst_i == ASU_FSKHZ) { asu_number(5, ASU_FSKHZ); return; }	// EA7JRS: the APRS rows of Settings
			{ static const int8_t sub_of[N_ASU] = { [ASU_PATHS] = SUB_PATHS + 1, [ASU_POPK] = SUB_POP + 1, [ASU_RINGK] = SUB_RING + 1, [ASU_LISTK] = SUB_LIST + 1,
				[ASU_POSITIONS] = SUB_POS + 1, [ASU_SBC] = SUB_SBC + 1, [ASU_STATS] = SUB_STATS + 1, [ASU_STD] = SUB_STD + 1, [ASU_GRPS] = SUB_GRPS + 1 };
			  if (sub_of[lst_i]) { sub_from = lst_i; sub_open(sub_of[lst_i] - 1, 0); return; } }
			if (lst_i == ASU_UNITS) { saved.x[134] = (uint8_t)((ui_units() + (k == K_P1 ? 2 : 1)) % 3 + 1); settings_dirty(); list_row(lst_i); return; }
			if (lst_i == ASU_COORD) { saved.x[135] = (uint8_t)((saved.x[135] % 3 + (k == K_P1 ? 2 : 1)) % 3); settings_dirty(); list_row(lst_i); return; }
			if (lst_i == ASU_MODEM || lst_i == ASU_AFSKHZ || lst_i == ASU_PATH || lst_i == ASU_HEARD) {
				int id = lst_i == ASU_MODEM ? SET_APRSMODEM : lst_i == ASU_AFSKHZ ? SET_APRSF : lst_i == ASU_PATH ? SET_APATH : SET_APRSPOP;
				asu_setting(id, k == K_P1 ? -1 : 1);
				if (nument_want == 5 || nument_want == 4) { asu_number(nument_want, lst_i); return; }	// FSK 4800 with no frequency, Custom: type it
				if (lst_i == ASU_MODEM) { list_set(N_ASU, lst_i, asu_row); lst_small = 1; aprs_setup_draw();
					toast(settings[SET_APRSMODEM].v == 2 ? "APRS modem off: nothing heard or sent" : settings[SET_APRSMODEM].v == 1 ? "FSK 4800: APRS LoRa+ trackers and iGates" : "AFSK 1200: any APRS radio"); return; }
				list_row(lst_i); return;
			}
			asu_change(k == K_P1 ? -1 : 1);
			list_row(lst_i);
			if (lst_i == ASU_QUIET) toast(aprs_cfg.quiet ? "APRS packets: muted" : "APRS packets: heard");
			if (lst_i == ASU_FEC) { toast(aprs_cfg.fec == FEC_AX25 ? "Plain AX.25: every APRS radio reads it" : aprs_cfg.fec == FEC_IL2P ? "IL2P: only IL2P stations read it" : "FX.25: AX.25 radios still read it"); }
			return;
		}
		if (list_key(k)) aprs_setup_draw();
		return;
	}
	// the list
	if (k == K_0) { lst_i = flt_st(lst_i); aprs_map = 1; aprs_draw(); return; }	// 1.1.3: the map
	if (k == K_3) { flt = (uint8_t)((flt + 1) % 5); aprs_info_i = flt_st(lst_i); aprs_list_set(); aprs_draw(); toast(flt_name[flt]); return; }	// (EA7JRS) the filter
	if (k == K_1) { if (!aprs_to[0]) aprs_next_to(1); aprs_v = AV_MSGS; aprs_msgs_draw(1); return; }
	if (k == K_9) { aprs_v = AV_SETUP; list_set(N_ASU, 0, asu_row); lst_small = 1; aprs_setup_draw(); return; }
	if (k == K_5) { aprs_v = AV_GROUP; aprs_group_draw(1); return; }		// the group (GM)
	if (k == K_2) { aprs_v = AV_BEACON; aprs_beacon_draw(1); return; }	// 1.5: My beacon
	if (k == K_STAR) { call_edit = 1; call_len = (int)strlen(saved.call); tap_key = 0; aprs_draw(); return; }
	if (k == K_HASH) { saved.beacon = (uint8_t)((saved.beacon + 1) % 6); settings_dirty(); aprs_draw(); return; }
	if (k == K_P2) { const char *w = radio_beacon(); aprs_draw(); toast(w); return; }
	if (k == K_OK && lst_n) { aprs_info_i = flt_st(lst_i); aprs_v = AV_INFO; aprs_draw(); return; }
	if (list_key(k)) aprs_draw();
}

// a message came in with the messages not on the screen: a banner (as Text's)
static void aprs_banner(void)
{
	const aprs_msg_t *m = aprs_nmsgs ? &aprs_msgs[aprs_nmsgs - 1] : 0;
	if (!m || m->state != MS_GOT) return;
	const color_t bg = C_GROUP;
	char t[80], *p;
	gfx_round(2, 2, SAFE_W - 4, 76, 16, bg, C_BG);
	gfx_round(12, 10, 26, 26, 7, C_GREEN, bg);
	gfx_icon(15, 13, icons_small[IC_APRS], ICON_SMALL, C_WHITE, C_GREEN);
	gfx_text(&f_tiny, 46, 15, "APRS MESSAGE", C_DIM, bg);
	gfx_text_r(&f_tiny, SAFE_W - 14, 15, "now", C_DIM, bg);
	p = put_s(t, "From "); put_s(p, m->call);
	gfx_text(&f_small, 14, 36, t, C_TEXT, bg);
	text_fit(&f_small, 14, 55, m->text, C_DIM, bg, SAFE_W - 14);
	toast_ms = 5000;
	if (aprs_cfg.alert) chime();
}
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): a station heard with the APRS app closed: a short notice at the top
// (Settings > APRS heard: new stations, all, off): its symbol, call, distance and direction, how it came, its text.
// Not over a toast or an alert, not while transmitting; the same station once a minute at most
static void aprs_heard_banner(const station_t *st, int is_new)
{
	const color_t bg = C_GROUP;
	char t[80], *p;
	gfx_round(2, 2, SAFE_W - 4, 76, 16, bg, C_BG);
	if (!aprs_sym(12, 10, st->sym_t, st->sym_c, bg)) { gfx_round(12, 10, 26, 26, 7, C_GREEN, bg); gfx_icon(15, 13, icons_small[IC_APRS], ICON_SMALL, C_WHITE, C_GREEN); }
	gfx_text(&f_tiny, 46, 15, is_new ? "APRS  NEW STATION" : "APRS HEARD", is_new ? C_GREEN : C_DIM, bg);
	gfx_text_r(&f_tiny, SAFE_W - 14, 15, "now", C_DIM, bg);
	p = put_s(t, st->call);
	if (st->lat_e5 != 0x7FFFFFFF && aprs_has_pos()) { p = put_s(p, "  "); p = aprs_put_dist(p, st); p = put_s(p, " "); put_s(p, aprs_compass(aprs_bearing(st))); }
	text_fit(&f_small, 14, 36, t, st->flags & ST_EMERG ? C_RED : C_TEXT, bg, SAFE_W - 14);
	p = put_s(t, st->via[0] ? "via " : "direct");
	if (st->via[0]) p = put_s(p, st->via);
	if (st->text[0]) { p = put_s(p, "  "); strncpy(p, st->text, (size_t)(t + sizeof t - 1 - p)); t[sizeof t - 1] = 0; }
	text_fit(&f_tiny, 14, 57, t, C_DIM, bg, SAFE_W - 14);
	toast_ms = 4000;
}
// EA7JRS: the list is by the last heard, so a station heard again moves to the top (aprs.c st_get): the row picked
// (the list, the map) and the card stay on the same station
void aprs_ui_moved(int from)	// the station at from now at 0, the ones above it one down (from = the count: a new one)
{
	int here = screen == S_APP && app_id == A_APRS;
	if (here && (aprs_v == AV_INFO || aprs_v == AV_PKT) && !aprs_map) { aprs_info_i = aprs_info_i == from ? 0 : aprs_info_i < from ? aprs_info_i + 1 : aprs_info_i; if (aprs_info_i >= NSTATIONS) aprs_info_i = 0; }
	else if (!here) aprs_info_i = 0;	// (the app opens on the latest)
	if (here && (aprs_v == AV_LIST || aprs_map)) {
		int s = aprs_v == AV_LIST && !aprs_map ? (flt_sel >= 0 ? flt_sel : flt_st(lst_i)) : lst_i;	// (the station under the cursor)
		s = s == from ? 0 : s < from ? s + 1 : s; if (s >= NSTATIONS) s = 0;
		if (aprs_v == AV_LIST && !aprs_map && flt) flt_sel = (int8_t)s; else lst_i = s;
	}
}
static void aprs_ui_tick(void)		// every 100 ms
{
	{ char ec[10]; if (aprs_emerg_new(ec)) { alert_aprs(ec); led_emerg_rx = 1; } }	// (EA7JRS: the alert window, alert.inc)
	{ char tc[10]; int e = aprs_team_event(tc); if (e) aprs_note_banner(e == TEAM_IN ? "IN RANGE" : "OUT OF RANGE", tc, e == TEAM_IN ? RGB(0x1E, 0x8E, 0x3E) : C_ORANGE, e == TEAM_IN ? 1 : 2); }
	eai_tick();
	{ static uint8_t gt; if (screen == S_APP && app_id == A_APRS && aprs_v == AV_GROUP && !aprs_map && !toast_ms && ++gt >= 10) { gt = 0; aprs_group_draw(0); } }
	{ static uint8_t bt; if (screen == S_APP && app_id == A_APRS && aprs_v == AV_BEACON && !call_edit && !toast_ms && ++bt >= 10) { bt = 0; aprs_beacon_draw(0); } }	// 1.5
	emerg_arm = emerg_arm > 100 ? emerg_arm - 100 : 0;
	int nm = aprs_msg_new(), ch = aprs_new();
	{ int rk = aprs_ring_new(); if (rk && !nm && !rv.tx) { if (rk - 1 >= APK_MSG) chime(); else { beep_tone(1760, 40); beep_done(); } } }	// (EA7JRS: the FT5DE's ringer by kind)
	int here = screen == S_APP && app_id == A_APRS && !call_edit;
	{ char hc[10]; int hn; static char last_c[10]; static uint32_t last_ms; static uint32_t clk;
	  clk += 100;
	  if (aprs_heard_last(hc, &hn) && !nm) {
		int v = settings[SET_APRSPOP].v;	// 0 new stations, 1 all, 2 off
		if (v != 2 && (hn || v == 1) && (aprs_cfg.pop_on >> aprs_heard_kind() & 1) && !here && screen != S_ALERT && !toast_ms && !rv.tx && (strcmp(hc, last_c) || clk - last_ms >= 60000u))
			for (int i = 0; i < nstations; i++) if (!strcmp(stations[i].call, hc)) { aprs_heard_banner(&stations[i], hn); strcpy(last_c, hc); last_ms = clk; break; }
	  } }
	if (ch && here) {
		if (aprs_v == AV_LIST && !aprs_map) { int keep = lst_i; if (flt) { flt_build(); keep = flt_sel >= 0 ? flt_row(flt_sel) : lst_i; flt_sel = -1; } list_set(flt ? flt_n : nstations, keep, aprs_row); lst_small = 1; lst_icon = aprs_row_icon; lst_icon_w = APRS_SYM_N; aprs_draw(); }
		else if (aprs_map || aprs_v == AV_INFO || aprs_v == AV_PKT) aprs_draw();
		else if (aprs_v == AV_MSGS) aprs_msgs_draw(0);
	}
	if (nm) {
		if (!(here && aprs_v == AV_MSGS)) led_unread |= 1;
		if (here && aprs_v == AV_MSGS) { if (aprs_cfg.alert) chime(); }
		else { if (!aprs_to[0] && aprs_nmsgs) strcpy(aprs_to, aprs_msgs[aprs_nmsgs - 1].call); aprs_banner(); }
	}
}
