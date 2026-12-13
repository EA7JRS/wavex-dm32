// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: what the debug log notes by itself (dlog.h). It only reads what the radio and the decoders already
// count: tuning, transmit and signal at once; once a second, what each decoder of the mode in use counted in that second
// (frames, voice, what the error correction caught or refused, 4FSK syncs found and lost), who was heard, and APRS,
// pager, 406 MHz and SSTV. Nothing is written when nothing happens.
#include <string.h>
#include "dlog.h"
#include "version.h"
#include "ui.h"
#include "rf.h"
#include "radio.h"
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
#include "sstv.h"

extern uint32_t millis(void);
extern uint32_t nxdn_fec_ok;		// nxdn.c: frames whose SACCH or FACCH1 passed

static const char *mname(void)
{
	static const char *const n[] = { "FM", "DMR", "P25", "NXDN", "NXDN96", "dPMR", "YSF", "M17", "D-STAR", "SSB" };
	return rv.am == 1 ? "AM" : n[rv.mode < 10 ? rv.mode : 0];
}
// " name +n", only when n is not 0 (or always, for the first of a line)
static char *cnt(char *p, const char *name, uint32_t now, uint32_t *was, int always)
{
	uint32_t d = now - *was; *was = now;
	if (!d && !always) return p;
	*p++ = ' '; p = dl_s(p, name); *p++ = ' '; return dl_u(p, d);
}
static char *call10(char *p, const char *s, int max) { for (int i = 0; i < max && s[i] && s[i] != ' '; i++) *p++ = s[i]; *p = 0; return p; }

static struct {
	int started;
	uint32_t hz, tx_hz; uint8_t mode, am, tx, rx;
	uint32_t tx_ms, rx_ms, sec_ms, batt_ms;
	m17_state_t m17; nxdn_state_t nx; uint32_t nx_fec; p25_state_t p25; dmr_stats_t dmr; ysf_state_t ysf;
	dstar_state_t ds; dpmr_state_t dp; uint32_t syncs, lost;
	afsk_stats_t aprs; uint32_t pager, b406s, b406b, sstv;
	uint32_t who;				// a hash of the last caller noted, so each call's caller is noted once
} w;

static uint32_t hash(const char *s, int n, uint32_t h) { for (int i = 0; i < n; i++) h = (h ^ (uint8_t)s[i]) * 16777619u; return h; }
static void who(const char *line, int n)
{
	uint32_t h = hash(line, n, 2166136261u);
	if (h == w.who) return;
	w.who = h; dlog(line);
}

static void snapshot(void)
{
	w.m17 = m17; w.nx = nxdn; w.nx_fec = nxdn_fec_ok; w.p25 = p25; w.dmr = dmr_stats; w.ysf = ysf; w.ds = dstar; w.dp = dpmr;
	w.syncs = fsk4_syncs; w.lost = fsk4_lost; w.aprs = afsk_stats; w.pager = pocsag_syncs; w.b406s = b406_syncs; w.b406b = b406_bad;
	w.sstv = sstv_count();
}

