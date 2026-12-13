// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// WaveX DM-32: DSC on VHF channel 70, receive only (see dsc.h). Fixed point: each tone is correlated over one bit (the
// matched filter), each level against its own envelope (W7AY's automatic threshold, which also takes away the FM
// pre-emphasis), and the bit clock follows the transitions. The calls are read as M.493 has them: a dot pattern, the
// phasing (DX symbol 125 and RX symbols 111 down to 104), then each symbol twice, DX and its RX copy five symbols later;
// the copy without detectable errors is taken when both agree, else the symbol that best matches both together.
#include <string.h>
#include "dsc.h"

dsc_heard_t dsc_list[NDSC];
int ndsc;
uint32_t dsc_calls, dsc_bad;
static uint32_t now_s;
static int8_t fresh = -1;

// ---- 10-unit symbols: 7 information bits, least significant first, then the number of 0 bits among them
static int ones7(int v) { int n = 0; for (int i = 0; i < 7; i++) n += (v >> i) & 1; return n; }
int dsc_codeword(int sym)
{
	int w = 0;
	for (int i = 0; i < 7; i++) w = (w << 1) | ((sym >> i) & 1);
	int zeros = 7 - ones7(sym & 0x7F);
	for (int i = 2; i >= 0; i--) w = (w << 1) | ((zeros >> i) & 1);
	return w;
}
int dsc_symbol_of(int word)
{
	int s = 0;
	for (int i = 0; i < 7; i++) if ((word >> (9 - i)) & 1) s |= 1 << i;
	return 7 - ones7(s) == (word & 7) ? s : -1;
}

// ---- names
const char *dsc_fmt_name(int f)
{
	switch (f) { case DSC_FMT_AREA: return "Area call"; case DSC_FMT_DISTRESS: return "DISTRESS ALERT"; case DSC_FMT_GROUP: return "Group call";
	case DSC_FMT_ALL: return "All ships"; case DSC_FMT_INDIV: return "Individual call"; case DSC_FMT_AUTO: return "Automatic call"; }
	return "Call";
}
const char *dsc_cat_name(int c)
{
	switch (c) { case DSC_CAT_ROUTINE: return "Routine"; case DSC_CAT_SAFETY: return "Safety"; case DSC_CAT_URGENCY: return "Urgency"; case DSC_CAT_DISTRESS: return "Distress"; }
	return "";
}
const char *dsc_nature_name(int n)
{
	static const char *const t[13] = { "Fire, explosion", "Flooding", "Collision", "Grounding", "Listing, capsizing", "Sinking",
		"Disabled and adrift", "Undesignated distress", "Abandoning ship", "Piracy, armed attack", "Man overboard", "", "EPIRB emission" };
	return n >= 100 && n <= 112 && t[n - 100][0] ? t[n - 100] : "";
}
const char *dsc_tc1_name(int t)
{
	switch (t) { case 100: return "FM simplex"; case 101: return "FM duplex"; case 103: return "Polling"; case 104: return "Unable to comply";
	case 105: return "End of call"; case 106: return "Data"; case 109: return "SSB voice"; case 110: return "Distress ack"; case 112: return "Distress relay";
	case 113: return "TTY FEC"; case 115: return "TTY ARQ"; case 118: return "Test"; case 121: return "Position update"; case 126: return "No information"; }
	return "";
}
const char *dsc_mmsi_kind(uint32_t m)
{
	if (m < 10000000u) return "coast station";
	if (m < 100000000u) return "group";
	uint32_t p3 = m / 1000000u, p2 = m / 10000000u;
	if (p3 == 111) return "SAR aircraft";
	if (p3 == 970) return "AIS-SART";
	if (p3 == 972) return "MOB device";
	if (p3 == 974) return "EPIRB-AIS";
	if (p2 == 98) return "craft of a ship";
	if (p2 == 99) return "aid to navigation";
	return "ship";
}
char *dsc_mmsi(char *p, uint32_t m)
{
	for (int i = 8; i >= 0; i--) { p[i] = (char)('0' + m % 10); m /= 10; }
	p[9] = 0;
	return p + 9;
}
int dsc_alarm(const dsc_call_t *c) { return c->valid && (c->fmt == DSC_FMT_DISTRESS || c->cat == DSC_CAT_DISTRESS || c->cat == DSC_CAT_URGENCY); }
uint32_t dsc_ship(const dsc_call_t *c) { return c->fmt != DSC_FMT_DISTRESS && c->distress ? c->distress : c->self; }

