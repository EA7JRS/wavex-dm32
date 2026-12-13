// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- The alert window, as the APRS LoRa+ ecosystem's (the app's AlertOverlay, the plotter's and the Display's): an
// emergency heard (an APRS station in emergency, a 406 MHz distress beacon) opens a window over whatever screen is up,
// with a header in the alert's colour, who it is, how far and which way, where, and when. It stays until a key: Back
// closes it, OK is GO TO (the compass) when it has a position, * opens its card (the APRS station, the beacon). Its
// chime comes again every 10 s for a minute. The same station or beacon closed opens no window again for 10 minutes;
// more than one wait in turn ("1 of 2"). Included by ui.c after the APRS and Distress beacon apps ----
#define NALERT 3
enum { AL_APRS, AL_406, AL_DSC, AL_AIS, AL_MSG, AL_CALL };	// (EA7JRS: AL_MSG a message received, AL_CALL a DMR private call to you, then missed: OE1PNN bugs 41, 42)
typedef struct {
	uint8_t kind, pos, col, quiet;		// (EA7JRS: col 1 orange, an urgency; 2 green, a DSC call for you; 3 cyan, a message; quiet: no chime)
	uint32_t id, seq;			// (EA7JRS: a DMR ID to call back; the inbox's count when the message came)
	uint16_t ch;				// (EA7JRS: DSC: the channel # listens on)
	char key[16], title[20], who[20], l1[36], l2[36], l3[36];
	int32_t la, lo;
	uint8_t hour, minute;
} alert_t;
static alert_t al_q[NALERT];
static int al_n, al_prev1;	// (al_prev1: the screen before, + 1; 0 none: zero-init, .data is full)
static uint32_t al_ms, al_chimes;
static struct { char key[16]; uint32_t s; } al_quiet[4];	// closed: not again for 10 minutes
static uint32_t al_s;		// seconds, for the quiet time

