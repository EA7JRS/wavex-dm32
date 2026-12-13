// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: Motorola TMS text messages (UDP 4007), the layout MOTOTRBO radios and BrandMeister's SMS service use, as
// RadioFoundry documents it (docs/spec/dmr-data.md 5.1, MIT): the length (2 octets, what follows), the header (0x80 a
// sequence octet follows, 0x40 ACK wanted, 0x20 in every TMS, the low 5 bits the type: 0 text, 0x1F ACK), the address
// size and address, the sequence and encoding octets (each with an extension bit 0x80), then the text in UTF-16LE.
#pragma once
#include <stdint.h>
// A TMS datagram's payload: 1 text (t filled, *ack_wanted), 2 an ACK, 0 neither; *seq its sequence number
int dmr_tms_parse(const uint8_t *u, int n, char *t, int max, int *ack_wanted, int *seq);
int dmr_tms_text(const char *text, int seq, int ack_wanted, uint8_t *out, int max);	// its length
int dmr_tms_ack(int seq, uint8_t *out);			// the ACK for sequence seq: its length