// ---- marine VHF channels (ITU-R RR Appendix 18): what a ship hears on one. Ships send on 156.000 + 0.050 x n (1-28)
// or 156.025 + 0.050 x (n - 60) (60-88); coast stations 4.6 MHz above on the duplex channels. 1xxx: the channel's ship
// frequency used simplex, 2xxx its coast one (as M.493 writes them)
uint32_t dsc_ch_hz(int ch)
{
	int coast = 0;
	if (ch >= 2000 && ch < 3000) { coast = 2; ch -= 2000; } else if (ch >= 1000 && ch < 2000) { coast = 1; ch -= 1000; }
	uint32_t hz;
	if (ch >= 1 && ch <= 28) hz = 156000000u + 50000u * (uint32_t)ch;
	else if (ch >= 60 && ch <= 88) hz = 156025000u + 50000u * (uint32_t)(ch - 60);
	else return 0;
	static const uint8_t simplex[] = { 6, 8, 9, 10, 13, 15, 16, 17, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77 };
	int sx = 0; for (unsigned i = 0; i < sizeof simplex; i++) if (simplex[i] == ch) sx = 1;
	if (coast == 2 || (!coast && !sx)) hz += 4600000u;
	return hz;
}
// a call for this station: to its MMSI (individual, automatic), or an area call over where it is
int dsc_for_me(const dsc_call_t *c, uint32_t mmsi, int have_pos, int32_t lat_e5, int32_t lon_e5)
{
	if (!c->valid || !mmsi) return 0;
	if ((c->fmt == DSC_FMT_INDIV || c->fmt == DSC_FMT_AUTO) && c->addr == mmsi) return 1;
	if (c->fmt == DSC_FMT_AREA && c->has_area && have_pos) {
		int32_t n = c->area_la * 100000, w = c->area_lo * 100000;
		return lat_e5 <= n && lat_e5 >= n - c->area_dla * 100000 && lon_e5 >= w && lon_e5 <= w + c->area_dlo * 100000;
	}
	return 0;
}

