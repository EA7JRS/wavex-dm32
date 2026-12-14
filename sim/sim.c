// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 simulator: the firmware's screens on a PC. Usage: sim "key key ..." out.rgb565
// Keys: 0-9 * # ok back up down p1 p2 sk1 sk2. Writes the 240 x 320 panel as RGB565, little endian.
#include "../src/ais.h"
#include "../src/aprs.h"
#include "../src/pcread.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/gfx.h"
#include "../src/ui.h"
#include "../src/dmr.h"
#include "../src/inbox.h"
#include "../src/gps.h"
#include "../src/tonefind.h"
#include "../src/fmath.h"
#include "../src/analog.h"
#include "../src/same.h"
#include "../src/radio.h"
#include "../src/chans.h"
#include "../src/settings.h"
#include "../src/p25.h"
#include "../src/ysf.h"
#include "../src/rf.h"
void gps_power(int on) { (void)on; }
void gps_poll(void) {}

static color_t fb[LCD_H][LCD_W];
static int wx, wy, ww, wh, cx, cy;

void disp_init(void) { memset(fb, 0, sizeof fb); }
void disp_window(int x, int y, int w, int h) { wx = x; wy = y; ww = w; wh = h; cx = x; cy = y; }
// Tests (SIM_FLICKER, issue #74): a pixel that a redraw sets to a colour it had neither before nor after (a clear
// before the text) is one the real panel shows blinking
static color_t fl_before[LCD_H][LCD_W], fl_first[LCD_H][LCD_W];
static uint8_t fl_n[LCD_H][LCD_W];
static int fl_on; static long fl_px, fl_ticks;
static void fl_begin(void) { if (fl_on) { memcpy(fl_before, fb, sizeof fb); memset(fl_n, 0, sizeof fl_n); } }
static void fl_end(void)
{
	if (!fl_on) return;
	long n = 0; int x0 = LCD_W, y0 = LCD_H, x1 = -1, y1 = -1;
	for (int y = 0; y < LCD_H; y++) for (int x = 0; x < LCD_W; x++)
		if (fl_n[y][x] > 1 && fl_first[y][x] != fl_before[y][x] && fl_first[y][x] != fb[y][x]) {
			n++; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
		}
	if (n) { fl_px += n; fl_ticks++; if (fl_on > 1) printf("flicker at x %d-%d y %d-%d: %ld\n", x0 - SAFE_X, x1 - SAFE_X, y0 - SAFE_Y, y1 - SAFE_Y, n); }
}
static void put(color_t c)
{
	if (cx >= 0 && cx < LCD_W && cy >= 0 && cy < LCD_H) {
		if (fl_on) { if (!fl_n[cy][cx]) fl_first[cy][cx] = c; if (fl_n[cy][cx] < 2 && (fl_n[cy][cx] == 0 || c != fl_first[cy][cx])) fl_n[cy][cx]++; }
		fb[cy][cx] = c;
	}
	if (++cx >= wx + ww) { cx = wx; cy++; }
}
void disp_color(color_t c, uint32_t n) { c = gfx_out(c); while (n--) put(c); }
void disp_push(const color_t *px, uint32_t n) { while (n--) put(gfx_out(*px++)); }

static int key_of(const char *s)
{
	static const char *names[K_COUNT] = { "", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "#",
		"ok", "back", "up", "down", "p1", "p2", "sk1", "sk2", "ptt" };
	for (int k = 1; k < K_COUNT; k++) if (!strcmp(s, names[k])) return k;
	return 0;
}

