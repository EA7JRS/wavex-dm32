// host test: chans.c editing (insert/remove/move across the two member sectors), against a model
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/chans.h"
#include "../src/flash.h"
static unsigned char fl[0x30000];
uint8_t port_sect[4096];
int flash_read(uint32_t a, void *b, uint32_t n) { if (a < FLASH_CH || a + n > FLASH_CH_END) { memset(b, 0xFF, n); return 1; } memcpy(b, fl + a - FLASH_CH, n); return 1; }
int flash_save(uint32_t a, const void *b, uint32_t n) { if (a < FLASH_CH || a + n > FLASH_CH_END || (a & 4095)) { printf("bad save %x\n", a); exit(1); } memcpy(fl + a - FLASH_CH, b, n); return 1; }
#define MZ 6
static int model[MZ][3000], mn[MZ]; static unsigned id;
static void check(const char *what) {
	for (int z = 0; z < MZ; z++) {
		if (chans_zone_len(z) != mn[z]) { printf("%s: zone %d len %d want %d\n", what, z, chans_zone_len(z), mn[z]); exit(1); }
		for (int i = 0; i < mn[z]; i++) { const chan_t *c = chans_get(z, i); if (c->rx != (uint32_t)model[z][i]) { printf("%s: zone %d ch %d rx %u want %d\n", what, z, i, c->rx, model[z][i]); exit(1); } }
	}
}
int main(void) {
	memset(fl, 0x5A, sizeof fl);			// old ID-database bytes in the area
	chans_load(); if (chans_zones()) return 1;
	char nm[8]; for (int z = 0; z < MZ; z++) { sprintf(nm, "Z%d", z); if (chans_new_zone(nm) != z) { printf("zone\n"); return 1; } }
	srand(7);
	for (int step = 0; step < 6000; step++) {
		int z = rand() % MZ, op = rand() % 10;
		if (op < 6 || mn[z] == 0) {
			int at = mn[z] ? rand() % (mn[z] + 1) : 0;
			chan_t c; memset(&c, 0, sizeof c); strcpy(c.name, "x"); c.rx = 100000000 + ++id; c.tx = c.rx; c.cc = 1; c.ts = 1;
			if (!chans_add(z, at, &c)) { int tot = 0; for (int k = 0; k < MZ; k++) tot += mn[k]; if (tot >= CH_RECS || tot >= CH_MEMBERS) continue; printf("add failed at %d (tot %d)\n", step, tot); return 1; }
			memmove(&model[z][at + 1], &model[z][at], sizeof(int) * (mn[z] - at)); model[z][at] = (int)c.rx; mn[z]++;
		} else if (op < 8) {
			int i = rand() % mn[z]; if (!chans_remove(z, i)) { printf("rm fail\n"); return 1; }
			memmove(&model[z][i], &model[z][i + 1], sizeof(int) * (mn[z] - i - 1)); mn[z]--;
		} else {
			int i = rand() % mn[z], to = rand() % mn[z]; if (!chans_move(z, i, to)) { printf("mv fail\n"); return 1; }
			int v = model[z][i]; memmove(&model[z][i], &model[z][i + 1], sizeof(int) * (mn[z] - i - 1)); memmove(&model[z][to + 1], &model[z][to], sizeof(int) * (mn[z] - 1 - to)); model[z][to] = v;
		}
		if (step % 97 == 0) { check("live"); chans_load(); check("reload"); }
	}
	check("end"); int tot = 0; for (int k = 0; k < MZ; k++) tot += mn[k];
	printf("ok: %d channels in %d zones, records in use %d\n", tot, MZ, chans_total());
	return chans_total() == tot ? 0 : 1;
}
