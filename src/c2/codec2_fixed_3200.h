// SPDX-License-Identifier: LGPL-2.1-only
// The integer Codec 2 3200 bit/s encoder (codec2_fixed_3200.c, from DM32-nxdn-p25 / Codec 2): its state
#pragma once
#include <stdint.h>
// (1.8 test8: 30 ms of history more for the pitch; the microphone's high pass; the noise floor's last 1.6 s)
struct CODEC2 { int16_t fixed_sn[480]; int32_t pv_min[8], hp_x[2], hp_y[2]; int16_t fixed_pitch; uint8_t pv_was, pv_n, pv_blk, pv_bin; };
void codec2_fixed_3200_init(struct CODEC2 *c2);
void codec2_fixed_3200_encode(struct CODEC2 *c2, unsigned char *bits, short speech[]);
