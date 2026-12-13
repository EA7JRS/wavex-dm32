// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- The alert window, as the APRS LoRa+ ecosystem's (the app's AlertOverlay, the plotter's and the Display's): an
// emergency heard (an APRS station in emergency, a 406 MHz distress beacon) opens a window over whatever screen is up,
// with a header in the alert's colour, who it is, how far and which way, where, and when. It stays until a key: Back
// closes it, OK is GO TO (the compass) when it has a position, * opens its card (the APRS station, the beacon). Its
// chime comes again every 10 s for a minute. The same station or beacon closed opens no window again for 10 minutes;
// more than one wait in turn ("1 of 2"). Included by ui.c after the APRS and Distress beacon apps ----
#define NALERT 3
enum { AL_APRS, AL_406, AL_DSC, AL_AIS };
typedef struct {
	uint8_t kind, pos, col;			// (EA7JRS: col 1 orange, an urgency; 2 green, a DSC call for you)
	uint16_t ch;				// (EA7JRS: DSC: the channel # listens on)
	char key[16], title[20], who[20], l1[36], l2[36], l3[36];
	int32_t la, lo;
	uint8_t hour, minute;
} alert_t;
static alert_t al_q[NALERT];
static int al_n, al_prev = -1;
static uint32_t al_ms, al_chimes;
static struct { char key[16]; uint32_t s; } al_quiet[4];	// closed: not again for 10 minutes
static uint32_t al_s;		// seconds, for the quiet time

