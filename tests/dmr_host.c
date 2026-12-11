// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 host test: the DMR driver (src/dmr.c) and the modem's color code set-up (src/c7000.c) on the PC, against
// a model of the registers they touch and of the interrupts they get. No radio and no chip: it checks the driver's own
// logic (what it writes, in which order, and when it gives up or starts again), not what the HR_C7000 makes of it.
//   gcc -O1 -w -Isrc -o build/dmr_host tests/dmr_host.c tests/dmr_host_c7.c && ./build/dmr_host
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#include "../src/hw.h"
#undef REG
volatile uint32_t *host_reg(uint32_t a);
#define REG(a) (*host_reg((uint32_t)(a)))
#define key_t wx_key_t		// (the driver's own name; the PC's headers have a type called that)
#include "../src/dmr.c"

// ---- the registers: the modem's (0x11000000), the timers' (0x14000000); everything else one spare word. The
// request registers clear as the chip's do: a write to SYS_INTERP_CLEAR (0x3A0) takes its bits out of the list
// (0x398), one to INTERP_CLEAR (0x3B0) out of the pending word. A write is seen at the next access (the driver gets a
// pointer), which is soon enough: every access comes through here ----
static uint32_t c7[0x1000 / 4], tmr[0x100 / 4], spare, ts_pending;
static uint32_t last_off = 0xFFFFFFFF, last_val;
// The slot clock, as the chip's notes describe it: it runs in active timing (our own) and while the chip holds a
// sender's timing, and stops when the slot syncs are released with no sender there ("an empty channel gives no slot
// interrupts"). dead: the fault under test, no slot interrupts whatever is written
static int timing, sender, dead;
static uint32_t now_t, next_slot;
#define WLOG 4096
static struct { uint16_t off; uint32_t v; } wlog[WLOG];
static int wn;
static void settle(void)
{
	if (last_off != 0xFFFFFFFF && c7[last_off / 4] != last_val) {	// the last access was a write of another value
		uint32_t v = c7[last_off / 4];
		if (wn < WLOG) { wlog[wn].off = (uint16_t)last_off; wlog[wn].v = v; wn++; }
		if (last_off == 0x408 && (v & 0xC00000) == 0xC00000) timing = sender;	// both slot syncs released
		if (last_off == 0x400 && (v & 3) == 3 && !timing) { timing = 1; next_slot = now_t + 5u * 84000u; }	// active timing
	}
	if (c7[0x3A0 / 4]) { c7[0x398 / 4] &= ~c7[0x3A0 / 4]; c7[0x3A0 / 4] = 0; }
	if (c7[0x3B0 / 4]) { ts_pending &= ~c7[0x3B0 / 4]; c7[0x3B0 / 4] = 0; }
	last_off = 0xFFFFFFFF;
}
volatile uint32_t *host_reg(uint32_t a)
{
	settle();
	if ((a & 0xFFFFF000u) == 0x11000000u) { last_off = a & 0xFFF; last_val = c7[last_off / 4]; if (last_off == 0x3A0 || last_off == 0x3B0) last_val = 0; return &c7[last_off / 4]; }
	if ((a & 0xFFFFFF00u) == 0x14000000u) return &tmr[(a & 0xFF) / 4];
	return &spare;
}
#define R(o) (settle(), c7[(o) / 4])
static int wfind(int from, uint16_t off, uint32_t v) { settle(); for (int i = from; i < wn; i++) if (wlog[i].off == off && wlog[i].v == v) return i; return -1; }

