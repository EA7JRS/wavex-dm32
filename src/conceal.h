// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: what a voice decoder does with a damaged frame (TIA-102.BABA frame repeat and mute). A frame that came
// through with too many bit errors is not decoded (its parameters are wrong and it comes out as a loud squawk): the last
// good one plays again, up to three times in a row; past that, or while the error rate stays high, the voice mutes.
#pragma once
#include <stdint.h>

typedef struct {
	uint32_t rate;		// the running bit error rate, Q16
	uint8_t have, reps;	// a good frame is kept; repeats in a row
	uint8_t last[49];	// the last good frame (49 AMBE+2 bits, or 8 IMBE words as 16 bytes)
	uint32_t repeats, mutes;	// counts, for Tools
} conceal_t;

enum { CONCEAL_PLAY = 0, CONCEAL_REPEAT = 1, CONCEAL_MUTE = 2 };

void conceal_reset(conceal_t *c);
// IMBE (P25 full rate, YSF VW): e0 the errors corrected in u0, et all corrected errors in the code word.
// The frame (8 int16 words) is replaced by the last good one on a repeat
int conceal_imbe(conceal_t *c, int16_t fv[8], int e0, int et);
// AMBE+2 (DMR, NXDN, YSF, dPMR): r is ambe_decode's result (-1: the first word beyond correction; else the corrected
// errors), e0 the errors corrected in the first word (ambe_e0). The 49 bits are replaced by the last good frame on a
// repeat
int conceal_ambe(conceal_t *c, uint8_t bits[49], int r, int e0);
