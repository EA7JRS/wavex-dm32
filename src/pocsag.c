// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: POCSAG. The audio, its DC taken off, is sliced to bits by a clock for each speed; each decoder looks for
// the sync word (either polarity), then reads batches of 16 code words: addresses and message words.
#include "pocsag.h"
#include "ui.h"
#include "mini.h"

#define SYNC 0x7CD215D8u
#define IDLE 0x7A89C197u
page_t pages[NPAGERMSG];
int npages;
uint32_t pocsag_syncs;
static int changed;
int pocsag_new(void) { int c = changed; changed = 0; return c; }

typedef struct {
	uint32_t step, clk;	// a turn per bit
	int last, inv, sync_ok, word_bits, words;
	uint32_t sr, word;
	uint32_t ric; uint8_t func; int active;	// the message being read
	char text[41]; int tl; uint32_t acc; int accn;
	uint16_t baud;
} dec_t;
static dec_t d512 = { .step = 274877907u, .baud = 512 };	// 512 / 8000 of a turn per sample
static dec_t d1200 = { .step = 644245094u, .baud = 1200 };

static int parity_ok(uint32_t w) { w ^= w >> 16; w ^= w >> 8; w ^= w >> 4; w ^= w >> 2; w ^= w >> 1; return !(w & 1); }
static int bch_ok(uint32_t w)	// BCH (31,21): the top 31 bits divide by the generator, and even parity
{
	uint32_t v = w >> 1;
	for (int i = 30; i >= 10; i--) if (v & (1u << i)) v ^= 0x769u << (i - 10);
	return v == 0 && parity_ok(w);
}
static int fix(uint32_t *w)	// good as is, or with one bit corrected
{
	if (bch_ok(*w)) return 1;
	for (int i = 0; i < 32; i++) if (bch_ok(*w ^ (1u << i))) { *w ^= 1u << i; return 1; }
	return 0;
}

static void finish(dec_t *d)
{
	if (!d->active) return;
	d->text[d->tl] = 0;
	memmove(&pages[1], &pages[0], sizeof pages[0] * (NPAGERMSG - 1));
	page_t *p = &pages[0];
	p->ric = d->ric; p->func = d->func; p->hour = rv.hour; p->minute = rv.minute; p->baud = (uint8_t)(d->baud / 100);
	strcpy(p->text, d->tl ? d->text : "(tone only)");
	if (npages < NPAGERMSG) npages++;
	changed = 1;
	d->active = 0;
}

static void msg_bits(dec_t *d, uint32_t data20)	// numeric: 4-bit digits, alpha: 7-bit characters, both LSB first
{
	for (int i = 19; i >= 0; i--) {
		d->acc |= ((data20 >> i) & 1) << d->accn;
		d->accn++;
		int need = d->func == 0 ? 4 : 7;
		if (d->accn == need) {
			char c;
			if (need == 4) { static const char num[] = "0123456789*U -)("; c = num[d->acc & 15]; }
			else c = (char)(d->acc & 0x7F);
			if (d->tl < 40 && c >= 32 && c < 127) d->text[d->tl++] = c;
			d->acc = 0; d->accn = 0;
		}
	}
}

static void word_in(dec_t *d, uint32_t w)
{
	int frame = d->words / 2;
	d->words++;
	if (!fix(&w)) return;		// two or more bad bits: skipped
	if (w == IDLE) { finish(d); return; }
	if (!(w & 0x80000000u)) {	// an address
		finish(d);
		d->ric = ((w >> 13) & 0x3FFFF) << 3 | (uint32_t)frame;
		d->func = (uint8_t)((w >> 11) & 3);
		d->active = 1; d->tl = 0; d->acc = 0; d->accn = 0;
	} else if (d->active) msg_bits(d, (w >> 11) & 0xFFFFF);
}

static void bit_in(dec_t *d, int b)
{
	d->sr = d->sr << 1 | (uint32_t)b;
	if (!d->sync_ok) {
		if (d->sr == SYNC || d->sr == ~SYNC) { d->inv = d->sr != SYNC; d->sync_ok = 1; d->word_bits = 0; d->words = 0; pocsag_syncs++; }
		return;
	}
	d->word = d->word << 1 | (uint32_t)(b ^ d->inv);
	if (++d->word_bits == 32) {
		d->word_bits = 0;
		if (d->words == 16) {		// after a batch: the next sync word, or the end
			d->words = 0;
			if (d->word != SYNC) { finish(d); d->sync_ok = 0; }
			return;
		}
		word_in(d, d->word);
	}
}

static int32_t dc, lpf;
static void run(dec_t *d, int sym)
{
	uint32_t before = d->clk;
	d->clk += d->step;
	if (sym != d->last) { int32_t e = (int32_t)(d->clk - 0x80000000u); d->clk -= (uint32_t)(e / 4); d->last = sym; }
	if (d->clk < before) bit_in(d, sym);
}

void pocsag_samples(const int16_t *x, int n)
{
	for (int k = 0; k < n; k++) {
		int32_t v = x[k];
		dc += (v - dc) >> 7;		// the DC level (the carrier's offset)
		lpf += ((v - dc) - lpf) >> 2;	// a little smoothing
		int sym = lpf > 0;
		run(&d512, sym);
		run(&d1200, sym);
	}
}
