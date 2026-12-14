// SPDX-License-Identifier: GPL-3.0-or-later
// APRS changes: Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: APRS (see aprs.h). The demodulator moved to afsk.c, the frames to ax25.c, the formats to aprs_fmt.c;
// here: what the radio does with them. Defaults and limits follow the APRS LoRa+ tracker where they apply on 2 m FM.
#include "aprs.h"
// EA7JRS: the MESSAGES inbox (inbox.c), weak: host tests link without it
#include "inbox.h"
extern void inbox_add(int type, const char *from, const char *text) __attribute__((weak));
#include "dprs.h"
#include "afsk.h"
#include "port.h"
#include "c7000.h"
#include "board.h"
#include "ui.h"
#include "radio.h"
#include "rf.h"
#include "gps.h"
#include "ais.h"
#include "geo.h"
#include "settings.h"
#include "flash.h"
#include "mini.h"

station_t stations[NSTATIONS];
int nstations;
uint32_t aprs_frames, aprs_bad;
aprs_store_t aprs_store;
char aprs_digi_by[10];
uint8_t aprs_digi_h, aprs_digi_m;
uint16_t aprs_digi_min;
aprs_cfg_t aprs_cfg;
static int changed, msg_new;
static void team_heard(const char *call); static void team_message(const char *from, const char *text);	// (the group watch, below)
static void ring(int k);	// (EA7JRS: below)
int aprs_new(void) { int c = changed; changed = 0; return c; }
int aprs_msg_new(void) { int c = msg_new; msg_new = 0; return c; }
static char emerg_call[10];
int aprs_emerg_new(char call[10]) { if (!emerg_call[0]) return 0; strcpy(call, emerg_call); emerg_call[0] = 0; return 1; }

const char aprs_syms[NSYMS][3] = { "/[", "/>", "/-", "/s", "/Y", "/b", "/<", "/j", "/k", "/R", "/;", "/'", "/O", "/$" };
const char *const aprs_sb_names[N_SB] = { "Standard", "Walking", "Cycling", "Driving", "Sailing", "Custom" };
const char *const aprs_kind_names[N_APK] = { "Mic-E", "Position", "Weather", "Object", "Item", "Status", "Other", "Message", "Group msg", "Bulletin", "ACK / REJ", "Your beacon", "Your message" };
const uint8_t aprs_status_every[N_STATUS_EVERY] = { 0, 1, 3, 6 };
const uint16_t aprs_txd_ms[N_TXD] = { 150, 250, 350, 500 };
const char *aprs_fec_name(int f) { static const char *const n[FEC_N] = { "AX.25", "FX.25 16", "FX.25 32", "FX.25 64", "IL2P+CRC" }; return f >= 0 && f < FEC_N ? n[f] : "AX.25"; }

// SmartBeaconing (HamHUD's): below slow km/h every slow_s, above fast km/h every fast_s, in between fast_s x fast / speed;
// on a turn of turn_min + slope / mph degrees, at most every min_s. Standard: the usual APRS values (the APRS LoRa+
// tracker's "APRS estandar"); the others a little quicker or slower for each way of moving, kept kind to a shared 2 m
// channel
static const struct { uint16_t slow_s; uint8_t slow; uint16_t fast_s; uint8_t fast, min_s, turn_min; uint16_t slope; } sbp[N_SB] = {
	{ 1800, 5, 90, 100, 15, 30, 240 },	// Standard
	{ 1800, 2, 180, 10, 30, 30, 60 },	// Walking
	{ 1800, 4, 120, 30, 20, 25, 100 },	// Cycling
	{ 1800, 10, 90, 100, 15, 25, 240 },	// Driving
	{ 1800, 2, 300, 25, 30, 20, 60 },	// Sailing
	{ 1800, 5, 120, 70, 30, 28, 260 },	// Custom: aprs_cfg.sbc (sb_custom)
};
typedef struct { uint16_t slow_s; uint8_t slow; uint16_t fast_s; uint8_t fast, min_s, turn_min; uint16_t slope; } sb_t;
// EA7JRS: SmartBeaconing Custom, as the FT5DE's: low / high speed km/h, slow rate min, fast rate s, turn angle, turn
// slope (x10 here: HamHUD's degrees x mph), turn time s
static const uint8_t sbc_min[7] = { 2, 6, 1, 10, 5, 1, 5 }, sbc_max[7] = { 30, 90, 100, 180, 90, 255, 180 }, sbc_def[7] = { 5, 70, 30, 120, 28, 26, 30 };
static sb_t sb_now(int p)
{
	sb_t s;
	if (p < 5) { s.slow_s = sbp[p].slow_s; s.slow = sbp[p].slow; s.fast_s = sbp[p].fast_s; s.fast = sbp[p].fast; s.min_s = sbp[p].min_s; s.turn_min = sbp[p].turn_min; s.slope = sbp[p].slope; return s; }
	const uint8_t *c = aprs_cfg.sbc;
	s.slow = c[0]; s.fast = c[1] > c[0] ? c[1] : (uint8_t)(c[0] + 1); s.slow_s = (uint16_t)(c[2] * 60); s.fast_s = c[3];
	s.turn_min = c[4]; s.slope = (uint16_t)(c[5] * 10); s.min_s = c[6];
	return s;
}
void aprs_sbc_step(int i, int dir)	// EA7JRS: one of the Custom values up or down (APRS setup)
{
	if (i < 0 || i > 6) return;
	int v = aprs_cfg.sbc[i] + dir * (i == 3 || i == 6 ? 5 : 1);
	if (v < sbc_min[i]) v = sbc_max[i]; else if (v > sbc_max[i]) v = sbc_min[i];
	aprs_cfg.sbc[i] = (uint8_t)v;
}

// ---- settings: two 4 KB sectors used in turn, as settings.c does ----
#define CFG_MAGIC 0x41505231u	// "APR1"
static uint32_t cfg_sum(const aprs_cfg_t *c)
{
	const uint8_t *p = (const uint8_t *)c; uint32_t h = 2166136261u;
	for (uint32_t i = 0; i < sizeof *c - 4; i++) h = (h ^ p[i]) * 16777619u;
	return h;
}
static int cfg_dirty; static uint32_t cfg_wait;
static void ext_defaults(void);
static void cfg_defaults(void)
{
	memset(&aprs_cfg, 0, sizeof aprs_cfg);
	aprs_cfg.magic = CFG_MAGIC;
	ext_defaults();
	aprs_cfg.fec = FEC_AX25;		// as the tracker: plain AX.25 unless chosen (FX.25 and IL2P take longer on the air)
	aprs_cfg.fmt = FMT_PLAIN;
	aprs_cfg.alt = 1; aprs_cfg.dao = 1;
	aprs_cfg.mice = MICE_M1;		// En route
	aprs_cfg.queries = 0; aprs_cfg.alert = 1;	// (1.3: queries off until chosen in Setup: nobody else makes this radio transmit)
	aprs_cfg.txd = 1;
	strcpy(aprs_cfg.comment, "WaveX DM-32");
}
// EA7JRS: the FT5DE-style fields, as a new record (or one from before them) starts
static void ext_defaults(void)
{
	aprs_cfg.ext = 1; aprs_cfg.amb = 0; aprs_cfg.no_spdcse = 0; aprs_cfg.pos_src = 0; aprs_cfg.stat_sel = 0;
	memcpy(aprs_cfg.sbc, sbc_def, 7);
	aprs_cfg.pop_on = (uint16_t)((1u << N_APK) - 1);	// the heard notice for every kind (Settings: new stations, all, off)
	aprs_cfg.ring_on = (uint16_t)(1u << APK_MSG | 1u << APK_GRP | 1u << APK_BLN);	// a sound for messages, as before
	aprs_cfg.list_on = (uint16_t)((1u << APK_OTHER) - 1);	// every kind in the list but other packets
	for (int i = 0; i < APRS_NPOS; i++) { aprs_cfg.pos[i][0] = 0x7FFFFFFF; aprs_cfg.pos[i][1] = 0; }
	static const char *const sm[APRS_NSTD] = { "QRV", "QRT", "On my way", "Call me", "73", "OK", "Thanks", "QSY?" };
	for (int i = 0; i < APRS_NSTD; i++) strcpy(aprs_cfg.stdmsg[i], sm[i]);
	memset(aprs_cfg.stat2, 0, sizeof aprs_cfg.stat2);
	memset(aprs_cfg.grp, 0, sizeof aprs_cfg.grp); strcpy(aprs_cfg.grp[0], "ALL"); strcpy(aprs_cfg.grp[1], "CQ"); strcpy(aprs_cfg.grp[2], "QST");
	memset(aprs_cfg.bln, 0, sizeof aprs_cfg.bln); strcpy(aprs_cfg.bln[0], "BLN"); strcpy(aprs_cfg.bln[1], "NWS"); strcpy(aprs_cfg.bln[2], "SKY");
	memset(aprs_cfg.path, 0, sizeof aprs_cfg.path);
	aprs_cfg.pager[0] = aprs_cfg.pager[2] = 5; aprs_cfg.pager[1] = aprs_cfg.pager[3] = 47;
	memset(aprs_cfg.dtmf, 0, sizeof aprs_cfg.dtmf);
}
// 1.5: the record grew by the group list (aprs.h, at its end): one written by 1.4 (the same up to the status text, then
// seq and check) is taken over as it is, with no group yet; it is written in the new layout at the next change
_Static_assert(__builtin_offsetof(aprs_cfg_t, team) == 112, "1.4's record: 112 bytes, then seq and check");
// EA7JRS: an older record: its head (up to `head` bytes), then seq and check. Read into c (the rest zero)
static int cfg_read_old(uint32_t addr, aprs_cfg_t *c, uint32_t head)
{
	uint8_t b[__builtin_offsetof(aprs_cfg_t, ext) + 8];
	if (head + 8 > sizeof b || !flash_read(addr, b, head + 8)) return 0;
	uint32_t h = 2166136261u, m, ck, sq;
	for (uint32_t i = 0; i < head + 4; i++) h = (h ^ b[i]) * 16777619u;
	memcpy(&m, b, 4); memcpy(&sq, b + head, 4); memcpy(&ck, b + head + 4, 4);
	if (m != CFG_MAGIC || ck != h) return 0;
	memset(c, 0, sizeof *c); memcpy(c, b, head); c->seq = sq;
	return 1;
}
static int cfg_read(uint32_t addr, aprs_cfg_t *c)
{
	if (flash_read(addr, c, sizeof *c) && c->magic == CFG_MAGIC && c->check == cfg_sum(c)) return 1;
	if (cfg_read_old(addr, c, __builtin_offsetof(aprs_cfg_t, ext))) return 1;	// (EA7JRS: before the FT5DE fields)
	if (cfg_read_old(addr, c, __builtin_offsetof(aprs_cfg_t, eai_code))) return 1;	// (EA7JRS: a 1.5 record, no EAI code)
	struct { uint8_t head[__builtin_offsetof(aprs_cfg_t, team)]; uint32_t seq, check; } o;
	if (!flash_read(addr, &o, sizeof o)) return 0;
	uint32_t h = 2166136261u, m;
	for (uint32_t i = 0; i < sizeof o - 4; i++) h = (h ^ ((const uint8_t *)&o)[i]) * 16777619u;
	memcpy(&m, o.head, 4);
	if (m != CFG_MAGIC || o.check != h) return 0;
	memset(c, 0, sizeof *c); memcpy(c, o.head, sizeof o.head); c->seq = o.seq;
	return 1;
}
static void cfg_load(void)
{
	aprs_cfg_t a, b;				// (on the stack: once, at power on)
	int ga = cfg_read(FLASH_APRS, &a), gb = cfg_read(FLASH_APRS2, &b);
	if (ga && (!gb || a.seq >= b.seq)) aprs_cfg = a;
	else if (gb) aprs_cfg = b;
	else cfg_defaults();
	aprs_cfg.comment[sizeof aprs_cfg.comment - 1] = 0; aprs_cfg.status[sizeof aprs_cfg.status - 1] = 0;
	for (int i = 0; i < APRS_TEAM; i++) aprs_cfg.team[i][9] = 0;
	if (aprs_cfg.fec >= FEC_N) aprs_cfg.fec = 0;
	if (aprs_cfg.fmt >= FMT_N) aprs_cfg.fmt = 0;
	if (aprs_cfg.sb >= N_SB) aprs_cfg.sb = 0;
	if (aprs_cfg.sym > NSYMS) aprs_cfg.sym = 0;
	if (aprs_cfg.mice > MICE_M6) aprs_cfg.mice = MICE_M1;
	if (aprs_cfg.status_n >= N_STATUS_EVERY) aprs_cfg.status_n = 0;
	if (aprs_cfg.txd >= N_TXD) aprs_cfg.txd = 1;
	if (aprs_cfg.ext != 1) ext_defaults();		// (EA7JRS)
	for (int i = 0; i < 7; i++) if (aprs_cfg.sbc[i] < sbc_min[i] || aprs_cfg.sbc[i] > sbc_max[i]) aprs_cfg.sbc[i] = sbc_def[i];
	if (aprs_cfg.amb > 4) aprs_cfg.amb = 0;
	if (aprs_cfg.pos_src >= APRS_NPOS + 1) aprs_cfg.pos_src = 0;
	if (aprs_cfg.stat_sel > 4) aprs_cfg.stat_sel = 0;
	for (int i = 0; i < APRS_NSTD; i++) aprs_cfg.stdmsg[i][16] = 0;
	for (int i = 0; i < 4; i++) { aprs_cfg.stat2[i][43] = 0; aprs_cfg.path[i][31] = 0; }
	for (int i = 0; i < 5; i++) aprs_cfg.grp[i][9] = 0;
	for (int i = 0; i < 3; i++) aprs_cfg.bln[i][9] = 0;
	for (int i = 0; i < 4; i++) if (aprs_cfg.pager[i] < 1 || aprs_cfg.pager[i] > 50) aprs_cfg.pager[i] = i & 1 ? 47 : 5;
	for (int i = 0; i < 10; i++) aprs_cfg.dtmf[i][16] = 0;
}
static void cfg_save(void)
{
	aprs_cfg.seq++;
	aprs_cfg.check = cfg_sum(&aprs_cfg);
	flash_save(aprs_cfg.seq & 1 ? FLASH_APRS : FLASH_APRS2, &aprs_cfg, sizeof aprs_cfg);
}
void aprs_cfg_dirty(void) { cfg_dirty = 1; cfg_wait = 0; }

