// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: the debug log. Text lines with the time since power-on, kept in RAM (the last 2 KB, always on);
// read on the cable with Settings > Cable = Debug log (115200 8N1, any serial terminal) or, with Cable = Network, at
// http://10.73.0.1/log. Lines are added from the main loop only (not from interrupts).
#pragma once
#include <stdint.h>
#define DLOG_N 2048			// (about 30 lines; RAM is short: the stack lives in what is left)
void dlog(const char *s);			// one line (no line end), stamped
// building a line: each returns the end; the buffer is the caller's (80 characters are plenty)
char *dl_s(char *p, const char *s);
char *dl_u(char *p, uint32_t v);
char *dl_i(char *p, int32_t v);
char *dl_mhz(char *p, uint32_t hz);		// 438.725000
char *dl_tenths(char *p, uint32_t v);		// 32 -> 3.2
uint32_t dlog_head(void);			// bytes written since power-on
int dlog_read(uint32_t from, char *out, int max);	// bytes from 'from' on (from too old: from the oldest kept)
uint32_t dlog_oldest(void);
char dlog_at(uint32_t pos);			// one byte ('.' if no longer kept)
uint32_t dlog_fix(uint32_t from);		// from, or (overwritten) the first whole line kept
void dlog_set_clock(uint32_t (*ms)(void));	// the time source (millis on the radio)
void dlog_tick(void);				// the watcher (dlog_watch.c): once a second, what changed