// the second's counts of the mode in use; 0 if nothing came
static int mode_line(char *t)
{
	char *p = t, *s;
	switch (rv.mode) {
	case 1:
		p = dl_s(p, "DMR"); s = p;
		p = cnt(p, "bursts", dmr_stats.bursts, &w.dmr.bursts, 0); p = cnt(p, "lost", dmr_stats.lost, &w.dmr.lost, 0);
		p = cnt(p, "bad", dmr_stats.bad_frames, &w.dmr.bad_frames, 0); p = cnt(p, "lc", dmr_stats.lcs, &w.dmr.lcs, 0);
		p = cnt(p, "end", dmr_stats.terms, &w.dmr.terms, 0); p = cnt(p, "unusable", dmr_stats.unusable, &w.dmr.unusable, 0);
		break;
	case 2:
		p = dl_s(p, "P25"); s = p;
		p = cnt(p, "frames", p25.frames, &w.p25.frames, 0); p = cnt(p, "ldu", p25.ldus, &w.p25.ldus, 0);
		p = cnt(p, "voice", p25.voice, &w.p25.voice, 0); p = cnt(p, "golay", p25.bad, &w.p25.bad, 0);
		p = cnt(p, "lc", p25.lc_ok, &w.p25.lc_ok, 0); p = cnt(p, "lc-bad", p25.lc_bad, &w.p25.lc_bad, 0);
		p = cnt(p, "nid-fixed", p25.nid_fixed, &w.p25.nid_fixed, 0);
		break;
	case 3: case 4:
		p = dl_s(p, rv.mode == 4 ? "NXDN96" : "NXDN48"); s = p;
		p = cnt(p, "frames", nxdn.frames, &w.nx.frames, 0); p = cnt(p, "voice", nxdn.voice, &w.nx.voice, 0);
		p = cnt(p, "fec-ok", nxdn_fec_ok, &w.nx_fec, 0); p = cnt(p, "lich-bad", nxdn.bad_lich, &w.nx.bad_lich, 0);
		p = cnt(p, "bad", nxdn.bad_frames, &w.nx.bad_frames, 0);
		p = cnt(p, "cac", nxdn.cac_ok, &w.nx.cac_ok, 0); p = cnt(p, "cac-bad", nxdn.cac_bad, &w.nx.cac_bad, 0);
		break;
	case 5:
		p = dl_s(p, "dPMR"); s = p;
		p = cnt(p, "frames", dpmr.frames, &w.dp.frames, 0); p = cnt(p, "voice", dpmr.voice, &w.dp.voice, 0);
		p = cnt(p, "bad", dpmr.bad, &w.dp.bad, 0);
		break;
	case 6:
		p = dl_s(p, "YSF"); s = p;
		p = cnt(p, "frames", ysf.frames, &w.ysf.frames, 0); p = cnt(p, "voice", ysf.voice, &w.ysf.voice, 0);
		p = cnt(p, "bad", ysf.bad, &w.ysf.bad, 0);
		break;
	case 7:
		p = dl_s(p, "M17"); s = p;
		p = cnt(p, "frames", m17.frames, &w.m17.frames, 0); p = cnt(p, "voice", m17.voice, &w.m17.voice, 0);
		p = cnt(p, "lsf", m17.lsf_ok, &w.m17.lsf_ok, 0); p = cnt(p, "lich", m17.lich_ok, &w.m17.lich_ok, 0);
		p = cnt(p, "bad", m17.bad, &w.m17.bad, 0);
		break;
	case 8:
		p = dl_s(p, "D-STAR"); s = p;
		p = cnt(p, "superframes", dstar.superframes, &w.ds.superframes, 0); p = cnt(p, "voice", dstar.voice, &w.ds.voice, 0);
		p = cnt(p, "headers", dstar.headers, &w.ds.headers, 0); p = cnt(p, "bad", dstar.bad_voice, &w.ds.bad_voice, 0);
		break;
	default: return 0;
	}
	int any = p != s;
	if (rv.mode >= 2 && rv.mode <= 7) {	// the 4FSK demodulator's syncs
		char *b = p; p = dl_s(p, " |"); char *c = p;
		p = cnt(p, "sync", fsk4_syncs, &w.syncs, 0); p = cnt(p, "sync-lost", fsk4_lost, &w.lost, 0);
		if (p == c) { p = b; *p = 0; } else any = 1;
	}
	if (!any) return 0;
	if (rv.rx) { p = dl_s(p, " | "); p = dl_i(p, rf.dbm); p = dl_s(p, " dBm"); }
	return 1;
}

// who is talking, once per call
static void caller(void)
{
	char t[96], *p = t;
	switch (rv.mode) {
	case 1: if (!dmr_call.active || !dmr_call.src) return;
		p = dl_s(p, "DMR "); p = dl_u(p, dmr_call.src); p = dl_s(p, dmr_call.group ? " > TG " : " > "); p = dl_u(p, dmr_call.dst);
		p = dl_s(p, " TS"); p = dl_u(p, dmr_call.ts); p = dl_s(p, " CC"); p = dl_u(p, dmr_call.cc);
		if (dmr_call.emergency) p = dl_s(p, " EMERGENCY");
		break;
	case 2: if (!p25.active || !p25.src) return;
		p = dl_s(p, "P25 NAC "); p = dl_u(p, p25.nac); *p++ = ' '; p = dl_u(p, p25.src);
		p = dl_s(p, p25.group ? " > TG " : " > "); p = dl_u(p, p25.group ? p25.tg : p25.dst);
		if (p25.alg != 0x80) { p = dl_s(p, " encrypted alg "); p = dl_u(p, p25.alg); }
		break;
	case 3: case 4: if (!nxdn.active || !nxdn.src) return;
		p = dl_s(p, "NXDN RAN "); p = dl_u(p, nxdn.ran); *p++ = ' '; p = dl_u(p, nxdn.src); p = dl_s(p, nxdn.group ? " > TG " : " > "); p = dl_u(p, nxdn.dst);
		break;
	case 6: if (!ysf.active || !ysf.src[0]) return;
		p = dl_s(p, "YSF "); p = call10(p, ysf.src, 10); p = dl_s(p, " > "); p = call10(p, ysf.dst, 10); p = dl_s(p, " DG-ID "); p = dl_u(p, ysf.dgid);
		break;
	case 7: if (!m17.active || !m17.src[0]) return;
		p = dl_s(p, "M17 "); p = call10(p, m17.src, 9); p = dl_s(p, " > "); p = call10(p, m17.dst, 9); p = dl_s(p, " CAN "); p = dl_u(p, m17.can);
		break;
	case 8: if (!dstar.active || !dstar.my[0]) return;
		p = dl_s(p, "D-STAR "); p = call10(p, dstar.my, 12); p = dl_s(p, " > "); p = call10(p, dstar.ur, 8);
		p = dl_s(p, " via "); p = call10(p, dstar.rpt1, 8);
		break;
	default: return;
	}
	who(t, (int)(p - t));
}