// the messages: kept over power off (the same two-sector scheme)
#define MSG_MAGIC 0x41504D31u	// "APM1"
static int msgs_dirty; static uint32_t msgs_wait;
static uint32_t store_sum(void)
{
	const uint8_t *p = (const uint8_t *)&aprs_store; uint32_t h = 2166136261u;
	for (uint32_t i = 0; i < sizeof aprs_store - 4; i++) h = (h ^ p[i]) * 16777619u;
	return h;
}
static int store_ok(uint32_t addr)
{
	return flash_read(addr, &aprs_store, sizeof aprs_store) && aprs_store.magic == MSG_MAGIC && aprs_store.check == store_sum() && aprs_store.n <= NMSGS;
}
static void msgs_load(void)
{
	uint32_t h[2], sa = 0, sb = 0;		// the newer good copy; read whole into its place (no second buffer)
	if (flash_read(FLASH_APMSG, h, sizeof h) && h[0] == MSG_MAGIC) sa = h[1];
	if (flash_read(FLASH_APMSG2, h, sizeof h) && h[0] == MSG_MAGIC) sb = h[1];
	uint32_t first = sa >= sb ? FLASH_APMSG : FLASH_APMSG2, second = sa >= sb ? FLASH_APMSG2 : FLASH_APMSG;
	if (!store_ok(first) && !store_ok(second)) { memset(&aprs_store, 0, sizeof aprs_store); aprs_store.magic = MSG_MAGIC; }
	for (int i = 0; i < aprs_store.n; i++) {
		aprs_msg_t *m = &aprs_store.m[i];
		m->call[9] = 0; m->text[sizeof m->text - 1] = 0; m->id[5] = 0;
		if (m->state == MS_SENDING) m->state = MS_FAILED;	// it was still waiting for its ack: not delivered
	}
}
static void msgs_save(void)
{
	aprs_store.seq++;
	aprs_store.check = store_sum();
	flash_save(aprs_store.seq & 1 ? FLASH_APMSG : FLASH_APMSG2, &aprs_store, sizeof aprs_store);
}
static void msgs_changed(void) { msgs_dirty = 1; msgs_wait = 0; }
// EA7JRS (OE1PNN point 26): a message of yours delivered (1: acked) or not (2: rejected, or no ack after the last try),
// counted for the screens to say so (ui.c: a toast and a sound)
uint32_t aprs_out_seq; uint8_t aprs_out_kind; char aprs_out_call[10];
static void aprs_outcome(int kind, const char *call) { aprs_out_kind = (uint8_t)kind; strncpy(aprs_out_call, call, 9); aprs_out_call[9] = 0; aprs_out_seq++; }

// ---- small things ----
static uint32_t now_ms, rnd_s = 0x2545F491u;
static uint32_t rnd(uint32_t n) { rnd_s ^= rnd_s << 13; rnd_s ^= rnd_s >> 17; rnd_s ^= rnd_s << 5; return n ? rnd_s % n : 0; }
void aprs_my_call(char *out)
{
	char *p = out;
	for (int i = 0; i < 6 && saved.call[i]; i++) *p++ = saved.call[i];
	if (saved.ssid) { *p++ = '-'; if (saved.ssid >= 10) *p++ = '1'; *p++ = (char)('0' + saved.ssid % 10); }
	*p = 0;
}
static int is_me(const char *call) { char m[10]; aprs_my_call(m); return m[0] && !strcmp(call, m); }
static uint16_t hash(const uint8_t *f, int len)	// a frame's source, destination and text (not the path)
{
	int a = ax25_addr_end(f, len);
	uint8_t t[14];
	for (int i = 0; i < 14; i++) t[i] = f[i] & (i == 6 || i == 13 ? 0x1E : 0xFE);
	uint16_t h = ax25_fcs(t, 14);
	return (uint16_t)(h ^ ax25_fcs(f + a, len - a) * 31u);
}

// ---- the frame: destination, you, the path from Settings ----
static int path_sel;
void aprs_set_path(int sel) { path_sel = sel >= 0 && sel <= 8 ? sel : 0; }	// (EA7JRS: 5..8 your own paths, aprs_cfg.path)
static int frame(uint8_t *f, int max, const char *dest, const char *info, int il, int with_path)
{
	if (!saved.call[0] || il + 7 * 10 + 2 > max) return 0;
	int n = 0;
	ax25_put_addr(f + n, dest, 0, 0, 0); n += 7;
	int last = !with_path || (path_sel == 4 && radio_aprs_hz() != 145825000u);
	ax25_put_addr(f + n, saved.call, saved.ssid, last, 0); n += 7;
	if (!last) {
		// 1.2: the path from Settings > Zones & region > APRS path (GitHub #15)
		// On the satellite frequency (145.825 MHz: the ISS and the other APRS digipeaters in orbit) the path is
		// ARISS,WIDE2-1
		if (radio_aprs_hz() == 145825000u) { ax25_put_addr(f + n, "ARISS", 0, 0, 0); n += 7; ax25_put_addr(f + n, "WIDE2", 1, 1, 0); n += 7; }
		else if (path_sel == 0) { ax25_put_addr(f + n, "WIDE1", 1, 0, 0); n += 7; ax25_put_addr(f + n, "WIDE2", 1, 1, 0); n += 7; }
		else if (path_sel == 1) { ax25_put_addr(f + n, "WIDE2", 1, 1, 0); n += 7; }
		else if (path_sel == 2) { ax25_put_addr(f + n, "WIDE2", 2, 1, 0); n += 7; }
		else if (path_sel >= 5 && aprs_cfg.path[path_sel - 5][0]) {	// EA7JRS: your own path, "WIDE1-1,WIDE2-2" (up to 8)
			const char *s = aprs_cfg.path[path_sel - 5]; int k = 0;
			while (*s && k < 8) {
				char c[10]; int l = 0, ssid = 0;
				while (*s == ',' || *s == ' ') s++;
				while (*s && *s != ',' && *s != '-' && l < 6) c[l++] = *s++;
				c[l] = 0;
				if (*s == '-') { s++; while (*s >= '0' && *s <= '9') ssid = ssid * 10 + (*s++ - '0'); }
				while (*s && *s != ',') s++;
				if (!l) break;
				const char *r = s; while (*r == ',' || *r == ' ') r++;
				ax25_put_addr(f + n, c, ssid > 15 ? 15 : ssid, !*r || k == 7, 0); n += 7; k++;
			}
			if (!k) { ax25_put_addr(f + n, "WIDE1", 1, 1, 0); n += 7; }
		}
		else { ax25_put_addr(f + n, "WIDE1", 1, 1, 0); n += 7; }
	}
	f[n++] = 0x03; f[n++] = 0xF0;
	memcpy(f + n, info, (size_t)il);
	n += il;
	ax25_normalize(f, n);
	return n;
}