// ---- reading a call
typedef struct { const uint8_t *s; int n, i; } rd_t;
static int next(rd_t *r) { int v = r->i < r->n ? (r->s[r->i] == 0xFF ? -1 : r->s[r->i]) : -1; r->i++; return v; }
static int peek(rd_t *r, int k) { return r->i + k < r->n ? (r->s[r->i + k] == 0xFF ? -1 : r->s[r->i + k]) : -1; }
static int digits(rd_t *r, int k, char *d)	// k symbols of two decimal digits each: 1, or 0 at one that is not
{
	for (int j = 0; j < k; j++) { int v = next(r); if (v < 0 || v > 99) return 0; d[2 * j] = (char)('0' + v / 10); d[2 * j + 1] = (char)('0' + v % 10); }
	d[2 * k] = 0;
	return 1;
}
static uint32_t num(const char *d, int from, int to) { uint32_t v = 0; for (int i = from; i < to; i++) v = v * 10 + (uint32_t)(d[i] - '0'); return v; }
static uint32_t mmsi_of(rd_t *r, int *ok) { char d[12]; if (!digits(r, 5, d)) { *ok = 0; return 0; } *ok = 1; return num(d, 0, 9); }	// (the 10th digit: 0)
static int position(const char *d, dsc_call_t *c)	// 1 read (or not given: 9999999999), 0 wrong
{
	if (!strcmp(d, "9999999999")) return 1;
	uint32_t la = num(d, 1, 3), lam = num(d, 3, 5), lo = num(d, 5, 8), lom = num(d, 8, 10);
	if (lam >= 60 || lom >= 60 || la * 60 + lam > 90 * 60 || lo * 60 + lom > 180 * 60 || d[0] > '3') return 0;
	int32_t a = (int32_t)(la * 100000u + lam * 100000u / 60u), o = (int32_t)(lo * 100000u + lom * 100000u / 60u);
	if (d[0] == '2' || d[0] == '3') a = -a;
	if (d[0] == '1' || d[0] == '3') o = -o;
	c->lat_e5 = a; c->lon_e5 = o; c->has_pos = 1;
	return 1;
}
static void freq(rd_t *r, uint32_t *hz, uint16_t *ch)
{
	if (peek(r, 0) == 126 && peek(r, 1) == 126 && peek(r, 2) == 126) { r->i += 3; return; }
	char d[12];
	if (!digits(r, 3, d)) return;
	if (d[0] == '4' && !digits(r, 1, d + 6)) return;
	if (d[0] <= '2') *hz = num(d, 0, 6) * 100u;		// MF / HF, 100 Hz
	else if (d[0] == '3') *ch = (uint16_t)num(d, 1, 6);	// an MF / HF channel
	else if (d[0] == '4') *hz = num(d, 1, 8) * 10u;		// 10 Hz
	else if (d[0] == '9') *ch = (uint16_t)num(d, 2, 6);	// a VHF channel
}
int dsc_parse(const uint8_t *sym, int n, dsc_call_t *c)
{
	memset(c, 0, sizeof *c); c->utc = -1;
	rd_t r = { sym, n, 0 };
	int fmt = next(&r), match = next(&r) == fmt, cat, ok, self_ok = 0, nat = -1, pos_ok = 1;
	char d[24];
	c->fmt = (uint8_t)(fmt < 0 ? 0 : fmt);
	if (fmt != DSC_FMT_DISTRESS) {
		if (fmt != DSC_FMT_ALL) {
			if (digits(&r, 5, d)) {
				if (fmt == DSC_FMT_AREA) {
					int la = (int)num(d, 1, 3), lo = (int)num(d, 3, 6);
					if (d[0] == '2' || d[0] == '3') la = -la;
					if (d[0] == '1' || d[0] == '3') lo = -lo;
					c->area_la = (int8_t)la; c->area_lo = (int16_t)lo; c->area_dla = (uint8_t)num(d, 6, 8); c->area_dlo = (uint8_t)num(d, 8, 10); c->has_area = 1;
				} else c->addr = num(d, 0, 9);
			}
		}
		cat = next(&r);
	} else cat = DSC_CAT_DISTRESS;
	c->cat = (uint8_t)(cat < 0 ? 0 : cat);
	c->self = mmsi_of(&r, &self_ok);
	if (fmt != DSC_FMT_DISTRESS) { int t = next(&r); c->tc1 = (uint8_t)(t < 0 ? 0 : t); if (cat != DSC_CAT_DISTRESS) { t = next(&r); c->tc2 = (uint8_t)(t < 0 ? 0 : t); } }
	if (fmt != DSC_FMT_DISTRESS && cat == DSC_CAT_DISTRESS) c->distress = mmsi_of(&r, &ok);
	if (fmt == DSC_FMT_DISTRESS || (cat == DSC_CAT_DISTRESS && n - r.i >= 11)) {
		nat = next(&r);
		if (digits(&r, 5, d)) pos_ok = position(d, c);
		if (digits(&r, 2, d) && strcmp(d, "8888")) c->utc = (int16_t)num(d, 0, 4);
		int s = next(&r); c->sub = (uint8_t)(s < 0 ? 0 : s);
	} else if (cat != DSC_CAT_DISTRESS) {
		if (peek(&r, 0) == 55) { if (digits(&r, 5, d)) pos_ok = position(d, c); }
		else {
			freq(&r, &c->rx_hz, &c->rx_ch);
			if (fmt != DSC_FMT_AUTO) freq(&r, &c->tx_hz, &c->tx_ch);
			else { next(&r); int k = n - 2 - r.i; for (int j = 0; j < k; j++) { int v = next(&r); if (v < 0 || v > 99) break; } }	// a telephone number
		}
	}
	c->nature = (uint8_t)(nat < 0 ? 0 : nat);
	int consumed = r.i;
	c->eos = (uint8_t)(n >= 2 && sym[n - 2] != 0xFF ? sym[n - 2] : 0);
	int x = 0, bad = 0;
	for (int k = 1; k < n - 1; k++) x ^= sym[k];
	for (int k = 0; k < n; k++) if (sym[k] == 0xFF) bad = 1;
	int ecc = n >= 4 && n >= 1 && x == sym[n - 1];
	int fmt_ok = fmt == DSC_FMT_AREA || fmt == DSC_FMT_DISTRESS || fmt == DSC_FMT_GROUP || fmt == DSC_FMT_ALL || fmt == DSC_FMT_INDIV || fmt == DSC_FMT_AUTO;
	int cat_ok = cat == DSC_CAT_ROUTINE || cat == DSC_CAT_SAFETY || cat == DSC_CAT_URGENCY || cat == DSC_CAT_DISTRESS;
	int eos_ok = c->eos == DSC_EOS_REQ || c->eos == DSC_EOS_ACK || c->eos == DSC_EOS;
	c->valid = (uint8_t)(match && fmt_ok && cat_ok && eos_ok && !bad && ecc && consumed == n - 2 && self_ok && (nat < 0 || (nat >= 100 && nat <= 112)) && pos_ok);
	if (!pos_ok) c->has_pos = 0;
	return c->valid;
}

