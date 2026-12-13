// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32, APRS+: the inbox (inbox.h).
#include "inbox.h"
#include "flash.h"
#include <string.h>

inbox_t inbox[NINBOX];
int ninbox;
uint32_t inbox_seq;
static uint8_t c_hour, c_min;
static uint32_t c_mins;			// minutes since power on (for the ten-minute check)
void inbox_clock(int hour, int minute, uint32_t minutes) { c_hour = (uint8_t)hour; c_min = (uint8_t)minute; c_mins = minutes; }
static uint8_t c_day, c_month;
void inbox_date(int day, int month) { c_day = (uint8_t)day; c_month = (uint8_t)month; }

// ---- EA7JRS (OE1PNN bugs 41, 42): kept over power-off: a message or a missed call not read is still there at the
// next power-on. Two sectors used in turn (the newer good one read), written a minute after a change and at power-off
// (settings_flush), not more: a run of messages is one write ----
#define IN_MAGIC 0x31584E49u	// "INX1"
typedef struct { uint32_t magic, seq, n; inbox_t m[NINBOX]; uint32_t sum; } in_rec_t;
static uint32_t in_seq, in_wait; static uint8_t in_due;
static uint32_t in_sum(const in_rec_t *r) { const uint8_t *b = (const uint8_t *)r; uint32_t h = 2166136261u; for (unsigned i = 0; i < sizeof *r - 4; i++) h = (h ^ b[i]) * 16777619u; return h; }
static int in_get(uint32_t addr, in_rec_t *r) { return flash_read(addr, r, sizeof *r) && r->magic == IN_MAGIC && r->n <= NINBOX && r->sum == in_sum(r); }
static void in_changed(void) { in_due = 1; in_wait = 0; }
void inbox_load(void)
{
	in_rec_t a, b; int ga = in_get(FLASH_INBOX, &a), gb = in_get(FLASH_INBOX2, &b);
	const in_rec_t *r = ga && (!gb || a.seq >= b.seq) ? &a : gb ? &b : 0;
	if (!r) return;
	in_seq = r->seq; ninbox = (int)r->n;
	memcpy(inbox, r->m, sizeof inbox);
	for (int i = 0; i < ninbox; i++) { inbox[i].at_min = 0xFFFFFF00u; inbox[i].from[11] = 0; inbox[i].text[53] = 0; }	// (from before: never "the same one lately")
	if (ninbox) inbox_seq++;
}
void inbox_flush(void)
{
	if (!in_due) return;
	in_due = 0;
	in_rec_t r; memset(&r, 0, sizeof r);
	r.magic = IN_MAGIC; r.seq = ++in_seq; r.n = (uint32_t)ninbox; memcpy(r.m, inbox, sizeof inbox); r.sum = in_sum(&r);
	flash_save(r.seq & 1 ? FLASH_INBOX2 : FLASH_INBOX, &r, sizeof r);
}
void inbox_tick(uint32_t ms) { if (in_due && (in_wait += ms) >= 60000) inbox_flush(); }

static void copy(char *d, const char *s, int n)	// printable ASCII only, trailing spaces off
{
	int k = 0;
	for (; s && s[k] && k < n - 1; k++) d[k] = s[k] >= 32 && s[k] < 127 ? s[k] : ' ';
	while (k > 0 && d[k - 1] == ' ') k--;
	d[k] = 0;
}
void inbox_add(int type, const char *from, const char *text)
{
	char f[12], t[54];
	copy(f, from, sizeof f); copy(t, text, sizeof t);
	if (!t[0]) return;
	for (int i = 0; i < ninbox; i++)		// the same one again lately: once
		if (inbox[i].type == type && !strcmp(inbox[i].from, f) && !strcmp(inbox[i].text, t) && c_mins - inbox[i].at_min < 10) return;
	memmove(&inbox[1], &inbox[0], sizeof inbox[0] * (NINBOX - 1));
	inbox_t *m = &inbox[0];
	m->type = (uint8_t)type; m->hour = c_hour; m->minute = c_min; m->day = c_day; m->month = c_month; m->unread = 1; m->at_min = c_mins;
	strcpy(m->from, f); strcpy(m->text, t);
	if (ninbox < NINBOX) ninbox++;
	inbox_seq++; in_changed();
}
int inbox_unread(void) { int n = 0; for (int i = 0; i < ninbox; i++) n += inbox[i].unread; return n; }
void inbox_read(int i) { if (i >= 0 && i < ninbox && inbox[i].unread) { inbox[i].unread = 0; in_changed(); } }
const char *inbox_type_name(int type)
{
	static const char *const n[IN_NTYPES] = { "APRS", "POCSAG", "FLEX", "DMR", "WaveX", "D-STAR", "M17", "Call" };
	return type >= 0 && type < IN_NTYPES ? n[type] : "?";
}
