// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include "sgp4.h"
#define MAXSATS 10
typedef struct { const char *name, *l1, *l2; uint32_t down, up; uint16_t tone; const char *note; } satdef_t;
extern int nsats;
#define NSATS nsats
typedef struct { int state; double rise_jd, max_jd, set_jd; double max_el; } pass_t;
extern satdef_t satdefs[MAXSATS];
extern sat_t sats[MAXSATS];
extern pass_t passes[MAXSATS];
int sats_from_web(void);		// 1: the list came from the website (My radio > Satellites)
void sats_init(void);
void sats_step(double jd_now, double lat, double lon, int budget);	// pass search, budget look() calls
void sats_reset(void);
uint32_t doppler(uint32_t hz, double rate_kms, int uplink);