static color_t al_col(const alert_t *a) { return a->col == 1 ? C_ORANGE : a->col == 2 ? C_GREEN : C_RED; }
static void al_where(char *p, const alert_t *a)	// "7.6 km 145 SE" from here, or "" without a fix
{
	*p = 0;
	if (!a->pos || !(gps.fix || gps.had_fix)) return;
	uint32_t km10 = geo_metres_e5(gps.lat_e5, gps.lon_e5, a->la, a->lo) / 100u;
	int b = geo_bearing_e5(gps.lat_e5, gps.lon_e5, a->la, a->lo);
	p = put_dist10(p, km10); p = put_s(p, "  "); p = put_u(p, (uint32_t)b, 3, '0'); p = put_s(p, " "); put_s(p, aprs_compass(b));
}
static void alert_draw(void)
{
	if (!al_n) return;
	const alert_t *a = &al_q[0];
	color_t c = al_col(a);
	gfx_fill(0, 0, SAFE_W, SAFE_H, C_BG);
	status_bar();
	// the header: a warning sign and the alert's name, in its colour
	gfx_round(6, 28, 208, 62, 16, c, C_BG);
	for (int y = 0; y < 30; y++) {			// the sign: a white triangle with a "!" in the colour
		color_t row[34]; int half = y * 16 / 29;
		for (int k = 0; k < 34; k++) row[k] = c;
		for (int k = 17 - half; k <= 17 + half && k < 34; k++) row[k] = C_WHITE;
		if ((y >= 9 && y <= 20) || (y >= 23 && y <= 26)) { row[16] = row[17] = c; if (y < 21) row[18] = c; }
		gfx_row(16, 44 + y, row, 34);
	}
	gfx_text(&f_small, 58, 38, a->title, C_WHITE, c);
	char t[40], *p;
	{ int h = a->hour; if (!settings[SET_HOURS].v) h = h % 12 ? h % 12 : 12;	// as the clock shows it (12 / 24 h)
	  p = put_u(t, (uint32_t)h, 1, ' '); *p++ = ':'; p = put_u(p, a->minute, 2, '0'); }
	if (al_n > 1) { p = put_s(p, "   1 of "); put_u(p, (uint32_t)al_n, 1, ' '); }
	gfx_text(&f_tiny, 58, 64, t, C_WHITE, c);
	// the body
	char w[40]; al_where(w, a);
	gfx_item_t it[6] = { { &f_med, 18, 106, C_TEXT, a->who }, { &f_small, 18, 140, C_CYAN, w[0] ? w : "" },
		{ &f_tiny, 18, 168, C_TEXT, a->l1 }, { &f_tiny, 18, 186, C_DIM, a->l2 }, { &f_tiny, 18, 204, C_DIM, a->l3 } };
	gfx_text_round(6, 96, 208, 128, 14, C_CARD, C_BG, it, 5);
	gfx_text_c(&f_tiny, SAFE_W / 2, 240, a->pos ? "OK: GO TO" : "", C_TEXT, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 258, "*: its card   Back: close", C_DIM, C_BG);
	if (a->ch) { p = put_s(t, "#: listen on ch "); put_u(p, a->ch % 1000u, 2, '0'); gfx_text_c(&f_tiny, SAFE_W / 2, 276, t, C_GREEN, C_BG); }
}
static int al_quieted(const char *key)
{
	for (int i = 0; i < 4; i++) if (al_quiet[i].key[0] && !strcmp(al_quiet[i].key, key) && al_s - al_quiet[i].s < 600) return 1;
	return 0;
}
static void alert_push(const alert_t *a)
{
	if (al_quieted(a->key)) return;
	for (int i = 0; i < al_n; i++) if (!strcmp(al_q[i].key, a->key)) { al_q[i] = *a; if (!i && screen == S_ALERT) alert_draw(); return; }	// the same one again: news
	if (al_n == NALERT) al_n--;			// full: the last waiting goes
	al_q[al_n++] = *a;
	al_q[al_n - 1].hour = rv.hour; al_q[al_n - 1].minute = rv.minute;
	if (screen != S_ALERT) {
		if (screen == S_PIN || screen == S_PC) return;	// (shown once the PIN or the PC is done)
		al_prev = screen; screen = S_ALERT;
	}
	al_ms = 0; al_chimes = 0;
	alert_draw();
	chime(); chime();
}
static void alert_close(void)
{
	int i = 0; while (i < 4 && al_quiet[i].key[0] && strcmp(al_quiet[i].key, al_q[0].key)) i++;
	if (i == 4) { i = 0; for (int k = 1; k < 4; k++) if (al_quiet[k].s < al_quiet[i].s) i = k; }
	strcpy(al_quiet[i].key, al_q[0].key); al_quiet[i].s = al_s;
	for (int k = 1; k < al_n; k++) al_q[k - 1] = al_q[k];
	al_n--;
	if (al_n) { al_ms = 0; al_chimes = 0; alert_draw(); return; }
	screen = al_prev >= 0 ? al_prev : S_HOME; al_prev = -1;
	ui_redraw();
}
static void alert_key(int k)
{
	const alert_t a = al_q[0];
	if (k == K_BACK || k == K_0) { alert_close(); return; }
	if (k == K_OK && a.pos) { alert_close(); nav_goto(2, a.who, a.la, a.lo); return; }
	if (k == K_HASH && a.ch) { alert_close(); screen = S_APP; open_app(A_DSC); dsc_listen(a.ch); dsc_view = -1; dsc_draw(); return; }	// EA7JRS
	if (k == K_STAR) {
		alert_close();
		if (a.kind == AL_406) { for (int i = 0; i < nb406; i++) if (!strcmp(b406_list[i].m.hexid, a.key)) { screen = S_APP; open_app(A_SAR); sar_sort(); for (int j = 0; j < nb406; j++) if (sar_order[j] == i) { sar_view = j; sar_sel = j; } sar_draw(); } }
		else if (a.kind == AL_DSC) { screen = S_APP; open_app(A_DSC); dsc_sort(); for (int j = 0; j < ndsc; j++) { char m[12]; dsc_mmsi(m, dsc_ship(&dsc_list[dsc_order[j]].c)); if (!strcmp(a.key + 3, m)) { dsc_view = j; dsc_sel = j; break; } } dsc_draw(); }
		else { screen = S_APP; open_app(A_APRS); }
	}
}
static void alert_tick(uint32_t ms)	// every 100 ms
{
	{ static uint32_t acc; if ((acc += ms) >= 1000) { acc -= 1000; al_s++; } }
	if (screen != S_ALERT || !al_n) return;
	if ((al_ms += ms) >= 10000 && al_chimes < 5) { al_ms = 0; al_chimes++; chime(); chime(); }
	static uint32_t redraw; if ((redraw += ms) >= 5000) { redraw = 0; alert_draw(); }	// the distance as you move
}
// the sources
static void alert_406(const b406_msg_t *m)
{
	alert_t a; memset(&a, 0, sizeof a);
	a.kind = AL_406; strcpy(a.key, m->hexid);
	put_s(a.title, "406 MHz DISTRESS");
	char *p = put_s(a.who, m->type[0] ? m->type : "Beacon"); (void)p;
	strncpy(a.l1, m->id[0] ? m->id : m->proto, sizeof a.l1 - 1);
	p = put_s(a.l2, "Hex ID "); put_s(p, m->hexid);
	if (m->has_pos) { a.pos = 1; a.la = m->lat_e5; a.lo = m->lon_e5; p = put_coord(a.l3, m->lat_e5, 0); *p++ = ' '; put_coord(p, m->lon_e5, 1); }
	else put_s(a.l3, "No position in the message");
	alert_push(&a);
}
static void alert_dsc(const dsc_call_t *c, int you)	// EA7JRS: a DSC distress alert, relay or acknowledgement, an urgency call, a call for you
{
	alert_t a; memset(&a, 0, sizeof a);
	a.kind = AL_DSC; a.ch = (uint16_t)dsc_call_ch(c);
	a.col = c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS ? 0 : c->cat == DSC_CAT_URGENCY ? 1 : 2;
	char m[12], *p; dsc_mmsi(m, dsc_ship(c));
	p = put_s(a.key, "DSC"); put_s(p, m);
	put_s(a.title, c->fmt == DSC_FMT_DISTRESS ? "DSC DISTRESS" : c->cat == DSC_CAT_DISTRESS ? (c->tc1 == 110 ? "DSC DISTRESS ACK" : "DSC DISTRESS RELAY") : c->cat == DSC_CAT_URGENCY ? "DSC URGENCY" : "DSC CALL FOR YOU");
	p = put_s(a.who, "MMSI "); put_s(p, m);
	dsc_what(a.l1, c, 1);
	if (c->has_pos) { a.pos = 1; a.la = c->lat_e5; a.lo = c->lon_e5; p = put_coord(a.l2, c->lat_e5, 0); *p++ = ' '; put_coord(p, c->lon_e5, 1); }
	else put_s(a.l2, c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS ? "No position in the call" : "");
	if (c->self != dsc_ship(c)) { p = put_s(a.l3, "by "); p = dsc_mmsi(p, c->self); p = put_s(p, " "); put_s(p, dsc_mmsi_kind(c->self)); }
	else { p = put_s(a.l3, "Ch 70, "); put_s(p, dsc_mmsi_kind(c->self)); }
	if (you) { if (!a.l2[0]) put_s(a.l2, dsc_cat_name(c->cat)); p = put_s(a.l3, "To you, "); dsc_mmsi(p, dsc_my(you - 1)); }
	alert_push(&a);
}
static void alert_aprs(const char *call)
{
	alert_t a; memset(&a, 0, sizeof a);
	a.kind = AL_APRS; strncpy(a.key, call, 15);
	put_s(a.title, "APRS EMERGENCY");
	strncpy(a.who, call, sizeof a.who - 1);
	const station_t *st = 0;
	for (int i = 0; i < nstations; i++) if (!strcmp(stations[i].call, call)) st = &stations[i];
	if (st) {
		if (st->lat_e5 != 0x7FFFFFFF) { a.pos = 1; a.la = st->lat_e5; a.lo = st->lon_e5; char *p = put_coord(a.l2, st->lat_e5, 0); *p++ = ' '; put_coord(p, st->lon_e5, 1); }
		strncpy(a.l1, st->text, sizeof a.l1 - 1);
	}
	put_s(a.l3, "Emergency beacon heard");
	alert_push(&a);
}