// ---- time and interrupts. board_ticks() moves the clock 50 us a call, so loops that wait on it end; while the
// model's slot clock runs it gives the timeslot interrupt every 30 ms, the RF TX interrupt 2.6 ms before a slot the
// driver armed, and timer 5's after the burst, all only with interrupts on (not inside irq_off, not inside a handler) ----
static uint32_t rftx_at, t5_at;
static int masked, in_isr, rftx_due, t5_due;
static irq_fn handler[64];
static int key_on, key_off_n, stat_voice_out, stat_rfdmr, stat_ticks_given, stat_rftx_given;
static void run_isr(int src) { if (handler[src]) { in_isr++; handler[src](); in_isr--; } }
static void events(void)
{
	if (masked || in_isr) return;
	if (rftx_due && (int32_t)(now_t - rftx_at) >= 0) { rftx_due = 0; stat_rftx_given++; ts_pending |= 4; run_isr(IRQ_MODEM_RFTX); t5_due = 1; t5_at = now_t + 31250u * 84u; }
	if (t5_due && (int32_t)(now_t - t5_at) >= 0) { t5_due = 0; run_isr(IRQ_T5); }
	if (!dead && timing && (int32_t)(now_t - next_slot) >= 0) {
		next_slot += 30u * TICK_MS;
		stat_ticks_given++;
		ts_pending |= 3;
		run_isr(IRQ_MODEM_TSTX);
		settle();
		if (c7[0x408 / 4] == 0x80) { rftx_due = 1; rftx_at = next_slot - 2600u * 84u; }	// a burst armed for the next slot
	}
}
uint32_t board_ticks(void) { now_t += 4200; events(); return now_t; }
static void run_ms(uint32_t ms) { uint32_t end = now_t + ms * TICK_MS; while ((int32_t)(end - now_t) > 0) { board_ticks(); dmr_poll(); } }
static void idle_ms(uint32_t ms) { uint32_t end = now_t + ms * TICK_MS; while ((int32_t)(end - now_t) > 0) board_ticks(); }	// (no main loop: only interrupts)
uint32_t irq_off(void) { masked++; return 0; }
void irq_restore(uint32_t p) { (void)p; masked--; }
void irq_on(void) {}
void irq_set(int src, irq_fn fn) { handler[src] = fn; }
void irq_enable(int src, int on) { (void)src; (void)on; }
void delay_ms(uint32_t ms) { (void)ms; }

// ---- the rest of the radio, as little as the driver needs ----
rf_status_t rf;
void rf_dmr(int on, uint32_t hz) { (void)on; (void)hz; stat_rfdmr++; }
void rf_dmr_b_reset(void) {}
void rf_dmr_b_set(int a, int b) { (void)a; (void)b; }
int rf_dmr_b_af(void) { return rf.section != 'B'; }
int rf_dmr_level(void) { return -120; }

void rf_dmr_tx_setup(uint32_t hz, int power) { (void)hz; (void)power; }
int rf_dmr_key(int on) { if (on) { key_on++; rf.pa_keys++; } else key_off_n++; return on; }
int tx_policy_ok(uint32_t hz, int digital) { (void)hz; (void)digital; return 1; }
uint8_t cal_tx_center(void) { return 115; }
uint16_t cal_modcal(uint32_t hz) { (void)hz; return 0x4D4D; }
void codec_decode(const uint8_t bits[49], int16_t pcm[CODEC_FRAME]) { (void)bits; memset(pcm, 0, sizeof(int16_t) * CODEC_FRAME); }
void codec_encode(const int16_t pcm[CODEC_FRAME], uint8_t bits[49]) { (void)pcm; memset(bits, 0, 49); }
int ambe_decode(const uint8_t *in9, uint8_t *bits49) { (void)in9; memset(bits49, 0, 49); return 0; }
void ambe_encode(const uint8_t *bits49, uint8_t *out9) { (void)bits49; memset(out9, 0, 9); }
int crypt_tx_on(void) { return 0; }
void crypt_rx_call(int p) { (void)p; }
void crypt_rx_new(int p) { (void)p; }
void crypt_rx_pi(const volatile uint8_t *pi) { (void)pi; }
void crypt_rx_burst_a(uint32_t ms) { (void)ms; }
int crypt_rx_frame(uint8_t bits[49], int burst, int f) { (void)bits; (void)burst; (void)f; return 1; }
uint8_t crypt_tx_begin(uint32_t seed, uint8_t pi[10], uint32_t dst) { (void)seed; (void)pi; (void)dst; return 0; }
void crypt_tx_frame(uint8_t bits[49], int sf, int fi) { (void)bits; (void)sf; (void)fi; }
void crypt_tx_late(uint8_t *f27, int sf, int vi) { (void)f27; (void)sf; (void)vi; }
void t3_rx(int dtype, const volatile uint8_t *b, int crc_ok, int slot) { (void)dtype; (void)b; (void)crc_ok; (void)slot; }
void voice_init(void) {}
int voice_room(void) { return 1; }
void voice_out(const int16_t *pcm) { (void)pcm; stat_voice_out++; }
void voice_idle_check(void) {}
void voice_stop(void) {}