// ---- transmit: tone bits from the HR_C7000's tone sender, 1200 a second ----
static uint32_t t_next; static int tone_now, bits_out;
static void tone_bit(int tone, void *ctx)
{
	(void)ctx;
	if (tone != tone_now) { tone_now = tone; c7_tone_freq(tone ? 1200 : 2200); }
	t_next += 70000;		// 84 MHz / 1200 baud
	uint32_t spin = 0, t0 = board_ticks();
	while ((int32_t)(board_ticks() - t_next) < 0)
		if (++spin > 1000 && board_ticks() == t0) break;	// (the simulator's clock stands still)
	if (!(++bits_out & 63)) wd_feed();	// FX.25 / IL2P frames can take a few seconds
}
// EA7JRS: a frame from the computer (KISS) may ask for its own FEC (its KISS port) and TX delay (KISS TXDELAY)
static uint8_t tx_fec = 0xFF; static uint16_t tx_txd_ms;
int aprs_tx_fec(void) { return tx_fec < FEC_N ? tx_fec : aprs_cfg.fec; }
int aprs_tx_lead_ms(void) { return tx_txd_ms ? tx_txd_ms : aprs_txd_ms[aprs_cfg.txd < N_TXD ? aprs_cfg.txd : 1]; }	// EA7JRS: FSK 4800 too
int aprs_send_raw(const uint8_t *f, int len)
{
	if (len < 16 || len > AX25_MAX) return 0;
	uint8_t *c = (uint8_t *)f;		// (the frames are ours, or KISS's buffer)
	ax25_normalize(c, len);			// the C bits the way IL2P rebuilds them, so its CRC matches
	int lead = (tx_txd_ms ? tx_txd_ms : aprs_txd_ms[aprs_cfg.txd < N_TXD ? aprs_cfg.txd : 1]) * 3 / 20;	// flags (or 0x55 bytes): 8 bits at 1200 baud
	tone_now = 1; bits_out = 0;
	c7_tone(1200);
	t_next = board_ticks();
	ax25_tx_stream(c, len, aprs_tx_fec(), lead, tone_bit, 0);
	c7_tone(0);
	return 1;
}

// ---- your own emergency ----
static int emerg_on;
int aprs_emergency_on(void) { return emerg_on; }

// ---- the position beacon ----
static int beacons_sent, status_due, beacon_due;
static uint8_t txf[160];		// the frame being sent (beacons, status, messages, acks: one at a time)
static uint32_t since_beacon = 0xFFFFFFF;	// the SmartBeaconing clock: any beacon restarts it (P2 too)
static uint16_t last_course;
// EA7JRS: the position sent, as the FT5DE's MY POSITION: the GPS, or a typed one / a memory P1..P10 (then the GPS is
// not used for APRS)
static int typed_pos(void) { int i = aprs_cfg.pos_src - 1; return aprs_cfg.pos_src && i < APRS_NPOS && aprs_cfg.pos[i][0] != 0x7FFFFFFF ? i : -1; }
int aprs_has_pos(void) { return typed_pos() >= 0 || gps.fix; }
void aprs_my_pos(int32_t *lat, int32_t *lon)
{
	int i = typed_pos();
	if (i >= 0) { *lat = aprs_cfg.pos[i][0]; *lon = aprs_cfg.pos[i][1]; return; }
	*lat = gps.lat_e5; *lon = gps.lon_e5;
	if (gps.fix) gps_best(lat, lon);	// (standing still, the averaged position)
}
static void fill_pos(aprs_pos_t *qp)	// our position report from the GPS and the APRS app's settings
{
	aprs_pos_t q;
	memset(&q, 0, sizeof q);
	aprs_my_pos(&q.lat, &q.lon);
	int typed = typed_pos() >= 0, kmh = typed ? 0 : gps.speed_kmh10 / 10;
	q.speed = kmh >= 3 && !aprs_cfg.no_spdcse ? kmh : -1;		// standing still: no course or speed (GPS wander)
	q.course = kmh >= 3 && gps.hdg_conf && !aprs_cfg.no_spdcse ? (gps.hdg10 + 5) / 10 % 360 : -1;	// (EA7JRS: the filtered heading; FT5DE's SPD/CSE)
	q.alt = aprs_cfg.alt && !typed && gps.fix && gps.alt_ok ? gps.alt_dm / 10 : APRS_NOALT;	// (only from a 3D fix)
	q.amb = aprs_cfg.amb;			// (EA7JRS: FT5DE's AMBIGUITY)
	if (aprs_cfg.sym && aprs_cfg.sym <= NSYMS) { q.sym_t = aprs_syms[aprs_cfg.sym - 1][0]; q.sym_c = aprs_syms[aprs_cfg.sym - 1][1]; }
	else aprs_sym_for_ssid(saved.ssid, &q.sym_t, &q.sym_c);
	q.msg_cap = 1; q.dao = aprs_cfg.dao && !q.amb; q.mice = aprs_cfg.mice;
	q.comment = aprs_cfg.comment;
	*qp = q;
}
static int pos_frame(uint8_t *f, int max)
{
	char info[120], dest[8];
	aprs_pos_t q; fill_pos(&q);
	int fmt = aprs_cfg.fmt < FMT_N ? aprs_cfg.fmt : 0;
	if (emerg_on) { fmt = FMT_MICE; q.mice = MICE_EMERG; q.comment = "EMERGENCY"; }	// Mic-E Emergency, and the word for those who read the text
	int il = aprs_info_pos(&q, fmt, info, sizeof info, dest);
	return frame(f, max, fmt == FMT_MICE ? dest : APRS_TOCALL, info, il, 1);
}
int aprs_beacon_frame(uint8_t *out, int max) { return pos_frame(out, max); }	// (the tests look at it)
// EA7JRS: our position as a D-PRS line (GPS-A) for D-STAR's slow data: "CALL>APZWVX,DSTAR*:!position" in plain APRS
// (not Mic-E: the tocall is ours), as ICOM radios send theirs. 0 without a fix or a callsign
int aprs_dprs_line(char *out, int max)
{
	if (!gps.fix || !saved.call[0]) return 0;
	char info[120], dest[8], t[170];
	aprs_pos_t q; fill_pos(&q);
	if (emerg_on) q.comment = "EMERGENCY";
	int il = aprs_info_pos(&q, FMT_PLAIN, info, sizeof info, dest);
	if (il <= 0 || il >= (int)sizeof info) return 0;
	info[il] = 0;
	char me[12]; aprs_my_call(me);
	char *p = t; const char *w;
	for (w = me; *w; ) *p++ = *w++;
	for (w = ">" APRS_TOCALL ",DSTAR*:"; *w; ) *p++ = *w++;
	for (int i = 0; i < il && p < t + sizeof t - 1; i++) *p++ = info[i];
	*p = 0;
	return dprs_make(t, out, max);
}
// EA7JRS: the beacon frame (and its counting) without sending it: FSK 4800 sends it through the physical layer
int aprs_beacon_send_frame(uint8_t *out, int max)
{
	int n = pos_frame(out, max);
	if (!n) return 0;
	beacons_sent++; ring(APK_TXBCN);	// (EA7JRS: the FT5DE's TX BCN sound)
	since_beacon = 0; last_course = gps.course10;
	int every = aprs_status_every[aprs_cfg.status_n < N_STATUS_EVERY ? aprs_cfg.status_n : 0];
	if (every && beacons_sent % every == 0) status_due = 1;
	return n;
}
int aprs_beacon_now(void)
{
	int n = pos_frame(txf, sizeof txf);
	if (!n) return 0;
	aprs_send_raw(txf, n);
	beacons_sent++; ring(APK_TXBCN);	// (EA7JRS: the FT5DE's TX BCN sound)
	since_beacon = 0; last_course = gps.course10;
	int every = aprs_status_every[aprs_cfg.status_n < N_STATUS_EVERY ? aprs_cfg.status_n : 0];
	if (every && beacons_sent % every == 0) status_due = 1;
	return 1;
}