static color_t al_col(const alert_t *a) { return a->col == 1 ? C_ORANGE : a->col == 2 ? C_GREEN : a->col == 3 ? C_CYAN : C_RED; }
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
		{ &f_tiny, 18, 168, C_TEXT, a->l1 }, { &f_tiny, 18, 186, a->kind == AL_MSG ? C_TEXT : C_DIM, a->l2 }, { &f_tiny, 18, 204, a->kind == AL_MSG ? C_TEXT : C_DIM, a->l3 } };
	gfx_text_round(6, 96, 208, 128, 14, C_CARD, C_BG, it, 5);
	if (a->kind == AL_MSG || a->kind == AL_CALL) {	// (EA7JRS)
		gfx_text_c(&f_tiny, SAFE_W / 2, 240, a->kind == AL_MSG ? (a->id ? "OK: read it   #: call back" : "OK: read it") : a->id ? "#: call back   OK: messages" : "OK: messages", C_TEXT, C_BG);
		gfx_text_c(&f_tiny, SAFE_W / 2, 258, "Back: close", C_DIM, C_BG);
		return;
	}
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
		al_prev1 = screen + 1; screen = S_ALERT;
	}
	al_ms = 0; al_chimes = a->kind == AL_MSG || a->kind == AL_CALL ? (a->quiet ? 5 : 3) : 0;	// (EA7JRS: a message or call: twice more at most; silent: never)
	alert_draw();
	page_wake = 1;			// (EA7JRS: the screen lit, as for a page: main.c)
	if (!a->quiet) { chime(); chime(); }
}
static void alert_close(void);
static void alert_drop(const char *key)	// EA7JRS: one taken back (a call answered): out of the queue, the window closed if it was it
{
	for (int i = 0; i < al_n; i++) if (!strcmp(al_q[i].key, key)) {
		if (!i && screen == S_ALERT) { alert_close(); return; }
		for (int k = i + 1; k < al_n; k++) al_q[k - 1] = al_q[k];
		al_n--; return;
	}
}
static void alert_close(void)
{
	int i = 0; while (i < 4 && al_quiet[i].key[0] && strcmp(al_quiet[i].key, al_q[0].key)) i++;
	if (i == 4) { i = 0; for (int k = 1; k < 4; k++) if (al_quiet[k].s < al_quiet[i].s) i = k; }
	strcpy(al_quiet[i].key, al_q[0].key); al_quiet[i].s = al_s;
	for (int k = 1; k < al_n; k++) al_q[k - 1] = al_q[k];
	al_n--;
	if (al_n) { al_ms = 0; al_chimes = 0; alert_draw(); return; }
	screen = al_prev1 ? al_prev1 - 1 : S_HOME; al_prev1 = 0;
	ui_redraw();
}
static void alert_key(int k)
{
	const alert_t a = al_q[0];
	if (k == K_BACK || k == K_0) { alert_close(); return; }
	if (k == K_OK && a.pos) { alert_close(); nav_goto(2, a.who, a.la, a.lo); return; }
	if (a.kind == AL_MSG || a.kind == AL_CALL) {	// (EA7JRS)
		if (k == K_HASH && a.id) { alert_close(); screen = S_APP; cl_call_back(a.id); return; }
		if (k == K_OK) {
			alert_close(); screen = S_APP; open_app(A_INBOX);
			uint32_t at = inbox_seq - a.seq;	// (newer ones came in on top of it since)
			if (a.kind == AL_MSG && at < (uint32_t)ninbox) { inb_view = (int)at; }
			inbox_draw(1);
		}
		return;
	}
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

// ---- EA7JRS (OE1PNN bugs 41, 42): a message received, a DMR private call to you and, unanswered, a missed call.
// Settings > Display & sound > Msg window: DMR texts and calls (to start), everything in the inbox, or off; silent or
// with the chime. The window stays until a key, lights the screen, and is still there when the screen is woken ----
static int msgpop(int dmr)	// the window for this kind (a DMR text or call: dmr): 0 no, 1 with the chime, 2 silent
{
	int v = settings[SET_MSGPOP].v, all = v == 1 || v == 4;
	if (v == 2 || (!dmr && !all)) return 0;
	return v >= 3 ? 2 : 1;
}
static void al_caller(char *who, uint32_t id)	// "EA7XYZ  2141234", or the ID alone
{
	char c8[8], n16[16], *p = who;
	if (iddb_find(id, c8, n16)) { int n = 0; while (n < 7 && c8[n] && c8[n] != ' ') *p++ = c8[n++]; p = put_s(p, "  "); }
	put_u(p, id, 1, ' ');
}
static void alert_msg(const inbox_t *m)
{
	int w = msgpop(m->type == IN_DMR); if (!w) return;
	alert_t a; memset(&a, 0, sizeof a);
	a.kind = AL_MSG; a.col = 3; a.quiet = w == 2; a.seq = inbox_seq;
	char *p = put_s(a.key, "M"); put_u(p, inbox_seq, 1, ' ');	// (each its own: none kept quiet by the one before)
	p = put_s(a.title, inbox_type_name(m->type)); put_s(p, " MESSAGE");
	if (m->type == IN_DMR) { uint32_t id = 0; for (const char *q = m->from; *q >= '0' && *q <= '9'; q++) id = id * 10 + (uint32_t)(*q - '0'); a.id = id; al_caller(a.who, id); }
	else strncpy(a.who, m->from[0] ? m->from : "?", sizeof a.who - 1);
	char *l[3] = { a.l1, a.l2, a.l3 }; const char *q = m->text;	// word wrap for the tiny font, 3 lines
	for (int i = 0; i < 3 && *q; i++) {
		while (*q == ' ') q++;
		int n = (int)strlen(q), end = 0, brk = 0;	// as much as fits in 188 pixels, broken at a space
		while (end < n && end < 35) { memcpy(l[i], q, (size_t)end + 1); l[i][end + 1] = 0; if (gfx_text_w(&f_tiny, l[i]) > 188) break; if (q[end] == ' ') brk = end; end++; }
		if (end < n && brk > 0) end = brk;
		memcpy(l[i], q, (size_t)end); l[i][end] = 0; q += end;
	}
	while (*q == ' ') q++;
	if (*q) { size_t k = strlen(a.l3); if (k > 30) k = 30; strcpy(a.l3 + k, "..."); }
	alert_push(&a);
}
static void alert_call(uint32_t id, int missed, int count)
{
	int w = msgpop(1); if (!w) return;
	alert_t a; memset(&a, 0, sizeof a);
	a.kind = AL_CALL; a.col = missed ? 1 : 2; a.quiet = w == 2; a.id = id; a.seq = inbox_seq;
	char *p = put_s(a.key, missed ? "X" : "C"); put_u(p, id, 1, ' ');
	put_s(a.title, missed ? "MISSED CALL" : "PRIVATE CALL");
	al_caller(a.who, id);
	put_s(a.l1, missed ? "Private call to you, not answered" : "Private call to you");
	if (missed && count > 1) { p = put_u(a.l2, (uint32_t)count, 1, ' '); put_s(p, " missed calls (MESSAGES > Inbox)"); }
	alert_push(&a);
}
// a private call to your DMR ID: the window while it lasts; answered (you talk within 30 s of its end) it goes; if
// not, "Missed call", kept in the inbox with its time (the envelope and the count of unread on the status bar)
static void call_watch(uint32_t ms)
{
	static uint32_t pc_id, pc_end; static uint8_t pc_on, pc_tx;
	uint32_t me = radio_dmr_id();
	int priv = me && rv.mode == 1 && rv.rx && !rv.group && rv.tg == me && rv.src && rv.src != me;
	if (priv) {
		if (!pc_on || rv.src != pc_id) { pc_on = 1; pc_id = rv.src; pc_tx = 0; alert_call(pc_id, 0, 0); }
		pc_end = 0;
		return;
	}
	if (!pc_on) return;
	if (rv.tx) pc_tx = 1;
	char k[16], *p = put_s(k, "C"); put_u(p, pc_id, 1, ' ');
	if (pc_tx) { pc_on = 0; alert_drop(k); return; }	// answered
	if ((pc_end += ms) < 30000) return;
	pc_on = 0; alert_drop(k);
	char id[12]; put_u(id, pc_id, 1, ' ');
	inbox_add(IN_CALL, id, "Missed private call");
	int n = 0; for (int i = 0; i < ninbox; i++) n += inbox[i].type == IN_CALL && inbox[i].unread;
	alert_call(pc_id, 1, n);
}
static void msg_watch(void)	// a new message in the inbox: its window
{
	static uint32_t seen; static uint8_t started;
	if (!started) { started = 1; seen = inbox_seq; return; }
	if (inbox_seq == seen) return;
	seen = inbox_seq;
	if (ninbox && inbox[0].type != IN_CALL) alert_msg(&inbox[0]);
}