// ---- the calls heard
void dsc_tick_s(uint32_t s) { now_s = s; }
int dsc_new(void) { int f = fresh; fresh = -1; return f; }
static void heard(const dsc_call_t *c, const uint8_t *sym, int n)
{
	uint32_t key = 2166136261u;
	for (int i = 0; i < n; i++) { key ^= sym[i]; key *= 16777619u; }
	for (int i = 0; i < ndsc; i++) if (dsc_list[i].key == key && now_s - dsc_list[i].last_s < 600) {	// a repeat: counted
		dsc_list[i].count++; dsc_list[i].last_s = now_s; return;
	}
	int at = ndsc < NDSC ? ndsc++ : 0;
	if (at == 0 && ndsc == NDSC) for (int i = 1; i < NDSC; i++) if (dsc_list[i].last_s < dsc_list[at].last_s) at = i;	// full: the oldest goes
	dsc_list[at].c = *c; dsc_list[at].key = key; dsc_list[at].count = 1; dsc_list[at].first_s = dsc_list[at].last_s = now_s;
	fresh = (int8_t)at;
}

void dsc_inject(const uint8_t *sym, int n) { dsc_call_t c; dsc_calls++; if (!dsc_parse(sym, n, &c)) { dsc_bad++; return; } heard(&c, sym, n); }	// (tests, the simulator)