// ---- the stations heard ----
// 1.5 (GitHub #75: APRS times far from the real time): the local time, or hour 255 while the radio has no time yet (no
// GPS time, not set by hand: the clock then runs from 12:00 at power-on); the app then shows how long ago
static void hhmm(uint8_t *h, uint8_t *m) { *h = gps.tod_ok ? rv.hour : 255; *m = rv.minute; }
uint16_t aprs_now_min(void) { return (uint16_t)(now_ms / 60000); }
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the last station heard, for the app's notice (aprs_heard_last)
static uint16_t heard_seq, heard_seen; static uint8_t heard_new, st_was_new; static char heard_call[10];
static uint8_t heard_kind, ring_kind;	// EA7JRS: the kind of the last station heard (APK_*), a sound wanted (APK_* + 1)
static void heard(const char *key) { heard_seq++; strcpy(heard_call, key); heard_new = st_was_new; }	// (positions, objects, status: not messages)
int aprs_heard_kind(void) { return heard_kind; }
int aprs_ring_new(void) { int k = ring_kind; ring_kind = 0; return k; }	// EA7JRS: a sound for this kind (APK_* + 1), 0 none
static void ring(int k) { if (k >= 0 && k < N_APK && (aprs_cfg.ring_on >> k & 1)) ring_kind = (uint8_t)(k + 1); }
int aprs_kind_of(int type, int wx)
{
	switch (type) {
	case AP_MICE: return APK_MICE;
	case AP_POS: return wx ? APK_WX : APK_POS;
	case AP_WX: return APK_WX;
	case AP_OBJECT: return APK_OBJ;
	case AP_ITEM: return APK_ITEM;
	case AP_STATUS: return APK_STATUS;
	case AP_MSG: case AP_QUERY: return APK_MSG;
	case AP_BULLETIN: return APK_BLN;
	case AP_ACK: case AP_REJ: return APK_ACK;
	default: return APK_OTHER;
	}
}
// EA7JRS: the FT5DE's message groups: a message to G1..G5 (the addressee itself) or to B1..B3 (its start: "BLN" is
// every BLNx) is shown; 1 a group, 2 a bulletin, 0 neither
static int grp_match(const char *to)
{
	char t[10]; int n = 0;
	while (n < 9 && to[n] && to[n] != ' ') { t[n] = to[n] >= 'a' && to[n] <= 'z' ? (char)(to[n] - 32) : to[n]; n++; }
	t[n] = 0;
	if (!n) return 0;
	for (int i = 0; i < 5; i++) if (aprs_cfg.grp[i][0] && !strcmp(aprs_cfg.grp[i], t)) return 1;
	for (int i = 0; i < 3; i++) { int l = (int)strlen(aprs_cfg.bln[i]); if (l && l <= n && !memcmp(aprs_cfg.bln[i], t, (size_t)l)) return 2; }
	return 0;
}
int aprs_is_group(const char *to) { return grp_match(to) || aprs_group_addr(to); }	// EA7JRS: sent once, no ack asked
int aprs_heard_last(char *call, int *is_new)	// EA7JRS: a station heard since the last ask (1), its call and whether it is new to the list
{
	if (heard_seq == heard_seen) return 0;
	heard_seen = heard_seq; strcpy(call, heard_call); *is_new = heard_new; heard_new = 0;
	return 1;
}
void aprs_ui_moved(int from) __attribute__((weak));	// (EA7JRS: aprs_ui.inc keeps the row picked on its station)
static station_t *st_get(const char *key)
{
	st_was_new = 0;
	// EA7JRS: one heard again goes to the top too, so the list is by the last heard (the first row the latest)
	for (int i = 0; i < nstations; i++) if (!strcmp(stations[i].call, key)) {
		if (i) { station_t t = stations[i]; memmove(&stations[1], &stations[0], sizeof stations[0] * (size_t)i); stations[0] = t; if (aprs_ui_moved) aprs_ui_moved(i); }
		return &stations[0];
	}
	st_was_new = 1;
	if (aprs_ui_moved) aprs_ui_moved(nstations);
	memmove(&stations[1], &stations[0], sizeof stations[0] * (NSTATIONS - 1));	// new: at the top, the oldest falls off
	station_t *s = &stations[0];
	memset(s, 0, sizeof *s);
	strcpy(s->call, key);
	s->lat_e5 = s->lon_e5 = 0x7FFFFFFF; s->alt = -32768; s->course = s->speed = -1; s->wx_temp = APRS_NOTEMP; s->wx_hum = -1; s->wx_dir = -1; s->wx_wind = 255; s->wx_press = 0;
	if (nstations < NSTATIONS) nstations++;
	return s;
}
static void st_update(const aprs_pkt_t *p, int kind)
{
	int obj = p->type == AP_OBJECT || p->type == AP_ITEM;	// (a message only notes its sender as heard)
	station_t *s = st_get(obj ? p->name : p->src);
	if (p->type != AP_MSG && p->type != AP_ACK && p->type != AP_REJ && p->type != AP_BULLETIN && p->type != AP_QUERY) heard(s->call);	// (EA7JRS)
	s->count++; hhmm(&s->hour, &s->minute); s->up_min = aprs_now_min(); s->kind = (uint8_t)kind;
	strcpy(s->via, kind >= RXK_C4FM ? "" : p->via);	// (EA7JRS: D-PRS's DSTAR* is not a digipeater)
	if (s->via[0]) s->flags |= ST_DIGI; else s->flags &= (uint8_t)~ST_DIGI;
	if (p->msg_cap) s->flags |= ST_MSG;
	{ size_t l = strlen(s->call); if (l > 3 && !strcmp(s->call + l - 3, "-12")) s->flags &= (uint8_t)~ST_MSG; }	// (EA7JRS: -12, a one-way tracker: no messages to it)
	if (obj) { s->flags |= ST_OBJ; if (p->killed) s->flags |= ST_KILLED; else s->flags &= (uint8_t)~ST_KILLED; }
	if (p->emergency) { if (!(s->flags & ST_EMERG)) strcpy(emerg_call, s->call); s->flags |= ST_EMERG; }	// (a new one: the alert)
	else if (p->lat != APRS_NOPOS || p->type == AP_STATUS) s->flags &= (uint8_t)~ST_EMERG;			// its next report without it: over
	if (p->telem) { s->tl_n = (uint8_t)(p->telem | (p->tl_hasbits ? 8 : 0)); s->tl_bits = p->tl_bits; for (int i = 0; i < 5; i++) s->tl[i] = i < p->telem ? p->tl_a[i] : 0; }
	if (p->phg_km) s->phg_km = (uint8_t)(p->phg_km > 255 ? 255 : p->phg_km);
	if (p->dev) s->dev = p->dev;
	if (p->lat != APRS_NOPOS) {
		s->lat_e5 = p->lat; s->lon_e5 = p->lon; s->sym_t = p->sym_t; s->sym_c = p->sym_c;
		s->course = p->course; s->speed = p->speed;
		s->alt = p->alt != APRS_NOALT && p->alt > -32768 && p->alt < 32767 ? (int16_t)p->alt : -32768;
	}
	if (p->type == AP_WX) { s->flags |= ST_WX; s->wx_temp = p->wx_temp; s->wx_hum = (int8_t)p->wx_hum; s->wx_dir = p->wx_dir; s->wx_wind = (uint8_t)(p->wx_wind < 0 ? 255 : p->wx_wind > 254 ? 254 : p->wx_wind); s->wx_press = p->wx_press > 0 ? p->wx_press : s->wx_press; }
	const char *t = p->type == AP_MICE && !p->text[0] ? aprs_mice_names[p->mice < 9 ? p->mice : 0] : p->text;
	if (p->type == AP_MICE && p->mice == MICE_EMERG) t = "EMERGENCY";
	if (t[0] && p->type != AP_MSG && p->type != AP_ACK && p->type != AP_REJ && p->type != AP_QUERY && p->type != AP_TELEM && p->type != AP_BULLETIN) {
		strncpy(s->text, t, sizeof s->text - 1); s->text[sizeof s->text - 1] = 0;
	}
	changed = 1;
}

// ---- messages ----
#define msg_seq (aprs_store.msg_seq)
static aprs_msg_t *msg_add(void)
{
	if (aprs_nmsgs >= NMSGS) {			// full: the oldest that isn't still being sent goes
		int k = 0; while (k < NMSGS - 1 && aprs_msgs[k].state == MS_SENDING) k++;
		memmove(&aprs_msgs[k], &aprs_msgs[k + 1], sizeof aprs_msgs[0] * (size_t)(NMSGS - 1 - k));
		aprs_nmsgs = NMSGS - 1;
	}
	aprs_msg_t *m = &aprs_msgs[aprs_nmsgs++];
	memset(m, 0, sizeof *m);
	hhmm(&m->hour, &m->minute);
	return m;
}
int aprs_msg_send(const char *to, const char *text)
{
	char call[8]; int ssid;
	if (!saved.call[0] || !text[0] || !ax25_parse_call(to, (int)strlen(to), call, &ssid)) return 0;
	aprs_msg_t *m = msg_add();
	strncpy(m->call, to, 9);
	for (int i = 0; m->call[i]; i++) if (m->call[i] >= 'a' && m->call[i] <= 'z') m->call[i] = (char)(m->call[i] - 32);
	strncpy(m->text, text, sizeof m->text - 1);
	if (!aprs_is_group(m->call)) {			// (EA7JRS: to a group: no number, no ack asked)
		msg_seq = (uint8_t)(msg_seq % 99 + 1);			// 01..99
		m->id[0] = (char)('0' + msg_seq / 10); m->id[1] = (char)('0' + msg_seq % 10); m->id[2] = 0;
	}
	m->state = MS_SENDING; m->tries = 0; m->next_ms = now_ms;
	changed = 1; msgs_changed();
	return 1;
}
static struct { char to[10]; char id[6]; } acks[4];	// acks to send
static int nacks;
static void ack_queue(const char *to, const char *id)
{
	for (int i = 0; i < nacks; i++) if (!strcmp(acks[i].to, to) && !strcmp(acks[i].id, id)) return;
	if (nacks == 4) { memmove(&acks[0], &acks[1], sizeof acks[0] * 3); nacks = 3; }
	strcpy(acks[nacks].to, to); strcpy(acks[nacks].id, id); nacks++;
}
static char reply_to[10], reply_text[68];		// the answer to a directed query (no ack wanted)
static void got_ack(const char *from, const char *id, int rej)
{
	for (int i = 0; i < aprs_nmsgs; i++) {
		aprs_msg_t *m = &aprs_msgs[i];
		if (m->state == MS_SENDING && !strcmp(m->call, from) && !strcmp(m->id, id)) { m->state = rej ? MS_REJECTED : MS_ACKED; changed = 1; msgs_changed(); aprs_outcome(rej ? 2 : 1, from); }
	}
}
static void query(const aprs_pkt_t *p, const char *path)	// ?APRSP ?APRSS ?APRSD ?APRST ?PING? and the general ?APRS?
{
	if (!aprs_cfg.queries || !saved.call[0]) return;
	const char *q = p->text;
	if (!p->to[0]) {					// general: everyone answers, at a random time within a minute
		if (!strcmp(q, "?APRS?") || !memcmp(q, "?APRS? ", 7)) beacon_due = (int)(5000 + rnd(55000)) + 1;
		return;
	}
	if (!strcmp(q, "?APRSP") || !strcmp(q, "?APRS?")) beacon_due = (int)(2000 + rnd(8000)) + 1;
	else if (!strcmp(q, "?APRSS")) status_due = 1;
	else if (!strcmp(q, "?APRSD")) {			// the stations heard direct
		char *o = reply_text, *e = reply_text + sizeof reply_text - 1;
		const char *h = "Directs="; while (*h) *o++ = *h++;
		for (int i = 0; i < nstations && o < e - 10; i++)
			if (!stations[i].via[0] && !(stations[i].flags & ST_OBJ)) { *o++ = ' '; for (const char *c = stations[i].call; *c && o < e; c++) *o++ = *c; }
		*o = 0;
		strcpy(reply_to, p->src);
	} else if (!strcmp(q, "?APRST") || !strcmp(q, "?PING?")) {	// the path the query came by
		char *o = reply_text, *e = reply_text + sizeof reply_text - 1;
		for (const char *c = path; *c && o < e; c++) *o++ = *c;
		*o = 0;
		strcpy(reply_to, p->src);
	}
}
static void got_message(const aprs_pkt_t *p, const char *path)
{
	int g = p->type == AP_BULLETIN || p->type == AP_MSG ? grp_match(p->to) : 0;	// (EA7JRS: the FT5DE's groups)
	if (p->type == AP_BULLETIN && !g) return;		// a group or bulletin not on your lists
	if (p->type == AP_BULLETIN || (p->type == AP_MSG && g && !is_me(p->to))) {
		for (int i = 0; i < aprs_nmsgs; i++)
			if (aprs_msgs[i].state == MS_BULLETIN && !strcmp(aprs_msgs[i].call, p->src) && !strcmp(aprs_msgs[i].text, p->text)) return;
		aprs_msg_t *m = msg_add();
		strcpy(m->call, p->src); memcpy(m->id, p->to, 5); m->id[5] = 0; strcpy(m->text, p->text); m->state = MS_BULLETIN;
		changed = 1; msgs_changed();
		if (inbox_add) inbox_add(IN_APRS, p->src, p->text);	// (EA7JRS)
		ring(g == 1 ? APK_GRP : APK_BLN);
		return;
	}
	if (!is_me(p->to)) return;				// ("EA7JRS" when your SSID is 0)
	if (p->type == AP_ACK || p->type == AP_REJ) { got_ack(p->src, p->id, p->type == AP_REJ); ring(APK_ACK); return; }
	if (p->id[0]) ack_queue(p->src, p->id);			// every copy is acknowledged (the first ack may be lost)
	if (p->ackid[0]) got_ack(p->src, p->ackid, 0);		// APRS 1.1 reply-ack
	if (p->type == AP_QUERY) { query(p, path); return; }
	for (int i = 0; i < aprs_nmsgs; i++) {			// already have it
		aprs_msg_t *m = &aprs_msgs[i];
		if (m->state == MS_GOT && !strcmp(m->call, p->src) && (p->id[0] ? !strcmp(m->id, p->id) : !strcmp(m->text, p->text))) return;
	}
	aprs_msg_t *m = msg_add();
	strcpy(m->call, p->src); strcpy(m->id, p->id); strcpy(m->text, p->text); m->state = MS_GOT;
	msg_new++; changed = 1; msgs_changed();
	if (inbox_add) inbox_add(IN_APRS, p->src, p->text);	// (EA7JRS)
	team_message(p->src, p->text);			// "ping", and "EAI <code>" from the group
}

