// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: POCSAG pager decoding (512 and 1200 baud) from the receive audio
#pragma once
#include <stdint.h>
#define NPAGERMSG 12
typedef struct { uint32_t ric; uint8_t func, hour, minute, baud; char text[41]; } page_t;
extern page_t pages[NPAGERMSG];
extern int npages;
extern uint32_t pocsag_syncs;
void pocsag_samples(const int16_t *s, int n);
int pocsag_new(void);