// ---- what the chip reports: a slot deframed (RX_TYPE_INFO) with the system interrupt ----
#define INFO_VOICE(n, cc)	(((uint32_t)(n) << 12) | ((uint32_t)(cc) << 4) | 1u)
#define INFO_DATA(t, cc)	(((uint32_t)(t) << 8) | ((uint32_t)(cc) << 4) | 2u)
#define INFO_NOTHING		0x00000015u
static void sender_on(void) { sender = 1; if (!timing) { timing = 1; next_slot = now_t + 9u * TICK_MS; } }	// the chip finds a sender: its slot ticks
static void deframed(uint32_t info) { settle(); c7[0x390 / 4] = info; c7[0x398 / 4] |= 8; run_isr(IRQ_MODEM_SYS); }
static void lc_to_rxram(uint32_t dst, uint32_t src) { volatile uint8_t *r = RXRAM; memset((void *)r, 0, 12); r[3] = (uint8_t)(dst >> 16); r[4] = (uint8_t)(dst >> 8); r[5] = (uint8_t)dst; r[6] = (uint8_t)(src >> 16); r[7] = (uint8_t)(src >> 8); r[8] = (uint8_t)src; }

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s  (", __LINE__, #c); printf(__VA_ARGS__); printf(")\n"); } } while (0)

static void fresh(char section, int cc_mode, uint32_t t0)
{
	if (active) dmr_stop();
	memset(c7, 0, sizeof c7); memset(&dmr_stats, 0, sizeof dmr_stats); memset(&dmr_diag, 0, sizeof dmr_diag);
	c7[0x39C / 4] = 0x1187F;		// the system interrupt mask, as c7_dmr_init leaves it
	c7[0x104 / 4] = 0x03269860;		// RF_MODE as c7_init leaves it
	wn = 0; ts_pending = 0; timing = sender = dead = 0; rftx_due = t5_due = 0; masked = in_isr = 0;
	key_on = key_off_n = stat_voice_out = 0; rf.pa_keys = 0; dmr_rftx_n = 0;
	now_t = t0; next_slot = now_t + 30u * TICK_MS;
	rf.section = section; dmr_cc_mode = (uint8_t)cc_mode;
	repeater = 0;
	dmr_start(441000000, 1, 1);
}

