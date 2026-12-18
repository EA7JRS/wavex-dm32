// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 1.7: dPMR transmit, Mode 1 (peer to peer) voice: the header, superframes of AMBE+2 voice, the end frame.
// Symbols go to the physical layer (phy.c) at 4800 a second: each dPMR symbol (2400 a second) twice.
#pragma once
#include <stdint.h>

// IDs as they go on the air (24 bits: chmode.h turns the 7 digits a dPMR radio shows into them); cc the channel
// (colour) code 0-63
typedef struct { uint32_t own, dst; uint8_t cc; } dpmrtx_cfg_t;
typedef struct { uint32_t frames, voice, silence; } dpmrtx_stats_t;
extern dpmrtx_stats_t dpmrtx_stats;

void dpmrtx_start(const dpmrtx_cfg_t *c);
void dpmrtx_pcm(const int16_t *x, int n);	// microphone (interrupt)
void dpmrtx_poll(void);				// main loop: encode, build frames
void dpmrtx_stop(void);				// PTT up: the superframe is finished, then the end frame
int dpmrtx_chunk(uint8_t out[36]);		// physical layer interrupt: 1 / 2 (last) / 0