void dlog_tick(void)
{
	char t[160], *p = t;
	uint32_t now = millis();
	if (!w.started) {
		w.started = 1; dlog_set_clock(millis);
		dlog("WaveX DM-32 " WAVEX_VERSION " APRS+ started");
		snapshot();
		w.hz = ~0u; w.sec_ms = w.batt_ms = now;
	}
	// tuning
	if (!rv.tx && (rv.hz != w.hz || rv.mode != w.mode || rv.am != w.am)) {
		w.hz = rv.hz; w.mode = rv.mode; w.am = rv.am;
		p = dl_s(t, "RX "); p = dl_mhz(p, rv.hz); *p++ = ' '; p = dl_s(p, mname());
		if (rv.ch) { p = dl_s(p, " ch "); p = dl_u(p, rv.ch); *p++ = ' '; p = call10(p, rv.name, 16); }
		dlog(t);
		w.who = 0;
	}
	// transmit
	if (rv.tx != w.tx) {
		w.tx = rv.tx;
		if (rv.tx) {
			w.tx_ms = now;
			p = dl_s(t, "TX "); p = dl_mhz(p, rv.tx_hz); *p++ = ' '; p = dl_s(p, mname()); *p++ = ' ';
			p = dl_tenths(p, (uint32_t)radio_tx_mw() / 100u); p = dl_s(p, " W");
			if (rv.vox) p = dl_s(p, " (VOX)");
		} else { p = dl_s(t, "TX end, "); p = dl_tenths(p, (now - w.tx_ms) / 100u); p = dl_s(p, " s"); }
		dlog(t);
	}
	// signal
	if (rv.rx != w.rx && !rv.tx) {
		w.rx = rv.rx;
		if (rv.rx) { w.rx_ms = now; p = dl_s(t, "signal "); p = dl_i(p, rf.dbm); p = dl_s(p, " dBm"); if (rv.blocked) p = dl_s(p, " (no tone: muted)"); }
		else { p = dl_s(t, "signal gone, "); p = dl_tenths(p, (now - w.rx_ms) / 100u); p = dl_s(p, " s"); }
		dlog(t);
	}
	caller();
	if (now - w.sec_ms < 1000u) return;
	w.sec_ms = now;
	if (mode_line(t)) dlog(t);
	// APRS (on the APRS frequency or the channel's), pager, 406 MHz, SSTV
	p = dl_s(t, "APRS"); char *s = p;
	p = cnt(p, "AX.25", afsk_stats.frames[0], &w.aprs.frames[0], 0); p = cnt(p, "FX.25", afsk_stats.frames[1], &w.aprs.frames[1], 0);
	p = cnt(p, "IL2P", afsk_stats.frames[2], &w.aprs.frames[2], 0); p = cnt(p, "fixed", afsk_stats.fixed, &w.aprs.fixed, 0);
	p = cnt(p, "twice", afsk_stats.dupes, &w.aprs.dupes, 0);
	if (p != s) dlog(t);
	p = dl_s(t, "POCSAG"); s = p; p = cnt(p, "sync", pocsag_syncs, &w.pager, 0); if (p != s) dlog(t);
	p = dl_s(t, "406 MHz"); s = p; p = cnt(p, "sync", b406_syncs, &w.b406s, 0); p = cnt(p, "bch-bad", b406_bad, &w.b406b, 0); if (p != s) dlog(t);
	p = dl_s(t, "SSTV"); s = p; p = cnt(p, "pictures", sstv_count(), &w.sstv, 0); if (p != s) dlog(t);
	// the battery, every 5 minutes
	if (now - w.batt_ms >= 300000u && rv.battery_mv) {
		w.batt_ms = now;
		p = dl_s(t, "battery "); p = dl_u(p, rv.battery_mv / 1000u); *p++ = '.'; p = dl_u(p, (rv.battery_mv % 1000u) / 100u);
		p = dl_u(p, (rv.battery_mv % 100u) / 10u); p = dl_s(p, " V "); p = dl_u(p, rv.battery); p = dl_s(p, " %");
		dlog(t);
	}
}