// ---- the digipeater: fill-in WIDE1-1 (the New-N paradigm) and your own call, traced, each frame once in 30 s ----
static struct { uint16_t h; uint32_t at; } dupes[12];
static int dupe(uint16_t h)
{
	for (int i = 0; i < 12; i++) if (dupes[i].h == h && dupes[i].at && now_ms - dupes[i].at < 30000) return 1;
	memmove(&dupes[1], &dupes[0], sizeof dupes[0] * 11);
	dupes[0].h = h; dupes[0].at = now_ms ? now_ms : 1;
	return 0;
}
static uint8_t digi_f[AX25_MAX]; static int digi_len; static uint32_t digi_at;
static void digipeat(const uint8_t *f, int len)
{
	int a = ax25_addr_end(f, len), nd = (a - 14) / 7;
	char c[10];
	int i = 0;
	while (i < nd && (f[14 + 7 * i + 6] & 0x80)) i++;	// the first digipeater not yet used
	if (i >= nd) return;
	const uint8_t *d = f + 14 + 7 * i;
	ax25_get_addr(d, c);
	int mine = is_me(c), wide11 = !strcmp(c, "WIDE1-1");
	if (!mine && !wide11) return;
	if (len + 7 > AX25_MAX) return;
	uint8_t *o = digi_f; int n;
	if (mine || nd >= 8) {					// your call: used; WIDE1-1 with no room left: your call in its place
		memcpy(o, f, (size_t)len); n = len;
		ax25_put_addr(o + 14 + 7 * i, saved.call, saved.ssid, i == nd - 1, 1);
	} else {						// WIDE1-1 -> YOURCALL*,WIDE1* (traced)
		memcpy(o, f, (size_t)(14 + 7 * i)); n = 14 + 7 * i;
		ax25_put_addr(o + n, saved.call, saved.ssid, 0, 1); n += 7;
		ax25_put_addr(o + n, "WIDE1", 0, i == nd - 1, 1); n += 7;
		memcpy(o + n, f + 14 + 7 * (i + 1), (size_t)(len - 14 - 7 * (i + 1))); n += len - 14 - 7 * (i + 1);
	}
	digi_len = n; digi_at = now_ms;
}

// ---- a frame heard ----
static uint8_t ts_have; static uint16_t ts_cand; static uint32_t ts_cand_ms;	// a time heard, waiting for another to agree
// EA7JRS (Copyright (C) 2026 Manuel - EA7JRS): the last frames heard, as text (TNC2), for a station's card (Packet,
// as the APRS LoRa+ app's LAST PACKET / DECODED / HOW IT GOT HERE): the last 6 stations, the newest first
#define NRAW 6
static struct { char key[10]; char tnc2[110]; uint8_t type, kind; } raws[NRAW];
static void raw_keep(const char *key, const uint8_t *f, int len, int type, int kind)
{
	int a = ax25_addr_end(f, len);
	if (!a || len < a + 2) return;
	int k;
	for (k = 0; k < NRAW - 1 && strcmp(raws[k].key, key); k++) {}
	memmove(&raws[1], &raws[0], sizeof raws[0] * (size_t)k);
	char *o = raws[0].tnc2, *e = raws[0].tnc2 + sizeof raws[0].tnc2 - 1;
	o += ax25_get_addr(f + 7, o); *o++ = '>'; o += ax25_get_addr(f, o);
	for (int i = 14; i < a && o < e - 12; i += 7) { *o++ = ','; o += ax25_get_addr(f + i, o); if (f[i + 6] & 0x80) *o++ = '*'; }
	*o++ = ':';
	for (int i = a + 2; i < len && o < e; i++) *o++ = f[i] >= ' ' && f[i] < 127 ? (char)f[i] : '.';
	*o = 0;
	strncpy(raws[0].key, key, 9); raws[0].key[9] = 0; raws[0].type = (uint8_t)type; raws[0].kind = (uint8_t)kind;
}
const char *aprs_raw_of(const char *key, int *type)	// the last frame heard from this station (TNC2), 0 not kept
{
	for (int k = 0; k < NRAW; k++) if (raws[k].key[0] && !strcmp(raws[k].key, key)) { if (type) *type = raws[k].type; return raws[k].tnc2; }
	return 0;
}
static void on_frame(const uint8_t *f, int len, int kind, int fixed)
{
	(void)fixed;
	int rf_heard = kind < RXK_C4FM;				// (EA7JRS: D-PRS and the like came by another mode)
	if (rf_heard) { aprs_frames++; port_kiss_ax25(f, len); }	// KISS mode: to the PC
	static aprs_pkt_t p;
	if (!aprs_parse(f, len, &p)) return;
	uint16_t h = hash(f, len);
	int seen = dupe(h);
	if (!p.third) team_heard(p.src);			// the group watch: heard just now
	// APRS+: the time, when the GPS has given none: a station's UTC time stamp, once a second packet agrees with the
	// first within two minutes (one station with a wrong clock does not set ours)
	if (rf_heard && !seen && !p.third && p.ts_h != 0xFF && (gps.time_src == GPS_TIME_NONE || gps.time_src == GPS_TIME_APRS)) {
		int now = p.ts_h * 60 + p.ts_m, was = (int)((ts_cand + ts_cand_ms / 60000u) % 1440u), d = (now - was + 1440) % 1440;
		if (ts_have && (d <= 2 || d >= 1438) && gps_set_time(GPS_TIME_APRS, 0, 0, 0, p.ts_h, p.ts_m, p.ts_s == 0xFF ? 30 : p.ts_s)) { ts_have = 0; changed = 1; }
		else { ts_have = 1; ts_cand = (uint16_t)now; ts_cand_ms = 0; }
	}
	char me[10]; aprs_my_call(me);
	if (me[0] && !strcmp(p.src, me) && !p.third) {		// your own packet, repeated: who by
		if (p.via[0]) { strcpy(aprs_digi_by, p.via); hhmm(&aprs_digi_h, &aprs_digi_m); aprs_digi_min = aprs_now_min(); changed = 1; }
		return;
	}
	if (aprs_cfg.digi && rf_heard && !seen && rf.hz == radio_aprs_hz() && saved.call[0] && !p.third) digipeat(f, len);
	int k = aprs_kind_of(p.type, 0);	// (EA7JRS: the FT5DE's filter, notice and ringer by kind)
	int beacon = k <= APK_OTHER;
	if (beacon && !(aprs_cfg.list_on >> k & 1)) return;	// not a kind kept in the list
	heard_kind = (uint8_t)k;
	if (beacon && !seen) ring(k);
	st_update(&p, kind);
	if (p.type != AP_MSG && p.type != AP_ACK && p.type != AP_REJ && p.type != AP_QUERY) raw_keep(p.type == AP_OBJECT || p.type == AP_ITEM ? p.name : p.src, f, len, p.type, kind);	// (EA7JRS)
	if (rf_heard && (p.type == AP_MSG || p.type == AP_ACK || p.type == AP_REJ || p.type == AP_BULLETIN || p.type == AP_QUERY)) {
		char path[60];				// the path it came by: "SRC>DST,DIGI*,..." (for ?APRST)
		int a = ax25_addr_end(f, len), k = 0;
		k += ax25_get_addr(f + 7, path + k); path[k++] = '>';
		k += ax25_get_addr(f, path + k);
		for (int i = 14; i < a && k < (int)sizeof path - 12; i += 7) { path[k++] = ','; k += ax25_get_addr(f + i, path + k); if (f[i + 6] & 0x80) path[k++] = '*'; }
		path[k] = 0;
		got_message(&p, path);
	}
}
void aprs_fsk_frame(const uint8_t *f, int len, int kind, int fixed, void *ctx) { (void)ctx; on_frame(f, len, kind, fixed); }	// EA7JRS: FSK 4800 (fsk48.c)

