// Copyright (C) 2026 Manuel - EA7JRS. SPDX-License-Identifier: GPL-3.0-or-later
// The fork's own settings sector (src/xplus.c) on the PC, over a flash made here: read back, two sectors used in turn,
// the record from before (one sector, no count) taken over, and a power cut in the middle of a save (the sector erased,
// nothing written yet) leaving the last good copy.
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../src/xplus.h"
#include "../src/flash.h"

static uint8_t mem[2][4096];
static int cut;				// the next save: erase only (the power goes)
static int idx(uint32_t a) { return a == FLASH_XPLUS ? 0 : a == FLASH_XPLUS2 ? 1 : -1; }
int flash_read(uint32_t addr, void *buf, uint32_t len) { int i = idx(addr & ~0xFFFu); if (i < 0) return 0; memcpy(buf, mem[i] + (addr & 0xFFF), len); return 1; }
int flash_save(uint32_t addr, const void *buf, uint32_t len)
{
	int i = idx(addr); if (i < 0) return 0;
	memset(mem[i], 0xFF, 4096);
	if (cut) { cut = 0; return 0; }
	memcpy(mem[i], buf, len); return 1;
}
// a fresh start: the module reads the flash again (it keeps what it read until then)
#define RESTART() do { extern void xplus_test_reload(void); xplus_test_reload(); } while (0)

static int fails, n;
static void check(const char *what, int ok) { n++; if (ok) printf("ok   %s\n", what); else { printf("FAIL %s\n", what); fails++; } }

int main(void)
{
	memset(mem, 0xFF, sizeof mem);
	uint8_t z[XP_N] = { 0 };
	check("erased flash: all zero", !memcmp(xplus(), z, XP_N));
	xplus()[XP_APRSHZ] = 0x42; xplus_save();
	RESTART();
	check("saved, read back after a restart", xplus()[XP_APRSHZ] == 0x42);
	xplus()[XP_MMSI1] = 7; xplus_save();
	RESTART();
	check("the second save, in the other sector, read back", xplus()[XP_MMSI1] == 7 && xplus()[XP_APRSHZ] == 0x42);
	check("both sectors written in turn", mem[0][0] != 0xFF && mem[1][0] != 0xFF);
	xplus()[XP_MMSI1] = 9; cut = 1; xplus_save();	// the power goes in the middle of this save
	RESTART();
	check("a power cut while saving: the last good copy", xplus()[XP_MMSI1] == 7 && xplus()[XP_APRSHZ] == 0x42);
	xplus()[XP_MMSI1] = 11; xplus_save();
	RESTART();
	check("saving again after it", xplus()[XP_MMSI1] == 11);
	// the record from before: "PLUS", the bytes, its sum (FNV-1a), one sector
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic; uint8_t b[XP_N2]; uint32_t sum; } o = { 0x53554C50u, { 0 }, 0 };
	o.b[XP_APRSHZ] = 0x5A; uint32_t h = 2166136261u; for (int i = 0; i < XP_N2; i++) h = (h ^ o.b[i]) * 16777619u; o.sum = h;
	memcpy(mem[0], &o, sizeof o);
	RESTART();
	check("the record from before taken over", xplus()[XP_APRSHZ] == 0x5A);
	xplus()[XP_MMSI2] = 3; xplus_save();
	RESTART();
	check("  and saved on in the new way", xplus()[XP_APRSHZ] == 0x5A && xplus()[XP_MMSI2] == 3);
	mem[1][10] ^= 1;			// the newest copy damaged: the other one
	RESTART();
	check("a damaged newest copy: the one before", xplus()[XP_APRSHZ] == 0x5A && xplus()[XP_MMSI2] == 0);
	// EA7JRS: the 16-byte record with its count ("LPS2", 5.x) taken over into the 48 bytes
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_N2]; uint32_t sum; } o2 = { 0x3253504Cu, 5, { 0 }, 0 };
	o2.b[XP_MMSI1] = 0x33; o2.b[XP_APRSHZ] = 0x44; h = 2166136261u ^ 5; for (int i = 0; i < XP_N2; i++) h = (h ^ o2.b[i]) * 16777619u; o2.sum = h;
	memcpy(mem[1], &o2, sizeof o2);
	RESTART();
	check("the 16-byte record taken over, the new bytes zero", xplus()[XP_MMSI1] == 0x33 && xplus()[XP_APRSHZ] == 0x44 && xplus()[XP_SIDE] == 0 && xplus()[XP_N - 1] == 0);
	xplus()[XP_N - 1] = 0x77; xplus_save();
	RESTART();
	check("  and the new bytes saved and read back", xplus()[XP_N - 1] == 0x77 && xplus()[XP_MMSI1] == 0x33);
	// EA7JRS: the 48-byte record ("LPS3", the two sides) taken over into the 52 (the APRS FSK 4800 frequency)
	memset(mem, 0xFF, sizeof mem);
	struct { uint32_t magic, seq; uint8_t b[XP_N3]; uint32_t sum; } o3 = { 0x3353504Cu, 9, { 0 }, 0 };
	o3.b[XP_SIDE + 1] = 0x21; o3.b[XP_N3 - 1] = 0x22; h = 2166136261u ^ 9; for (int i = 0; i < XP_N3; i++) h = (h ^ o3.b[i]) * 16777619u; o3.sum = h;
	memcpy(mem[1], &o3, sizeof o3);
	RESTART();
	check("the 48-byte record taken over, the FSK frequency zero", xplus()[XP_SIDE + 1] == 0x21 && xplus()[XP_N3 - 1] == 0x22 && xplus()[XP_FSKHZ] == 0 && xplus()[XP_FSKHZ + 3] == 0);
	xplus()[XP_FSKHZ] = 0x5C; xplus_save();
	RESTART();
	check("  and the FSK frequency saved and read back", xplus()[XP_FSKHZ] == 0x5C && xplus()[XP_SIDE + 1] == 0x21);
	// saved later: nothing written until 3 s after the last change, then once
	xplus()[XP_SIDE] = 1; xplus_later(); xplus_tick(2000);
	xplus()[XP_SIDE] = 2; xplus_later(); xplus_tick(2900);
	RESTART();
	check("later: not yet written within 3 s of the last change", xplus()[XP_SIDE] == 0);
	xplus()[XP_SIDE] = 2; xplus_later(); xplus_tick(3000);
	RESTART();
	check("later: written 3 s after", xplus()[XP_SIDE] == 2);
	xplus()[XP_SIDE] = 3; xplus_later(); xplus_flush();
	RESTART();
	check("flush: written at once (power off)", xplus()[XP_SIDE] == 3);
	printf(fails ? "xplus_test: %d of %d failed\n" : "xplus_test: all %d passed\n", fails ? fails : n, n);
	return fails != 0;
}