static void test_start(void)
{
	// the classic section, by itself: every color code, the fixed sync threshold (as every version before)
	fresh('A', 0, 1000);
	CHECK(R(0x384) == 0x101, "LOCAL_CC %X", R(0x384));
	CHECK(R(0x104) == 0x03268860, "RF_MODE %X", R(0x104));
	CHECK(dmr_diag.any == 1, "any %d", dmr_diag.any);
	CHECK(R(0x400) == 0xC0 && R(0x404) == 5 && R(0x408) == 0x40 && R(0x388) == 2 && R(0x100) == 0x6E, "receive set-up %X %X %X", R(0x400), R(0x404), R(0x408));
	// the restart's order: requests dropped, the mode pass, passive timing, slots off, syncs released, receive, slots on
	int a = wfind(0, 0x100, 0x80), b = wfind(a, 0x100, 0x6E), c = wfind(b, 0x400, 0xC0), d = wfind(c, 0x408, 0xC00000), e = wfind(d, 0x408, 0x40), f = wfind(e, 0x404, 5);
	CHECK(a >= 0 && b > a && c > b && d > c && e > d && f > e, "restart order %d %d %d %d %d %d", a, b, c, d, e, f);
	// the newer section, by itself: only the channel's code, the threshold that follows the signal, no inversion
	fresh('B', 0, 1000);
	CHECK(R(0x384) == 0x001, "LOCAL_CC %X", R(0x384));
	CHECK(R(0x104) == 0x03261860, "RF_MODE %X", R(0x104));
	CHECK(dmr_diag.any == 0, "any %d", dmr_diag.any);
	{ int cc = wfind(0, 0x384, 0x001), m = wfind(0, 0x104, 0x03261860); CHECK(cc >= 0 && m > cc, "cc_opt 0 before b12 goes on: %d %d", cc, m); }
	// set by hand, both ways on both sections
	fresh('B', 2, 1000);
	CHECK(R(0x384) == 0x101 && R(0x104) == 0x03260860 && dmr_diag.any == 1, "B any: %X %X", R(0x384), R(0x104));
	fresh('A', 1, 1000);
	CHECK(R(0x384) == 0x001 && R(0x104) == 0x03269860 && dmr_diag.any == 0, "A match: %X %X", R(0x384), R(0x104));
	// from the channel's code to every code while running (the mode key, then the tune): b12 off before cc_opt 1
	wn = 0; dmr_cc_mode = 2; dmr_stop(); dmr_start(441000000, 3, 1);
	{ int m = wfind(0, 0x104, 0x03268860), cc = wfind(0, 0x384, 0x103); CHECK(m >= 0 && cc > m, "b12 off before cc_opt 1: %d %d", m, cc); }
	CHECK(R(0x384) == 0x103 && !(R(0x104) & 0x1000), "any after match: %X %X", R(0x384), R(0x104));
	// leaving DMR puts the FM word back
	dmr_stop();
	CHECK(R(0x104) == 0x03269860 && R(0x100) == 0x80, "left: %X %X", R(0x104), R(0x100));
}

// a direct transmission with the slot clock running: three headers, voice A to F, the terminator; one burst every
// other slot, each keyed and unkeyed; then receive on our timing for 150 ms and the full restart
static void test_tx(char section, uint32_t t0)
{
	fresh(section, 0, t0);
	uint32_t restarts0 = dmr_stats.restarts;
	CHECK(dmr_tx(1, 441000000, 0, 9, 1, 555555) == 1, "key-up");
	CHECK(R(0x400) == 0xC3 && timing, "active timing %X", R(0x400));
	int w0 = wn;
	run_ms(1000);
	CHECK(dmr_transmitting(), "still sending");
	CHECK(dmr_diag.stalls == 0, "stalls %u", dmr_diag.stalls);
	// 1000 ms: 33 ticks, 16 or 17 armed: 3 headers and the voice bursts
	CHECK(dmr_diag.tx_ticks >= 32 && dmr_diag.tx_ticks <= 34, "tx ticks %u", dmr_diag.tx_ticks);
	CHECK(dmr_stats.tx_bursts >= 12 && dmr_stats.tx_bursts <= 14, "voice bursts %u", dmr_stats.tx_bursts);
	CHECK(dmr_rftx_n == dmr_stats.tx_bursts + 3 || dmr_rftx_n + 1 == dmr_stats.tx_bursts + 3, "bursts keyed %u for %u + 3", dmr_rftx_n, dmr_stats.tx_bursts);
	CHECK(key_on == (int)dmr_rftx_n && key_off_n >= key_on - 1, "PA on %d off %d", key_on, key_off_n);
	{ int h1 = wfind(w0, 0x418, 0x10), v1 = wfind(w0, 0x418, 0x08), v2 = wfind(w0, 0x418, 0x18), v6 = wfind(w0, 0x418, 0x58); CHECK(h1 >= 0 && v1 > h1 && v2 > v1 && v6 > v2, "headers then voice A, B .. F: %d %d %d %d", h1, v1, v2, v6); }
	uint32_t before = now_t;
	CHECK(dmr_tx(0, 0, 0, 0, 0, 0) == 0, "PTT up");
	CHECK(!dmr_transmitting(), "ended");
	CHECK((now_t - before) / TICK_MS < 520, "the end took %u ms", (now_t - before) / TICK_MS);
	CHECK(wfind(w0, 0x418, 0x20) > 0, "a terminator went out");
	CHECK(R(0x400) == 0xC0 && R(0x408) == 0x40, "receive on our timing: %X %X", R(0x400), R(0x408));
	CHECK(dmr_stats.restarts == restarts0 && timing, "no restart yet, our timing kept");
	run_ms(100);
	CHECK(dmr_stats.restarts == restarts0, "kept for an answer at 100 ms");
	run_ms(120);
	CHECK(dmr_stats.restarts == restarts0 + 1 && !timing, "released after 150 ms: %u", dmr_stats.restarts - restarts0);
	run_ms(3000);
	CHECK(dmr_stats.restarts == restarts0 + 1 && dmr_diag.stale == 0, "an empty channel is left alone: %u restarts, %u stale", dmr_stats.restarts - restarts0, dmr_diag.stale);
	CHECK(key_off_n == key_on, "PA off as often as on: %d %d", key_on, key_off_n);
}

