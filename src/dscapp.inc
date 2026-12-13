// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Tools > Marine DSC: Digital Selective Calling on VHF channel 70 (dsc.c), receive only, as the APRS LoRa+ app's DSC
// receiver. The radio listens on 156.525 MHz FM and lists the calls heard (distress in red, urgency in orange, safety in
// yellow); a call's card has who called, who it is about, the nature of distress, the position (with distance and
// bearing from your GPS), the time, the channel proposed and GO TO. A distress or urgency call opens the alert window
// wherever you are; a call with a position goes to the APRS list as a ship (its MMSI). PTT does nothing here: channel
// 70 is for DSC only, and this radio is not a marine one. Up to two MMSIs of your own (#, kept in xplus.c's sector): a
// call to one of them, or an area call over where you are, opens the alert window too, as "for you". # on a call (or in
// its alert) listens on the channel it proposes (16 for distress and urgency without one); with Auto channel on (*,
// saved.x[177] bit 0) the radio goes there by itself for those calls, as a marine radio does. Back, or 5 minutes without a
// signal, brings it back to channel 70. Receive only: no acknowledgement is sent. Included by ui.c after sar.inc ----
static int dsc_moved, dsc_pv, dsc_pz, dsc_pi, dsc_sel, dsc_view = -1; static uint32_t dsc_ph, dsc_s, dsc_ms;
static int dsc_order[NDSC];		// the list newest first
static int dsc_listen_ch; static uint32_t dsc_lms;	// listening on a working channel (0: on channel 70), how long without a signal
static int dsc_edit; static uint32_t dsc_num; static int dsc_num_n;	// the MMSI being typed (dsc_view -2): which, digits
static uint32_t dsc_my(int i) { uint32_t v; memcpy(&v, xplus() + XP_MMSI1 + 4 * i, 4); return v > 999999999u ? 0 : v; }
static void dsc_my_set(int i, uint32_t v) { memcpy(xplus() + XP_MMSI1 + 4 * i, &v, 4); xplus_save(); }
#define DSC_AUTO ((int)xbits(177, 0, 1))	// Auto channel (x[177] bit 0)
static int dsc_you(const dsc_call_t *c)	// 1 or 2: for one of your MMSIs (or an area call over you); 0 not
{
	for (int i = 0; i < 2; i++) if (dsc_for_me(c, dsc_my(i), gps.fix || gps.had_fix, gps.lat_e5, gps.lon_e5)) return i + 1;
	return 0;
}
static int dsc_call_ch(const dsc_call_t *c)	// the channel to listen on: the one proposed, else 16 for distress and urgency
{
	if (c->rx_ch && dsc_ch_hz(c->rx_ch)) return c->rx_ch;
	return c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS || c->cat == DSC_CAT_URGENCY ? 16 : 0;
}

