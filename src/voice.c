// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the speaker side of digital voice. The prompt FIFO takes 32 samples (64 bytes, low byte first, byte
// writes) whenever AUDIO_CONTROL b31 is clear; a push waits 200 us after the bit clears, or it can land in the half
// being played. A 2 ms timer interrupt does the pushing from a sample queue.
#include "voice.h"
#include "hw.h"
#include "board.h"
#include "c7000.h"
#include "mini.h"

#define C7(o)	REG(0x11000000u + (o))
#ifndef FIFO			// (EA7JRS: tests/voice_test.c gives its own)
#define FIFO	((volatile uint8_t *)0x16000980u)
#endif
#define T2(o)	REG(0x14000014u + (o))
#define N 2048
static int16_t q[N];
static volatile uint32_t head, tail, last_t;
static volatile int playing, ready;
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the start margin learns from the radio's own gaps. A call starts with
// `want` samples queued (40 ms at first). If the queue runs dry while frames are still coming (the decoder or the air
// fell behind), it waits to fill to `want` again instead of playing each frame as it lands (one pause, not a stutter),
// and `want` grows by 20 ms, up to 120 ms. A call with no gap takes 10 ms off again
#define WANT_MIN 320
#define WANT_MAX 960
static volatile uint32_t want_x;	// want = WANT_MIN + want_x (zero at start: initialized data would cost the stack 1 KB)
#define want (WANT_MIN + want_x)
static volatile uint8_t dry, dry_counted, call_gap;
static uint32_t gaps;		// mid-call gaps since power on (Tools)

static void t2_isr(void)
{
	(void)T2(0x0C);
	c7_audio_pump();			// 1.4: the receive audio's halves, taken here so none is lost (c7000.c)
	if (!playing) return;
	uint32_t have = head - tail;
	if (dry) { if (have < want) return; dry = 0; dry_counted = 0; }	// (EA7JRS: refilling after a gap)
	if (have < 32) { dry = 1; return; }
	if (C7(0x080) & (1u << 31)) return;
	uint32_t t0 = board_ticks();
	while (board_ticks() - t0 < 84u * 200u) {}
	for (int i = 0; i < 32; i++) {
		int16_t v = q[(tail + (uint32_t)i) & (N - 1)];
		FIFO[2 * i] = (uint8_t)v;
		FIFO[2 * i + 1] = (uint8_t)(v >> 8);
	}
	WX_SYNC(); tail += 32;			// 1.5 (PR #81): the slot read before it is given back
}
void voice_init(void)
{
	if (ready) return;
	irq_set(2, t2_isr);
	T2(0x08) = 0;
	T2(0x00) = 84000000u / 500u;		// 2 ms
	T2(0x08) = 0x03;			// enabled, periodic, interrupt on
	irq_enable(2, 1);
	irq_on();
	ready = 1;
}
int voice_room(void) { return N - (head - tail) >= 160; }
static void on(int o)
{
	if (o == playing) return;
	playing = o;
	if (o) { C7(0x080) |= 1u << 7; pin_out(PIN_AMP, 1); }
	else {
		pin_out(PIN_AMP, 0); C7(0x080) &= ~(1u << 7); head = tail = 0;
		if (!call_gap && want_x) want_x -= 80;		// (EA7JRS: a call without a gap)
		call_gap = 0; dry = 0; dry_counted = 0;
	}
}
// Digital level (Settings): an automatic gain on the decoded voice, quiet talkers up and loud ones down, within
// 0.25x .. 4x, toward a steady level; off: as decoded
static int agc_on; static int32_t agc_g = 256;	// gain x256
void voice_agc(int on) { agc_on = on; agc_g = 256; }
// EA7JRS (#76): with the AGC off, a fixed gain of your choice (Settings > Digital RX gain), x256
static int32_t fix_g = 256;
void voice_gain_db(int db) { static const int16_t g[] = { 128, 181, 256, 362, 511, 722, 1020 }; int i = (db + 6) / 3; fix_g = g[i < 0 ? 0 : i > 6 ? 6 : i]; }

