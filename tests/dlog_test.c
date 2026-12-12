// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The debug log (src/dlog.c, src/dlog_watch.c) on the PC: a made-up few minutes of the radio (tuning, an M17 call
// with its counts, a transmission, APRS, NXDN) through the watcher, the lines printed, and the ring checked: that it
// keeps the last 2 KB, that a reader that fell behind starts on a whole line, and that nothing is logged when nothing
// happens. -q: only the checks.
#include <stdio.h>
#include <string.h>
#include "dlog.h"
#include "ui.h"
#include "rf.h"
#include "m17.h"
#include "nxdn.h"
#include "p25.h"
#include "dmr.h"
#include "ysf.h"
#include "dstar.h"
#include "dpmr.h"
#include "fsk4.h"
#include "afsk.h"
#include "pocsag.h"
#include "b406.h"

// what the watcher reads
radio_view_t rv; rf_status_t rf;
m17_state_t m17; nxdn_state_t nxdn; p25_state_t p25; dmr_stats_t dmr_stats; dmr_call_t dmr_call; ysf_state_t ysf;
dstar_state_t dstar; dpmr_state_t dpmr; afsk_stats_t afsk_stats;
uint32_t fsk4_syncs, fsk4_lost, pocsag_syncs, b406_syncs, b406_bad, nxdn_fec_ok;
static uint32_t now_ms = 1500, pictures;
uint32_t millis(void) { return now_ms; }
int radio_tx_mw(void) { return 5000; }
uint32_t sstv_count(void) { return pictures; }

static void run(int ms) { for (int t = 0; t < ms; t += 10) { now_ms += 10; dlog_tick(); } }
static int fails;
static void check(int ok, const char *what) { if (!ok) { printf("FAIL %s\n", what); fails++; } }
static int count(const char *s, const char *what) { int n = 0; for (const char *p = s; (p = strstr(p, what)); p++) n++; return n; }

int main(int argc, char **argv)
{
	int quiet = argc > 1 && !strcmp(argv[1], "-q");
	static char all[DLOG_N + 1];
	rv.hz = 438725000; rv.mode = 7; rv.ch = 12; strcpy(rv.name, "M17 Sevilla"); rv.battery_mv = 7920; rv.battery = 84;
	run(2000);
	// an M17 call: 3 s of frames
	rv.rx = 1; rf.dbm = -97; m17.active = 1; strcpy(m17.src, "EA7JRS"); strcpy(m17.dst, "ALL"); m17.can = 0;
	for (int s = 0; s < 3; s++) { m17.frames += 25; m17.voice += 24; m17.lich_ok += 5; m17.bad += s; fsk4_syncs += 1; run(1000); }
	m17.lsf_ok++; run(1000);
	rv.rx = 0; m17.active = 0; run(1500);
	// a reply
	rv.tx = 1; rv.tx_hz = 438725000; run(3200); rv.tx = 0; run(1000);
	// nothing for a minute: nothing logged
	uint32_t before = dlog_head(); run(60000);
	check(dlog_head() == before, "quiet: nothing logged");
	// APRS on the VFO, then NXDN 9600
	rv.hz = 144800000; rv.mode = 0; rv.ch = 0; run(500);
	afsk_stats.frames[0] += 2; afsk_stats.frames[2] += 1; afsk_stats.fixed += 1; run(1000);
	rv.hz = 446006250; rv.mode = 4; rv.ch = 0; run(500);
	rv.rx = 1; rf.dbm = -104; nxdn.active = 1; nxdn.ran = 1; nxdn.src = 3021; nxdn.dst = 100; nxdn.group = 1;
	for (int s = 0; s < 2; s++) { nxdn.frames += 12; nxdn.voice += 11; nxdn_fec_ok += 10; nxdn.bad_frames += 2; nxdn.bad_lich += 1; fsk4_syncs += 2; fsk4_lost += s; run(1000); }
	rv.rx = 0; nxdn.active = 0; run(1000);
	b406_syncs += 3; b406_bad += 1; run(1000);
	now_ms += 300000; run(1000);			// the battery line, after 5 minutes
	int n = dlog_read(0, all, DLOG_N); all[n] = 0;
	if (!quiet) fputs(all, stdout);
	check(strstr(all, "RX 438.725000 M17 ch 12 M17") != 0, "tuning line");
	check(count(all, "M17 EA7JRS > ALL CAN 0") == 1, "the caller once per call");
	check(strstr(all, "M17 frames 25 voice 24 lich 5 | sync 1 | -97 dBm") != 0, "M17 counts");
	check(strstr(all, "TX 438.725000 M17 5.0 W") != 0 && strstr(all, "TX end, 3.2 s") != 0, "transmit");
	check(strstr(all, "APRS AX.25 2 IL2P 1 fixed 1") != 0, "APRS");
	check(strstr(all, "NXDN96 frames 12 voice 11 fec-ok 10 lich-bad 1 bad 2 | sync 2 | -104 dBm") != 0, "NXDN counts");
	check(strstr(all, "NXDN RAN 1 3021 > TG 100") != 0, "NXDN caller");
	check(strstr(all, "406 MHz sync 3 bch-bad 1") != 0, "406");
	check(strstr(all, "battery 7.92 V 84 %") != 0, "battery");
	check(strstr(all, "signal gone, 4.0 s") != 0, "signal time");
	// the ring: past 2 KB, a reader from 0 gets whole lines and the newest
	for (int i = 0; i < 100; i++) { char t[40], *p = dl_s(t, "filler line "); dl_u(p, (uint32_t)i); dlog(t); }
	n = dlog_read(0, all, DLOG_N); all[n] = 0;
	check(n <= DLOG_N && all[0] == '[', "after wrapping: starts on a whole line");
	check(strstr(all, "filler line 99\r\n") != 0 && strstr(all, "filler line 10\r\n") == 0, "after wrapping: the newest kept");
	check(dlog_at(0) == '.' && dlog_at(dlog_head() - 1) == '\n', "dlog_at");
	if (fails) { printf("%d failed\n", fails); return 1; }
	printf("dlog: all checks passed\n");
	return 0;
}