void aprs_init(void)
{
	cfg_load();
	msgs_load();
	afsk_init(on_frame);
	rnd_s ^= board_ticks();
}
static uint32_t emerg_left_ms;		// a timed emergency (EAI by message, man down): what is left
char aprs_eai_by[10];
void aprs_emergency(int on) { emerg_on = on; emerg_left_ms = 0; aprs_eai_by[0] = 0; if (on) since_beacon = 0xFFFFFFF; }	// (on: the first one at once)
void aprs_emergency_for(int minutes, const char *by)
{
	if (!emerg_on) since_beacon = 0xFFFFFFF;
	emerg_on = 1; emerg_left_ms = (uint32_t)minutes * 60000u;
	strncpy(aprs_eai_by, by, 9); aprs_eai_by[9] = 0;
}
uint32_t aprs_emergency_left_s(void) { return emerg_on ? (emerg_left_ms + 999) / 1000 : 0; }

// ---- the group watch (as the APRS LoRa+ tracker's, after Yaesu's ARTS and GM) and EAI by message ----
// Up to five callsigns. A member is IN while it has been heard within "OUT after" (and, if set, is within "Max
// distance"), OUT otherwise; the change is an event for the screen. Nobody is given for lost before that time has
// gone by since power on. With "Poll", whoever has been silent that long gets a "ping" message: this firmware and the
// tracker answer "pong, 73!". "EAI <code>" from a member starts your emergency for the time set, "EAI STOP <code>"
// ends it; the answer is "EAI ON nmin" / "EAI OFF". A wrong code or sender gets no answer.
aprs_team_t aprs_team[APRS_TEAM];
const uint8_t aprs_team_out_min[N_TEAM_OUT] = { 10, 5, 15, 30, 60 };
const uint8_t aprs_team_km[N_TEAM_KM] = { 0, 5, 10, 25, 50, 100 };
const uint8_t aprs_team_poll_min[N_TEAM_POLL] = { 0, 2, 5, 10 };
const uint8_t aprs_eai_min[N_EAI_MIN] = { 10, 1, 3, 5, 20, 30, 50 };
const uint8_t aprs_mandown_min[N_MANDOWN] = { 0, 5, 10, 20, 30 };
static uint32_t team_ms, team_up_s, team_poll_s[APRS_TEAM];
static uint8_t team_ev[APRS_TEAM];		// a change not yet told
int aprs_team_slot(const char *call)
{
	for (int i = 0; i < APRS_TEAM; i++) {
		const char *m = aprs_cfg.team[i];
		if (!m[0]) continue;
		int n = 0, dash = 0;
		while (m[n] && m[n] == call[n]) { if (m[n] == '-') dash = 1; n++; }
		if (!m[n] && (!call[n] || (call[n] == '-' && !dash))) return i;	// the same, or a member written with no SSID
	}
	return -1;
}
int aprs_team_toggle(const char *call)
{
	int k = -1, n = 0;
	for (int i = 0; i < APRS_TEAM; i++) if (!strcmp(aprs_cfg.team[i], call)) k = i;
	if (k >= 0) aprs_cfg.team[k][0] = 0;
	else {
		for (int i = 0; i < APRS_TEAM && k < 0; i++) if (!aprs_cfg.team[i][0]) k = i;
		if (k < 0) return -1;
		strncpy(aprs_cfg.team[k], call, 9); aprs_cfg.team[k][9] = 0;
		aprs_team[k].state = TEAM_UNKNOWN; aprs_team[k].ever = 0; aprs_team[k].heard_s = 0; team_ev[k] = 0;
		for (int i = 0; i < nstations; i++) if (!strcmp(stations[i].call, call)) { aprs_team[k].ever = 1; aprs_team[k].state = TEAM_IN; }	// on the list: heard, in range (no alert for this)
	}
	for (int i = 0; i < APRS_TEAM; i++) if (aprs_cfg.team[i][0]) n++;
	aprs_cfg_dirty();
	return n;
}
int aprs_team_event(char call[10])
{
	for (int i = 0; i < APRS_TEAM; i++) if (team_ev[i]) { int e = team_ev[i]; team_ev[i] = 0; strcpy(call, aprs_cfg.team[i]); return e; }
	return 0;
}
static const char *team_addr(int i, char *t)	// where to write to a member: its call as last heard, or as written
{
	for (int k = 0; k < nstations; k++) if (aprs_team_slot(stations[k].call) == i) return stations[k].call;
	strcpy(t, aprs_cfg.team[i]); return t;
}
int aprs_team_ping(int slot)
{
	int n = 0; char t[10];
	for (int i = 0; i < APRS_TEAM; i++) if (aprs_cfg.team[i][0] && (slot < 0 || slot == i) && aprs_msg_send(team_addr(i, t), "ping")) { n++; team_poll_s[i] = 0; }
	return n;
}
int aprs_team_say(const char *text)
{
	int n = 0; char t[10];
	for (int i = 0; i < APRS_TEAM; i++) if (aprs_cfg.team[i][0] && aprs_team[i].state == TEAM_IN && aprs_msg_send(team_addr(i, t), text)) n++;
	return n;
}
static void team_heard(const char *call)
{
	int i = aprs_team_slot(call);
	if (i >= 0) { aprs_team[i].heard_s = 0; aprs_team[i].ever = 1; team_poll_s[i] = 0; }
}
static void team_second(void)
{
	uint32_t out_s = (uint32_t)aprs_team_out_min[aprs_cfg.team_out < N_TEAM_OUT ? aprs_cfg.team_out : 0] * 60u;
	uint32_t km = aprs_team_km[aprs_cfg.team_km < N_TEAM_KM ? aprs_cfg.team_km : 0];
	uint32_t poll_s = (uint32_t)aprs_team_poll_min[aprs_cfg.team_poll < N_TEAM_POLL ? aprs_cfg.team_poll : 0] * 60u;
	if (team_up_s < 0xFFFFFF) team_up_s++;
	for (int i = 0; i < APRS_TEAM; i++) {
		aprs_team_t *m = &aprs_team[i];
		if (!aprs_cfg.team[i][0]) { m->state = TEAM_UNKNOWN; continue; }
		if (m->heard_s < 0xFFFFFF) m->heard_s++;
		int in = m->ever && m->heard_s < out_s;
		if (in && km && gps.fix)		// and near enough, when its position is known
			for (int k = 0; k < nstations; k++)
				if (aprs_team_slot(stations[k].call) == i && stations[k].lat_e5 != 0x7FFFFFFF && geo_metres_e5(gps.lat_e5, gps.lon_e5, stations[k].lat_e5, stations[k].lon_e5) > km * 1000u) in = 0;
		if (in && m->state != TEAM_IN) { m->state = TEAM_IN; team_ev[i] = TEAM_IN; changed = 1; }
		else if (!in && (m->state == TEAM_IN || (m->state == TEAM_UNKNOWN && team_up_s >= out_s))) {
			if (m->state == TEAM_IN) team_ev[i] = TEAM_OUT;
			m->state = TEAM_OUT; changed = 1;
		}
		if (poll_s && saved.call[0] && ++team_poll_s[i] >= poll_s && m->heard_s >= poll_s) aprs_team_ping(i);
	}
}
static int upper_eq(const char *a, const char *b)	// the same, whatever the case
{
	for (;; a++, b++) {
		char x = *a >= 'a' && *a <= 'z' ? (char)(*a - 32) : *a, y = *b >= 'a' && *b <= 'z' ? (char)(*b - 32) : *b;
		if (x != y) return 0;
		if (!x) return 1;
	}
}
// "ping" to you: "pong, 73!", only with Setup > Answer queries on (as ?APRS?: off until chosen, so nobody else makes the
// radio transmit). EA7JRS: and "EAI <code>" from a member of your group, with Setup > EAI on and its code set
static void team_message(const char *from, const char *text)
{
	char u[5]; int n = 0;
	for (; n < 4 && text[n]; n++) u[n] = text[n] >= 'a' && text[n] <= 'z' ? (char)(text[n] - 32) : text[n];
	u[n] = 0;
	if (!strcmp(u, "PING")) { if (!text[4] && aprs_cfg.queries) aprs_msg_send(from, "pong, 73!"); return; }
	if (strcmp(u, "EAI ") || !aprs_cfg.eai || strlen(aprs_cfg.eai_code) < 4 || aprs_team_slot(from) < 0) return;
	const char *r = text + 4;
	while (*r == ' ') r++;
	int stop = (r[0] == 'S' || r[0] == 's') && (r[1] == 'T' || r[1] == 't') && (r[2] == 'O' || r[2] == 'o') && (r[3] == 'P' || r[3] == 'p') && r[4] == ' ';
	if (stop) { r += 5; while (*r == ' ') r++; }
	char code[13]; n = 0;
	for (; n < 12 && r[n]; n++) code[n] = r[n];
	if (r[n]) return;					// (longer than a code can be)
	while (n && code[n - 1] == ' ') n--;
	code[n] = 0;
	if (!upper_eq(code, aprs_cfg.eai_code)) return;		// a wrong code: no answer (the function is not given away)
	if (stop) { aprs_emergency(0); aprs_msg_send(from, "EAI OFF"); changed = 1; return; }
	int min = aprs_eai_min[aprs_cfg.eai_min < N_EAI_MIN ? aprs_cfg.eai_min : 0];
	aprs_emergency_for(min, from);
	char a[16], *p = a;
	memcpy(p, "EAI ON ", 7); p += 7;
	if (min >= 10) *p++ = (char)('0' + min / 10);
	*p++ = (char)('0' + min % 10); memcpy(p, "min", 4);
	aprs_msg_send(from, a);
	changed = 1;
}
void aprs_samples(const int16_t *x, int n) { afsk_samples(x, n); }
static uint8_t inj_f[AX25_MAX];		// (aprs_inject and aprs_heard_tnc2: one buffer)
void aprs_inject(const char *tnc2, int kind)	// the simulators and the web emulator: a frame as if heard
{
	uint8_t *f = inj_f;
	int n = ax25_from_tnc2(tnc2, f, sizeof inj_f);
	if (n) on_frame(f, n, kind, 0);
}
// EA7JRS: a ship heard by an AIS receiver on the cable (ais.c): in the list by its MMSI, its name (when a static
// message has given it) kept as the comment. At most 8 of them, the nearest: a busy harbour does not push the APRS
// stations out. An active AIS-SART, MOB or EPIRB-AIS always gets in, as an emergency
static uint32_t ais_q[4]; static int ais_qn;	// ships with a new position, for ui.c's alerts
void aprs_heard_ais(const ais_msg_t *m)
{
	char k[10]; uint32_t v = m->mmsi;
	for (int i = 8; i >= 0; i--) { k[i] = (char)('0' + v % 10); v /= 10; }
	k[9] = 0;
	station_t *s = 0;
	for (int i = 0; i < nstations; i++) if (!strcmp(stations[i].call, k)) s = &stations[i];
	if (m->has_name || m->has_call) {		// a static message: the name and call of one already in the list
		if (!s) return;
		char t[28], *p = t; const char *w = m->has_name ? m->name : m->call;
		while (*w && p < t + 20) *p++ = *w++;
		if (m->has_name && m->has_call && p < t + 26) { *p++ = ' '; for (w = m->call; *w && p < t + 27; ) *p++ = *w++; }
		*p = 0;
		strcpy(s->text, t); changed = 1;
		if (!m->has_pos) return;
	}
	if (!m->has_pos) return;
	int sart = ais_sart(m);
	if (!s) {
		int n = 0, far = -1; uint32_t fm = 0, dm = gps.had_fix ? geo_metres_e5(gps.lat_e5, gps.lon_e5, m->lat_e5, m->lon_e5) : 0;
		for (int i = 0; i < nstations; i++) {
			if (stations[i].kind != RXK_AIS) continue;
			n++;
			uint32_t d = gps.had_fix && stations[i].lat_e5 != 0x7FFFFFFF ? geo_metres_e5(gps.lat_e5, gps.lon_e5, stations[i].lat_e5, stations[i].lon_e5) : 0;
			if (!(stations[i].flags & ST_EMERG) && (far < 0 || d >= fm)) { far = i; fm = d; }
		}
		if (n >= 8) {
			if (far < 0 || (!sart && dm >= fm)) return;	// farther than every ship kept
			s = &stations[far];
			memset(s, 0, sizeof *s); strcpy(s->call, k); s->alt = -32768; s->wx_temp = APRS_NOTEMP; s->wx_hum = -1; s->wx_dir = -1; s->wx_wind = 255;
		} else s = st_get(k);
		const char *w = sart == 1 ? "AIS-SART ACTIVE" : sart == 2 ? "AIS-SART test" : m->type == 21 ? "AIS aid to navigation" : m->type >= 18 ? "AIS class B" : "AIS class A";
		strcpy(s->text, w);
	}
	s->count++; hhmm(&s->hour, &s->minute); s->kind = RXK_AIS;
	s->via[0] = 0; s->flags &= (uint8_t)~(ST_DIGI | ST_EMERG);
	if (sart == 1) s->flags |= ST_EMERG;
	s->lat_e5 = m->lat_e5; s->lon_e5 = m->lon_e5; s->alt = -32768;
	s->speed = (int16_t)(m->has_mov ? m->sog_kn10 * 1852 / 10000 : -1);
	s->course = (int16_t)(m->has_mov ? m->cog10 / 10 : -1);
	uint32_t p3 = m->mmsi / 1000000u;
	s->sym_t = sart ? '\\' : m->type == 21 ? '\\' : '/';
	s->sym_c = sart ? '!' : m->type == 21 ? 'N' : p3 == 111 ? '^' : 's';	// an emergency, a navigation buoy, a SAR aircraft, a ship
	changed = 1;
	if (ais_qn < 4) ais_q[ais_qn++] = m->mmsi;	// for the alerts (SART, collision): ui.c
	else if (sart == 1) ais_q[3] = m->mmsi;		// (full: an emergency takes the last place)
}
uint32_t aprs_ais_new(void) { if (!ais_qn) return 0; uint32_t v = ais_q[0]; ais_qn--; for (int i = 0; i < ais_qn; i++) ais_q[i] = ais_q[i + 1]; return v; }
// EA7JRS: a Yaesu radio's position heard in C4FM (its GPS inside the voice): on the list as a station, and for the
// group watch, as an APRS beacon would be. Its symbol by the model: a car for the mobiles, a house for the FT-991A,
// a repeater for the DR-1X / DR-2X, a person for the handhelds
// EA7JRS: a station's position heard outside APRS (a Yaesu's GPS in C4FM, an ICOM's NMEA in D-STAR, a DMR radio's GPS
// Info or LRRP): on the list, with how it came (kind) and a text, and for the group watch
void aprs_heard_at(const char *call, int32_t lat_e5, int32_t lon_e5, int kind, const char *text, char sym_c)
{
	char k[10]; int n = 0;
	while (n < 9 && call[n] && call[n] != ' ') { k[n] = call[n]; n++; }
	k[n] = 0;
	if (!n) return;
	station_t *s = st_get(k); heard(k);
	s->count++; hhmm(&s->hour, &s->minute); s->kind = (uint8_t)kind;
	s->via[0] = 0; s->flags &= (uint8_t)~(ST_DIGI | ST_EMERG);
	s->lat_e5 = lat_e5; s->lon_e5 = lon_e5; s->course = s->speed = -1; s->alt = -32768;
	s->sym_t = '/'; s->sym_c = sym_c;
	strncpy(s->text, text, sizeof s->text - 1); s->text[sizeof s->text - 1] = 0;
	changed = 1;
	team_heard(k);
}
// EA7JRS: a Yaesu radio's position heard in C4FM (its GPS inside the voice). Its symbol by the model: a car for the
// mobiles, a house for the FT-991A, a repeater for the DR-1X / DR-2X, a person for the handhelds
void aprs_heard_c4fm(const char *call, int32_t lat_e5, int32_t lon_e5, const char *radio)
{
	char t[28]; char *p = t; const char *w = "C4FM ";
	while (*w) *p++ = *w++;
	for (w = radio ? radio : "Yaesu"; *w && p < t + sizeof t - 1; ) *p++ = *w++;
	*p = 0;
	aprs_heard_at(call, lat_e5, lon_e5, RXK_C4FM, t, !radio ? '[' : (radio[1] == 'T' && radio[2] == 'M') ? '>' : radio[0] == 'D' ? 'r' : !strcmp(radio, "FT-991A") ? '-' : '[');
}
// EA7JRS: an M17 radio's position (its LSF's GNSS META): the symbol by its station type (a house fixed, a car mobile,
// a person handheld), its course, speed and altitude when it sent them, and its META text if it sent one
void aprs_heard_m17(const char *call, int32_t lat_e5, int32_t lon_e5, int type, int course, int speed_kmh, int alt_m, const char *text)
{
	char t[28]; char *p = t; const char *w = text && text[0] ? text : type == 1 ? "M17 mobile" : type == 0 ? "M17 fixed" : "M17 GNSS";
	while (*w && p < t + sizeof t - 1) *p++ = *w++;
	*p = 0;
	aprs_heard_at(call, lat_e5, lon_e5, RXK_M17, t, type == 0 ? '-' : type == 1 ? '>' : '[');
	station_t *s = st_get(call);
	s->course = (int16_t)course; s->speed = (int16_t)speed_kmh; s->alt = (int16_t)alt_m;
}
// EA7JRS: an APRS packet in TNC2 text heard outside APRS RF (D-PRS in D-STAR): parsed as one, but neither digipeated,
// nor passed to KISS, nor answered (it did not come on the APRS frequency)
void aprs_heard_tnc2(const char *tnc2, int kind)
{
	uint8_t *f = inj_f;
	int n = ax25_from_tnc2(tnc2, f, sizeof inj_f);
	if (n) on_frame(f, n, kind, 0);
}