// ---- symbols to a call
enum { S_PHASING, S_FILL_DX, S_FILL_RX, S_DX, S_RX, S_DX_EOS, S_RX_EOS, S_DONE };
static const uint8_t expected[9] = { 110, 125, 109, 125, 108, 125, 107, 125, 106 };
static uint32_t ph_pat[10]; static uint8_t ph_off[10];
static struct {
	uint8_t state, phase_idx, idx, nb, errors;
	int16_t buf[3], soft_buf[3][10];
	uint8_t hard[DSC_MAXSYM + 2], bytes[DSC_MAXSYM + 2], weak[DSC_MAXSYM + 2];
} sy;
static void sy_init(int offset) { sy.state = offset ? S_PHASING : S_FILL_DX; sy.phase_idx = (uint8_t)offset; sy.idx = 0; sy.errors = 0; sy.nb = 0; }
static int32_t metric(int sym, const int32_t *soft)
{
	int zeros = 7 - ones7(sym); int32_t m = 0;
	for (int i = 0; i < 7; i++) m += (sym >> i) & 1 ? soft[i] : -soft[i];
	for (int i = 0; i < 3; i++) m += (zeros >> (2 - i)) & 1 ? soft[7 + i] : -soft[7 + i];
	return m;
}
static int select_sym(int dx, int rx, const int16_t *ds, const int16_t *rs)
{
	int s;
	if (dx != -1) { s = dx; if (dx != rx) sy.errors++; } else if (rx != -1) { s = rx; sy.errors++; } else { s = -1; sy.errors += 2; }
	if (sy.nb >= DSC_MAXSYM + 2) return s;
	sy.hard[sy.nb] = (uint8_t)(s < 0 ? 0xFF : s);
	int32_t comb[10], scale = 0;
	for (int i = 0; i < 10; i++) { comb[i] = ds[i] + rs[i]; scale += comb[i] < 0 ? -comb[i] : comb[i]; }
	int best = 0; int32_t bm = -0x7FFFFFFF, nm = -0x7FFFFFFF;
	for (int c = 0; c < 128; c++) { int32_t m = metric(c, comb); if (m > bm) { nm = bm; bm = m; best = c; } else if (m > nm) nm = m; }
	if (dx == -1 || dx != rx) s = best;
	sy.weak[sy.nb] = (uint8_t)(scale <= 0 || s != best || 10 * (bm - nm) < scale);	// margin under a tenth
	sy.bytes[sy.nb++] = (uint8_t)s;
	return s;
}
static void erase_weak(void)	// with more than one weak symbol a wrong combination could pass the ECC: unreadable
{
	int w = 0; for (int i = 0; i < sy.nb; i++) w += sy.weak[i];
	if (w > 1) for (int i = 0; i < sy.nb; i++) if (sy.weak[i]) sy.bytes[i] = 0xFF;
}
static int sy_feed(const int16_t *soft)	// 1 when the call is complete (or too long)
{
	int w = 0;
	for (int i = 0; i < 10; i++) w = (w << 1) | (soft[i] > 0);
	int sym = dsc_symbol_of(w);
	switch (sy.state) {
	case S_PHASING: if (sym != expected[9 - sy.phase_idx]) sy.errors++; if (--sy.phase_idx == 0) sy.state = S_FILL_DX; break;
	case S_FILL_DX:
		memcpy(sy.soft_buf[sy.idx], soft, sizeof sy.soft_buf[0]); sy.buf[sy.idx++] = (int16_t)sym;
		if (sy.idx == 3) { sy.state = S_RX; sy.idx = 0; } else sy.state = S_FILL_RX;
		break;
	case S_FILL_RX: if ((sy.idx == 1 && sym != 105) || (sy.idx == 2 && sym != 104)) sy.errors++; sy.state = S_FILL_DX; break;
	case S_RX: {
		int a = select_sym(sy.buf[sy.idx], sym, sy.soft_buf[sy.idx], soft);
		sy.state = a == DSC_EOS || a == DSC_EOS_REQ || a == DSC_EOS_ACK ? S_DX_EOS : S_DX;
		if (sy.nb > 40) { sy.state = S_DONE; erase_weak(); return 1; }
		break; }
	case S_DX: case S_DX_EOS:
		memcpy(sy.soft_buf[sy.idx], soft, sizeof sy.soft_buf[0]); sy.buf[sy.idx] = (int16_t)sym; sy.idx = (uint8_t)((sy.idx + 1) % 3);
		sy.state = sy.state == S_DX ? S_RX : S_RX_EOS;
		break;
	case S_RX_EOS: select_sym(sy.buf[sy.idx], sym, sy.soft_buf[sy.idx], soft); sy.state = S_DONE; erase_weak(); return 1;
	}
	return 0;
}
static void sy_done(void)	// the hard copy when it gives a valid call or the soft one does not; else the soft one
{
	dsc_call_t c;
	const uint8_t *m = sy.hard;
	if (!dsc_parse(sy.hard, sy.nb, &c) && dsc_parse(sy.bytes, sy.nb, &c)) m = sy.bytes;
	else dsc_parse(sy.hard, sy.nb, &c);
	c.errors = sy.errors;
	dsc_calls++;
	if (!c.valid) { dsc_bad++; return; }
	heard(&c, m, sy.nb);
}

