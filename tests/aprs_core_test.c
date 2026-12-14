// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32 APRS on the PC: what the radio does with what it hears (aprs.c), with the radio around it stubbed out:
// the digipeater, acks, messages and their retries, queries, the SmartBeaconing clock.
#include <stdio.h>
#include <string.h>
#include "../src/aprs.h"
#include "../src/ui.h"
#include "../src/rf.h"
#include "../src/gps.h"
#include "../src/settings.h"

// ---- the radio, stubbed: frames "sent" are kept as TNC2 text ----
radio_view_t rv; rf_status_t rf; saved_t saved;	// (gps and gps_good: the real gps.c)
static char sent[16][200]; static int nsent, busy, beacons, sent_fec[16];
static uint32_t aprs_hz = 144800000;
uint32_t radio_aprs_hz(void) { return aprs_hz; }
int radio_aprs_rx_busy(void) { return 0; }
int radio_aprs_raw(const uint8_t *f, int n)
{
	if (busy) return 0;
	if (nsent < 16) { sent_fec[nsent] = aprs_tx_fec(); ax25_to_tnc2(f, n, sent[nsent++], 200); }
	return 1;
}
static int khere, kraw;
int radio_kiss_here(void) { return khere; }
int radio_kiss_raw(const uint8_t *f, int n) { kraw++; return radio_aprs_raw(f, n); }
const char *radio_beacon(void) { beacons++; aprs_beacon_now(); return "Beacon sent"; }
void port_kiss_ax25(const uint8_t *f, int n) { (void)f; (void)n; }
void c7_tone(uint32_t hz) { (void)hz; }
void c7_tone_freq(uint32_t hz) { (void)hz; }
uint32_t board_ticks(void) { return 0; }
void wd_feed(void) {}
#include "../src/flash.h"
uint8_t fl_a[4096], fl_b[4096]; static int fl_init;
static uint8_t *fl(uint32_t a) { if (!fl_init) { memset(fl_a, 0xFF, 4096); memset(fl_b, 0xFF, 4096); fl_init = 1; } return a == FLASH_APMSG ? fl_a : a == FLASH_APMSG2 ? fl_b : 0; }
int flash_read(uint32_t a, void *b, uint32_t n) { uint8_t *p = fl(a); if (p) memcpy(b, p, n); else memset(b, 0xFF, n); return 1; }
int flash_save(uint32_t a, const void *b, uint32_t n) { uint8_t *p = fl(a); if (p) { memset(p, 0xFF, 4096); memcpy(p, b, n); } return 1; }

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static void run(int ms) { for (int t = 0; t < ms; t += 10) aprs_tick(10); }
static int find(const char *s) { for (int i = 0; i < nsent; i++) if (strstr(sent[i], s)) return 1; return 0; }

