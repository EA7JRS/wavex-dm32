// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: APRS on 2-level FSK at 4800 bit/s, so the DM-32 and the APRS LoRa+ trackers (their APRS FSK
// profile with the bit rate at 4.8 kbps and the deviation at 1.2 kHz) hear each other on UHF. The DM-32 can't make
// G3RUH 9600 (its HR_C7000 modem sends 4800 symbols a second, its FM audio is voice band) and the trackers' LoRa chips
// can't make AFSK 1200; both can make this. On the air it is the tracker's G3RUH format at half the speed:
//  - AX.25 and FX.25: HDLC, NRZI, then the G3RUH scrambler (x^17 + x^12 + 1), as ax25_g3ruh.cpp's g3ruhEncode
//  - IL2P+CRC: neither NRZI nor the scrambler (IL2P has its own), as Dire Wolf and the trackers send it
// Transmit: one bit a symbol on the HR_C7000's physical layer (1: +3, 0: -3; 1200 Hz deviation, as D-STAR's GMSK).
// Receive: the flat discriminator audio at 24 kHz (the tap, as the 4FSK modes), 5 samples a bit. Not standard APRS:
// other radios don't hear it (AFSK 1200 stays the APRS of every other radio)
#pragma once
#include <stdint.h>
#include "ax25.h"

#define FSK48_BAUD 4800
#define FSK48_DEV 1200			// Hz, the outer symbols' deviation (the tracker: 1.2 kHz, GFSK BT 0.5)
#define FSK48_FS 24000			// the tap's samples a second

// transmit: the frame's symbols into the shared queue (txq.h), lead_ms of flags (IL2P: 0x55 bytes) before it.
// Returns the symbols queued (a whole number of 144-symbol chunks), 0 if it can't
int fsk48_tx_build(const uint8_t *frame, int len, int fec, int lead_ms);
int fsk48_chunk(uint8_t out[36]);	// the physical layer's source (phy.h): 1 a chunk, 2 the last one, 0 none

// receive
typedef struct { uint32_t bits, flags, frames, ax25, fx25, il2p, fixed; } fsk48_stats_t;
extern fsk48_stats_t fsk48_stats;
void fsk48_rx_start(ax25_fec_t *fec, ax25_rx_fn cb, void *ctx);	// fec: the FX.25 / IL2P decoders' RAM (0: AX.25 only)
void fsk48_samples(const int16_t *x, int n);
int fsk48_busy(void);			// a packet is coming in (flags heard in the last 250 ms, or a frame under way)