int main(int argc, char **argv)
{
	disp_init();
	settings_load();
#ifndef WASM
	fl_on = getenv("SIM_FLICKER") ? atoi(getenv("SIM_FLICKER")) : 0;
	if (getenv("SIM_POKE")) {	// tests: saved bytes before the first screen, "v0=0,x254=1,x230=3,f=1"
		char pk[512]; strncpy(pk, getenv("SIM_POKE"), sizeof pk - 1); pk[sizeof pk - 1] = 0;
		for (char *t = strtok(pk, ","); t; t = strtok(0, ",")) {
			int i = atoi(t + 1); char *e = strchr(t, '='); if (!e) continue;
			if (t[0] == 'v' && i >= 0 && i < 24) saved.v[i] = (uint8_t)atoi(e + 1);
			if (t[0] == 'x' && i >= 0 && i < 255) saved.x[i] = (uint8_t)atoi(e + 1);
			if (t[0] == 'f') saved.vfo = (uint8_t)atoi(e + 1);
			if (t[0] == 'd') saved.dmr_id = (uint32_t)atol(e + 1);	// EA7JRS: d=3136001, the DMR ID (PTT keys up on DMR)		// f=1: the radio starts on the VFO (with the offset and tone poked)
			if (t[0] == 'm' && i >= 0 && i < NMEM) {	// a memory: m3=146520000
				mem_t *m = &saved.mem[i]; memset(m, 0, sizeof *m); sprintf(m->name, "M%d", i); m->rx = m->tx = (uint32_t)atol(e + 1); m->wide = 1; m->used = 1;
			}
		}
	}
#endif
#ifndef WASM
	if (getenv("SIM_TGN")) {	// tests: talk group names, "1:91=My world,2:100=Dispatch" (kind:number=name)
		extern unsigned char *sim_ch_mem(void); int sim_ch_hit(uint32_t, uint32_t);
		static struct { uint32_t key; char name[13]; } e[64]; int n = 0;
		char tg[1024]; strncpy(tg, getenv("SIM_TGN"), sizeof tg - 1); tg[sizeof tg - 1] = 0;
		for (char *t = strtok(tg, ","); t && n < 64; t = strtok(0, ",")) {
			char *c = strchr(t, ':'), *q = strchr(t, '='); if (!c || !q) continue;
			e[n].key = (uint32_t)atoi(t) << 24 | (uint32_t)atol(c + 1); strncpy(e[n].name, q + 1, 12); n++;
		}
		for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (e[j].key < e[i].key) { __typeof__(e[0]) x = e[i]; e[i] = e[j]; e[j] = x; }
		sim_ch_hit(0xF80000u, 1);
		unsigned char *m = sim_ch_mem() + 46 * 4096;
		memcpy(m, "WXTN", 4); m[4] = (unsigned char)n; m[5] = 0; m[6] = 16; m[7] = 0; memset(m + 8, 0, 8);
		for (int i = 0; i < n; i++) { unsigned char *r = m + 16 + 16 * i; r[0] = (unsigned char)e[i].key; r[1] = (unsigned char)(e[i].key >> 8); r[2] = (unsigned char)(e[i].key >> 16); r[3] = (unsigned char)(e[i].key >> 24); memset(r + 4, 0, 12); memcpy(r + 4, e[i].name, strlen(e[i].name)); }
	}
#endif
	ui_init();
	radio_init();
	ui_redraw();
	{ const char *radio_boot_note(void); void ui_toast(const char *); const char *n = radio_boot_note(); if (n) ui_toast(n); }
#ifdef WAVEX_NORPT
	{ int n = radio_boot_clean();	// a personal build kept clean: its one-time clean-up ran (radio.c)
	  if (n >= 0) {
		static char t[64] = "Repeaters and offsets removed\n";
		char *q = t + 30, d[6]; int k = 0;
		do { d[k++] = (char)('0' + n % 10); n /= 10; } while (n && k < 5);
		while (k) *q++ = d[--k];
		for (const char *w = " channels taken out"; *w;) *q++ = *w++;
		*q = 0;
		void ui_toast(const char *); ui_clean_start(); ui_redraw(); ui_toast(t);
	  } }
#endif
	if (argc > 1) {
		char *buf = strdup(argv[1]);	// (a script of any length: 1023 characters were all that ran before)
		for (char *t = strtok(buf, " "); t; t = strtok(0, " ")) {
			if (!strcmp(t, "gps") || !strcmp(t, "gps2d")) {	// a fix in New York, ten satellites
				// APRS+: four constellations, GSA with the satellites of the fix (gps2d: a poor 2D fix)
				int d2 = !strcmp(t, "gps2d");
				const char *n[] = {
					d2 ? "$GNGGA,083015.00,4042.7680,N,07400.3600,W,1,03,6.8,,M,,,,*00" : "$GNGGA,083015.00,4042.7680,N,07400.3600,W,1,11,0.9,184.0,M,,,,*00",
					d2 ? "$GNGSA,A,2,02,13,18,,,,,,,,,,9.9,6.8,1.0,1*00" : "$GNGSA,A,3,02,05,07,13,18,24,,,,,,,1.5,0.9,1.2,1*00",
					d2 ? "$GNGSA,A,2,,,,,,,,,,,,,9.9,6.8,1.0,3*00" : "$GNGSA,A,3,04,11,19,,,,,,,,,,1.5,0.9,1.2,3*00",
					d2 ? "$GNGSA,A,2,,,,,,,,,,,,,9.9,6.8,1.0,4*00" : "$GNGSA,A,3,21,27,,,,,,,,,,,1.5,0.9,1.2,4*00",
					"$GPGSV,2,1,08,02,65,045,42,05,40,120,38,07,22,200,31,09,12,300,18*00",
					"$GPGSV,2,2,08,13,70,250,44,18,55,160,40,24,35,010,33,29,15,270,*00",
					"$GLGSV,1,1,03,68,48,310,29,77,25,085,21,83,09,190,*00",
					"$GAGSV,1,1,04,04,58,205,39,11,33,060,35,19,27,335,30,36,06,140,14*00",
					"$BDGSV,1,1,03,21,44,275,36,27,19,115,27,30,07,020,*00",
					"$GNRMC,083015.00,A,4042.7680,N,07400.3600,W,0.0,0.0,061226,,,A*00" };
				for (unsigned i = 0; i < sizeof n / sizeof n[0]; i++) {	// checksums filled in here
					char line[128]; strcpy(line, n[i]);
					unsigned char x = 0; char *p = line + 1; while (*p != '*') x ^= (unsigned char)*p++;
					sprintf(p, "*%02X\r\n", x);
					for (char *q = line; *q; q++) gps_byte(*q);
				}
				rv.battery = 84; rv.battery_mv = 8120;
				ui_tick(1000); ui_redraw(); continue;
			}
			if (!strcmp(t, "gpsmove")) {	// APRS+: under way, 12.4 knots on 228
				const char *l = "$GNRMC,083016.00,A,4042.7680,N,07400.3600,W,12.4,228.0,061226,,,A*00"; char b[100]; unsigned char x = 0; for (const char *q = l + 1; *q != '*'; q++) x ^= (unsigned char)*q;
				sprintf(b, "%.*s*%02X\r\n", (int)(strchr(l, '*') - l), l, x); for (char *q = b; *q; q++) gps_byte(*q);
				ui_tick(1000); ui_redraw(); continue;
			}
			if (!strncmp(t, "gpslost:", 8)) {	// APRS+: the fix lost so many seconds ago
				const char *l = "$GNRMC,083016.00,V,,,,,,,061226,,,N*6E\r\n"; for (const char *q = l; *q; q++) gps_byte(*q);
				gps_tick((uint32_t)atoi(t + 8) * 1000u); ui_tick(1000); ui_redraw(); continue;
			}
			if (!strncmp(t, "tone:", 5) || !strncmp(t, "dcs:", 4)) {	// what the Tone app would hear: tone:885 (0.1 Hz), dcs:023
				static int16_t b[256]; int c = t[0] == 't'; double hz = atoi(t + 5) / 10.0; uint32_t w = tonefind_dcs_word((uint16_t)strtol(t + 4, 0, 8));
				for (int i = 0; i < 8000 * 5 / 2; i++) {
					b[i & 255] = (int16_t)(c ? 1200 * m_sin(6.283185307 * hz * i / 8000.0) + rand() % 4000 - 2000 : ((w >> ((int)(i * 134.4 / 8000.0) % 23) & 1) ? 1200 : -1200) + rand() % 800 - 400);
					if ((i & 255) == 255) tonefind_samples(b, 256);
				}
				ui_tick(300); ui_redraw(); continue;
			}
			if (!strcmp(t, "aprstime")) {	// two stations with a UTC time stamp: the clock takes it when the GPS gave none
				void aprs_inject(const char *, int);
				aprs_inject("EA7AAA-9>APRS:@110923z3631.80N/00617.00W>one", 0); aprs_inject("EA7BBB-7>APRS:/092315h3632.10N/00616.50W[two", 0);
				for (int ms = 0; ms < 2000; ms += 10) { gps_tick(10); radio_tick(10); ui_tick(10); }
				ui_redraw(); continue;
			}
			if (!strncmp(t, "run:", 4)) { gps_tick((uint32_t)atoi(t + 4) * 1000u); ui_tick(1000); ui_redraw(); continue; }	// so many seconds pass (the clock runs by itself)
			if (!strcmp(t, "vfodcs")) { radio_vfo(146520000); radio_set_tone(0x8000 | 023); radio_set_rtone(0x8000 | 023); ui_redraw(); continue; }	// the VFO with DCS 023, for ARTS
			if (!strncmp(t, "utc:", 4) && strlen(t) == 16) {	// utc:YYMMDDhhmmss, the clock set (satellites)
				int v[6]; for (int i = 0; i < 6; i++) v[i] = (t[4 + 2 * i] - '0') * 10 + t[5 + 2 * i] - '0';
				gps_set_time(GPS_TIME_GPS, 2000 + v[0], v[1], v[2], v[3], v[4], v[5]); ui_tick(1000); ui_redraw(); continue;
			}
			if (!strncmp(t, "ticks:", 6)) { for (int n = atoi(t + 6); n > 0; n--) ui_tick(1); ui_tick(1000); ui_redraw(); continue; }	// so many turns of the main loop (the pass search)
			if (!strncmp(t, "vfo:", 4)) { radio_vfo((uint32_t)atol(t + 4)); ui_redraw(); continue; }	// tests: the VFO on a frequency, Hz
			if (!strncmp(t, "heard:", 6)) { extern an_heard_t an_heard; strncpy(an_heard.cw, t + 6, sizeof an_heard.cw - 1); for (char *q = an_heard.cw; *q; q++) if (*q == '_') *q = ' '; an_heard.seq++; ui_tick(400); ui_redraw(); continue; }	// tests: what the Morse decoder heard (_ for a space)
			if (!strncmp(t, "same:", 5)) {	// tests: a SAME header heard three times on NOAA WX1 (_ for a space)
				static char h[260]; static int16_t au[8000 * 6]; strncpy(h, t + 5, sizeof h - 1); for (char *q = h; *q; q++) if (*q == '_') *q = ' ';
				radio_select(0, 4); for (int ms = 0; ms < 300; ms += 10) { radio_tick(10); ui_tick(10); }
				for (int c = 0; c < 3; c++) { int n = same_modulate(h, 8000, au, 8000 * 5); for (int i = n; i < n + 8000; i++) au[i] = 0; same_samples(au, n + 8000); }
				for (int ms = 0; ms < 500; ms += 10) { radio_tick(10); ui_tick(10); }
				ui_redraw(); continue;
			}
			if (!strcmp(t, "logo")) { void boot_logo(void); void boot_jingle(int, int); boot_logo(); boot_jingle(0, 1); continue; }
			if (!strncmp(t, "sig:", 4)) { void sim_sig(char k); sim_sig(t[4]); continue; }
			if (!strncmp(t, "open:", 5)) { void ui_demo_open(int); ui_demo_open(atoi(t + 5)); continue; }	// an app by its tile
			if (!strcmp(t, "mycall")) { strcpy(saved.call, "N0CALL"); saved.ssid = 9; continue; }	// APRS+: a callsign for the APRS demo
			if (!strcmp(t, "aprsdemo")) {	// APRS+: APRS stations, a message and an object, as if heard
				void aprs_inject(const char *tnc2, int kind);
				static const char *const demo[] = {
					"EA7URC-3>APMI06,WIDE2-1:!4045.12NS07357.80W#PHG5130 Digipeater W3",
					"K2ABC-9>APDR16,EA7URC-3*,WIDE2-1:=4048.30N/07402.10W>210/045/A=000312 APRSdroid",
					"W2XYZ-7>T2SP0W,WIDE1-1:`c0ol!O[/>Monitoring 145.500=",
					"N2WX>APRS:!4038.50N/07410.20W_220/004g010t068r000p000P000h55b10132WX station",
					"K2ABC-9>APDR16,WIDE1-1::N0CALL-9 :Hello from APRSdroid, are you around?{12",
					"N2OEM>APDW17,WIDE2-1:;EOC      *101830z4041.00N/07359.00Wo Emergency Ops Center",
					"KD2FX-5>APZWVX,WIDE1-1:=4044.00N/07355.00W[FX.25 test",
				};
				for (unsigned i = 0; i < sizeof demo / sizeof demo[0]; i++) { aprs_inject(demo[i], i == 6 ? 1 : i == 3 ? 2 : 0); for (int ms = 0; ms < 200; ms += 10) { radio_tick(10); ui_tick(10); } }
				continue;
			}
			if (!strcmp(t, "aprsenv") && getenv("SIM_APRS")) {	// pictures: your own APRS lines, SIM_APRS="line|line|..."
				void aprs_inject(const char *tnc2, int kind);
				static char ev[2048]; strncpy(ev, getenv("SIM_APRS"), sizeof ev - 1);
				for (char *l = ev, *e; l && *l; l = e) {
					e = strchr(l, '|'); if (e) *e++ = 0;
					aprs_inject(l, 0); for (int ms = 0; ms < 200; ms += 10) { radio_tick(10); ui_tick(10); }
				}
				continue;
			}
			if (!strncmp(t, "dmrpos:", 7)) { extern uint32_t dmr_pos_seq, dmr_pos_last; dmr_pos_last = (uint32_t)atol(t + 7); dmr_pos_seq++; for (int ms = 0; ms < 200; ms += 10) radio_tick(10); ui_tick(400); ui_redraw(); continue; }	// EA7JRS: a DMR position report from this ID (sim_hw: 3187654 near New York)
			if (!strncmp(t, "m17gps:", 7)) {	// EA7JRS: an M17 radio's GNSS META heard: m17gps:CALL,lat,lon,type[,text]
				char cl[12] = { 0 }, tx[40] = { 0 }; double la = 0, lo = 0; int ty = 2; sscanf(t + 7, "%11[^,],%lf,%lf,%d,%39[^\n]", cl, &la, &lo, &ty, tx);
				aprs_heard_m17(cl, (int32_t)(la * 1e5), (int32_t)(lo * 1e5), ty, ty == 1 ? 90 : -1, ty == 1 ? 50 : -1, 120, tx); ui_tick(400); ui_redraw(); continue;
			}
			if (!strncmp(t, "c4fm:", 5)) {	// EA7JRS: a Yaesu radio's GPS heard in C4FM: c4fm:CALL,lat,lon (degrees)
				char cl[12] = { 0 }; double la = 0, lo = 0; sscanf(t + 5, "%11[^,],%lf,%lf", cl, &la, &lo);
				void aprs_heard_c4fm(const char *, int32_t, int32_t, const char *); aprs_heard_c4fm(cl, (int32_t)(la * 1e5), (int32_t)(lo * 1e5), "FT5D"); ui_tick(400); ui_redraw(); continue;
			}
			if (!strcmp(t, "aprsemerg")) { void aprs_inject(const char *, int); aprs_inject("EA7SOS-9>APZWVX:=4046.00N/07358.00W>EMERGENCY accident", 0); for (int ms = 0; ms < 300; ms += 10) { radio_tick(10); ui_tick(10); } continue; }
			if (!strcmp(t, "banner")) { void ui_demo_banner(void); ui_demo_banner(); continue; }
			if (!strcmp(t, "holdback")) { ui_key_raw(K_BACK); for (int ms = 0; ms < 1600; ms += 10) ui_tick(10); ui_key_raw(0); continue; }
			if (!strncmp(t, "hold:", 5)) {	// a key held for 0.9 s, then let go: hold:sk1
				int hk = key_of(t + 5);
				ui_key_raw(hk); ui_key(hk);
				for (int ms = 0; ms < 900; ms += 10) { radio_tick(10); ui_tick(10); }
				ui_key_raw(0);
				for (int ms = 0; ms < 100; ms += 10) { radio_tick(10); ui_tick(10); }
				continue;
			}
			if (!strncmp(t, "tap:", 4)) {	// a short press and release (the keys that act on release): tap:*
				int tk = key_of(t + 4);
				ui_key_raw(tk); ui_key(tk);
				for (int ms = 0; ms < 100; ms += 10) { radio_tick(10); ui_tick(10); }
				ui_key_raw(0);
				for (int ms = 0; ms < 100; ms += 10) { radio_tick(10); ui_tick(10); }
				continue;
			}
			if (!strncmp(t, "vfomode:", 8)) { radio_set_dmr(atoi(t + 8), 1, 1, 0); ui_redraw(); continue; }	// 1.5: tests: the VFO's mode (3 P25)
			if (!strncmp(t, "p25enc:", 7)) { extern p25_state_t p25; p25.alg = (uint8_t)atoi(t + 7); p25.es_ok++; continue; }	// 1.5: tests: the call's encryption sync heard (128 clear)
			if (!strcmp(t, "txst")) { printf("%d|", rv.tx); continue; }	// 1.5: tests: transmitting (1) or not
			if (!strncmp(t, "vox:", 4)) {	// 1.5: tests: the mic level VOX reads (ADC channel 1), vox:<level>:<ms>, 10 ms ticks
				extern int sim_mic_adc; sim_mic_adc = atoi(t + 4); const char *c = strchr(t + 4, ':');
				for (int ms = c ? atoi(c + 1) : 0; ms > 0; ms -= 10) { radio_tick(10); ui_tick(10); }
				continue;
			}
			if (!strcmp(t, "route")) { extern int sim_route; printf("%d|", sim_route); continue; }	// 1.5: tests: the decoders' route (1) or the mic's (0)
			if (!strcmp(t, "phyoff")) { extern int sim_phy_off_asks; printf("%d|", sim_phy_off_asks); sim_phy_off_asks = 0; continue; }	// 1.5: phy_busy() asked with it off
			if (!strcmp(t, "hz")) { printf("%u%s|", (unsigned)rv.hz, rv.scan ? "s" : ""); continue; }	// 1.5: tests: the frequency the radio is on (s: scanning)
			if (!strncmp(t, "p25call:", 8)) {	// tests: a P25 group call heard on this talk group
				extern p25_state_t p25; p25.lc_ok = 1; p25.group = 1; p25.tg = (uint16_t)atoi(t + 8); p25.src = 1234567; p25.nac = 0x293; p25.active = 1;
				rv.rx = 1; ui_redraw(); for (int ms = 0; ms < 300; ms += 10) ui_tick(10);
				continue;
			}
			if (!strncmp(t, "theme:", 6)) { void ui_demo_theme(int); ui_demo_theme(atoi(t + 6)); continue; }	// pictures: a theme by its number
			if (!strncmp(t, "ssdvair:", 8)) {	// APRS+ (EA7JRS): SSDV packets (a file of 256-byte ones) sent as the APRS LoRa+
				// tracker sends them in FSK (preamble, 2D D4, the packet without its 0x55; 4800 Bd, ramps of about a bit),
				// as the discriminator's 8 kHz audio into the receiver, the app taking them as they come
				void sim_ssdv_air(const char *f); sim_ssdv_air(t + 8); continue;
			}
			if (!strncmp(t, "zone:", 5)) { radio_select(atoi(t + 5), 0); ui_redraw(); continue; }	// EA7JRS: tests: a zone, its first channel
			if (!strncmp(t, "gpsat:", 6)) {	// EA7JRS: a fix at lat,lon (degrees): gpsat:36.53,-6.29
				double la = atof(t + 6), lo = atof(strchr(t, ',') ? strchr(t, ',') + 1 : "0"); char g[120], b[130]; unsigned char x = 0;
				double ala = la < 0 ? -la : la, alo = lo < 0 ? -lo : lo;
				sprintf(g, "GNRMC,083016.00,A,%02d%07.4f,%c,%03d%07.4f,%c,0.0,0.0,061226,,,A", (int)ala, (ala - (int)ala) * 60, la < 0 ? 'S' : 'N', (int)alo, (alo - (int)alo) * 60, lo < 0 ? 'W' : 'E');
				for (char *q = g; *q; q++) x ^= (unsigned char)*q;
				sprintf(b, "$%s*%02X\r\n", g, x); for (char *q = b; *q; q++) gps_byte(*q);
				x = 0; sprintf(g, "GNGGA,083016.00,%02d%07.4f,%c,%03d%07.4f,%c,1,10,0.9,20.0,M,,,,", (int)ala, (ala - (int)ala) * 60, la < 0 ? 'S' : 'N', (int)alo, (alo - (int)alo) * 60, lo < 0 ? 'W' : 'E');
				for (char *q = g; *q; q++) x ^= (unsigned char)*q;
				sprintf(b, "$%s*%02X\r\n", g, x); for (char *q = b; *q; q++) gps_byte(*q);
				ui_tick(1000); radio_tick(10); ui_redraw(); continue;
			}
			if (!strncmp(t, "gpswalk:", 8) || !strncmp(t, "gpsstill:", 9)) {	// EA7JRS: so many seconds walking NE at 4.3 km/h (the module's course wandering) or standing still near New York, a fix a second
				static double la = 40.7128, lo = -74.006; static unsigned rs = 7; int walk = t[3] == 'w', n = atoi(strchr(t, ':') + 1);
				for (int i = 0; i < n; i++) {
					if (walk) { la += 0.0000076; lo += 0.0000100; }
					rs = rs * 1103515245u + 12345u; double nla = la + ((int)(rs >> 16) % 5 - 2) * 0.000005; rs = rs * 1103515245u + 12345u; double nlo = lo + ((int)(rs >> 16) % 5 - 2) * 0.000005;
					int crs = walk ? (45 + (int)(rs >> 20) % 121 - 60 + 360) % 360 : 0;
					double ala = nla, alo = -nlo; char g[120], b[130]; unsigned char x = 0;
					sprintf(g, "GNRMC,083016.00,A,%02d%07.4f,N,%03d%07.4f,W,%.1f,%d.0,061226,,,A", (int)ala, (ala - (int)ala) * 60, (int)alo, (alo - (int)alo) * 60, walk ? 2.3 : 0.0, crs);
					for (char *q = g; *q; q++) x ^= (unsigned char)*q;
					sprintf(b, "$%s*%02X\r\n", g, x); for (char *q = b; *q; q++) gps_byte(*q);
					x = 0; sprintf(g, "GNGGA,083016.00,%02d%07.4f,N,%03d%07.4f,W,1,10,1.2,20.0,M,,,,", (int)ala, (ala - (int)ala) * 60, (int)alo, (alo - (int)alo) * 60);
					for (char *q = g; *q; q++) x ^= (unsigned char)*q;
					sprintf(b, "$%s*%02X\r\n", g, x); for (char *q = b; *q; q++) gps_byte(*q);
					gps_tick(1000);
				}
				ui_tick(1000); ui_redraw(); continue;
			}
			if (!strncmp(t, "tz:", 3)) { void ui_demo_tz(int); ui_demo_tz(atoi(t + 3)); continue; }	// pictures: a time zone by its number (6 Eastern)
			if (!strcmp(t, "crash")) { void ui_crash_screen(uint32_t, uint32_t); ui_crash_screen(2, 0x0301ABCDu); continue; }	// what a crash shows
			if (!strcmp(t, "quiet")) { void sim_stations(int n); sim_stations(0); continue; }	// tests: nothing on the air
			if (!strncmp(t, "scankey:", 8)) { extern int sim_scan_from, sim_scan_n; sim_scan_n = 0; sim_scan_from = atoi(t + 8); continue; }	// 1.5 (sim_hw.c)
			if (!strncmp(t, "pcnote:", 7)) {	// pictures: what the PC is doing over the cable (1.3.1), pcnote:w12 r5 s f c
				void ui_pc_note(const char *, uint32_t, uint32_t, int); char k = t[7]; uint32_t v = (uint32_t)atoi(t + 8);
				if (k == 'w') ui_pc_note("writing channels", v, 47, 0); else if (k == 'r') ui_pc_note("reading channels", v, 48, 0);
				else if (k == 'f') ui_pc_note("Channels written", 0, 0, 1); else if (k == 'c') ui_pc_note("Settings saved\nTurn the radio off and on", 0, 0, 1);
				else ui_pc_note("writing settings", 0, 0, 0);
				continue;
			}
			if (!strcmp(t, "dstartx")) { extern char sim_dstar_ur[9], sim_dstar_rpt1[9]; printf("%s|%s|", sim_dstar_rpt1, sim_dstar_ur); continue; }
			if (!strcmp(t, "gwtx")) { extern char sim_m17_dst[10]; extern uint32_t sim_gw_dst; extern int sim_gw_grp; printf("%s|%u%s|", sim_m17_dst, sim_gw_dst, sim_gw_grp ? "" : "p"); continue; }	// tests: the last M17 / TG destination	// tests: the last D-STAR header sent (EA7JRS)
			if (!strcmp(t, "offs")) { int ui_demo_offs(void); printf("%d|", ui_demo_offs()); continue; }	// tests: the Offset row, as its index
			if (!strcmp(t, "pagedemo")) {	// pictures: made-up FLEX pages in the Pager list (not real traffic)
				void pager_add(uint32_t, uint8_t, uint8_t, uint8_t, const char *);
				pager_add(1234567, 3, 0, 16, "A1 Brandweer Voorbeeldstraat 12 Teststad 12345");
				pager_add(1234568, 3, 0, 16, "Ambulance 17-999 Testlaan 5 Teststad, rit 12345");
				pager_add(1234569, 3, 0, 16, "P 2 Brandmelding Testweg 80 Teststad (voorbeeldbericht, niet echt): rookmelder in kantoorpand, geen slachtoffers bekend, bevestigd door de meldkamer");
				pager_add(1234570, 3, 0, 16, "Test bericht 4");
				for (int ms = 0; ms < 600; ms += 10) { radio_tick(10); ui_tick(10); }
				ui_redraw(); continue;
			}
			if (!strcmp(t, "who")) { printf("%s|", rv.name); continue; }	// tests: the channel the radio is on
			if (!strcmp(t, "lock")) { int ui_key_locked(void); printf("%d|", ui_key_locked()); continue; }	// tests: the keys locked
			if (!strcmp(t, "tg")) { printf("%u/%u|", (unsigned)rv.tg, (unsigned)rv.ts); continue; }	// EA7JRS: tests: the talk group and slot in use
			if (!strncmp(t, "st:", 3)) {	// EA7JRS: tests: a signal on the air, st:<slot 0-11>,<Hz>,<dBm> (slots past the last are added)
				void sim_station(int, uint32_t, int); void sim_stations(int); static int nst_used;
				int i = atoi(t + 3); const char *c1 = strchr(t, ','); const char *c2 = c1 ? strchr(c1 + 1, ',') : 0;
				if (c1 && c2) { sim_station(i, (uint32_t)atol(c1 + 1), atoi(c2 + 1)); if (i + 1 > nst_used) nst_used = i + 1; sim_stations(nst_used); }
				continue;
			}
			if (!strcmp(t, "PTT")) { ui_ptt(1); continue; }
			if (!strncmp(t, "inbox:", 6)) {	// EA7JRS: tests: a message into the inbox, inbox:<type>,<from>,<text> (_ for a space)
				char f[16] = { 0 }, x[64] = { 0 }; const char *c1 = strchr(t + 6, ','); const char *c2 = c1 ? strchr(c1 + 1, ',') : 0;
				if (c1 && c2) { int n = (int)(c2 - c1 - 1); if (n > 15) n = 15; memcpy(f, c1 + 1, (size_t)n); strncpy(x, c2 + 1, 63); for (char *q = x; *q; q++) if (*q == '_') *q = ' ';
					void inbox_add(int, const char *, const char *); inbox_add(atoi(t + 6), f, x); }
				continue;
			}
			if (!strncmp(t, "dmrcall:", 8)) {	// EA7JRS: tests: a DMR call heard (or ended), dmrcall:<src>,<dst>,<group>,<active>
				unsigned long v[4] = { 0 }; const char *q = t + 8; for (int k = 0; k < 4 && q; k++) { v[k] = strtoul(q, 0, 10); q = strchr(q, ','); if (q) q++; }
				dmr_call.src = (uint32_t)v[0]; dmr_call.dst = (uint32_t)v[1]; dmr_call.group = (uint8_t)v[2]; dmr_call.active = (uint8_t)v[3]; dmr_call.seq++;
				continue;
			}
			if (!strcmp(t, "scr")) { const char *ui_demo_screen(void); void inbox_read(int); printf("%s|", ui_demo_screen()); continue; }	// EA7JRS: tests: what is on the screen
			if (!strcmp(t, "inb")) { printf("%d %s %s %s|", ninbox, ninbox ? inbox_type_name(inbox[0].type) : "-", ninbox ? inbox[0].from : "-", ninbox ? inbox[0].text : "-"); continue; }	// EA7JRS: tests: the inbox's newest
			if (!strcmp(t, "rvab")) { printf("%d %s %u %d t%u sq%d / %s %u %d t%u|", rv.dual, rv.name, (unsigned)rv.hz, rv.mode, (unsigned)radio_tx_tone(), rv.sq, rv.b_name, (unsigned)rv.b_hz, rv.b_mode, (unsigned)rv.b_tone); continue; }	// EA7JRS: tests: dual watch and the two sides
			if (!strncmp(t, "ysfch:", 6)) {	// EA7JRS (bug 46): a YSF channel "name,Hz,talk group (DG-ID)" in a zone of your own, selected
				char nm[16] = ""; unsigned hz = 0, tg = 0; sscanf(t + 6, "%15[^,],%u,%u", nm, &hz, &tg);
				int z = chans_zones() ? 0 : chans_new_zone("YSF");
				chan_t c; memset(&c, 0, sizeof c); strncpy(c.name, nm, 14); c.rx = c.tx = hz; c.digital = 6; c.wide = 1; c.tg = tg; c.cc = 1; c.ts = 1; c.group = 1;
				chans_add(z, -1, &c); radio_select(3 + z, chans_zone_len(z) - 1); continue;
			}
			if (!strncmp(t, "sel:", 4)) { int z = 0, i = 0; sscanf(t + 4, "%d,%d", &z, &i); radio_select(3 + z, i); continue; }
			if (!strncmp(t, "xs:", 3)) { int i = 0, v = 0; sscanf(t + 3, "%d,%d", &i, &v); if (i >= 0 && i < (int)sizeof saved.x) saved.x[i] = (uint8_t)v; continue; }	// a byte of saved.x (tests)
			if (!strncmp(t, "dgtype:", 7)) { radio_dgid_typed(atoi(t + 7)); continue; }
			if (!strcmp(t, "dgid")) { int f, d = radio_dgid_sent(&f); printf("%d %d %d|", d, f, radio_dgid_cmd()); continue; }
			if (!strcmp(t, "rfhz")) { printf("%u %d %d|", (unsigned)rf.hz, rv.mode, rv.tx); continue; }	// EA7JRS: tests: what the receiver is tuned to, the mode, transmitting
			if (!strcmp(t, "PTTUP")) { ui_ptt(0); continue; }
			if (!strncmp(t, "t:", 2)) {	// let time pass: t:500 = half a second
				for (int ms = atoi(t + 2); ms > 0; ms -= 10) { fl_begin(); radio_tick(10); ui_tick(10); fl_end(); }
				continue;
			}
			if (!strcmp(t, "bootlogo")) { void boot_logo(void); boot_logo(); continue; }	// EA7JRS: pictures: the start-up screen
			if (!strncmp(t, "setv:", 5)) { void ui_demo_set(int, int); int i = atoi(t + 5); const char *c = strchr(t, ','); ui_demo_set(i, c ? atoi(c + 1) : 0); for (int ms = 0; ms < 300; ms += 10) { radio_tick(10); ui_tick(10); } continue; }	// EA7JRS: tests: a Settings row set (setv:row,value)
			if (!strncmp(t, "wxlist:", 7)) {	// EA7JRS: a node's rooms arrived in the WIRES-X tool: "wxlist:n,total[,cut]"
				extern ysf_wx_list_t *ysf_wx_list; int n = 0, tot = 0, cut = 0; sscanf(t + 7, "%d,%d,%d", &n, &tot, &cut);
				if (ysf_wx_list) { ysf_wx_list_t *L = ysf_wx_list; L->n = 0; L->total = (uint16_t)tot;
					static const char *const nm[] = { "FCS00100", "FCS00290", "FCS00291", "FCS00330", "FCS00464", "FCS00500", "FCS00515" };
					static const char *const ds[] = { "REPEATER", "ESPANA", "ANDALUCIA", "UK", "NETHERLANDS", "SCANDINAVIA", "PORTUGAL" };
					for (int i = 0; i < n && i < 20; i++) { L->r[i].id = (uint32_t)(10 + i); snprintf(L->r[i].name, 17, "%s", nm[i % 7]); snprintf(L->r[i].desc, 15, "%s", ds[i % 7]); L->r[i].users = (uint8_t)(i * 3 % 7); }
					L->n = (uint8_t)(n > 20 ? 20 : n); L->done = (uint8_t)(cut ? 2 : 1); L->seq++; }
				continue; }
			if (!strcmp(t, "rdsdemo")) {	// EA7JRS: pictures: a station's RDS as rds.c takes it (pop, TP, RT+ artist / title)
				int rds_group(uint16_t, uint16_t, uint16_t, uint16_t, uint16_t);
				const char *rt = "ADELE - HELLO   \r   ";
				for (int pass = 0; pass < 2; pass++) {
					for (int sg = 0; sg < 5; sg++) rds_group(0, 0xE211, (uint16_t)(0x2000 | 1 << 10 | 10 << 5 | sg), (uint16_t)((unsigned char)rt[sg * 4] << 8 | (unsigned char)rt[sg * 4 + 1]), (uint16_t)((unsigned char)rt[sg * 4 + 2] << 8 | (unsigned char)rt[sg * 4 + 3]));
					rds_group(0, 0xE211, (uint16_t)(0x3000 | 1 << 10 | 10 << 5 | 22), 0, 0x4BD7);
					rds_group(0, 0xE211, (uint16_t)(0xB000 | 1 << 10 | 10 << 5 | 1 << 4 | 1 << 3), (uint16_t)(4 << 13 >> 3 & 0 | (4 & 7) << 13 | 0 << 7 | 4 << 1), (uint16_t)(1 << 11 | 8 << 5 | 4));
				}
				ui_redraw(); continue; }
			if (!strcmp(t, "aprshz")) { printf("aprs=%u|", (unsigned)radio_aprs_hz()); continue; }	// EA7JRS: tests: the APRS frequency in use
			if (!strcmp(t, "rxhz")) { printf("hz=%u|", (unsigned)rv.hz); continue; }	// EA7JRS: tests: the frequency shown
			if (!strcmp(t, "txrf")) { int rf_transmitting(void); printf("tx=%d|", rf_transmitting()); continue; }	// EA7JRS: tests: transmitting now? (the RF side)
			if (!strncmp(t, "mmsi1:", 6)) { void ui_demo_mmsi(int, uint32_t); ui_demo_mmsi(0, (uint32_t)atol(t + 6)); continue; }	// EA7JRS: tests: your first MMSI (Marine DSC)
			if (!strcmp(t, "mymmsi")) { uint32_t ui_demo_mmsi_get(int); printf("mmsi=%u|", (unsigned)ui_demo_mmsi_get(0)); continue; }
			if (!strcmp(t, "dscdemo")) {	// EA7JRS: pictures: a DSC distress alert off New York, then an individual call
				void dsc_inject(const uint8_t *, int);
				static const uint8_t al[] = { 112, 112, 22, 41, 23, 45, 60, 105, 14, 3, 10, 73, 51, 10, 42, 100, 127 };
				static const uint8_t in[] = { 120, 120, 22, 41, 23, 45, 0, 100, 22, 49, 87, 65, 0, 100, 126, 90, 0, 72, 126, 126, 126, 117 };
				uint8_t b[32]; int x = 0;
				memcpy(b, al, sizeof al); for (int i = 1; i < (int)sizeof al; i++) x ^= al[i]; b[sizeof al] = (uint8_t)x; dsc_inject(b, (int)sizeof al + 1);
				for (int k = 0; k < 10; k++) ui_tick(1000);
				x = 0; memcpy(b, in, sizeof in); for (int i = 1; i < (int)sizeof in; i++) x ^= in[i]; b[sizeof in] = (uint8_t)x; dsc_inject(b, (int)sizeof in + 1);
				for (int k = 0; k < 3; k++) ui_tick(100);
				continue;
			}
			if (!strncmp(t, "ais:", 4)) {	// EA7JRS: tests: an AIS sentence as from a receiver on the cable (port.c's path)
				static char ab[240]; static ais_asm_t aa = { ab, sizeof ab, 0, 0, 0, 0 }; ais_msg_t m;
				if (ais_sentence(&aa, t + 4, &m)) aprs_heard_ais(&m);
				continue;
			}
			if (!strcmp(t, "alerts")) { const char *ui_demo_alert(int *); int n; const char *ti = ui_demo_alert(&n); printf("alerts=%d:%s|", n, ti); continue; }	// EA7JRS: tests
			if (!strcmp(t, "nsta")) { printf("nsta=%d|", nstations); continue; }	// EA7JRS: tests: stations in the APRS list
			if (!strcmp(t, "aisdemo")) {	// EA7JRS: pictures: a ship coming at you 1.5 nm north, its name, an AIS-SART 3 nm east
				static const char *const l[] = { "!AIVDM,1,1,,A,15M:IfPP1pre>SPGCo>725`00000,0*24",
					"!AIVDM,2,1,3,A,55M:IfP2;=`1L@?7;?@mJ0QDA<tp00000000001600000000000000000000,0*47", "!AIVDM,2,2,3,A,00000000000,2*27",
					"!AIVDM,1,1,,A,1>M;`h>P00reQp`GBt`00?v00000,0*07" };
				static char ab[240]; static ais_asm_t aa = { ab, sizeof ab, 0, 0, 0, 0 }; ais_msg_t m;
				for (int i = 0; i < 4; i++) if (ais_sentence(&aa, l[i], &m)) { aprs_heard_ais(&m); for (int k = 0; k < 20; k++) ui_tick(10); }
				continue;
			}
			if (!strcmp(t, "b406demo")) {	// EA7JRS: pictures: two 406 MHz beacons heard (an EPIRB off New York, a self-test)
				void b406_build_mmsi(uint8_t *, int, uint32_t, int32_t, int32_t, int, int); void b406_inject(const uint8_t *, int);
				static uint8_t b[144];
				b406_build_mmsi(b, 366, 123456, 4052000, -7385000, 1, 1); b406_inject(b, 144);
				for (int k = 0; k < 10; k++) ui_tick(1000);
				b406_build_mmsi(b, 224, 765432, 4062300, -7392100, 1, 0); b406_inject(b, 144); b406_inject(b, 144);
				for (int k = 0; k < 3; k++) ui_tick(100);
				continue;
			}
			if (!strncmp(t, "pow:", 4)) { void radio_set_power(int); radio_set_power(atoi(t + 4)); continue; }	// EA7JRS: pictures: the TX power level (0-2)
			if (!strncmp(t, "batt:", 5)) { rv.battery = (uint8_t)atoi(t + 5); rv.battery_mv = 6600 + rv.battery * 18; ui_tick(60000); ui_redraw(); continue; }	// EA7JRS: pictures: the battery at a percentage
			if (!strncmp(t, "rx:", 3)) { rv.rx = 1; rv.level = (uint8_t)atoi(t + 3); ui_redraw(); continue; }
			int k = key_of(t);
			if (k) ui_key(k);
			// a key that can wait to see whether it is held (the side keys, P1 / P2) acts when it is let go: one tick
			// with no key down, so that "sk1 sk1 sk1" is three presses as on the radio and not one held key
			if (k == K_SK1 || k == K_SK2 || k == K_P1 || k == K_P2) { radio_tick(10); ui_tick(10); }
		}
	}
	FILE *f = fopen(argc > 2 ? argv[2] : "out.rgb565", "wb");
	fwrite(fb, sizeof fb, 1, f);
	fclose(f);
#ifndef WASM
	if (getenv("SIM_CRC")) {	// tests (1.4.1): 'h' as the PC gets it, and the channel area it was taken from
		static uint8_t w[4096], o[256]; int len = pcread_crcs(0, w, o);
		printf("crc len=%d n=%d", len, o[1]); for (int s = 0; s < o[1]; s++) printf(" %08x", (unsigned)(o[2 + 4 * s] | o[3 + 4 * s] << 8 | o[4 + 4 * s] << 16 | (unsigned)o[5 + 4 * s] << 24)); printf("\n");
		FILE *cf = fopen(getenv("SIM_CRC"), "wb"); if (cf) { for (uint32_t s = 0; s < 48; s++) { flash_read(0xF80000u + 4096u * s, w, 4096); fwrite(w, 1, 4096, cf); } fclose(cf); }
	}
	if (getenv("SIM_PCREAD")) {	// tests (1.4.1): what the PC reads with 'k' and 'c', page by page as it asks (pcread.c)
		static uint8_t o[1100]; int first = 0, total = 0, zn[200], nz = 0;
		do {
			pcread_zones(first, o); total = o[0]; int k = o[2];
			for (int j = 0; j < k && nz < 200; j++) {
				const uint8_t *e = o + 3 + PCR_ZENT * j;
				printf("zone %d kind=%d flags=%d n=%d name=%s\n", first + j, e[0], e[1], e[2] | e[3] << 8, (const char *)e + 4);
				zn[nz++] = e[2] | e[3] << 8;
			}
			if (!k) break;
			first += k;
		} while (first < total);
		for (int z = 0; z < nz; z++) {
			int got = 0, bad = 0;
			for (int i0 = 0; ; ) {
				pcread_chans(z, i0, o); int k = o[3];
				if (o[0] != z || (o[1] | o[2] << 8) != i0) bad++;
				for (int j = 0; j < k; j++) {
					const uint8_t *r = o + 4 + 40 * j; char nm[15]; memcpy(nm, r, 14); nm[14] = 0;
					uint32_t rx = (uint32_t)(r[14] | r[15] << 8 | r[16] << 16 | (uint32_t)r[17] << 24);
					if (atoi(getenv("SIM_PCREAD")) > 1 || got + j < 3 || got + j == zn[z] - 1) printf("  z%d ch%d %s%c%c %u mode=%d skip=%d\n", z, got + j, nm, r[35] ? r[35] : ' ', r[36] ? r[36] : ' ', rx, r[27], r[26] >> 6 & 1);
				}
				got += k; if (!k || got >= zn[z]) break;
				i0 = got;
			}
			printf("zone %d channels read=%d of %d%s\n", z, got, zn[z], bad ? " BAD PAGES" : "");
		}
	}
	if (getenv("SIM_DUMP")) {	// tests: the saved bytes named, "x151,x230,v5", one per line
		char pk[512]; strncpy(pk, getenv("SIM_DUMP"), sizeof pk - 1); pk[sizeof pk - 1] = 0;
		for (char *t = strtok(pk, ","); t; t = strtok(0, ",")) {
			int i = atoi(t + 1);
			if (t[0] == 'v' && i >= 0 && i < 24) printf("v%d=%d\n", i, saved.v[i]);
			if (t[0] == 'x' && i >= 0 && i < 255) printf("x%d=%d\n", i, saved.x[i]);
		}
	}
	if (fl_on) printf("flicker: %ld pixels in %ld redraws\n", fl_px, fl_ticks);
#endif
	return 0;
}

