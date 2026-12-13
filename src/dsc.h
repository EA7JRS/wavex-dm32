// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: Digital Selective Calling on VHF channel 70 (ITU-R M.493: 1200 baud, 1300 Hz = binary 1, 2100 Hz =
// binary 0, on FM), receive only, from the flat discriminator audio (8 kHz). As the APRS LoRa+ app decodes it (its Dsc):
// the symbol layout, the phasing, the time diversity with soft decisions and the fields after SDRangel's DSC decoder
// (Jon Beniston M7RCE, GPL-3.0-or-later), written again; relays, acknowledgements and positions as M.493 gives them.
#pragma once
#include <stdint.h>

#define DSC_CH70_HZ 156525000u
#define NDSC 8				// calls kept

enum { DSC_FMT_AREA = 102, DSC_FMT_DISTRESS = 112, DSC_FMT_GROUP = 114, DSC_FMT_ALL = 116, DSC_FMT_INDIV = 120, DSC_FMT_AUTO = 123 };
enum { DSC_CAT_ROUTINE = 100, DSC_CAT_SAFETY = 108, DSC_CAT_URGENCY = 110, DSC_CAT_DISTRESS = 112 };
enum { DSC_EOS_REQ = 117, DSC_EOS_ACK = 122, DSC_EOS = 127 };
#define DSC_MAXSYM 42

typedef struct {
	uint8_t fmt, cat, tc1, tc2, nature, sub, eos;	// tc1, tc2, nature, sub: 0 when not in the call
	uint8_t valid, has_pos, has_area, errors;
	uint32_t self, addr, distress;	// MMSIs (9 digits; a coast station starts 00, a group 0); 0: not in the call
	int32_t lat_e5, lon_e5;		// degrees x 100000 (has_pos)
	int16_t utc;			// the position's time, hhmm; -1 not given
	uint16_t rx_ch, tx_ch;		// VHF channels proposed (0: none)
	uint32_t rx_hz, tx_hz;		// MF / HF frequencies proposed (0: none)
	int8_t area_la; int16_t area_lo; uint8_t area_dla, area_dlo;	// an area call: its NW corner and size, degrees
} dsc_call_t;

typedef struct { dsc_call_t c; uint32_t key; uint16_t count; uint32_t first_s, last_s; } dsc_heard_t;
extern dsc_heard_t dsc_list[NDSC];
extern int ndsc;
extern uint32_t dsc_calls, dsc_bad;	// calls read, and of them the ones that failed their checks

void dsc_start(void);
void dsc_samples(const int16_t *x, int n);
void dsc_tick_s(uint32_t s);		// seconds, for the ages and repeats
int dsc_new(void);			// the index of a call new since the last ask (a repeat in 10 min is not new), or -1
int dsc_parse(const uint8_t *sym, int n, dsc_call_t *c);	// a call's symbols (0xFF unreadable): 1 valid
int dsc_alarm(const dsc_call_t *c);	// distress (an alert, a relay, an acknowledgement) or urgency
uint32_t dsc_ship(const dsc_call_t *c);	// the ship in distress: the sender of an alert, the one a relay names; else the sender
const char *dsc_fmt_name(int f);
const char *dsc_cat_name(int c);
const char *dsc_nature_name(int n);
const char *dsc_tc1_name(int t);
const char *dsc_mmsi_kind(uint32_t m);	// "coast station", "group", "SAR aircraft", "ship"...
char *dsc_mmsi(char *p, uint32_t m);	// the 9 digits
uint32_t dsc_ch_hz(int ch);		// a marine VHF channel: the frequency a ship hears (0: not one)
int dsc_for_me(const dsc_call_t *c, uint32_t mmsi, int have_pos, int32_t lat_e5, int32_t lon_e5);	// to this MMSI, or an area call over it

// tests: the 10-bit words, and calls built and sent as M.493 sends them
int dsc_codeword(int sym);
int dsc_symbol_of(int word);
void dsc_inject(const uint8_t *sym, int n);	// a call's symbols, as if heard