// a direct key-up and no slot ticks: restarted after 200 ms, three times, then the transmission ends by itself; with
// ticks after the first restart it simply goes out
static void test_stall(char section, uint32_t t0)
{
	fresh(section, 0, t0);
	uint32_t restarts0 = dmr_stats.restarts;
	dead = 1;
	CHECK(dmr_tx(1, 441000000, 0, 9, 1, 555555) == 1, "key-up");
	run_ms(150);
	CHECK(dmr_diag.stalls == 0 && dmr_transmitting(), "150 ms: not yet (%u)", dmr_diag.stalls);
	int w0 = wn;
	run_ms(100);
	CHECK(dmr_diag.stalls == 1 && dmr_transmitting(), "250 ms: restarted once (%u)", dmr_diag.stalls);
	CHECK(dmr_stats.restarts == restarts0 + 1, "a full restart");
	{ int clr = wfind(w0, 0x3B0, 7), fm = wfind(w0, 0x100, 0x80), act = wfind(w0, 0x400, 0xC3); CHECK(clr >= 0 && fm > clr && act > fm, "requests dropped, the mode pass, active timing again: %d %d %d", clr, fm, act); }
	CHECK(R(0x400) == 0xC3 && R(0x408) == 0, "keyed up again: %X %X", R(0x400), R(0x408));
	dead = 0; next_slot = now_t + 5u * TICK_MS;	// now the clock runs
	run_ms(600);
	CHECK(dmr_diag.stalls == 1 && dmr_stats.tx_bursts >= 6, "it went out: %u stalls, %u voice bursts", dmr_diag.stalls, dmr_stats.tx_bursts);
	dead = 1;				// and stops for good
	run_ms(250); CHECK(dmr_diag.stalls == 2 && dmr_transmitting(), "second restart (%u)", dmr_diag.stalls);
	run_ms(210); CHECK(dmr_diag.stalls == 3 && dmr_transmitting(), "third restart (%u)", dmr_diag.stalls);
	run_ms(210); CHECK(dmr_diag.stalls == 4 && !dmr_transmitting(), "then it ends by itself (%u, sending %d)", dmr_diag.stalls, dmr_transmitting());
	CHECK(!dmr_tx_failed(), "not a repeater's failure");
	dmr_tx_cleanup();			// (radio.c does this when it sees the transmission ended)
	CHECK(R(0x400) == 0xC0 && R(0x408) == 0x40, "receiving: %X %X", R(0x400), R(0x408));
	CHECK(key_off_n >= key_on, "PA off: %d %d", key_on, key_off_n);
	// PTT let go while it is stalled: back at once, not after the 600 ms wait
	fresh(section, 0, t0 + 77);
	dead = 1;
	dmr_tx(1, 441000000, 0, 9, 1, 555555);
	run_ms(120);
	uint32_t before = now_t;
	dmr_tx(0, 0, 0, 0, 0, 0);
	CHECK(!dmr_transmitting() && R(0x400) == 0xC0, "PTT up in a stall: %X", R(0x400));
	CHECK((now_t - before) / TICK_MS <= 610, "took %u ms", (now_t - before) / TICK_MS);
}

