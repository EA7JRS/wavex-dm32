// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX+ DM-32: Lightweight ROM-only multi-language UI engine
// (English, Español, Català, Português, Français, Italiano, Deutsch).
// Zero extra static RAM (only 1 byte active language index); full UTF-8 Latin-1 strings.
#pragma once
#include <stdint.h>

enum {
	LANG_EN = 0,
	LANG_ES = 1,
	LANG_CA = 2,
	LANG_PT = 3,
	LANG_FR = 4,
	LANG_IT = 5,
	LANG_DE = 6,
	NLANG   = 7
};

void lang_set(int id);
int  lang_get(void);

// Translate an English UI string to the active language.
// Returns s unchanged for LANG_EN or if s is not in the static dictionary (e.g. callsigns, frequencies).
const char *tr(const char *s);
