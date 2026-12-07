// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 in the browser: the firmware's UI and radio logic (the same C as the radio), a 240 x 320 screen.
#include <string.h>
#include "../src/gfx.h"
#include "../src/ui.h"
#include "../src/gps.h"
#include "../src/radio.h"
#include "../src/settings.h"
void gps_power(int on) { (void)on; }
void gps_poll(void) {}
static color_t fb[LCD_H][LCD_W];
static int wx, wy, ww, cx, cy;
void disp_init(void) { memset(fb, 0, sizeof fb); }
void disp_window(int x, int y, int w, int h) { (void)h; wx = x; wy = y; ww = w; cx = x; cy = y; }
static void put(color_t c) { if (cx >= 0 && cx < LCD_W && cy >= 0 && cy < LCD_H) fb[cy][cx] = c; if (++cx >= wx + ww) { cx = wx; cy++; } }
void disp_color(color_t c, uint32_t n) { while (n--) put(c); }
void disp_push(const color_t *px, uint32_t n) { while (n--) put(*px++); }
__attribute__((export_name("fb"))) void *web_fb(void) { return fb; }
__attribute__((export_name("start"))) void web_start(void) { disp_init(); settings_load(); ui_init(); { void ui_demo_tz(int); ui_demo_tz(6); } radio_init(); ui_redraw(); }
__attribute__((export_name("key"))) void web_key(int k) { if (k > 0 && k < K_COUNT && k != K_PTT) ui_key(k); }
__attribute__((export_name("tick"))) void web_tick(int ms) { for (; ms > 0; ms -= 10) { radio_tick(10); ui_tick(10); } }
__attribute__((export_name("signal"))) void web_signal(int level) { rv.rx = level > 0; rv.level = (uint8_t)level; ui_redraw(); }
// a GPS fix in New York (the demo's place, as on the UV-32 emulator) at the browser's UTC time: the clock, GPS and satellites work
static char *two(char *p, int v) { *p++ = (char)('0' + v / 10 % 10); *p++ = (char)('0' + v % 10); return p; }
static void nmea(const char *body)
{
	unsigned char x = 0; for (const char *p = body; *p; p++) x ^= (unsigned char)*p;
	const char *h = "0123456789ABCDEF"; gps_byte('$'); for (const char *p = body; *p; p++) gps_byte(*p);
	gps_byte('*'); gps_byte(h[x >> 4]); gps_byte(h[x & 15]); gps_byte('\r'); gps_byte('\n');
}
__attribute__((export_name("gps_at"))) void web_gps_at(int y, int mo, int d, int hh, int mi, int ss)
{
	char t[7], dt[7], b[96], *p;
	p = two(t, hh); p = two(p, mi); p = two(p, ss); *p = 0;
	p = two(dt, d); p = two(p, mo); p = two(p, y % 100); *p = 0;
	p = b; for (const char *q = "GPRMC,"; *q; q++) *p++ = *q; for (int i = 0; t[i]; i++) *p++ = t[i];
	for (const char *q = ".00,A,4042.7680,N,07400.3600,W,0.0,0.0,"; *q; q++) *p++ = *q; for (int i = 0; dt[i]; i++) *p++ = dt[i];
	for (const char *q = ",,,A"; *q; q++) *p++ = *q; *p = 0; nmea(b);
	p = b; for (const char *q = "GPGGA,"; *q; q++) *p++ = *q; for (int i = 0; t[i]; i++) *p++ = t[i];
	for (const char *q = ".00,4042.7680,N,07400.3600,W,1,08,0.9,12.0,M,,,,"; *q; q++) *p++ = *q; *p = 0; nmea(b);
	if (!rv.battery) { rv.battery = 84; rv.battery_mv = 8120; }
}
__attribute__((export_name("gps"))) void web_gps(void) { web_gps_at(2026, 12, 6, 16, 30, 15); ui_redraw(); }
int abs(int v) { return v < 0 ? -v : v; }
void ui_demo_open(int i);
__attribute__((export_name("open"))) void web_open(int i) { ui_demo_open(i); }