// receive: a header, voice, a terminator; the timing dropped 390 ms after the last usable burst; slots the chip can't
// use are not a call and are dropped the same way; ticks with nothing deframed are stale after 600 ms
static void test_rx(char section, uint32_t t0)
{
	fresh(section, 0, t0);
	uint32_t restarts0 = dmr_stats.restarts;
	sender_on();
	lc_to_rxram(9, 444444);
	deframed(INFO_DATA(1, 1));		// a voice LC header
	CHECK(dmr_call.active && dmr_call.src == 444444 && dmr_call.dst == 9 && dmr_call.group, "the call: %u > %u", dmr_call.src, dmr_call.dst);
	for (int sf = 0; sf < 3; sf++) for (int n = 1; n <= 6; n++) { run_ms(60); deframed(INFO_VOICE(n, 1)); }
	run_ms(20);
	CHECK(dmr_stats.bursts == 18 && stat_voice_out == 54, "18 voice bursts, 54 frames played: %u %d", dmr_stats.bursts, stat_voice_out);
	CHECK(dmr_diag.deframes == 19 && dmr_diag.usable == 19 && dmr_stats.unusable == 0, "counts %u %u %u", dmr_diag.deframes, dmr_diag.usable, dmr_stats.unusable);
	CHECK(dmr_stats.restarts == restarts0, "no restart in a call");
	run_ms(40); deframed(INFO_DATA(2, 1));	// the terminator
	CHECK(!dmr_call.active && dmr_stats.terms == 1, "the call ended");
	sender = 0;				// (the sender left; the chip keeps its timing until it is released)
	run_ms(300); CHECK(dmr_stats.restarts == restarts0 && timing, "timing kept 300 ms after it");
	run_ms(120); CHECK(dmr_stats.restarts == restarts0 + 1 && !timing, "dropped after 390 ms: %u", dmr_stats.restarts - restarts0);
	run_ms(2000); CHECK(dmr_stats.restarts == restarts0 + 1 && dmr_diag.stale == 0, "then quiet");
	// a sender the chip can't use (another timing, a weak signal): slots reported, none usable
	sender_on();
	for (int i = 0; i < 10; i++) { run_ms(30); deframed(INFO_NOTHING); }
	CHECK(!dmr_call.active && dmr_diag.usable == 20 && dmr_stats.unusable == 10, "not a call: %u usable, %u not", dmr_diag.usable, dmr_stats.unusable);
	CHECK(dmr_stats.restarts == restarts0 + 1, "still following at 300 ms");
	run_ms(130); CHECK(dmr_stats.restarts == restarts0 + 2, "dropped 390 ms after the first: %u", dmr_stats.restarts - restarts0);
	// slot ticks and nothing deframed at all
	uint32_t stale0 = dmr_diag.stale;
	run_ms(500); CHECK(dmr_diag.stale == stale0, "500 ms of bare ticks: not yet");
	run_ms(200); CHECK(dmr_diag.stale == stale0 + 1 && dmr_stats.restarts == restarts0 + 3, "stale after 600 ms: %u, restarts %u", dmr_diag.stale - stale0, dmr_stats.restarts - restarts0);
	run_ms(700); CHECK(dmr_diag.stale == stale0 + 2, "and again while the ticks go on: %u", dmr_diag.stale - stale0);
	sender = 0;				// the sender leaves: one more release, then no ticks and no restarts
	run_ms(5000); CHECK(dmr_diag.stale <= stale0 + 3 && !timing, "the last timing released: %u", dmr_diag.stale - stale0);
	{ uint32_t r = dmr_stats.restarts; run_ms(5000); CHECK(dmr_stats.restarts == r, "no ticks, no restarts: %u", dmr_stats.restarts - r); }
	// late entry: voice with no header plays too
	stat_voice_out = 0;
	sender_on();
	for (int n = 1; n <= 6; n++) { run_ms(60); deframed(INFO_VOICE(n, 1)); }
	run_ms(20);
	CHECK(stat_voice_out == 18, "late entry played: %d", stat_voice_out);
}