// APRS+ (EA7JRS): the FSK of the ssdvair: token. 96 kHz NRZ, three one-bit moving averages (close to the Gaussian
// BT 0.5 shaping), every 12th sample (8 kHz) into the receiver; the UI runs every 10 ms of audio
#include "../src/ssdv.h"
void sim_ssdv_air(const char *fn)
{
	FILE *f = fopen(fn, "rb"); if (!f) return;
	static uint8_t pk[112 * 256]; int np = (int)(fread(pk, 256, 112, f)); fclose(f);
	static uint8_t bits[112 * 300 * 8]; int nb = 0;
	for (int i = 0; i < 200; i++) bits[nb++] = (uint8_t)(i & 1);
	for (int k = 0; k < np; k++) {
		uint8_t fr[5 + 2 + 255]; memset(fr, 0xAA, 5); fr[5] = 0x2D; fr[6] = 0xD4; memcpy(fr + 7, pk + 256 * k + 1, 255);
		for (int i = 0; i < (int)sizeof fr; i++) for (int b = 7; b >= 0; b--) bits[nb++] = (fr[i] >> b) & 1;
		for (int i = 0; i < 40; i++) bits[nb++] = (uint8_t)(i & 1);
	}
	int up = 20, n96 = nb * up;
	static float a[112 * 300 * 8 * 20], c[112 * 300 * 8 * 20];
	for (int i = 0; i < n96; i++) a[i] = bits[i / up] ? 4000.0f : -4000.0f;
	for (int pass = 0; pass < 3; pass++) {
		float acc = 0;
		for (int i = 0; i < n96; i++) { acc += a[i]; if (i >= up) acc -= a[i - up]; c[i] = acc / up; }
		memcpy(a, c, sizeof(float) * (size_t)n96);
	}
	int16_t blk[80]; int nblk = 0;
	for (int i = 0; i < n96; i += 12) {
		blk[nblk++] = (int16_t)a[i];
		if (nblk == 80) { ssdvrx_samples(blk, nblk); nblk = 0; ui_tick(10); }
	}
	if (nblk) ssdvrx_samples(blk, nblk);
	ui_tick(10); ui_redraw();
}
