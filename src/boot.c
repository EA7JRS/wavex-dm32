// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the start-up picture and jingle (the WaveX ones, as the UV-32 has them: the antenna, three waves going
// out with four rising notes, the name), and the little message chime. Sound through the modem's prompt FIFO (the
// path digital voice takes), sine notes made here at 8 kHz.
#include "boot.h"
#include "gfx.h"
#include "voice.h"
#include "board.h"
// EA7JRS: the three fonts the start-up screen uses are ui.c's (fonts.h's are static: including it here put a second
// copy of the big, medium and tiny fonts in flash, about 39 KB)
#include "gfx.h"
extern const font_t *const ui_font_big, *const ui_font_med, *const ui_font_tiny;
#define f_big (*ui_font_big)
#define f_med (*ui_font_med)
#define f_tiny (*ui_font_tiny)
#include "version.h"

static const int8_t sn[64] = { 0,12,25,37,49,60,71,81,90,98,106,112,117,122,125,127,127,127,125,122,117,112,106,98,90,
	81,71,60,49,37,25,12,0,-12,-25,-37,-49,-60,-71,-81,-90,-98,-106,-112,-117,-122,-125,-127,-127,-127,-125,-122,-117,
	-112,-106,-98,-90,-81,-71,-60,-49,-37,-25,-12 };

static void note(uint32_t hz, uint32_t ms, int vol)	// one note (0 Hz: a rest), soft at both ends
{
	static int16_t buf[160];
	uint32_t n = ms * 8, i = 0, ph = 0, step = hz * 2097u;	// phase in 2^24 turns: 2^24 / 8000 = 2097
	while (i < n) {
		for (int k = 0; k < 160; k++, i++) {
			int env = i < 160 ? (int)i : (n - i < 320 ? (int)((n - i) / 2) : 160);
			if (i >= n) env = 0;
			buf[k] = hz ? (int16_t)(sn[(ph >> 18) & 63] * env * vol / 160) : 0;
			ph += step;
		}
		uint32_t t0 = board_ticks();
		while (!voice_room() && board_ticks() - t0 < 100u * TICK_MS) {}
		voice_tone(buf);
	}
}
static void finish(void)		// let the queue play out, then the speaker off
{
	static const int16_t z[160];
	for (int i = 0; i < 6; i++) { uint32_t t0 = board_ticks(); while (!voice_room() && board_ticks() - t0 < 100u * TICK_MS) {} voice_tone(z); }
	delay_ms(260);
	voice_stop();
}

#define CX (SAFE_W / 2)
#define CY 120
// a ring: the top half of a disc in a colour with the inside cleared (the waves over the antenna)
static void half_disc(int cx, int cy, int r, color_t c)
{
	for (int dy = 0; dy <= r; dy++) {
		int dx = 0; while ((dx + 1) * (dx + 1) + dy * dy <= r * r) dx++;
		gfx_fill(cx - dx, cy - dy, 2 * dx + 1, 1, c);
	}
}
static void dot(void) { half_disc(CX, CY, 8, C_YELLOW); for (int dy = 1; dy <= 8; dy++) { int dx = 0; while ((dx + 1) * (dx + 1) + dy * dy <= 64) dx++; gfx_fill(CX - dx, CY + dy, 2 * dx + 1, 1, C_YELLOW); } }
static void wave(int r, color_t c) { half_disc(CX, CY, r, c); half_disc(CX, CY, r - 6, C_BG); dot(); }

// EA7JRS: WaveX's antenna and its waves again; the APRS+ logo picture (44.7 KB of flash) is gone. The name keeps the
// fork's green "+"
void boot_logo(void)
{
	gfx_clear(C_BG);
	gfx_fill(CX - 3, CY + 8, 6, 43, C_CYAN);		// the antenna
	dot();
	gfx_fill(CX - 15, CY + 51, 30, 5, C_CYAN);
	gfx_fill(CX - 24, CY + 61, 48, 3, C_BLUE);
	int w1 = gfx_text_w(&f_big, "WaveX"), w2 = gfx_text_w(&f_big, "+"), x = CX - (w1 + w2) / 2;
	gfx_text(&f_big, x, 196, "WaveX", C_TEXT, C_BG);
	gfx_text(&f_big, x + w1, 196, "+", C_GREEN, C_BG);
	gfx_text_c(&f_med, CX, 232, "DM-32 RADIO", C_DIM, C_BG);
	gfx_text_c(&f_tiny, CX, 286, WAVEX_VERSION, C_SEP, C_BG);
	gfx_fill(CX - 38, 304, 76, 3, C_GREEN);
	backlight(1);
}

void boot_jingle(int sound, int waves)
{
	static const uint16_t nt[7][2] = { { 523, 160 }, { 0, 40 }, { 659, 170 }, { 0, 40 }, { 784, 190 }, { 0, 40 }, { 1047, 480 } };
	voice_init();
	for (int i = 0; i < 7; i++) {
		if (sound) note(nt[i][0], nt[i][1], 100);
		else delay_ms(nt[i][1]);
		if (!waves) continue;
		if (i == 1) wave(34, C_GREEN);			// the waves go out with the notes
		if (i == 3) wave(52, C_BLUE);
		if (i == 5) { wave(70, C_CYAN); wave(52, C_BLUE); wave(34, C_GREEN); }
	}
	if (sound) finish();
	delay_ms(300);
}

// single tones for Morse practice (0 Hz: a rest), then beep_done() lets them play out
void beep_tone(uint32_t hz, uint32_t ms) { voice_init(); note(hz, ms, 70); }
void beep_done(void) { finish(); }

void chime(void)			// a new message: two quick rising notes, twice
{
	static const uint16_t nt[6][2] = { { 1319, 90 }, { 0, 30 }, { 1760, 140 }, { 0, 120 }, { 1319, 90 }, { 1760, 140 } };
	voice_init();
	for (int i = 0; i < 6; i++) note(nt[i][0], nt[i][1], 80);
	finish();
}
#ifdef WASM
void boot_demo(int s)	// the web build: the start-up screen step by step (0 the logo, 1-3 the waves going out)
{
	if (s == 0) boot_logo();			// (EA7JRS: the APRS+ logo, no waves over it)
}
#endif
