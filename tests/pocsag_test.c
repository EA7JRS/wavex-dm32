// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the pager decoder on the PC (make test): a page built here, as flat discriminator audio at 8 kHz, at the
// three speeds, in both polarities, with noise and with bits wrong.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/pocsag.h"
#include "../src/ui.h"
radio_view_t rv;

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint32_t cw(uint32_t d21)		// 21 bits -> BCH(31,21) + even parity
{
	uint32_t v = d21 << 10, r = v;
	for (int i = 30; i >= 10; i--) if (r >> i & 1) r ^= 0x769u << (i - 10);
	v |= r; v <<= 1;
	return v | (uint32_t)(__builtin_popcount(v) & 1);
}
static uint32_t words[64]; static int nw;
static void build(uint32_t ric, const char *text)
{
	uint32_t batch[16]; nw = 0;
	for (int i = 0; i < 16; i++) batch[i] = 0x7A89C197u;
	int at = (int)(ric & 7) * 2;
	batch[at++] = cw((ric >> 3) << 2 | 3);			// address, function 3 (text)
	uint32_t acc = 0; int nb = 0;
	for (const char *s = text;; s++) {
		int c = *s ? *s : 4, last = !*s;			// EOT pads
		for (int b = 0; b < 7; b++) { acc = acc << 1 | (uint32_t)(c >> b & 1); if (++nb == 20) { if (at < 16) batch[at++] = cw(1u << 20 | acc); acc = 0; nb = 0; } }
		if (last && nb == 0) break;
		if (last) s--;						// keep padding until the word is full
	}
	for (int i = 0; i < 18; i++) words[nw++] = 0xAAAAAAAAu;		// preamble, 576 bits
	words[nw++] = 0x7CD215D8u;
	for (int i = 0; i < 16; i++) words[nw++] = batch[i];
}
static int run(int baud, int inv, int noise, int flip)
{
	static int16_t s[80000]; int n = 0; double t = 0;
	npages = 0; srand(7);
	for (int w = 0; w < nw; w++) for (int b = 31; b >= 0; b--) {
		int bit = (int)(words[w] >> b & 1);
		if (flip && w == 19 + flip && (b == 20 || b == 9)) bit ^= 1;	// two wrong bits in one word
		for (t += 8000.0 / baud; t >= 1.0 && n < 79000; t -= 1.0) s[n++] = (int16_t)(((bit ^ inv) ? -6000 : 6000) + (noise ? rand() % (2 * noise) - noise : 0) + 900);
	}
	for (int i = 0; i < 800; i++) s[n++] = (int16_t)(rand() % 2000 - 1000);	// the carrier drops
	pocsag_samples(s, n);
	return npages;
}

int main(void)
{
	static const int bauds[3] = { 512, 1200, 2400 };
	build(1234560, "CQ CQ DE EA7JRS TEST");
	for (int b = 0; b < 3; b++) for (int inv = 0; inv < 2; inv++) {
		int n = run(bauds[b], inv, 0, 0);
		CHECK(n == 1 && pages[0].ric == 1234560 && !strcmp(pages[0].text, "CQ CQ DE EA7JRS TEST") && !pages[0].numeric && pages[0].baud == bauds[b] / 100,
			"%d baud%s: %d pages, RIC %u, '%s'", bauds[b], inv ? " inverted" : "", n, (unsigned)pages[0].ric, pages[0].text);
		n = run(bauds[b], inv, 3000, 0);
		CHECK(n == 1 && !strcmp(pages[0].text, "CQ CQ DE EA7JRS TEST"), "%d baud%s with noise: %d pages, '%s'", bauds[b], inv ? " inverted" : "", n, pages[0].text);
	}
	int at = (1234560 & 7) * 2;
	int n = run(1200, 0, 0, at + 1);		// two wrong bits in the first message word: corrected
	CHECK(n == 1 && !strcmp(pages[0].text, "CQ CQ DE EA7JRS TEST"), "two bits wrong: %d pages, '%s'", n, pages[0].text);
	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}