static int dsc_sort(void)
{
	int n = ndsc;
	for (int i = 0; i < n; i++) dsc_order[i] = i;
	for (int i = 1; i < n; i++) { int v = dsc_order[i], j = i; while (j > 0 && dsc_list[dsc_order[j - 1]].last_s < dsc_list[v].last_s) { dsc_order[j] = dsc_order[j - 1]; j--; } dsc_order[j] = v; }
	return n;
}
static color_t dsc_col(const dsc_call_t *c)
{
	if (c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS) return C_RED;
	return c->cat == DSC_CAT_URGENCY ? C_ORANGE : c->cat == DSC_CAT_SAFETY ? C_YELLOW : C_CYAN;
}
static const char *dsc_title(const dsc_call_t *c)	// what it is, in a few words
{
	if (c->fmt == DSC_FMT_DISTRESS) return "DISTRESS";
	if (c->cat == DSC_CAT_DISTRESS) return c->tc1 == 110 ? "Distress ack" : "Distress relay";
	if (c->cat == DSC_CAT_URGENCY) return "URGENCY";
	if (c->cat == DSC_CAT_SAFETY) return "Safety";
	return dsc_fmt_name(c->fmt);
}
static char *dsc_age(char *p, uint32_t s)	// "12 s ago", "3 min ago", "2 h ago"
{
	uint32_t a = dsc_s - s;
	if (a < 60) { p = put_u(p, a, 1, ' '); return put_s(p, " s ago"); }
	if (a < 3600) { p = put_u(p, a / 60, 1, ' '); return put_s(p, " min ago"); }
	p = put_u(p, a / 3600, 1, ' '); return put_s(p, " h ago");
}
static char *dsc_where(char *p, const dsc_call_t *c)	// "12.3 km 245" from here, or the position
{
	if (!c->has_pos) return put_s(p, c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS ? "no position" : "");
	if (gps.fix || gps.had_fix) {
		uint32_t km10 = geo_metres_e5(gps.lat_e5, gps.lon_e5, c->lat_e5, c->lon_e5) / 100u;
		p = put_dist10(p, km10); *p++ = ' '; return put_u(p, (uint32_t)geo_bearing_e5(gps.lat_e5, gps.lon_e5, c->lat_e5, c->lon_e5), 3, '0');
	}
	p = put_coord(p, c->lat_e5, 0); *p++ = ' '; return put_coord(p, c->lon_e5, 1);
}
static char *dsc_what(char *p, const dsc_call_t *c, int full)	// the nature of distress, or the channel (and what for)
{
	if (c->nature) return put_s(p, dsc_nature_name(c->nature));
	if (c->rx_ch) { p = put_s(p, "Ch "); p = put_u(p, c->rx_ch, 2, '0'); if (full && c->tc1 && c->tc1 != 126) { p = put_s(p, "  "); p = put_s(p, dsc_tc1_name(c->tc1)); } return p; }
	if (c->rx_hz) { p = put_u(p, c->rx_hz / 1000, 1, ' '); p = put_s(p, "."); p = put_u(p, c->rx_hz % 1000 / 100, 1, ' '); return put_s(p, " kHz"); }
	return put_s(p, c->tc1 ? dsc_tc1_name(c->tc1) : "");
}
static void dsc_status(void)
{
	char t[48], *p = put_freq(t, rv.hz, 3);
	if (dsc_listen_ch) { p = put_s(p, " MHz  ch "); p = put_u(p, (uint32_t)dsc_listen_ch % 1000, 2, '0'); put_s(p, "  Back: ch 70"); }
	else put_s(p, rv.hz == DSC_CH70_HZ ? " MHz  ch 70  listening" : " MHz  not on ch 70");
	gfx_text_panel(10, 50, 200, 16, C_BG, (gfx_item_t[]){ { &f_tiny, SAFE_W / 2 - gfx_text_w(&f_tiny, t) / 2, 52, dsc_listen_ch ? C_GREEN : rv.hz == DSC_CH70_HZ ? C_CYAN : C_ORANGE, t } }, 1);
}
static void dsc_list_draw(void)
{
	app_title("MARINE DSC");
	dsc_status();
	int n = dsc_sort();
	if (!n) {
		gfx_round(6, 70, 208, 150, 14, C_CARD, C_BG);
		gfx_text_c(&f_small, SAFE_W / 2, 100, "Listening for", C_DIM, C_CARD);
		gfx_text_c(&f_small, SAFE_W / 2, 122, "DSC calls", C_DIM, C_CARD);
		gfx_text_c(&f_tiny, SAFE_W / 2, 154, "VHF channel 70, 156.525 MHz", C_DIM, C_CARD);
		char t[40], *p = put_s(t, "calls read "); p = put_u(p, dsc_calls, 1, ' '); p = put_s(p, "  refused "); put_u(p, dsc_bad, 1, ' ');
		gfx_text_c(&f_tiny, SAFE_W / 2, 180, t, C_DIM, C_CARD);
	}
	if (dsc_sel >= n) dsc_sel = n ? n - 1 : 0;
	int top = dsc_sel > 2 ? dsc_sel - 2 : 0;
	for (int r = 0; r < 3 && top + r < n; r++) {
		const dsc_heard_t *h = &dsc_list[dsc_order[top + r]];
		const dsc_call_t *c = &h->c;
		int y = 70 + r * 60, sel = top + r == dsc_sel;
		color_t bg = sel ? C_SEP : C_CARD, col = dsc_col(c);
		char a[48], l2[48], l3[48], *p;
		p = put_s(a, dsc_alarm(c) ? dsc_title(c) : c->fmt == DSC_FMT_INDIV ? "Individual" : c->fmt == DSC_FMT_AUTO ? "Automatic" : dsc_title(c)); p = put_s(p, "  "); dsc_what(p, c, 0);
		p = put_s(l2, "MMSI "); p = dsc_mmsi(p, dsc_ship(c)); p = put_s(p, "  "); put_s(p, dsc_you(c) ? "FOR YOU" : dsc_mmsi_kind(dsc_ship(c)));
		p = dsc_where(l3, c); if (l3[0]) p = put_s(p, "  "); p = put_u(p, h->count, 1, ' '); p = put_s(p, "x  "); dsc_age(p, h->last_s);
		gfx_item_t it[3] = { { &f_small, 18, y + 4, col, a }, { &f_tiny, 18, y + 25, C_TEXT, l2 }, { &f_tiny, 18, y + 39, C_DIM, l3 } };
		gfx_text_round(6, y, 208, 54, 12, bg, C_BG, it, 3);
		gfx_fill(6 + 5, y + 10, 3, 34, col);
	}
	gfx_text_c(&f_tiny, SAFE_W / 2, 274, "OK: the call   #: my MMSI", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 290, DSC_AUTO ? "*: auto channel  On" : "*: auto channel  Off", DSC_AUTO ? C_GREEN : C_DIM, C_BG);
}
static void dsc_card_draw(void)
{
	const dsc_heard_t *h = &dsc_list[dsc_order[dsc_view]];
	const dsc_call_t *c = &h->c;
	color_t col = dsc_col(c);
	app_title(dsc_title(c));
	char r[9][48], *p;
	p = put_s(r[0], dsc_fmt_name(c->fmt)); if (c->fmt != DSC_FMT_DISTRESS && c->cat) { p = put_s(p, "  "); put_s(p, dsc_cat_name(c->cat)); }
	p = put_s(r[1], "From "); p = dsc_mmsi(p, c->self); p = put_s(p, " "); put_s(p, dsc_mmsi_kind(c->self));
	r[2][0] = 0;
	if (c->distress) { p = put_s(r[2], "About "); p = dsc_mmsi(p, c->distress); }
	else if (c->addr) { p = put_s(r[2], "To "); p = dsc_mmsi(p, c->addr); p = put_s(p, " "); put_s(p, dsc_you(c) ? "YOU" : dsc_mmsi_kind(c->addr)); }
	else if (c->has_area) { p = put_s(r[2], "Area "); p = put_u(p, (uint32_t)(c->area_la < 0 ? -c->area_la : c->area_la), 2, '0'); p = put_s(p, c->area_la < 0 ? "S " : "N ");
		p = put_u(p, (uint32_t)(c->area_lo < 0 ? -c->area_lo : c->area_lo), 3, '0'); p = put_s(p, c->area_lo < 0 ? "W " : "E "); p = put_u(p, c->area_dla, 1, ' '); p = put_s(p, "x"); put_u(p, c->area_dlo, 1, ' '); }
	dsc_what(r[3], c, 1);
	if (c->has_pos) { p = put_coord(r[4], c->lat_e5, 0); *p++ = ' '; put_coord(p, c->lon_e5, 1); }
	else put_s(r[4], c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS ? "No position given" : "");
	r[5][0] = 0;
	if (c->utc >= 0) { p = put_s(r[5], "At "); p = put_u(p, (uint32_t)c->utc / 100, 2, '0'); *p++ = ':'; p = put_u(p, (uint32_t)c->utc % 100, 2, '0'); p = put_s(p, " UTC"); }
	if (c->sub && c->sub != 126) { p = put_s(r[5][0] ? r[5] + strlen(r[5]) : r[5], r[5][0] ? "  then " : "Then "); put_s(p, dsc_tc1_name(c->sub)); }
	r[6][0] = 0;
	if (c->has_pos) { p = put_s(r[6], "From here: "); if (gps.fix || gps.had_fix) dsc_where(p, c); else put_s(p, "no GPS fix"); }
	p = put_u(r[7], h->count, 1, ' '); p = put_s(p, h->count == 1 ? " time, " : " times, last "); dsc_age(p, h->last_s);
	p = put_s(r[8], c->eos == DSC_EOS_REQ ? "Acknowledgement requested" : c->eos == DSC_EOS_ACK ? "An acknowledgement" : "");
	if (c->errors) { p = put_s(p, r[8][0] ? "  " : ""); p = put_u(p, c->errors, 1, ' '); put_s(p, " fixed"); }
	const int Y = 52;
	gfx_item_t it[9] = { { &f_small, 18, Y + 6, col, r[0] }, { &f_tiny, 18, Y + 30, C_TEXT, r[1] }, { &f_tiny, 18, Y + 46, C_TEXT, r[2] },
		{ &f_small, 18, Y + 64, col, r[3] }, { &f_small, 18, Y + 88, C_TEXT, r[4] }, { &f_tiny, 18, Y + 112, C_DIM, r[5] },
		{ &f_small, 18, Y + 130, C_CYAN, r[6] }, { &f_tiny, 18, Y + 154, C_DIM, r[7] }, { &f_tiny, 18, Y + 170, C_DIM, r[8] } };
	gfx_text_round(6, Y, 208, 196, 14, C_CARD, C_BG, it, 9);
	gfx_fill(6 + 5, Y + 10, 3, 30, col);
	gfx_text_c(&f_tiny, SAFE_W / 2, 262, c->has_pos ? "OK: GO TO   Back: the list" : "Back: the list", C_DIM, C_BG);
	int ch = dsc_call_ch(c);
	if (ch) { char t[24], *q = put_s(t, "#: listen on ch "); put_u(q, (uint32_t)ch % 1000, 2, '0'); gfx_text_c(&f_tiny, SAFE_W / 2, 278, t, C_GREEN, C_BG); }
}
static void dsc_mmsi_draw(void)	// typing one of your MMSIs
{
	app_title(dsc_edit ? "MMSI 2" : "MMSI 1");
	char t[16];
	if (dsc_num_n) { char *p = t; for (int i = dsc_num_n - 1; i >= 0; i--) { uint32_t d = dsc_num; for (int k = 0; k < i; k++) d /= 10; *p++ = (char)('0' + d % 10); } *p = 0; }
	else put_s(t, "-");
	gfx_round(CARD_X, 70, CARD_W, 96, 14, C_CARD, C_BG);
	gfx_text(&f_tiny, 14, 76, dsc_edit ? "A SECOND MMSI (9 DIGITS)" : "YOUR MMSI (9 DIGITS)", C_DIM, C_CARD);
	gfx_text_c(&f_big, SAFE_W / 2, 104, t, C_TEXT, C_CARD);
	char cur[24], *p = put_s(cur, "Now: "); if (dsc_my(dsc_edit)) dsc_mmsi(p, dsc_my(dsc_edit)); else put_s(p, "none");
	gfx_text_c(&f_tiny, SAFE_W / 2, 186, cur, C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 246, "#: delete   *: none", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 262, dsc_edit ? "OK: save   Back: the list" : "OK: save, then MMSI 2", C_DIM, C_BG);
	gfx_text_c(&f_tiny, SAFE_W / 2, 278, "Calls to it: alert for you", C_DIM, C_BG);
}
static void dsc_draw(void) { if (dsc_view == -2) dsc_mmsi_draw(); else if (dsc_view >= 0 && dsc_view < ndsc) dsc_card_draw(); else { dsc_view = -1; dsc_list_draw(); } }
static void dsc_listen(int ch)	// to a working channel, listening (channel 70 left for the while)
{
	uint32_t hz = dsc_ch_hz(ch);
	if (!hz) return;
	radio_dsc(0); radio_vfo(hz); dsc_listen_ch = ch; dsc_lms = 0;
}
static void dsc_to70(void) { dsc_listen_ch = 0; radio_vfo(DSC_CH70_HZ); radio_dsc(1); }
static void dsc_open(void)
{
	if (!dsc_moved) { dsc_moved = 1; dsc_pv = radio_is_vfo(); dsc_pz = radio_zone(); dsc_pi = radio_index(); dsc_ph = rv.hz; }
	dsc_view = -1; dsc_listen_ch = 0; radio_force_fm(1); radio_vfo(DSC_CH70_HZ); radio_dsc(1); dsc_draw();
}
static void dsc_leave(void)
{
	radio_dsc(0);
	radio_force_fm(0);
	if (!dsc_moved) return;
	dsc_moved = 0;
	if (rf.hz != DSC_CH70_HZ && (!dsc_listen_ch || rf.hz != dsc_ch_hz(dsc_listen_ch))) { dsc_listen_ch = 0; return; }
	dsc_listen_ch = 0;
	if (dsc_pv) radio_vfo(dsc_ph); else radio_select(dsc_pz, dsc_pi);
}
static int dsc_back(void)
{
	if (dsc_view != -1) { dsc_view = -1; dsc_draw(); return 1; }
	if (dsc_listen_ch) { dsc_to70(); dsc_draw(); return 1; }	// from a working channel back to 70
	return 0;
}
static void dsc_key(int k)
{
	if (dsc_view == -2) {			// an MMSI typed
		if (k >= K_0 && k <= K_9) { if (dsc_num_n < 9) { dsc_num = dsc_num * 10 + (uint32_t)(k - K_0); dsc_num_n++; } dsc_draw(); return; }
		if (k == K_HASH) { dsc_num /= 10; if (dsc_num_n) dsc_num_n--; dsc_draw(); return; }
		if (k == K_STAR) { dsc_num = 0; dsc_num_n = 9; }
		else if (k != K_OK) return;
		if (dsc_num_n == 9) dsc_my_set(dsc_edit, dsc_num); else if (dsc_num_n) { toast("An MMSI has 9 digits"); return; }
		if (!dsc_edit) { dsc_edit = 1; dsc_num = 0; dsc_num_n = 0; } else dsc_view = -1;
		dsc_draw(); return;
	}
	if (dsc_view >= 0) {
		const dsc_call_t *c = &dsc_list[dsc_order[dsc_view]].c;
		if (k == K_OK && c->has_pos) { char nm[12]; dsc_mmsi(nm, dsc_ship(c)); nav_goto(2, nm, c->lat_e5, c->lon_e5); }
		if (k == K_HASH && dsc_call_ch(c)) { dsc_listen(dsc_call_ch(c)); dsc_view = -1; dsc_draw(); }
		return;
	}
	if (k == K_HASH) { dsc_edit = 0; dsc_num = 0; dsc_num_n = 0; dsc_view = -2; dsc_draw(); return; }
	if (k == K_STAR) { xbits_set(177, 0, 1, !DSC_AUTO); settings_dirty(); dsc_list_draw(); return; }
	if (k == K_DOWN && ndsc) { dsc_sel = (dsc_sel + 1) % ndsc; dsc_list_draw(); return; }
	if (k == K_UP && ndsc) { dsc_sel = (dsc_sel + ndsc - 1) % ndsc; dsc_list_draw(); return; }
	if (k == K_OK && ndsc) { dsc_view = dsc_sel; dsc_draw(); return; }
}
static void dsc_aprs(const dsc_call_t *c)	// a ship with a position: to the APRS list, its MMSI as the name
{
	if (!c->has_pos) return;
	char nm[12], t[40], *p; dsc_mmsi(nm, dsc_ship(c));
	p = put_s(t, "DSC "); p = put_s(p, dsc_title(c)); if (c->nature) { p = put_s(p, ": "); put_s(p, dsc_nature_name(c->nature)); }
	aprs_heard_at(nm, c->lat_e5, c->lon_e5, RXK_DSC, t, 's');
}
// every 100 ms, the app open or not: calls heard; a new one goes to the APRS list, an alarm to the alert window (ui.c)
static int dsc_tick(uint32_t ms)
{
	if ((dsc_ms += ms) >= 1000) { dsc_ms -= 1000; dsc_s++; dsc_tick_s(dsc_s); }
	int f = dsc_new();
	if (f >= 0) dsc_aprs(&dsc_list[f].c);
	if (f >= 0 && dsc_moved && DSC_AUTO && !dsc_listen_ch) {	// Auto channel: as a marine radio, to a call for you or a distress
		const dsc_call_t *c = &dsc_list[f].c;
		int ch = dsc_call_ch(c);
		if (ch && (dsc_you(c) || c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS)) dsc_listen(ch);
	}
	if (dsc_listen_ch) {			// back to 70 after 5 minutes without a signal
		if (rv.rx) dsc_lms = 0; else if ((dsc_lms += ms) >= 300000) { dsc_to70(); if (screen == S_APP && app_id == A_DSC && dsc_view == -1) dsc_list_draw(); }
	}
	if (screen == S_APP && app_id == A_DSC) {
		if (f >= 0 && dsc_view < 0) dsc_list_draw();
		else { static uint32_t t; if ((t += ms) >= 5000 && dsc_view < 0) { t = 0; dsc_list_draw(); } }	// the ages
	}
	return f;
}

void ui_demo_mmsi(int i, uint32_t v) { dsc_my_set(i, v); }	// (tests: sim.c)
uint32_t ui_demo_mmsi_get(int i) { return dsc_my(i); }
