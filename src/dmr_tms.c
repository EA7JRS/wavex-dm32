// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: Motorola TMS text messages (see dmr_tms.h)
#include "dmr_tms.h"

int dmr_tms_parse(const uint8_t *u, int n, char *t, int max, int *ack_wanted, int *seq)
{
	if (n < 4 || max < 1) return 0;
	int end = (u[0] << 8 | u[1]) + 2; if (end > n) end = n;
	int h = u[2], i = 4 + u[3];				// past the address
	*ack_wanted = (h & 0x40) != 0; *seq = 0; t[0] = 0;
	if ((h & 0x80) && i < end) { *seq = u[i] & 0x1F; if ((u[i] & 0x80) && i + 1 < end) *seq |= u[i + 1] & 0x60; }
	if ((h & 0x1F) == 0x1F) return 2;
	if (h & 0x1F) return 0;					// a control PDU, not a simple text
	if (h & 0x80) while (i < end) if (!(u[i++] & 0x80)) break;	// the sequence and encoding octets
	int k = 0;
	for (; i + 1 < end && k < max - 1; i += 2) {
		unsigned c = (unsigned)(u[i] | u[i + 1] << 8);
		if (!c) break;
		t[k++] = (char)(c >= 32 && c < 127 ? c : '?');
	}
	t[k] = 0;
	return 1;
}
