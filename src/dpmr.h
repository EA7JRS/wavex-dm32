// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: dPMR conventional voice receive (AMBE+2 through the codec)
#pragma once
#include <stdint.h>
// 1.5 (#83): id the caller's own ID, to the called ID (0: not both halves yet), as on the air (24 bits: chmode.h has
// the 7 digits a dPMR radio shows). 1.7: cc the channel (colour) code heard (-1 not yet), fmt the call's format (0 a
// call to all, 1 peer to peer), heads the headers read, ends the end frames
typedef struct { uint32_t frames, voice, bad, id, to; uint8_t active; int8_t cc; uint8_t fmt; uint32_t heads, ends; } dpmr_state_t;
extern dpmr_state_t dpmr;
void dpmr_start(void);
void dpmr_samples(const int16_t *x, int n);
void dpmr_poll(void);
