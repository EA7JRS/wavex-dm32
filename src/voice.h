// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: decoded digital voice to the speaker, through the modem's prompt FIFO (DMR, NXDN, P25)
#pragma once
#include <stdint.h>
void voice_init(void);			// the 2 ms feeder timer (once)
int voice_room(void);			// room for another 160-sample frame
void voice_out(const int16_t *pcm);	// one 20 ms frame of decoded voice (filtered, level matched); playing starts after two are queued
void voice_beep_level(int v);		// EA7JRS: 0 Mid, 1 Low, 2 High (Settings > Beep level)
void voice_tone(const int16_t *pcm);	// EA7JRS: one 20 ms frame of a beep, as it is
void voice_feed(const int16_t *x, int n);	// EA7JRS: analog audio through the processor (adsp.c), any length
void voice_feed_reset(void);
uint32_t voice_gaps(void);		// EA7JRS: mid-call gaps in the voice since power on
int voice_margin_ms(void);		// EA7JRS: the start margin it learned (40 .. 120 ms)
void voice_idle_check(void);		// stops the speaker 200 ms after the last frame
void voice_stop(void);
void voice_agc(int on);			// Settings > Digital level: automatic gain on
void voice_gain_db(int db);		// EA7JRS (#76): the fixed gain with the AGC off, -6 .. +12 dB in steps of 3