// ---- the demodulator, 8 kHz
static const int16_t sintab[64] = { 0,1606,3196,4756,6270,7723,9102,10393,11585,12664,13622,14449,15136,15678,16068,16304,16383,16304,16068,15678,15136,14449,13622,12664,11585,10393,9102,7723,6270,4756,3196,1606,0,-1606,-3196,-4756,-6270,-7723,-9102,-10393,-11585,-12664,-13622,-14449,-15136,-15678,-16068,-16304,-16383,-16304,-16068,-15678,-15136,-14449,-13622,-12664,-11585,-10393,-9102,-7723,-6270,-4756,-3196,-1606 };
#define SIN(p) sintab[((p) >> 26) & 63]
#define COS(p) sintab[(((p) >> 26) + 16) & 63]
#define NW 7				// samples a bit (8000 / 1200 = 6.67)
#define SPB 1707			// samples a bit, x 256
#define W1 697932185u			// 1300 Hz a sample, of 2^32
#define W0 1127428915u			// 2100 Hz
static struct {
	int32_t re1[NW], im1[NW], re0[NW], im0[NW], sr1, si1, sr0, si0, env1, env0, cc;
	uint32_t ph1, ph0, bits, count;
	uint8_t pos, data, got_sop, bit_count, ph_err;
	int16_t soft[10];
} d;
void dsc_start(void)
{
	memset(&d, 0, sizeof d); d.cc = -SPB / 2;
	static const uint8_t seq[13] = { 125, 111, 125, 110, 125, 109, 125, 108, 125, 107, 125, 106, 105 };
	for (int k = 0; k < 10; k++) {
		uint32_t w = 0;
		for (int j = 0; j < 3; j++) w = (w << 10) | (uint32_t)dsc_codeword(seq[k + j]);
		ph_pat[k] = w; ph_off[k] = (uint8_t)(9 - k);
	}
}
static int pop32(uint32_t v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }
static void bit(int16_t s)
{
	d.bits = (d.bits << 1) | (s > 0);
	if (d.got_sop && d.bit_count < 10) d.soft[d.bit_count] = s;
	d.bit_count++;
	if (d.got_sop && (sy.state != S_PHASING || d.ph_err)) {	// a phasing pattern again: start over there
		uint32_t pat = d.bits & 0x3FFFFFFF;
		for (int k = 0; k < 10; k++) if (pat == ph_pat[k]) { sy_init(ph_off[k]); d.ph_err = 0; d.bit_count = 0; return; }
	}
	if (!d.got_sop) {
		if (d.bit_count == 30) {
			d.bit_count--;
			uint32_t pat = d.bits & 0x3FFFFFFF;
			int best = -1, be = 3;
			for (int k = 0; k < 10; k++) { int e = pop32(pat ^ ph_pat[k]); if (e < be) { be = e; best = k; } }
			if (best >= 0) { sy_init(ph_off[best]); d.ph_err = (uint8_t)be; d.got_sop = 1; d.bit_count = 0; }
		}
	} else if (d.bit_count == 10) {
		d.bit_count = 0;
		if (sy_feed(d.soft)) { sy_done(); d.got_sop = 0; d.bits = 0; d.bit_count = 0; d.ph_err = 0; }
	}
}
static int32_t mag(int32_t a, int32_t b) { if (a < 0) a = -a; if (b < 0) b = -b; return a > b ? a + (b * 3 >> 3) : b + (a * 3 >> 3); }
void dsc_samples(const int16_t *x, int n)
{
	if (!ph_pat[0]) dsc_start();
	for (int i = 0; i < n; i++) {
		int32_t v = x[i];
		int32_t a1 = v * COS(d.ph1) >> 6, b1 = -v * SIN(d.ph1) >> 6, a0 = v * COS(d.ph0) >> 6, b0 = -v * SIN(d.ph0) >> 6;
		d.ph1 += W1; d.ph0 += W0;
		d.sr1 += a1 - d.re1[d.pos]; d.si1 += b1 - d.im1[d.pos]; d.sr0 += a0 - d.re0[d.pos]; d.si0 += b0 - d.im0[d.pos];
		d.re1[d.pos] = a1; d.im1[d.pos] = b1; d.re0[d.pos] = a0; d.im0[d.pos] = b0;
		if (++d.pos == NW) d.pos = 0;
		if (d.count < NW) { d.count++; continue; }
		int32_t l1 = mag(d.sr1, d.si1), l0 = mag(d.sr0, d.si0);
		d.env1 += l1 > d.env1 ? (l1 - d.env1) * 5 / 8 : (l1 - d.env1) / 128;
		d.env0 += l0 > d.env0 ? (l0 - d.env0) * 5 / 8 : (l0 - d.env0) / 128;
		int32_t dd = (l1 - d.env1 / 2) - (l0 - d.env0 / 2);
		int32_t den = ((d.env1 + d.env0) >> 12) + 1, sv = dd / den;
		if (sv > 32767) sv = 32767; else if (sv < -32767) sv = -32767;
		uint8_t prev = d.data;
		d.data = dd > 0;
		if (d.data != prev) d.cc -= d.cc * (d.got_sop ? 13 : 51) / 256;
		d.cc += 256;
		if (d.cc >= SPB / 2 - 256) { bit((int16_t)sv); d.cc -= SPB; }
	}
}
