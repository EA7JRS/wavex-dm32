// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: voice frame repeat and mute (conceal.h). The rules are the P25 vocoder standard's (TIA-102.BABA):
//  full rate (IMBE): repeat if e0 >= 2 or eT >= 10 + 40 eR; eR = 0.95 eR + 0.000365 eT; mute while eR > 0.0875
//  half rate (AMBE+2): repeat if the first word is beyond correction, or either Golay word was corrected by three bits
//    (more errors than a word corrects come out as a wrong word corrected by three), or eT >= 7; eR = 0.95 eR + 0.001064 eT;
//    mute while eR > 0.096
// and on both, mute after three repeats in a row until a good frame comes.
#include "conceal.h"
#include "mini.h"

void conceal_reset(conceal_t *c) { memset(c, 0, sizeof *c); }

static int decide(conceal_t *c, int bad, uint32_t mute_at, void *frame, int size)
{
	if (bad || c->rate > mute_at) {
		if (!bad) {			// a clean frame while the rate is still high: kept, but quiet
			memcpy(c->last, frame, (size_t)size); c->have = 1; c->reps = 0;
			c->mutes++;
			return CONCEAL_MUTE;
		}
		if (c->have && c->reps < 3 && c->rate <= mute_at) {
			c->reps++; c->repeats++;
			memcpy(frame, c->last, (size_t)size);
			return CONCEAL_REPEAT;
		}
		c->mutes++;
		return CONCEAL_MUTE;
	}
	memcpy(c->last, frame, (size_t)size); c->have = 1; c->reps = 0;
	return CONCEAL_PLAY;
}

int conceal_imbe(conceal_t *c, int16_t fv[8], int e0, int et)
{
	if (et < 0) et = 0;
	c->rate = (uint32_t)(((uint64_t)c->rate * 62259u) >> 16) + 24u * (uint32_t)et;	// 0.95, 0.000365 (Q16)
	int bad = e0 >= 2 || ((uint32_t)et << 16) >= 10u * 65536u + 40u * c->rate;
	return decide(c, bad, 5734u, fv, 16);		// 0.0875
}

int conceal_ambe(conceal_t *c, uint8_t bits[49], int r, int e0)
{
	int et = r < 0 ? 8 : r;
	c->rate = (uint32_t)(((uint64_t)c->rate * 62259u) >> 16) + 70u * (uint32_t)et;	// 0.95, 0.001064 (Q16)
	return decide(c, r < 0 || e0 >= 3 || r - e0 >= 3 || et >= 7, 6291u, bits, 49);	// 0.096 (r - e0: the second word's)
}