// ---- EA7JRS: KISS from the computer. Its data frames wait in a queue instead of being lost when the channel is busy
// or the radio is transmitting, and go out as a KISS TNC sends them: the channel heard clear for a slot time, then
// sent with a chance of P / 256 each slot (p-persistence; full duplex: at once). The KISS parameters TXDELAY, P,
// SlotTime and FullDuplex are taken (not kept over power off). The KISS port says the FEC: 0 the APRS app's, 1 plain
// AX.25, 2 FX.25, 3 IL2P+CRC. 420 bytes hold five or six APRS frames; a frame waiting more than 30 s is dropped (the computer's software resends) ----
static uint8_t kq[800]; static uint16_t kq_n;		// frames back to back: length (2), FEC (1), the frame
static uint8_t k_txd, k_p = 63, k_slot = 10, k_full;	// TXDELAY (10 ms, 0: the APRS app's), P (0-255), SlotTime (10 ms)
static uint32_t k_wait, k_age;
uint32_t aprs_kiss_drops;
void aprs_kiss_in(int cmd, const uint8_t *d, int n)
{
	int port = (cmd >> 4) & 15, c = cmd & 15;
	if (cmd == 0xFF) return;					// return from KISS (stays in KISS here)
	if (c != 0) {
		if (n < 1) return;
		if (c == 1) k_txd = d[0]; else if (c == 2) k_p = d[0]; else if (c == 3) k_slot = d[0]; else if (c == 5) k_full = d[0] != 0;
		return;							// (4 TXtail and 6 SetHardware: nothing to do)
	}
	if (n < 15 || n > AX25_MAX) return;			// (EA7JRS: 15, an AX.25 S or U frame: SABM, UA, RR, DISC)
	if ((size_t)kq_n + 3u + (size_t)n > sizeof kq) { aprs_kiss_drops++; return; }
	uint8_t fec = port == 1 ? FEC_AX25 : port == 2 ? FEC_FX25_16 : port == 3 ? FEC_IL2P : 0xFF;
	kq[kq_n] = (uint8_t)n; kq[kq_n + 1] = (uint8_t)(n >> 8); kq[kq_n + 2] = fec;
	memcpy(kq + kq_n + 3, d, (size_t)n);
	kq_n = (uint16_t)(kq_n + 3 + n);
}
uint8_t *aprs_kiss_mem(unsigned *n) { kq_n = 0; *n = sizeof kq; return kq; }	// EA7JRS: D-RATS borrows it (KISS off)
void aprs_kiss_clear(void) { kq_n = 0; k_age = 0; }
int aprs_kiss_waiting(void) { int k = 0; for (unsigned i = 0; i < kq_n; i += 3u + (unsigned)(kq[i] | kq[i + 1] << 8)) k++; return k; }
static void kiss_pop(void) { unsigned l = 3u + (unsigned)(kq[0] | kq[1] << 8); memmove(kq, kq + l, kq_n - l); kq_n = (uint16_t)(kq_n - l); k_age = 0; }

