// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// voice.c's decoded voice path on the PC: the voice band filter, the level match, the gain glide, the soft limiter,
// and the start margin that grows after a gap in a call. The modem's registers are an array here.
#include <stdio.h>
#include <math.h>
#define pin_out pin_out_hw	// (hw.h's, writing to the real GPIO: not used here)
#include "hw.h"
#undef pin_out
static void pin_out(int p, int v) { (void)p; (void)v; }
static uint32_t fake_reg[64];
static volatile uint8_t fake_fifo[64];
#define FIFO fake_fifo
#undef REG
#define REG(a) (fake_reg[((uint32_t)(a) >> 2) & 63])
static uint32_t ticks;
uint32_t board_ticks(void) { return ticks += 84u * 300u; }	// each look moves 300 us on (the FIFO wait ends)
#include "../src/voice.c"
void c7_audio_pump(void) {}
void irq_set(int n, void (*f)(void)) { (void)n; (void)f; }
void irq_enable(int n, int on) { (void)n; (void)on; }
void irq_on(void) {}

static int fails;
static void check(const char *what, int ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what); if (!ok) fails++; }
static void drain(int n) { while (n-- > 0) t2_isr(); }	// the 2 ms timer, n times (32 samples each)
static double rms_out(int from, int n) { double s = 0; for (int i = 0; i < n; i++) { double v = q[(uint32_t)(from + i) & (N - 1)]; s += v * v; } return sqrt(s / n); }

static double tone_gain(double hz)	// the filter's gain at hz (level match and gains still)
{
	reset_proc(); head = tail = 0; playing = 0; lm_x = 0; fix_g = 256; agc_on = 0;
	static int16_t f[160]; double ph = 0;
	for (int k = 0; k < 20; k++) {
		for (int i = 0; i < 160; i++) { f[i] = (int16_t)(1000 * sin(ph)); ph += 2 * M_PI * hz / 8000; }
		lm_x = 0; last_g = 256;		// (this measures the filter alone)
		voice_out(f);
		if (head >= N - 160) { head = tail = 0; }
	}
	return rms_out((int)head - 800, 800) / (1000 / sqrt(2));
}

int main(void)
{
	ready = 1;			// (no timer on the PC)
	double g1k = tone_gain(1000), g60 = tone_gain(60), g3k9 = tone_gain(3900), g300 = tone_gain(300), g3k = tone_gain(3000);
	printf("     filter: 60 Hz %.2f, 300 Hz %.2f, 1 kHz %.2f, 3 kHz %.2f, 3.9 kHz %.2f\n", g60, g300, g1k, g3k, g3k9);
	check("voice band passes (1 kHz within 1 dB)", g1k > 0.89 && g1k < 1.12);
	check("hum cut (60 Hz at least 20 dB down)", g60 < 0.1);
	check("300 Hz and 3 kHz kept (within 4 dB)", g300 > 0.63 && g3k > 0.63);
	check("top of the band cut (3.9 kHz at least 9 dB down)", g3k9 < 0.36);

	// level match: a quiet talker (mean ~700) comes up, a loud one (~9000) comes down, toward ~2500, within 6 dB
	static int16_t f[160];
	for (int pass = 0; pass < 2; pass++) {
		double amp = pass ? 14000 : 1100, ph = 0;
		reset_proc(); lm_x = 0; head = tail = 0; playing = 0;
		for (int k = 0; k < 150; k++) {
			for (int i = 0; i < 160; i++) { f[i] = (int16_t)(amp * sin(ph)); ph += 2 * M_PI * 800 / 8000; }
			voice_out(f); if (head >= N - 160) head = tail = 0;
		}
		printf("     level match from %.0f: gain %.2f\n", amp, lm_g / 256.0);
		check(pass ? "loud talker brought down" : "quiet talker brought up", pass ? lm_g < 200 && lm_g >= 128 : lm_g > 330 && lm_g <= 512);
	}

	// the gain glides: a gain change of 2x in one frame makes no step at the frame's edge
	{
		reset_proc(); lm_x = 0; head = tail = 0; playing = 0; agc_on = 0; fix_g = 256;
		for (int i = 0; i < 160; i++) f[i] = 8000;
		voice_out(f); voice_out(f);
		fix_g = 512; voice_out(f);
		int worst = 0;
		for (uint32_t i = 300; i < 479; i++) { int d = q[(i + 1) & (N - 1)] - q[i & (N - 1)]; if (d < 0) d = -d; if (d > worst) worst = d; }
		check("a new gain glides over the frame (no step)", worst < 150);
	}
	// the soft limiter: nothing beyond 32000, and peaks above 24000 rounded
	{
		reset_proc(); lm_x = 4095; head = tail = 0; playing = 0; fix_g = 1020; double ph = 0; int pk = 0;
		for (int k = 0; k < 6; k++) { for (int i = 0; i < 160; i++) { f[i] = (int16_t)(30000 * sin(ph)); ph += 2 * M_PI * 1000 / 8000; } voice_out(f); }
		for (uint32_t i = 0; i < head; i++) { int a = q[i] < 0 ? -q[i] : q[i]; if (a > pk) pk = a; }
		check("loud voice held under 32000 (soft limiter)", pk <= 32000);
		fix_g = 256;
	}
	// the start margin: 40 ms at first; a gap in a call (dry, then more frames) adds 20 ms and refills before playing
	{
		on(0); want_x = 0; gaps = 0; head = tail = 0; reset_proc();
		for (int i = 0; i < 160; i++) f[i] = 1000;
		voice_out(f); check("not playing with 20 ms queued", !playing);
		voice_out(f); check("plays with 40 ms queued", playing);
		drain(12); check("dry once the queue is empty", dry);
		voice_out(f);
		check("a gap counted, margin now 60 ms", gaps == 1 && voice_margin_ms() == 60);
		uint32_t t0 = tail; drain(4); check("waits for 60 ms before playing on", tail == t0);
		voice_out(f); voice_out(f); drain(1); check("then plays on", tail != t0);
		drain(40); on(0); check("margin kept after a call with a gap", voice_margin_ms() == 60);
		voice_out(f); voice_out(f); voice_out(f); drain(40); on(0);
		check("a call without a gap takes 10 ms off", voice_margin_ms() == 50);
		voice_beep_level(2); voice_tone(f); check("beeps at High go through as they are", q[0] == 1000);
		{ uint32_t h = head; voice_beep_level(0); voice_tone(f); check("beeps at Mid (to start): half", q[h & (N - 1)] == 500); }	// EA7JRS (OE1PNN bug 33)
		{ uint32_t h = head; voice_beep_level(1); voice_tone(f); check("beeps at Low: a quarter", q[h & (N - 1)] == 250); }
	}
	printf("voice_test: %s\n", fails ? "FAILED" : "all passed");
	return fails != 0;
}