// ---- EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the decoded voice made cleaner and even ----
// 1. A voice band filter: high pass at 250 Hz (the vocoders' low hum and thumps) and low pass at 3.5 kHz (their hiss at
//    the top of the band); two second-order Butterworth sections, Q12 (the sums fit 32 bits: no 64-bit multiply)
// 2. Level match: every mode and talker brought toward the same loudness, slowly (about 1 s), within -6 .. +6 dB, on
//    speech only; with the AGC off it sits before your fixed gain, so that gain still sets how loud
// 3. The gain glides across the frame from the last frame's to this one's (no step every 20 ms), and a soft limiter
//    rounds the peaks above 24000 instead of clipping them
typedef struct { int32_t x1, x2, y1, y2; } bq_t;
static bq_t hp, lp;
static int32_t lm_x, last_g;	// level match (lm_g, x256; kept x4096 as 4096 + lm_x), the gain last frame ended on (x256; 0: none yet)
#define lm_g ((4096 + lm_x) >> 4)
static int16_t biquad(bq_t *f, int32_t x, int32_t b0, int32_t b1, int32_t b2, int32_t a1, int32_t a2)
{
	int32_t y = (b0 * x + b1 * f->x1 + b2 * f->x2 - a1 * f->y1 - a2 * f->y2) >> 12;
	if (y > 32767) y = 32767; else if (y < -32768) y = -32768;
	f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
	return (int16_t)y;
}
static int16_t soft_limit(int32_t v)
{
	int32_t a = v < 0 ? -v : v;
	if (a > 24000) { a = 24000 + (a - 24000) / 4; if (a > 32000) a = 32000; }
	return (int16_t)(v < 0 ? -a : a);
}
static void reset_proc(void) { memset(&hp, 0, sizeof hp); memset(&lp, 0, sizeof lp); last_g = 0; }
static void put(const int16_t *pcm)
{
	for (int i = 0; i < 160; i++) q[(head + (uint32_t)i) & (N - 1)] = pcm[i];
	WX_SYNC(); head += 160;
	last_t = board_ticks();
	if (dry && playing && !dry_counted) {		// frames again after the queue ran dry: a real gap
		dry_counted = 1; call_gap = 1; gaps++;
		if (want < WANT_MAX) want_x += 160;
	}
	if (head - tail >= want) on(1);
}
// EA7JRS (OE1PNN bug 33): the beeps' own level (Settings > Display & sound > Beep level): the volume knob is the
// speaker amplifier's, after the processor, so a beep can't be made independent of it; its level can be set
static uint8_t beep_lvl;		// 0 Mid (half, to start), 1 Low (a quarter), 2 High (as they were)
void voice_beep_level(int v) { beep_lvl = (uint8_t)(v % 3); }
void voice_tone(const int16_t *pcm)	// beeps, at their level
{
	voice_init();
	if (beep_lvl == 2) { put(pcm); return; }
	static int16_t b[160]; int sh = beep_lvl ? 2 : 1;
	for (int i = 0; i < 160; i++) b[i] = (int16_t)(pcm[i] >> sh);
	put(b);
}
void voice_out(const int16_t *pcm)
{
	voice_init();
	static int16_t tmp[160];
	if (!playing && head == tail) reset_proc();	// a new call: the filters from rest
	int32_t pk = 0, sum = 0;
	for (int i = 0; i < 160; i++) {
		int16_t v = biquad(&hp, pcm[i], 3565, -7130, 3565, -7061, 3103);
		v = biquad(&lp, v, 3101, 6202, 3101, 5957, 2351);
		tmp[i] = v;
		int32_t a = v < 0 ? -v : v; sum += a; if (a > pk) pk = a;
	}
	int32_t g;
	if (agc_on) {
		if (pk > 300) {				// speech: aim the peak at about 12000
			int32_t w = 12000 * 256 / pk;
			if (w > 1024) w = 1024;
			if (w < 64) w = 64;
			agc_g += w < agc_g ? (w - agc_g) / 2 : (w - agc_g) / 16;	// down fast, up slowly
		}
		g = agc_g;
	} else {
		int32_t mean = sum / 160;
		if (pk > 300 && mean > 60) {		// speech: toward a mean of about 2500 (peaks near 12000)
			int32_t w = 2500 * 256 / mean;
			if (w > 512) w = 512;
			if (w < 128) w = 128;
			lm_x += (w * 16 - (4096 + lm_x)) / 48;
		}
		g = lm_g * fix_g / 256;
	}
	int32_t g0 = last_g ? last_g : g;
	for (int i = 0; i < 160; i++) {
		int32_t gi = g0 + (g - g0) * i / 160;
		tmp[i] = soft_limit(tmp[i] * gi / 256);
	}
	last_g = g;
	put(tmp);
}
// EA7JRS: analog receive audio through the processor (adsp.c): any number of samples, gathered into 20 ms frames for
// the same path as decoded voice (filter, level match, glide, limiter)
static int16_t feed[160]; static int feed_n;
void voice_feed(const int16_t *x, int n)
{
	while (n > 0) {
		int k = 160 - feed_n < n ? 160 - feed_n : n;
		memcpy(feed + feed_n, x, (size_t)k * 2); feed_n += k; x += k; n -= k;
		if (feed_n == 160) { feed_n = 0; if (voice_room()) voice_out(feed); }
	}
}
void voice_feed_reset(void) { feed_n = 0; }
uint32_t voice_gaps(void) { return gaps; }
int voice_margin_ms(void) { return (int)(want / 8); }
void voice_idle_check(void) { if (playing && head - tail < 32 && board_ticks() - last_t > 200u * 84000u) on(0); }
void voice_stop(void) { on(0); }
