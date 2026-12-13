// Copyright (C) 2026 Manuel - EA7JRS. SPDX-License-Identifier: GPL-3.0-or-later
// The extra settings (src/xplus.c) on the PC, over a flash made here: read back, two sectors used in turn, damaged
// copies, and a power cut in the middle of a save (the sector erased, nothing written yet) leaving the last good copy.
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
static int xplus_newest(void) { uint32_t s0, s1; memcpy(&s0, mem[0] + 4, 4); memcpy(&s1, mem[1] + 4, 4); return s1 > s0 ? 1 : 0; }
static void check(const char *what, int ok) { n++; if (ok) printf("ok   %s\n", what); else { printf("FAIL %s\n", what); fails++; } }

int main(void)
{
	memset(mem, 0xFF, sizeof mem);
	uint8_t z[XP_N] = { 0 };
	check("erased flash: all zero", !memcmp(xplus(), z, XP_N));
	xplus()[XP_MMSI2] = 0x42; xplus_save();
	RESTART();
	check("saved, read back after a restart", xplus()[XP_MMSI2] == 0x42);
	xplus()[XP_MMSI1] = 7; xplus_save();
	RESTART();
	check("the second save, in the other sector, read back", xplus()[XP_MMSI1] == 7 && xplus()[XP_MMSI2] == 0x42);
	check("both sectors written in turn", mem[0][0] != 0xFF && mem[1][0] != 0xFF);
	xplus()[XP_MMSI1] = 9; cut = 1; xplus_save();	// the power goes in the middle of this save
	RESTART();
	check("a power cut while saving: the last good copy", xplus()[XP_MMSI1] == 7 && xplus()[XP_MMSI2] == 0x42);
	xplus()[XP_MMSI1] = 11; xplus_save();
	RESTART();
	check("saving again after it", xplus()[XP_MMSI1] == 11);
	mem[0][10] ^= 1; mem[1][10] ^= 1;	// both damaged: all zero
	RESTART();
	check("both copies damaged: all zero", !memcmp(xplus(), z, XP_N));
	xplus()[XP_MMSI2] = 3; xplus_save();
	RESTART();
	check("  and saved on after it", xplus()[XP_MMSI2] == 3);
	mem[0][10] ^= 1; mem[1][10] ^= 1;
	xplus()[XP_MMSI2] = 4; xplus_save(); xplus()[XP_MMSI2] = 5; xplus_save();
	mem[(xplus_newest())][12] ^= 1;	// the newest copy damaged: the other one
	RESTART();
	check("a damaged newest copy: the one before", xplus()[XP_MMSI2] == 4);
	printf(fails ? "xplus_test: %d of %d failed\n" : "xplus_test: all %d passed\n", fails ? fails : n, n);
	return fails != 0;
}