// ---- the timers: beacons, the queue, saving ----
static uint32_t clear_ms, gap_ms = 0xFFFF, slot_ms = 200;
static int first_fix_done;
static int send(const uint8_t *f, int n)		// on the APRS frequency; 0 if it couldn't go now
{
	if (!radio_aprs_raw(f, n)) return 0;
	gap_ms = 0; slot_ms = 100 + rnd(400);
	return 1;
}
static uint32_t beacon_every(int mode)	// the time between beacons now, ms (mode: saved.beacon, 6 an emergency; not 0 or 4)
{
	uint32_t due;
	if (mode == 6) due = 60000;				// your emergency: every minute
	else if (mode <= 3) { static const uint16_t fixed_s[] = { 0, 300, 600, 1800 }; due = fixed_s[mode] * 1000u; }
	else {
		const sb_t b = sb_now(aprs_cfg.sb < N_SB ? aprs_cfg.sb : 0);
		int v = typed_pos() >= 0 ? 0 : gps.speed_kmh10 / 10;	// (EA7JRS: a typed position: not moving)
		uint32_t rate = v <= b.slow ? b.slow_s : v >= b.fast ? b.fast_s : (uint32_t)b.fast_s * b.fast / (uint32_t)v;
		if (rate > b.slow_s) rate = b.slow_s;
		due = rate * 1000u;
		if (v > b.slow && since_beacon >= b.min_s * 1000u) {	// corner pegging
			int turn = (int)gps.course10 - (int)last_course; if (turn < 0) turn = -turn; if (turn > 1800) turn = 3600 - turn;
			int mph = v * 621 / 1000; if (mph < 1) mph = 1;
			if (turn >= (b.turn_min + b.slope / mph) * 10) due = 0;
		}
	}
	return due;
}
// 1.5 (GitHub #75): for the APRS app's My beacon page. What holds the timed beacons now (0: nothing), and the seconds
// until the next one (0xFFFFFFFF: none timed)
const char *aprs_beacon_hold(uint32_t *next_s)
{
	int mode = emerg_on ? 6 : saved.beacon;
	*next_s = 0xFFFFFFFFu;
	if (!mode) return "Off: # turns it on";
	if (!saved.call[0]) return "no callsign: * sets it";
	if (mode == 4) return "after you transmit";
	if (!aprs_has_pos()) return "Waiting for a GPS fix";
	if (typed_pos() < 0 && !gps_good() && mode != 6) return "Poor fix (HDOP over 5)";
	uint32_t due = beacon_every(mode);
	*next_s = !first_fix_done || since_beacon >= due ? 0 : (due - since_beacon + 999) / 1000;
	return 0;
}
static void beacon_timers(uint32_t ms)
{
	if (since_beacon < 0xFFFFFFF) since_beacon += ms;
	int mode = saved.beacon;
	if (emerg_on) mode = 6;
	if (!mode || mode == 4 || !aprs_has_pos() || !saved.call[0]) return;	// (After TX: radio.c)
	if (typed_pos() < 0 && !gps_good() && mode != 6) return;			// a poor fix (HDOP over 5): wait for a better one; an emergency goes anyway
	uint32_t due = beacon_every(mode);
	if (!first_fix_done) { first_fix_done = 1; due = 0; }	// the first fix after power on: a beacon at once
	if (since_beacon >= due) {
		const char *w = radio_beacon();
		if (!strcmp(w, "Channel busy") || !strcmp(w, "Transmitting")) since_beacon = due > 5000 ? due - 5000 : 0;	// again in 5 s
		else since_beacon = 0;
	}
}
void aprs_tick(uint32_t ms)
{
	now_ms += ms;
	if (ts_cand_ms < 600000) ts_cand_ms += ms; else ts_have = 0;
	if ((team_ms += ms) >= 1000) { team_ms -= 1000; team_second(); }
	if (emerg_on && emerg_left_ms) { if (emerg_left_ms > ms) emerg_left_ms -= ms; else { aprs_emergency(0); changed = 1; } }	// a timed emergency ends	// (a time heard long ago no longer counts)
	if (cfg_dirty && (cfg_wait += ms) > 3000) { cfg_dirty = 0; cfg_save(); }
	if (msgs_dirty && !rv.tx && (msgs_wait += ms) > 15000) { msgs_dirty = 0; msgs_save(); }	// (15 s: several changes, one write)
	if (gap_ms < 0xFFFF) gap_ms += ms;
	int here = rf.hz == radio_aprs_hz();
	if (here && (rf.open || radio_aprs_rx_busy())) clear_ms = 0; else if (clear_ms < 0xFFFFFF) clear_ms += ms;	// (1.5: a packet, heard or not)
	if (beacon_due && (beacon_due -= (int)ms) <= 0) beacon_due = -1;	// a query's answer: due now
	if (kq_n && (k_age += ms) > 30000) { kiss_pop(); aprs_kiss_drops++; }	// (EA7JRS: KISS, too old)
	static uint32_t kclear_ms;		// EA7JRS: KISS on this channel (Winlink and the like): how long it has been clear
	int kh = radio_kiss_here();
	if (kh && rf.open) kclear_ms = 0; else if (kclear_ms < 0xFFFFFF) kclear_ms += ms;
	if (rv.tx) return;
	beacon_timers(ms);
	if (digi_len && now_ms - digi_at > 5000) digi_len = 0;	// too late to be useful
	if (kq_n && gap_ms >= 300 && (k_full || (kh ? kclear_ms >= (uint32_t)k_slot * 10u : !here || clear_ms >= (uint32_t)k_slot * 10u))) {	// EA7JRS: KISS, p-persistence
		if ((k_wait += ms) >= (uint32_t)k_slot * 10u) {
			k_wait = 0;
			if (k_full || rnd(256) <= k_p) {
				unsigned l = (unsigned)(kq[0] | kq[1] << 8);
				tx_fec = kq[2]; tx_txd_ms = (uint16_t)(k_txd * 10u);
				int ok = kh ? radio_kiss_raw(kq + 3, (int)l) : radio_aprs_raw(kq + 3, (int)l);
				tx_fec = 0xFF; tx_txd_ms = 0;
				if (ok) { kiss_pop(); gap_ms = 0; slot_ms = 100 + rnd(400); }
				return;
			}
		}
	} else k_wait = 0;
	if (gap_ms < 1500 || clear_ms < slot_ms) return;		// a gap after each of ours, the channel clear a moment
	uint8_t *f = txf;
	const int fmax = sizeof txf;
	char info[100];
	int n;
	if (digi_len && here) { if (radio_aprs_raw(digi_f, digi_len)) { digi_len = 0; gap_ms = 0; slot_ms = 100 + rnd(400); } return; }
	if (nacks && here) {
		n = aprs_info_ack(acks[0].to, acks[0].id, 0, info, sizeof info);
		n = frame(f, fmax, APRS_TOCALL, info, n, 1);
		if (n && send(f, n)) { memmove(&acks[0], &acks[1], sizeof acks[0] * 3); nacks--; }
		return;
	}
	if (reply_to[0] && here) {
		n = aprs_info_msg(reply_to, reply_text, "", info, sizeof info);
		n = frame(f, fmax, APRS_TOCALL, info, n, 1);
		if (n && send(f, n)) reply_to[0] = 0;
		return;
	}
	if (beacon_due < 0) { beacon_due = 0; if (aprs_has_pos()) radio_beacon(); return; }
	if (status_due) {
		const char *stx = aprs_cfg.stat_sel && aprs_cfg.stat_sel <= 4 && aprs_cfg.stat2[aprs_cfg.stat_sel - 1][0] ? aprs_cfg.stat2[aprs_cfg.stat_sel - 1] : aprs_cfg.status;	// (EA7JRS: the one chosen of 5)
		n = aprs_info_status(stx[0] ? stx : "WaveX DM-32 APRS", info, sizeof info);
		n = frame(f, fmax, APRS_TOCALL, info, n, 1);
		if (!n || send(f, n)) status_due = 0;
		return;
	}
	// your messages: again after 30 s, 1, 2 and 5 min until acknowledged, then 15 min more for a late ack (EA7JRS, as
	// the APRS LoRa+ app: 5 sends in about 23 minutes; the aprs.world guide's de facto hour would load the channel); to
	// a group, once (MS_GROUP)
	static const uint16_t wait_s[5] = { 30, 60, 120, 300, 900 };
	for (int i = 0; i < aprs_nmsgs; i++) {
		aprs_msg_t *m = &aprs_msgs[i];
		if (m->state != MS_SENDING || (int32_t)(now_ms - m->next_ms) < 0) continue;
		if (m->tries >= 5) { m->state = MS_FAILED; changed = 1; msgs_changed(); aprs_outcome(2, m->call); continue; }
		n = aprs_info_msg(m->call, m->text, m->id, info, sizeof info);
		n = frame(f, fmax, APRS_TOCALL, info, n, 1);
		if (n && send(f, n)) {
			ring(APK_TXMSG);			// (EA7JRS: the FT5DE's TX MSG sound)
			if (!m->id[0]) m->state = MS_GROUP;
			else { m->next_ms = now_ms + wait_s[m->tries] * 1000u; m->tries++; }
			changed = 1; msgs_changed();
		}
		return;
	}
}
