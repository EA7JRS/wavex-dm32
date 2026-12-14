// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: APRS on 2-level FSK at 4800 bit/s (fsk48.h)
#include <string.h>
#include "fsk48.h"
#include "txq.h"

// ---- transmit ----
static uint32_t lfsr;			// the G3RUH scrambler's last 17 line bits
static int plain_il2p, last_line;	// IL2P goes as it is; the last line bit (the tail repeats it)
static uint32_t q_head, q_tail, q_end;
static int q_full;
static void put_sym(int b) { if (q_head < TXQ_N) txq[q_head++] = (uint8_t)(b ? 1 : 3); else q_full = 1; }	// 1: +3, 0: -3
static void line_bit(int b)		// one line bit (after NRZI for AX.25 / FX.25), scrambled, as a symbol
{
	last_line = b;
	if (plain_il2p) { put_sym(b); return; }
	int x = (b ^ (int)(lfsr >> 16) ^ (int)(lfsr >> 11)) & 1;
	lfsr = (lfsr << 1 | (uint32_t)x) & 0x1FFFF;
	put_sym(x);
}
// (ax25.c's NRZI starts on 1, the AFSK mark; the tracker's on 0: the other way round, the line is the tracker's bit for bit)
static void sink(int tone, void *ctx) { (void)ctx; line_bit(plain_il2p ? tone : !tone); }
int fsk48_tx_build(const uint8_t *f, int len, int fec, int lead_ms)
{
	int kind = ax25_tx_kind(f, len, fec);
	// lead: flags (or 0x55 bytes for IL2P), 8 bits each at 4800 bit/s, cut down until it all fits the queue
	for (int lead = lead_ms * 3 / 5; ; lead = lead > 8 ? lead - 8 : 0) {
		lfsr = 0; plain_il2p = kind == FEC_IL2P; last_line = 0; q_head = q_tail = 0; q_full = 0;
		ax25_tx_stream(f, len, kind, lead, sink, 0);
		// the tail: the last line bit again (no change: 1s to HDLC, after its closing flags), so the receiver's
		// descrambler and clock see the end, up to a whole chunk
		for (int i = 0; i < 32 || (q_head % 144); i++) line_bit(last_line);
		if (!q_full) break;
		if (!lead) return 0;
	}
	q_end = q_head;
	return (int)q_end;
}
int fsk48_chunk(uint8_t out[36])
{
	if (q_tail >= q_end) return 0;
	for (int i = 0; i < 36; i++) {
		uint8_t b = 0;
		for (int j = 0; j < 4; j++) b = (uint8_t)(b << 2 | txq[q_tail + (uint32_t)(4 * i + j)]);
		out[i] = b;
	}
	q_tail += 144;
	return q_tail >= q_end ? 2 : 1;
}

// ---- receive: 24 kHz discriminator samples, 5 a bit ----
// The DC (the carrier's offset) comes off with a slow average; each bit is the sum of its middle samples, timed by a
// clock that the zero crossings (placed between samples) pull to the bit edges; then the descrambler
fsk48_stats_t fsk48_stats;
static ax25_rx_t rx;
static int32_t dc;			// Q8
static uint32_t clk;			// the bit clock: a bit ends when it wraps
#define CLK_STEP 858993459u		// 2^32 / 5
static int32_t acc, prev_v;
static uint32_t dlfsr;			// the descrambler's last 17 bits as they came in
static uint8_t flag_sh, flag_run, flag_gap; static uint32_t now_s, busy_until;
void fsk48_rx_start(ax25_fec_t *fec, ax25_rx_fn cb, void *ctx)
{
	ax25_rx_init(&rx, fec, cb, ctx);
	dc = 0; clk = 0; acc = 0; prev_v = 0; dlfsr = 0; flag_sh = 0; flag_run = 0; flag_gap = 99; now_s = 0; busy_until = 0;
	memset(&fsk48_stats, 0, sizeof fsk48_stats);
}
static void bit_in(int in)
{
	fsk48_stats.bits++;
	int level = (in ^ (int)(dlfsr >> 16) ^ (int)(dlfsr >> 11)) & 1;	// the descrambler
	dlfsr = (dlfsr << 1 | (uint32_t)in) & 0x1FFFF;
	static int pl;
	int b = level == pl; pl = level;				// NRZI, for the busy watch only (rx does its own)
	flag_sh = (uint8_t)(flag_sh >> 1 | b << 7);
	if (flag_sh == 0x7E) {				// a flag: three in a row (8 bits apart) is a packet starting, not noise
		fsk48_stats.flags++;
		flag_run = flag_gap == 7 ? (uint8_t)(flag_run < 9 ? flag_run + 1 : 9) : 0; flag_gap = 0;
		if (flag_run >= 2) busy_until = now_s + FSK48_FS / 4;
	} else if (flag_gap < 99) flag_gap++;
	uint32_t f0 = rx.frames[0] + rx.frames[1] + rx.frames[2];
	ax25_rx_bit2(&rx, level, in);
	uint32_t f1 = rx.frames[0] + rx.frames[1] + rx.frames[2];
	if (f1 != f0) { fsk48_stats.frames++; fsk48_stats.ax25 = rx.frames[RXK_AX25]; fsk48_stats.fx25 = rx.frames[RXK_FX25]; fsk48_stats.il2p = rx.frames[RXK_IL2P]; fsk48_stats.fixed = rx.fixed; }
}
void fsk48_samples(const int16_t *x, int n)
{
	for (int i = 0; i < n; i++) {
		now_s++;
		int32_t s = (int32_t)x[i] << 8;
		dc += (s - dc) >> 9;				// about 21 ms: a hundred bits
		int32_t v = (s - dc) >> 8;
		if ((v ^ prev_v) < 0) {				// a zero crossing: it should be at a bit edge (clk 0)
			// where between the two samples it crossed (5 samples a bit: the sample grid alone is too coarse), so
			// the clock's phase then; pulled a sixteenth of the way to 0
			int32_t d = prev_v - v, fr = d ? (int32_t)(((int64_t)prev_v << 12) / d) : 2048;	// 0..4096: the crossing's place after the last sample
			fr = fr < 0 ? 0 : fr > 4096 ? 4096 : fr;
			int32_t e = (int32_t)(clk - (uint32_t)(((uint64_t)CLK_STEP * (uint32_t)(4096 - fr)) >> 12));	// the phase when it crossed
			int64_t c = (int64_t)clk - e / 16;	// (not across the bit's end either way: no bit lost or doubled)
			clk = c < 0 ? 0 : c > 0xFFFFFFFFLL ? 0xFFFFFFFFu : (uint32_t)c;
		}
		prev_v = v;
		if (clk > CLK_STEP / 2 && clk < 0xFFFFFFFFu - CLK_STEP / 2) acc += v;	// the bit's middle (the samples by its edges carry the neighbours: 1-2 dB better)
		uint32_t c0 = clk; clk += CLK_STEP;
		if (clk < c0) { bit_in(acc > 0); acc = 0; }	// wrapped: the bit is over
	}
}
int fsk48_busy(void) { return (int32_t)(busy_until - now_s) > 0; }