int main(void)
{
	strcpy(saved.call, "EA7JRS"); saved.ssid = 9;
	rf.hz = aprs_hz; rv.hour = 12; rv.minute = 30;
	aprs_init();
	aprs_set_path(0);

	// the digipeater: off by default; fill-in WIDE1-1 when on (traced), each frame once
	aprs_inject("EA7AAA-7>APRS,WIDE1-1,WIDE2-1:!3630.00N/00600.00W>hi", RXK_AX25);
	run(3000);
	CHECK(nsent == 0, "digipeated with the digipeater off: %s", sent[0]);
	aprs_cfg.digi = 1;
	aprs_inject("EA7AAA-7>APRS,WIDE1-1,WIDE2-1:!3630.00N/00600.00W>hello", RXK_AX25);
	run(3000);
	CHECK(nsent == 1 && !strcmp(sent[0], "EA7AAA-7>APRS,EA7JRS-9,WIDE1*,WIDE2-1:!3630.00N/00600.00W>hello"), "fill-in: %s", sent[0]);
	aprs_inject("EA7AAA-7>APRS,EA7URC-3,WIDE1*,WIDE2-1:!3630.00N/00600.00W>hello", RXK_AX25);
	run(3000);
	CHECK(nsent == 1, "a copy repeated twice: %s", sent[1]);
	aprs_inject("EA7BBB>APRS,EA7URC-3*,WIDE2-1:!3630.00N/00600.00W>x", RXK_AX25);
	run(3000);
	CHECK(nsent == 1, "WIDE2-1 is for full digipeaters: %s", sent[1]);
	aprs_inject("EA7BBB>APRS,EA7JRS-9,WIDE2-1:>via me", RXK_AX25);
	run(3000);
	CHECK(nsent == 2 && !strcmp(sent[1], "EA7BBB>APRS,EA7JRS-9*,WIDE2-1:>via me"), "own call: %s", sent[1]);
	aprs_cfg.digi = 0;

	// a message to you: kept, acknowledged (every copy), shown once
	nsent = 0;
	aprs_inject("EA7CCC-5>APDR16,WIDE1-1::EA7JRS-9 :Hola Manuel{AB}", RXK_FX25);
	run(3000);
	CHECK(aprs_nmsgs == 1 && aprs_msgs[0].state == MS_GOT && !strcmp(aprs_msgs[0].text, "Hola Manuel") && aprs_msg_new() == 1, "message kept");
	CHECK(find("EA7JRS-9>APZWVX,WIDE1-1,WIDE2-1::EA7CCC-5 :ackAB"), "ack: %s", sent[0]);
	aprs_inject("EA7CCC-5>APDR16,WIDE1-1::EA7JRS-9 :Hola Manuel{AB}", RXK_AX25);
	run(3000);
	CHECK(aprs_nmsgs == 1 && nsent == 2, "the copy: acked again (%d), not kept twice (%d)", nsent, aprs_nmsgs);
	aprs_inject("EA7CCC-5>APDR16::EA7JRS-1 :not for me{1", RXK_AX25);
	run(3000);
	CHECK(aprs_nmsgs == 1 && nsent == 2, "someone else's message");

	// your message: sent, again after 30 s, stops on the ack; another one acknowledged by a reply-ack
	nsent = 0;
	CHECK(aprs_msg_send("ea7ccc-5", "Que tal"), "queued");
	run(2000);
	CHECK(nsent == 1 && strstr(sent[0], "::EA7CCC-5 :Que tal{"), "sent: %s", sent[0]);
	char id[6]; strcpy(id, aprs_msgs[aprs_nmsgs - 1].id);
	run(31000);
	CHECK(nsent == 2, "the second try: %d", nsent);
	char ack[80]; sprintf(ack, "EA7CCC-5>APDR16::EA7JRS-9 :ack%s", id);
	aprs_inject(ack, RXK_AX25);
	run(70000);
	CHECK(aprs_msgs[aprs_nmsgs - 1].state == MS_ACKED && nsent == 2, "acknowledged, no more tries (%d)", nsent);
	aprs_msg_send("EA7CCC-5", "Otra");
	run(2000);
	strcpy(id, aprs_msgs[aprs_nmsgs - 1].id);
	sprintf(ack, "EA7CCC-5>APDR16::EA7JRS-9 :Bien{CD}%s", id);
	aprs_inject(ack, RXK_AX25);
	run(2000);
	CHECK(aprs_msgs[aprs_nmsgs - 2].state == MS_ACKED, "reply-ack: %d", aprs_msgs[aprs_nmsgs - 2].state);
	// no ack at all: five tries, then "not delivered"
	nsent = 0;
	aprs_msg_send("EA7DDD", "Hello?");
	run(30000 + 60000 + 120000 + 300000 + 5000);
	CHECK(nsent == 5 && aprs_msgs[aprs_nmsgs - 1].state == MS_SENDING, "five sends in 30 s, 1, 2, 5 min: %d", nsent);
	run(900000);
	CHECK(nsent == 5 && aprs_msgs[aprs_nmsgs - 1].state == MS_FAILED, "15 min more, then not delivered: %d %d", nsent, aprs_msgs[aprs_nmsgs - 1].state);
	// (EA7JRS) to a group: once, no number, no ack asked
	nsent = 0; aprs_msg_send("ALL", "Net at 20z"); run(60000);
	CHECK(nsent == 1 && aprs_msgs[aprs_nmsgs - 1].state == MS_GROUP && !aprs_msgs[aprs_nmsgs - 1].id[0], "to ALL: once, %d", nsent);
	CHECK(aprs_group_addr("BLN1") && aprs_group_addr("BLN4WX   ") && aprs_group_addr("QST") && aprs_group_addr("CQ") && !aprs_group_addr("CQ1ABC") && !aprs_group_addr("EA7JRS"), "group addressees");
	// a busy channel: it waits
	nsent = 0; busy = 1;
	aprs_msg_send("EA7DDD", "Wait");
	run(5000);
	CHECK(nsent == 0, "busy");
	busy = 0; run(3000);
	CHECK(nsent == 1, "after the channel clears: %d", nsent);

	// queries: not answered until turned on in Setup (1.3), then each kind
	nsent = 0; beacons = 0; gps.fix = 1;
	aprs_inject("EA7EEE>APRS::EA7JRS-9 :?APRSP", RXK_AX25);
	aprs_inject("EA7EEE>APRS:?APRS?", RXK_AX25);
	run(70000);
	CHECK(!find("::EA7EEE") && beacons == 0, "queries off: no answer and no beacon (%d beacons)", beacons);	// (the message above is still being tried)
	nsent = 0;
	gps.fix = 0; aprs_cfg.queries = 1;
	aprs_inject("EA7EEE>APRS::EA7JRS-9 :?APRSD", RXK_AX25);
	run(3000);
	CHECK(find("::EA7EEE   :Directs=") && find("EA7CCC-5"), "?APRSD: %s", sent[0]);
	aprs_inject("EA7EEE>APRS,EA7URC-3*::EA7JRS-9 :?APRST", RXK_AX25);
	run(3000);
	CHECK(find(":EA7EEE>APRS,EA7URC-3*"), "?APRST: %s", nsent > 1 ? sent[1] : "");
	gps.fix = 1;
	aprs_inject("EA7EEE>APRS::EA7JRS-9 :?APRSP", RXK_AX25);
	run(12000);
	CHECK(beacons == 1, "?APRSP: a beacon (%d)", beacons);
	aprs_inject("EA7EEE>APRS::EA7JRS-9 :?APRSS", RXK_AX25);
	run(3000);
	CHECK(find(":>WaveX DM-32 APRS"), "?APRSS: the status");

	// your own beacon heard through a digipeater
	aprs_inject("EA7JRS-9>APZWVX,EA7URC-3*,WIDE2-1:=3630.00N/00600.00W>x", RXK_AX25);
	CHECK(!strcmp(aprs_digi_by, "EA7URC-3"), "digi by '%s'", aprs_digi_by);
	// stations: objects, emergencies
	aprs_inject("EA7FFF>APRS:;EOC      *101830z3631.00N/00601.00Wo Ops", RXK_AX25);
	aprs_inject("EA7GGG>T2SP0W:`c0ol!O[/>", RXK_IL2P);
	int obj = 0, kinds = 0;
	for (int i = 0; i < nstations; i++) { if (!strcmp(stations[i].call, "EOC") && stations[i].flags & ST_OBJ) obj = 1; if (!strcmp(stations[i].call, "EA7GGG") && stations[i].kind == RXK_IL2P) kinds = 1; }
	CHECK(obj && kinds, "object %d, IL2P kind %d", obj, kinds);

	// an emergency: said once, again only after a report without it
	char ec[10];
	aprs_emerg_new(ec);
	aprs_inject("EA7HHH-9>APRS:!3632.00N/00602.00W>EMERGENCY accident", RXK_AX25);
	CHECK(aprs_emerg_new(ec) && !strcmp(ec, "EA7HHH-9"), "emergency alert");
	aprs_inject("EA7HHH-9>APRS:!3632.00N/00602.00W>EMERGENCY accident 2", RXK_AX25);
	CHECK(!aprs_emerg_new(ec), "the same emergency again: no new alert");
	aprs_inject("EA7HHH-9>APRS:!3632.00N/00602.00W>all fine", RXK_AX25);
	aprs_inject("EA7HHH-9>T2SP0W:`c0ol!O[/>", RXK_AX25);
	CHECK(!aprs_emerg_new(ec), "Mic-E off duty is no emergency");
	aprs_inject("EA7HHH-9>363200:`c0ol!O[/>", RXK_AX25);
	CHECK(aprs_emerg_new(ec), "Mic-E Emergency after it was over: a new alert");
	aprs_inject("EA7III>APRS:!3632.00N/00602.00W_090/010g015t068h55b10132", RXK_AX25);
	aprs_inject("EA7KKK>APRS:!3632.00N/00602.00W#PHG5132 digi", RXK_AX25);
	{ int w = 0, r = 0; for (int i = 0; i < nstations; i++) { if (!strcmp(stations[i].call, "EA7III") && stations[i].wx_dir == 90 && stations[i].wx_wind == 16) w = 1; if (!strcmp(stations[i].call, "EA7KKK") && stations[i].phg_km == 13) r = 1; }
	  CHECK(w && r, "wind %d, PHG range %d", w, r); }

	// SmartBeaconing: standing still, nothing for 30 min after the first; at 100 km/h every 90 s; a 90 degree turn at once
	beacons = 0; saved.beacon = 5; aprs_cfg.sb = 0; gps.fix = 1; gps.speed_kmh10 = 0;
	run(5000);
	CHECK(beacons == 1, "the first fix: a beacon (%d)", beacons);
	run(600000);
	CHECK(beacons == 1, "standing still: no more (%d)", beacons);
	gps.speed_kmh10 = 1000; gps.course10 = 900;
	run(1300000);
	int b0 = beacons;
	run(91000);
	CHECK(beacons - b0 == 1, "100 km/h: one every 90 s (%d)", beacons - b0);
	run(20000); b0 = beacons;
	gps.course10 = 1800;
	run(1000);
	CHECK(beacons - b0 == 1, "a turn: at once (%d)", beacons - b0);
	saved.beacon = 0;

	// messages are kept: what was saved comes back, and one still waiting for its ack comes back as not delivered
	{
		extern uint8_t fl_a[4096], fl_b[4096];
		aprs_msg_send("EA7ZZZ", "keep me");
		int n0 = aprs_nmsgs;
		run(20000);
		CHECK(fl_a[0] != 0xFF || fl_b[0] != 0xFF, "messages written to flash");
		aprs_init();
		CHECK(aprs_nmsgs == n0 && !strcmp(aprs_msgs[n0 - 1].text, "keep me") && aprs_msgs[n0 - 1].state == MS_FAILED, "messages read back: %d of %d, state %d", aprs_nmsgs, n0, aprs_msgs[n0 - 1].state);
		aprs_cfg.digi = 0; aprs_set_path(0);
	}
	// your own emergency: Mic-E Emergency beacons every minute, whatever the beacon setting
	nsent = 0; beacons = 0; saved.beacon = 0; gps.fix = 1; gps.lat_e5 = 3650000; gps.lon_e5 = -600000; gps.speed_kmh10 = 0;
	aprs_emergency(1);
	run(125000);
	CHECK(beacons == 3 && aprs_emergency_on(), "emergency beacons: %d in 2 min", beacons);
	{ aprs_pkt_t q; uint8_t fr[200]; int fn = aprs_beacon_frame(fr, sizeof fr);
	  CHECK(fn && aprs_parse(fr, fn, &q) && q.type == AP_MICE && q.mice == MICE_EMERG && q.emergency && !strcmp(q.text, "EMERGENCY") && q.lat > 3649900 && q.lat < 3650100, "the emergency frame: type %d status %d '%s'", q.type, q.mice, q.text); }
	aprs_emergency(0); 
	{ int b1 = beacons; run(130000); CHECK(beacons == b1, "stopped: no more (%d)", beacons - b1); }


	// by satellite: on 145.825 MHz the path is ARISS, whatever the path chosen; back on 144.800 it is the chosen one
	aprs_hz = 145825000; nsent = 0;
	CHECK(aprs_msg_send("EA7CCC-5", "via the ISS"), "queued for the satellite");
	run(2000);
	CHECK(nsent >= 1 && strstr(sent[0], ",ARISS,WIDE2-1:") && !strstr(sent[0], "WIDE1"), "by satellite: %s", sent[0]);
	aprs_set_path(4); nsent = 0;
	CHECK(aprs_msg_send("EA7CCC-5", "no path"), "queued"); run(2000);
	CHECK(nsent >= 1 && strstr(sent[0], ",ARISS,WIDE2-1:"), "by satellite with the path set to None: %s", sent[0]);
	aprs_hz = 144800000; aprs_set_path(0); nsent = 0;
	CHECK(aprs_msg_send("EA7CCC-5", "on the ground"), "queued"); run(2000);
	CHECK(nsent >= 1 && strstr(sent[0], "WIDE1-1,WIDE2-1:") && !strstr(sent[0], "ARISS"), "on the ground: %s", sent[0]);

	// the time from two stations' stamps, only when the GPS has given none
	gps.time_src = GPS_TIME_NONE; gps.tod_ok = 0; gps.have_time = 0;
	aprs_inject("EA7AAA-9>APRS:@110923z3631.80N/00617.00W>one", 0);
	CHECK(!gps.tod_ok, "one stamp is not enough");
	aprs_inject("EA7BBB-7>APRS:/092415h3632.10N/00616.50W[two", 0);
	CHECK(gps.tod_ok && !gps.have_time && gps.time_src == GPS_TIME_APRS && gps.hour == 9 && gps.minute == 24 && gps.second == 15, "the time from APRS: %02d:%02d:%02d src %d", gps.hour, gps.minute, gps.second, gps.time_src);
	gps.time_src = GPS_TIME_GPS; gps.hour = 12;
	aprs_inject("EA7CCC-9>APRS:@110930z3631.80N/00617.00W>three", 0); aprs_inject("EA7DDD-9>APRS:@110930z3631.90N/00617.00W>four", 0);
	CHECK(gps.hour == 12 && gps.time_src == GPS_TIME_GPS, "not over the GPS's time");
	gps.time_src = GPS_TIME_NONE; gps.tod_ok = 0;
	aprs_inject("EA7EEE-9>APRS:@110930z3631.80N/00617.00W>five", 0); aprs_inject("EA7FFF-9>APRS:@111530z3631.90N/00617.00W>six", 0);
	CHECK(!gps.tod_ok, "two stamps that do not agree");
	aprs_inject("EA7GGG-9>APRS:/110930/3631.80N/00617.00W>local", 0); aprs_inject("EA7HHH-9>APRS:/110930/3631.70N/00617.00W>local", 0);
	CHECK(!gps.tod_ok, "local-time stamps are not taken");
	// the group watch: IN when heard, OUT after the time set, and not before that time has passed since power on
	strcpy(saved.call, "EA7JRS"); saved.ssid = 9; gps.fix = 1; gps.lat_e5 = 3653000; gps.lon_e5 = -629000;
	memset(aprs_cfg.team, 0, sizeof aprs_cfg.team); aprs_cfg.team_out = 1; aprs_cfg.team_km = 0; aprs_cfg.team_poll = 0;	// OUT after 5 min
	CHECK(aprs_team_toggle("EA7TTA-9") == 1 && aprs_team_toggle("EA7TTB") == 2 && aprs_team_slot("EA7TTB-7") == 1 && aprs_team_slot("EA7TTBX") < 0, "members; one with any SSID");
	char ev[10];
	aprs_inject("EA7TTA-9>APRS:!3632.00N/00617.00W>hello", 0);
	for (int i = 0; i < 20; i++) aprs_tick(100);
	CHECK(aprs_team_event(ev) == TEAM_IN && !strcmp(ev, "EA7TTA-9") && aprs_team[0].state == TEAM_IN, "a member comes in range");
	CHECK(aprs_team[1].state != TEAM_IN && !aprs_team_event(ev), "the other, never heard: no alert");
	for (int i = 0; i < 301; i++) aprs_tick(1000);
	CHECK(aprs_team_event(ev) == TEAM_OUT && !strcmp(ev, "EA7TTA-9") && aprs_team[0].state == TEAM_OUT, "out of range after 5 min");
	CHECK(aprs_team[1].state == TEAM_OUT && !aprs_team_event(ev), "never heard: OUT, with no alert");
	aprs_inject("EA7TTB-7>APRS:!3632.00N/00617.00W>hi", 0);
	for (int i = 0; i < 20; i++) aprs_tick(100);
	CHECK(aprs_team_event(ev) == TEAM_IN && !strcmp(ev, "EA7TTB"), "the one with any SSID, in");
	// too far counts as OUT
	aprs_cfg.team_km = 1;		// 5 km
	aprs_inject("EA7TTB-7>APRS:!3700.00N/00617.00W>far", 0);
	for (int i = 0; i < 20; i++) aprs_tick(100);
	CHECK(aprs_team_event(ev) == TEAM_OUT && aprs_team[1].state == TEAM_OUT, "heard, but 50 km away with 5 km set");
	aprs_cfg.team_km = 0;
	// ping: answered only with Answer queries on (as ?APRS?: nobody else makes the radio transmit until chosen)
	aprs_cfg.queries = 0; nsent = 0;
	aprs_inject("EA7TTA-9>APRS::EA7JRS-9 :ping{7", 0);
	for (int i = 0; i < 100; i++) aprs_tick(100);
	{ int pong = 0; for (int i = 0; i < nsent; i++) if (strstr(sent[i], "pong")) pong = 1; CHECK(!pong, "ping not answered with Answer queries off"); }
	aprs_cfg.queries = 1; nsent = 0;
	aprs_inject("EA7TTA-9>APRS::EA7JRS-9 :ping{8", 0);
	for (int i = 0; i < 100 && !strstr(sent[nsent ? nsent - 1 : 0], "pong"); i++) aprs_tick(100);
	{ int pong = 0; for (int i = 0; i < nsent; i++) if (strstr(sent[i], ":EA7TTA-9 :pong, 73!")) pong = 1; CHECK(pong, "ping answered with pong (%d frames)", nsent); }
	aprs_cfg.queries = 0;
	// EAI by message: only from a member, only with the code
	aprs_cfg.eai = 1; strcpy(aprs_cfg.eai_code, "MAYDAY7"); aprs_cfg.eai_min = 3;	// 5 min
	aprs_emergency(0);
	aprs_inject("EA7ZZZ-1>APRS::EA7JRS-9 :EAI MAYDAY7", 0);
	CHECK(!aprs_emergency_on(), "EAI from a stranger: nothing");
	aprs_inject("EA7TTA-9>APRS::EA7JRS-9 :EAI WRONG", 0);
	CHECK(!aprs_emergency_on(), "EAI with a wrong code: nothing");
	nsent = 0;
	aprs_inject("EA7TTA-9>APRS::EA7JRS-9 :eai mayday7", 0);
	CHECK(aprs_emergency_on() && aprs_emergency_left_s() == 300 && !strcmp(aprs_eai_by, "EA7TTA-9"), "EAI starts the emergency for 5 min: %d %us", aprs_emergency_on(), (unsigned)aprs_emergency_left_s());
	for (int i = 0; i < 100; i++) aprs_tick(100);
	{ int on = 0; for (int i = 0; i < nsent; i++) if (strstr(sent[i], ":EA7TTA-9 :EAI ON 5min")) on = 1; CHECK(on, "answered EAI ON 5min"); }
	aprs_inject("EA7TTA-9>APRS::EA7JRS-9 :EAI STOP MAYDAY7", 0);
	CHECK(!aprs_emergency_on(), "EAI STOP ends it");
	aprs_emergency_for(1, "");
	for (int i = 0; i < 61; i++) aprs_tick(1000);
	CHECK(!aprs_emergency_on(), "a timed emergency ends by itself");
	aprs_cfg.eai = 0;
	aprs_inject("EA7TTA-9>APRS::EA7JRS-9 :EAI MAYDAY7{9", 0);
	CHECK(!aprs_emergency_on(), "EAI off in Setup: nothing");
	// EA7JRS: KISS from the computer: queued while the channel is busy, out once it is clear, none lost; the parameters;
	// the KISS port picks the FEC. Only the KISS frames are counted (our own messages may still be retrying)
	{
		uint8_t f[100]; int n; aprs_cfg.digi = 0;
		for (int i = 0; i < aprs_nmsgs; i++) aprs_msgs[i].state = MS_FAILED;	// (our earlier messages: no more retries here)
		run(3000); nsent = 0;
		rf.open = 1;					// someone is talking on the APRS frequency
		n = ax25_from_tnc2("EA7KIS-1>APRS,WIDE1-1:>one", f, sizeof f); aprs_kiss_in(0x00, f, n);
		n = ax25_from_tnc2("EA7KIS-1>APRS,WIDE1-1:>two", f, sizeof f); aprs_kiss_in(0x00, f, n);
		run(5000);
		CHECK(nsent == 0 && aprs_kiss_waiting() == 2, "busy channel: both wait (sent %d, waiting %d)", nsent, aprs_kiss_waiting());
		rf.open = 0;
		run(8000);
		CHECK(nsent == 2 && find(">one") && find(">two") && aprs_kiss_waiting() == 0, "clear: both out (%d)", nsent);
		// P = 0 waits slot after slot (a chance of 1 in 256); full duplex sends at once, busy or not
		aprs_kiss_in(0x02, (const uint8_t *)"\x00", 1); nsent = 0;
		n = ax25_from_tnc2("EA7KIS-1>APRS:>three", f, sizeof f); aprs_kiss_in(0x00, f, n);
		run(1500);
		CHECK(nsent == 0, "P = 0: still waiting after 1.5 s");
		aprs_kiss_in(0x05, (const uint8_t *)"\x01", 1); rf.open = 1;
		run(1000);
		CHECK(nsent == 1 && find(">three"), "full duplex: out at once though busy");
		aprs_kiss_in(0x05, (const uint8_t *)"\x00", 1); aprs_kiss_in(0x02, (const uint8_t *)"\xff", 1); rf.open = 0; run(3000);
		// the KISS port: 1 AX.25, 2 FX.25, 3 IL2P, 0 the APRS app's
		aprs_cfg.fec = FEC_FX25_32; nsent = 0;
		n = ax25_from_tnc2("EA7KIS-1>APRS:>p0", f, sizeof f); aprs_kiss_in(0x00, f, n);
		n = ax25_from_tnc2("EA7KIS-1>APRS:>p1", f, sizeof f); aprs_kiss_in(0x10, f, n);
		n = ax25_from_tnc2("EA7KIS-1>APRS:>p2", f, sizeof f); aprs_kiss_in(0x20, f, n);
		n = ax25_from_tnc2("EA7KIS-1>APRS:>p3", f, sizeof f); aprs_kiss_in(0x30, f, n);
		run(12000);
		CHECK(nsent == 4 && sent_fec[0] == FEC_FX25_32 && sent_fec[1] == FEC_AX25 && sent_fec[2] == FEC_FX25_16 && sent_fec[3] == FEC_IL2P,
		      "KISS ports and FEC: %d sent, %d %d %d %d", nsent, sent_fec[0], sent_fec[1], sent_fec[2], sent_fec[3]);
		CHECK(aprs_tx_fec() == FEC_FX25_32, "after them, the APRS app's FEC again");
		aprs_cfg.fec = FEC_AX25;
		// the queue holds 800 bytes; past that a frame is dropped and counted; one waiting over 30 s goes too
		rf.open = 1; uint32_t d0 = aprs_kiss_drops;
		for (int i = 0; i < 12; i++) { n = ax25_from_tnc2("EA7KIS-1>APRS,WIDE1-1,WIDE2-1:>a longer status text to fill the queue", f, sizeof f); aprs_kiss_in(0x00, f, n); }
		CHECK(aprs_kiss_drops > d0 && aprs_kiss_waiting() >= 5, "full queue: %d waiting, %u dropped", aprs_kiss_waiting(), aprs_kiss_drops - d0);
		int w = aprs_kiss_waiting(); run(31000);
		CHECK(aprs_kiss_waiting() == w - 1, "the oldest dropped after 30 s (%d -> %d)", w, aprs_kiss_waiting());
		rf.open = 0; run(60000);
		CHECK(aprs_kiss_waiting() == 0, "all out once clear");
		// a parameter frame and the return byte are not sent
		nsent = 0; aprs_kiss_in(0x01, (const uint8_t *)"\x1e", 1); aprs_kiss_in(0xFF, 0, 0); run(2000);
		CHECK(nsent == 0, "parameters are not sent");
		// KISS on this channel (Winlink): the channel's own carrier holds the frames, they go out there (radio_kiss_raw);
		// AX.25 connected-mode frames too, down to the 15 bytes of an S or U frame (SABM, UA, RR, DISC)
		khere = 1; kraw = 0; nsent = 0; rf.open = 1;
		uint8_t sabm[15];
		{ static const char *dst = "EA7RMS", *src = "EA7JRS"; memset(sabm, ' ' << 1, 14);
		  for (int i = 0; dst[i]; i++) sabm[i] = (uint8_t)(dst[i] << 1);
		  for (int i = 0; src[i]; i++) sabm[7 + i] = (uint8_t)(src[i] << 1);
		  sabm[6] = 0xE0 | (10 << 1); sabm[13] = 0x61 | (1 << 1); sabm[14] = 0x3F; }
		aprs_kiss_in(0x00, sabm, 15);
		n = ax25_from_tnc2("EA7JRS-1>EA7RMS-10:I-frame payload", f, sizeof f); f[14] = 0x00; f[15] = 0xF0; aprs_kiss_in(0x00, f, n);
		run(3000);
		CHECK(aprs_kiss_waiting() == 2 && kraw == 0, "this channel busy: the SABM and the I frame wait (%d waiting)", aprs_kiss_waiting());
		rf.open = 0; run(5000);
		CHECK(kraw == 2 && aprs_kiss_waiting() == 0, "this channel clear: both out on it (%d)", kraw);
		khere = 0;
	}
	// EA7JRS: the FT5DE's APRS menu: ambiguity, no speed/course, a typed position, your own path, message groups
	{
		aprs_pkt_t q; uint8_t fr[200]; int fn;
		gps.fix = 1; gps.lat_e5 = 3653000; gps.lon_e5 = -617000; gps.speed_kmh10 = 300; gps.hdg_conf = 2; gps.hdg10 = 900;
		aprs_cfg.fmt = FMT_PLAIN; aprs_cfg.dao = 1; aprs_cfg.amb = 2; aprs_cfg.no_spdcse = 1;
		fn = aprs_beacon_frame(fr, sizeof fr);
		CHECK(fn && aprs_parse(fr, fn, &q) && q.amb == 2 && q.speed < 0, "ambiguity 2, no speed: amb %d speed %d", q.amb, q.speed);
		{ char t[200]; int k = 0; for (int i = 16; i < fn && k < 60; i++) t[k++] = (char)fr[i]; t[k] = 0;
		  CHECK(strstr(t, "3631.  N") && strstr(t, "00610.  W") && !strstr(t, "!W"), "blanked digits, no DAO: %s", t); }
		aprs_cfg.fmt = FMT_MICE; fn = aprs_beacon_frame(fr, sizeof fr);
		CHECK(fn && aprs_parse(fr, fn, &q) && q.amb == 2, "Mic-E ambiguity 2: %d", q.amb);
		aprs_cfg.fmt = FMT_PLAIN; aprs_cfg.amb = 0; aprs_cfg.no_spdcse = 0;
		aprs_cfg.pos[3][0] = 4071280; aprs_cfg.pos[3][1] = -7400600; aprs_cfg.pos_src = 4;	// P3
		gps.fix = 0;
		fn = aprs_beacon_frame(fr, sizeof fr);
		CHECK(aprs_has_pos() && fn && aprs_parse(fr, fn, &q) && q.lat > 4071200 && q.lat < 4071400 && q.lon < -7400500 && q.lon > -7400700, "typed position P3 with no GPS: %ld %ld", (long)q.lat, (long)q.lon);
		aprs_cfg.pos_src = 0; gps.fix = 1;
		strcpy(aprs_cfg.path[1], "WIDE1-1,WIDE2-2"); aprs_set_path(6); nsent = 0;
		CHECK(aprs_msg_send("EA7CCC-5", "own path"), "queued"); run(2000);
		CHECK(nsent >= 1 && strstr(sent[0], "APZWVX,WIDE1-1,WIDE2-2:"), "your own path: %s", sent[0]);
		aprs_set_path(0);
		int n0 = aprs_nmsgs;
		strcpy(aprs_cfg.grp[3], "REMER");
		aprs_inject("EA7BBB-9>APRS::REMER    :ejercicio a las 10", 0);
		(void)n0;
#define LASTM (aprs_msgs[aprs_nmsgs - 1])
		CHECK(LASTM.state == MS_BULLETIN && !strcmp(LASTM.text, "ejercicio a las 10"), "a message to your group G4 is shown: %s", LASTM.text);
		aprs_inject("EA7BBB-9>APRS::OTROGRP  :no es tuyo", 0);
		CHECK(!strcmp(LASTM.text, "ejercicio a las 10"), "another group: not shown (%s)", LASTM.text);
		aprs_cfg.grp[0][0] = 0;	// ALL off
		aprs_inject("EA7BBB-9>APRS::ALL      :para todos", 0);
		CHECK(!strcmp(LASTM.text, "ejercicio a las 10"), "ALL taken off the groups: not shown (%s)", LASTM.text);
		strcpy(aprs_cfg.grp[0], "ALL");
		CHECK(aprs_msg_send("REMER", "a mi grupo") && !aprs_msgs[aprs_nmsgs - 1].id[0], "to your group: no message number");
	}
	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}
