// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Motorola TMS (src/dmr_tms.c): the text as MOTOTRBO and BrandMeister send it, read back; the ACKs as RadioFoundry's
// captures show them (00 03 BF 00 0A for 10, 00 04 BF 00 9E 60 for 126)
#include <stdio.h>
#include <string.h>
#include "../src/dmr_tms.h"
static int fails, n;
static void check(const char *what, int ok) { n++; if (!ok) { printf("FAIL %s\n", what); fails++; } }
int main(void)
{
	uint8_t b[300]; char t[80]; int ack, seq;
	int m = dmr_tms_text("Hello from WaveX", 7, 1, b, sizeof b);
	check("layout", m == 6 + 32 && b[0] == 0 && b[1] == m - 2 && b[2] == 0xE0 && b[3] == 0 && b[4] == 0x87 && b[5] == 0x04 && b[6] == 'H' && b[7] == 0);
	check("read back", dmr_tms_parse(b, m, t, sizeof t, &ack, &seq) == 1 && !strcmp(t, "Hello from WaveX") && ack == 1 && seq == 7);
	// as a MOTOTRBO radio sends it, with an address (size 4)
	uint8_t r[40] = { 0x00, 0x00, 0xE0, 0x04, 0x0C, 0x30, 0xA0, 0x10, 0x85, 0x04, 'O', 0, 'K', 0 };
	r[1] = 14 - 2;
	check("with an address", dmr_tms_parse(r, 14, t, sizeof t, &ack, &seq) == 1 && !strcmp(t, "OK") && seq == 5);
	check("ACK 10", dmr_tms_ack(10, b) == 5 && !memcmp(b, "\x00\x03\xBF\x00\x0A", 5));
	check("ACK 126", dmr_tms_ack(126, b) == 6 && !memcmp(b, "\x00\x04\xBF\x00\x9E\x60", 6));
	check("an ACK read as one", dmr_tms_parse((const uint8_t *)"\x00\x03\xBF\x00\x0A", 5, t, sizeof t, &ack, &seq) == 2);
	check("an ACK 126 read back", dmr_tms_parse((const uint8_t *)"\x00\x04\xBF\x00\x9E\x60", 6, t, sizeof t, &ack, &seq) == 2 && seq == 126);
	check("an ACK with 0x9F (other MOTOTRBO gear)", dmr_tms_parse((const uint8_t *)"\x00\x03\x9F\x00\x0A", 5, t, sizeof t, &ack, &seq) == 2);
	m = dmr_tms_text("no ack", 1, 0, b, sizeof b);
	check("no ACK wanted: A0", b[2] == 0xA0 && dmr_tms_parse(b, m, t, sizeof t, &ack, &seq) == 1 && ack == 0);
	if (fails) { printf("dmr_tms_test: %d of %d failed\n", fails, n); return 1; }
	printf("dmr_tms_test: all %d passed\n", n);
	return 0;
}
