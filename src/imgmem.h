// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: working RAM shared by decoders that run only inside their own apps, never two at once: SSTV
// (sstv.c) and SSDV (ssdv.c), the Images apps, and the 406 MHz beacon receiver (b406.c), Marine > Distress beacons.
// Each takes it (imgmem_owner) and starts clean when it finds another had it. Weak, so that a host test of one module
// links alone.
#pragma once
#include <stdint.h>
#define IMGMEM_N 2048
enum { IMG_NONE, IMG_SSTV, IMG_SSDV, IMG_B406 };
__attribute__((weak, aligned(4))) uint8_t imgmem[IMGMEM_N];
__attribute__((weak)) uint8_t imgmem_owner;
