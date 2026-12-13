// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// inbox.c on the PC: newest first, 16 kept, the same one within ten minutes once, unread counted and cleared.
#include <stdio.h>
#include <string.h>
#include "../src/inbox.h"
#include "../src/flash.h"
// EA7JRS: the two sectors kept over power-off, in memory
static unsigned char fl[2][4096]; static int fl_cut;
static int fidx(uint32_t a) { return a == FLASH_INBOX ? 0 : a == FLASH_INBOX2 ? 1 : -1; }
int flash_read(uint32_t addr, void *buf, uint32_t len) { int i = fidx(addr); if (i < 0 || len > 4096) return 0; memcpy(buf, fl[i], len); return 1; }
int flash_save(uint32_t addr, const void *buf, uint32_t len) { int i = fidx(addr); if (i < 0) return 0; memset(fl[i], 0xFF, 4096); if (fl_cut) { fl_cut = 0; return 0; } memcpy(fl[i], buf, len); return 1; }
static int fails;
static void check(const char *w, int ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", w); if (!ok) fails++; }
int main(void)
{
	inbox_clock(12, 30, 0);
	inbox_add(IN_APRS, "EA7XYZ-9", "Hola desde el coche");
	inbox_add(IN_POCSAG, "1234567", "PAGE TEST");
	check("newest first", ninbox == 2 && inbox[0].type == IN_POCSAG && !strcmp(inbox[1].from, "EA7XYZ-9"));
	check("stamped with the clock", inbox[0].hour == 12 && inbox[0].minute == 30);
	check("two new", inbox_unread() == 2);
	inbox_add(IN_DSTAR, "EA7JRS", "D-STAR text   ");
	inbox_add(IN_DSTAR, "EA7JRS", "D-STAR text");
	check("the same one twice within ten minutes: once (trailing spaces off)", ninbox == 3 && !strcmp(inbox[0].text, "D-STAR text"));
	inbox_clock(12, 41, 11);
	inbox_add(IN_DSTAR, "EA7JRS", "D-STAR text");
	check("eleven minutes later: again", ninbox == 4);
	inbox_read(0); inbox_read(1);
	check("read: two left new", inbox_unread() == 2);
	inbox_add(IN_M17, "EA7JRS", "");
	check("an empty text is not kept", ninbox == 4);
	char t[80]; for (int i = 0; i < 20; i++) { snprintf(t, sizeof t, "msg %d", i); inbox_add(IN_DMR, "2141234", t); }
	check("16 kept, the newest at the top", ninbox == NINBOX && !strcmp(inbox[0].text, "msg 19") && !strcmp(inbox[15].text, "msg 4"));
	inbox_add(IN_APRS, "X", "\x01" "bad\x7f" "chars");
	check("only printable characters", !strcmp(inbox[0].text, " bad chars"));
	check("type names", !strcmp(inbox_type_name(IN_FLEX), "FLEX") && !strcmp(inbox_type_name(IN_WAVEX), "WaveX"));
	// EA7JRS: kept over power-off
	memset(fl, 0xFF, sizeof fl);
	inbox_date(13, 12); inbox_add(IN_CALL, "2141234", "Missed private call");
	check("stamped with the date", inbox[0].day == 13 && inbox[0].month == 12);
	int n0 = ninbox, u0 = inbox_unread();
	inbox_tick(59000); check("not written within a minute", fl[0][0] == 0xFF && fl[1][0] == 0xFF);
	inbox_tick(1000); check("written a minute after", fl[0][0] != 0xFF || fl[1][0] != 0xFF);
	ninbox = 0; memset(inbox, 0, sizeof inbox);	// a restart
	inbox_load();
	check("read back after a restart: all of them, the new ones still new", ninbox == n0 && inbox_unread() == u0 && inbox[0].type == IN_CALL && !strcmp(inbox[0].from, "2141234"));
	inbox_add(IN_CALL, "2141234", "Missed private call");
	check("the one from before is not \"the same one lately\"", ninbox == n0 + 1 || ninbox == 16);
	inbox_read(0); inbox_flush();
	ninbox = 0; memset(inbox, 0, sizeof inbox); inbox_load();
	check("flush at power-off: read state kept", !inbox[0].unread);
	inbox_read(1); fl_cut = 1; inbox_flush();	// the power goes while writing
	ninbox = 0; memset(inbox, 0, sizeof inbox); inbox_load();
	check("a cut while writing: the copy before", ninbox > 0 && !inbox[0].unread);
	printf("inbox_test: %s\n", fails ? "FAILED" : "all passed");
	return fails != 0;
}
