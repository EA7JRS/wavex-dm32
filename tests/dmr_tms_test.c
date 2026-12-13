// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Motorola TMS (src/dmr_tms.c): texts as MOTOTRBO radios and BrandMeister send them, without and with an address,
// read back; ACKs (00 03 BF 00 0A for 10, 00 04 BF 00 9E 60 for 126, as RadioFoundry's captures show) are not texts
#include <stdio.h>
#include <string.h>
#include "../src/dmr_tms.h"
static int fails, n;
static void check(const char *what, int ok) { n++; if (!ok) { printf("FAIL %s\n", what); fails++; } }
int main(void)
{
	char t[80]; int ack, seq;
	// no address: E0 00, sequence 7, encoding 04, "Hello"
	uint8_t a[40] = { 0, 0, 0xE0, 0x00, 0x87, 0x04, 'H', 0, 'e', 0, 'l', 0, 'l', 0, 'o', 0 }; a[1] = 16 - 2;
	check("no address", dmr_tms_parse(a, 16, t, sizeof t, &ack, &seq) == 1 && !strcmp(t, "Hello") && ack == 1 && seq == 7);
	// with an address (size 4), no ACK wanted
	uint8_t r[40] = { 0, 0, 0xA0, 0x04, 0x0C, 0x30, 0xA0, 0x10, 0x85, 0x04, 'O', 0, 'K', 0 }; r[1] = 14 - 2;
	check("with an address", dmr_tms_parse(r, 14, t, sizeof t, &ack, &seq) == 1 && !strcmp(t, "OK") && ack == 0 && seq == 5);
	// the length says where it ends, whatever padding follows
	uint8_t p[40] = { 0, 8, 0xA0, 0x00, 0x81, 0x04, 'H', 0, 'i', 0, 'X', 0, 'Y', 0 };
	check("ends at its length", dmr_tms_parse(p, 14, t, sizeof t, &ack, &seq) == 1 && !strcmp(t, "Hi"));
	check("an ACK is not a text", dmr_tms_parse((const uint8_t *)"\x00\x03\xBF\x00\x0A", 5, t, sizeof t, &ack, &seq) == 2 && seq == 10);
	check("an ACK 126", dmr_tms_parse((const uint8_t *)"\x00\x04\xBF\x00\x9E\x60", 6, t, sizeof t, &ack, &seq) == 2 && seq == 126);
	check("an ACK with 0x9F (other MOTOTRBO gear)", dmr_tms_parse((const uint8_t *)"\x00\x03\x9F\x00\x0A", 5, t, sizeof t, &ack, &seq) == 2);
	check("too short", dmr_tms_parse((const uint8_t *)"\x00\x01\xA0", 3, t, sizeof t, &ack, &seq) == 0);
	if (fails) { printf("dmr_tms_test: %d of %d failed\n", fails, n); return 1; }
	printf("dmr_tms_test: all %d passed\n", n);
	return 0;
}
