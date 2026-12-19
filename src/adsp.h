// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: the analog receive audio through the processor (Settings > Analog DSP). The FD6818's audio comes
// in through the HR_C7000 (the decoders' route, 8 kHz) and goes out by the digital voice path (voice.c: its voice band
// filter, level match and soft limiter), instead of from the chip straight to the speaker. On top of that:
//  - CW: a 700 Hz band pass (two sections, about 225 Hz wide): only the note, the rest of the 1.7 kHz filter's hiss out
//  - Notch: an adaptive line enhancer's error (NLMS, 32 taps, 6 ms delay): steady tones (a carrier's whistle, a
//    heterodyne) are predicted and taken away; speech, which changes, is not
//  - Noise reduction: the same predictor with a short delay, its prediction kept (NLMS, 32 taps, 10 samples): what is
//    correlated (speech, a CW note) passes, noise is lowered (delay 1.25 ms, so band-limited noise is not predicted)
// Integer only; about 3 % of the processor with both on. Experimental (Off by default): the HR_C7000 playing while it
// takes the FM receive audio is the route the digital modes use, here for analog
#pragma once
#include <stdint.h>
enum { ADSP_OFF, ADSP_CLEAN, ADSP_NOTCH, ADSP_NR, ADSP_BOTH, ADSP_NR2, ADSP_BOTH2, ADSP_N };	// NR2: spectral (adsp.c)
void adsp_cw(int width, int pitch);	// Settings > CW filter (0 225, 1 100, 2 500 Hz) and CW pitch (0 700, 1 600, 2 800 Hz)
void adsp_opts(int blanker, int agc);	// Settings > Blanker, DSP AGC (AM, SSB, CW)
void adsp_set(int mode);		// Settings > Analog DSP
int adsp_mode(void);
void adsp_reset(void);			// a new signal: the filters and predictors from rest
void adsp_run(int16_t *x, int n, int cw);	// in place; cw: 0 FM, 1 CW BP, 2 SSB 300-2700 Hz BP, 3 AM 300 Hz HP, 4 AM 300-2500 Hz (8.33 kHz channels)