// a system request left pending with no handler run: dropped after 50 ms, and counted
static void test_stuck(uint32_t t0)
{
	fresh('B', 0, t0);
	settle(); c7[0x398 / 4] |= 8;		// (the interrupt was lost: the handler never runs)
	run_ms(30); CHECK(dmr_diag.stuck == 0 && (R(0x398) & 8), "30 ms: left alone");
	run_ms(40); CHECK(dmr_diag.stuck == 1 && !(R(0x398) & 8), "dropped after 50 ms: %u, list %X", dmr_diag.stuck, R(0x398));
	// a request that is being served is not one: the handler runs between the polls
	for (int i = 0; i < 20; i++) { run_ms(20); deframed(INFO_NOTHING); }
	CHECK(dmr_diag.stuck == 1, "served requests are not lost ones: %u", dmr_diag.stuck);
	// one the mask leaves out is not ours
	settle(); c7[0x398 / 4] |= 0x4000;
	run_ms(200); CHECK(dmr_diag.stuck == 1, "masked causes are not counted as lost: %u", dmr_diag.stuck);
	run_ms(400);				// (the receiver's restart after the unusable slots above drops every request)
	// a cause that comes while an older one waits: only the older one is dropped, the new one 50 ms after it came
	settle(); c7[0x398 / 4] = 4;
	run_ms(40); settle(); c7[0x398 / 4] |= 8;
	run_ms(20); CHECK(dmr_diag.stuck == 2 && (R(0x398) & 0xC) == 8, "the older one dropped, the new one kept: %u, list %X", dmr_diag.stuck, R(0x398));
	run_ms(70); CHECK(dmr_diag.stuck == 3 && !(R(0x398) & 0xC), "then the newer: %u, list %X", dmr_diag.stuck, R(0x398));
}

// through a repeater nothing changed: a key-up with the repeater silent waits for it (no stall check there), PTT up ends it
static void test_repeater(uint32_t t0)
{
	fresh('A', 0, t0);
	dmr_set_repeater(1);
	dead = 1;				// (whatever the reason: no slot ticks while it waits for the repeater)
	CHECK(dmr_tx(1, 446000000, 0, 9, 1, 555555) == 1, "key-up");
	CHECK(R(0x400) == 0xC3, "the wake-up in our own timing: %X", R(0x400));
	run_ms(2000);
	CHECK(dmr_diag.stalls == 0 && dmr_transmitting(), "left as it was: %u stalls, sending %d", dmr_diag.stalls, dmr_transmitting());
	dmr_tx(0, 0, 0, 0, 0, 0);
	CHECK(!dmr_transmitting() && R(0x400) == 0xC4, "PTT up: receiving through the repeater again: %X", R(0x400));
	dmr_set_repeater(0);
}

int main(void)
{
	// the buffers the driver reaches by address: TX / RX RAM and the voice RAM (0x16000000), the mic's samples (0x18000000)
	if (mmap((void *)0x16000000u, 0x2000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != (void *)0x16000000u ||
	    mmap((void *)0x18000000u, 0x2000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != (void *)0x18000000u) { printf("no memory at the modem's addresses\n"); return 2; }
	static const uint32_t starts[] = { 1000, 0xFFFFFFFFu - 300u * TICK_MS, 0xFFFFFFFFu - 2500u * TICK_MS, 0x7FFFFFFFu - 400u * TICK_MS };	// (the 51 s count wraps inside the test)
	test_start();
	for (unsigned i = 0; i < sizeof starts / sizeof starts[0]; i++) {
		for (int s = 0; s < 2; s++) { test_tx("AB"[s], starts[i]); test_stall("AB"[s], starts[i]); test_rx("AB"[s], starts[i]); }
		test_stuck(starts[i]); test_repeater(starts[i]);
	}
	if (fails) { printf("dmr_host: %d of %d checks FAILED\n", fails, checks); return 1; }
	printf("dmr_host: %d checks passed (start-up words on both RF sections, a direct over, a key-up without slot ticks, receive and its restarts, a lost request, the repeater path left alone; with the clock wrapping)\n", checks);
	return 0;
}
