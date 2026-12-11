// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 simulator: the firmware's screens on a PC. Usage: sim "key key ..." out.rgb565
// Keys: 0-9 * # ok back up down p1 p2 sk1 sk2. Writes the 240 x 320 panel as RGB565, little endian.
#include "../src/tonefind.h"
#include "../src/fmath.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/gfx.h"
#include "../src/ui.h"
#include "../src/gps.h"
#include "../src/radio.h"
#include "../src/settings.h"
void gps_power(int on) { (void)on; }
void gps_poll(void) {}

static color_t fb[LCD_H][LCD_W];
static int wx, wy, ww, wh, cx, cy;

void disp_init(void) { memset(fb, 0, sizeof fb); }
void disp_window(int x, int y, int w, int h) { wx = x; wy = y; ww = w; wh = h; cx = x; cy = y; }
static void put(color_t c)
{
	if (cx >= 0 && cx < LCD_W && cy >= 0 && cy < LCD_H) fb[cy][cx] = c;
	if (++cx >= wx + ww) { cx = wx; cy++; }
}
void disp_color(color_t c, uint32_t n) { while (n--) put(c); }
void disp_push(const color_t *px, uint32_t n) { while (n--) put(*px++); }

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
	ui_init();
	radio_init();
	ui_redraw();
	if (argc > 1) {
		char buf[1024];
		strncpy(buf, argv[1], sizeof buf - 1);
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
			if (!strncmp(t, "tone:", 5) || !strncmp(t, "dcs:", 4)) {	// APRS+: what the Tone app would hear: tone:885 (0.1 Hz), dcs:023
				static int16_t b[256]; int c = t[0] == 't'; double hz = atoi(t + 5) / 10.0; uint32_t w = tonefind_dcs_word((uint16_t)strtol(t + 4, 0, 8));
				for (int i = 0; i < 8000 * 5 / 2; i++) {
					b[i & 255] = (int16_t)(c ? 1200 * m_sin(6.283185307 * hz * i / 8000.0) + rand() % 4000 - 2000 : ((w >> ((int)(i * 134.4 / 8000.0) % 23) & 1) ? 1200 : -1200) + rand() % 800 - 400);
					if ((i & 255) == 255) tonefind_samples(b, 256);
				}
				ui_tick(300); ui_redraw(); continue;
			}
			if (!strcmp(t, "aprstime")) {	// APRS+: two stations with a UTC time stamp: the clock takes it when the GPS gave none
				void aprs_inject(const char *, int);
				aprs_inject("EA7AAA-9>APRS:@110923z3631.80N/00617.00W>one", 0); aprs_inject("EA7BBB-7>APRS:/092315h3632.10N/00616.50W[two", 0);
				for (int ms = 0; ms < 2000; ms += 10) { gps_tick(10); radio_tick(10); ui_tick(10); }
				ui_redraw(); continue;
			}
			if (!strncmp(t, "utc:", 4) && strlen(t) == 16) {	// APRS+: utc:YYMMDDhhmmss, the clock set (satellites)
				int v[6]; for (int i = 0; i < 6; i++) v[i] = (t[4 + 2 * i] - '0') * 10 + t[5 + 2 * i] - '0';
				gps_set_time(GPS_TIME_GPS, 2000 + v[0], v[1], v[2], v[3], v[4], v[5]); ui_tick(1000); ui_redraw(); continue;
			}
			if (!strncmp(t, "ticks:", 6)) { for (int n = atoi(t + 6); n > 0; n--) ui_tick(1); ui_tick(1000); ui_redraw(); continue; }	// APRS+: so many turns of the main loop (the pass search)
			if (!strncmp(t, "run:", 4)) { gps_tick((uint32_t)atoi(t + 4) * 1000u); ui_tick(1000); ui_redraw(); continue; }	// APRS+: so many seconds pass (the clock runs by itself)
			if (!strcmp(t, "vfodcs")) { radio_vfo(146520000); radio_set_tone(0x8000 | 023); ui_redraw(); continue; }	// APRS+: the VFO with DCS 023, for ARTS
			if (!strcmp(t, "logo")) { void boot_logo(void); void boot_jingle(int, int); boot_logo(); boot_jingle(0, 1); continue; }
			if (!strncmp(t, "sig:", 4)) { void sim_sig(char k); sim_sig(t[4]); continue; }
			if (!strncmp(t, "open:", 5)) { void ui_demo_open(int); ui_demo_open(atoi(t + 5)); continue; }	// an app by its tile
			if (!strcmp(t, "mycall")) { strcpy(saved.call, "EA7JRS"); saved.ssid = 9; continue; }	// APRS+: a callsign for the APRS demo
			if (!strcmp(t, "aprsdemo")) {	// APRS+: APRS stations, a message and an object, as if heard
				void aprs_inject(const char *tnc2, int kind);
				static const char *const demo[] = {
					"EA7URC-3>APMI06,WIDE2-1:!4045.12NS07357.80W#PHG5130 Digipeater W3",
					"K2ABC-9>APDR16,EA7URC-3*,WIDE2-1:=4048.30N/07402.10W>210/045/A=000312 APRSdroid",
					"W2XYZ-7>T2SP0W,WIDE1-1:`c0ol!O[/>Monitoring 145.500=",
					"N2WX>APRS:!4038.50N/07410.20W_220/004g010t068r000p000P000h55b10132WX station",
					"K2ABC-9>APDR16,WIDE1-1::EA7JRS-9 :Hello from APRSdroid, are you around?{12",
					"N2OEM>APDW17,WIDE2-1:;EOC      *101830z4041.00N/07359.00Wo Emergency Ops Center",
					"KD2FX-5>APZWVX,WIDE1-1:=4044.00N/07355.00W[FX.25 test",
				};
				for (unsigned i = 0; i < sizeof demo / sizeof demo[0]; i++) { aprs_inject(demo[i], i == 6 ? 1 : i == 3 ? 2 : 0); for (int ms = 0; ms < 200; ms += 10) { radio_tick(10); ui_tick(10); } }
				continue;
			}
			if (!strcmp(t, "aprsemerg")) { void aprs_inject(const char *, int); aprs_inject("EA7SOS-9>APZWVX:=4046.00N/07358.00W>EMERGENCY accident", 0); for (int ms = 0; ms < 300; ms += 10) { radio_tick(10); ui_tick(10); } continue; }
			if (!strcmp(t, "banner")) { void ui_demo_banner(void); ui_demo_banner(); continue; }
			if (!strcmp(t, "holdback")) { ui_key_raw(K_BACK); for (int ms = 0; ms < 1600; ms += 10) ui_tick(10); ui_key_raw(0); continue; }
			if (!strcmp(t, "PTT")) { ui_ptt(1); continue; }
			if (!strcmp(t, "PTTUP")) { ui_ptt(0); continue; }
			if (!strncmp(t, "t:", 2)) {	// let time pass: t:500 = half a second
				for (int ms = atoi(t + 2); ms > 0; ms -= 10) { radio_tick(10); ui_tick(10); }
				continue;
			}
			if (!strncmp(t, "rx:", 3)) { rv.rx = 1; rv.level = (uint8_t)atoi(t + 3); ui_redraw(); continue; }
			int k = key_of(t);
			if (k) ui_key(k);
		}
	}
	FILE *f = fopen(argc > 2 ? argv[2] : "out.rgb565", "wb");
	fwrite(fb, sizeof fb, 1, f);
	fclose(f);
	return 0;
}
