// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32 1.7 (GitHub #167): waypoints, up to WP_MAX named places (saved from the GPS, typed in, or written by
// the PC over the cable), kept in one sector of the data flash (FLASH_WAYPT):
//   "WXWP", count (u16, informational), 10 bytes reserved, then 24-byte records from byte 16:
//   lat (i32, 1e-5 degree), lon (i32), name (12 bytes, ASCII, zero padded), flags (1), reserved (3)
//   A free record starts with FF FF FF FF. The radio reads WP_MAX records; the PC may write fewer.
// The three points of 1.6 and before (saved.x[230..253]) come over once, as "Point 1" to "Point 3".
#pragma once
#include <stdint.h>
#define WP_MAX 20
#define WP_NAME 12
typedef struct { int32_t lat, lon; char name[WP_NAME + 1]; uint8_t flags; } waypt_t;
void waypts_load(void);				// at power-on, and after the PC wrote them
int waypts_count(void);
const waypt_t *waypts_get(int i);		// 0..count-1, in the order kept
int waypts_add(const waypt_t *w);		// its index, -1 full or the flash wouldn't take it
int waypts_set(int i, const waypt_t *w);	// 1 saved
int waypts_del(int i);				// 1 saved (the ones after it move up)
int waypts_valid(int32_t lat, int32_t lon);	// a position the radio can use
