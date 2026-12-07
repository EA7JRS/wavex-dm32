// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: NXDN48. A frame is 192 symbols: FSW (10), LICH (8), SACCH (30), four VCH of 36 symbols (72 bits each).
// Everything after the FSW is scrambled on each dibit's high bit (X^9 + X^4 + 1). A VCH is the DMR AMBE+2 frame
// bit for bit. The LICH: RF channel type (2), functional channel (2), steal option (2), direction (1), even parity
// over the first four; each bit an outer symbol (0 = +3, 1 = -3).
#include "nxdn.h"
#include "fsk4.h"
#include "ambe.h"
#include "codec.h"
#include "voice.h"
#include "mini.h"
#include "nxdnfec.h"

nxdn_state_t nxdn;
static const int8_t fsw[10] = { -3, 1, -3, 3, -3, -3, 3, 3, -1, 3 };	// CDF59
static uint8_t pn[182];

static uint8_t dibit(int8_t s) { return s == 3 ? 1 : s == 1 ? 0 : s == -1 ? 2 : 3; }	// 01 +3, 00 +1, 10 -1, 11 -3

#define NVF 16
static uint8_t vf[NVF][9];
static volatile uint32_t vf_head, vf_tail;

static void call_msg(const uint8_t *m)	// VCALL (0x01) or TX_REL (0x08): source and destination
{
	int t = m[0] & 0x3F;
	if (t != 0x01 && t != 0x08) return;
	nxdn.src = (uint16_t)(m[3] << 8 | m[4]);
	nxdn.dst = (uint16_t)(m[5] << 8 | m[6]);
	nxdn.group = (m[2] >> 5) == 1;
	nxdn.ids++;
	if (t == 0x08) nxdn.active = 0;
}
static void frame(const int8_t *s, int n)
{
	static uint8_t bits[384];
	nxdn.frames++;
	for (int k = 0; k < 192; k++) {
		uint8_t d = dibit(s[k]);
		uint8_t hi = (uint8_t)(d >> 1), lo = d & 1;
		if (k >= 10) hi ^= pn[k - 10];
		bits[2 * k] = hi; bits[2 * k + 1] = lo;
	}
	uint8_t l[8];
	for (int k = 0; k < 8; k++) l[k] = bits[2 * (10 + k)];	// the high bit of each LICH symbol
	int par = (l[0] + l[1] + l[2] + l[3]) & 1;
	if (par != l[7]) { nxdn.bad_lich++; return; }
	// who is calling: the VCALL in FACCH1 (a call's first frame) or across a superframe's four SACCH parts
	{
		static uint8_t fr[192];
		for (int k = 0; k < 192; k++) fr[k] = dibit(s[k]);
		int usc0 = l[2] << 1 | l[3], opt0 = l[4] << 1 | l[5];
		uint8_t m[10];
		for (int h = 0; h < 2; h++) {
			int is_facch = h == 0 ? !(opt0 & 2) : !(opt0 & 1);
			if (is_facch && nx_facch1_get(fr, h, m) == 0) call_msg(m);
		}
		uint8_t sa[4];
		if (usc0 == 2 && nx_sacch_get(fr, sa) == 0) {
			int part = 3 - (sa[0] >> 6);
			nxdn.ran = sa[0] & 0x3F;
			static uint8_t sm[10]; static int have;
			if (part == 0) { memset(sm, 0, sizeof sm); have = 0; }
			for (int i = 0; i < 18; i++) {
				int b = 18 * part + i, ib = 8 + i;
				if ((sa[ib >> 3] >> (7 - (ib & 7))) & 1) sm[b >> 3] |= (uint8_t)(0x80 >> (b & 7));
			}
			have |= 1 << part;
			if (part == 3 && have == 15) call_msg(sm);
		}
	}
	int rf = l[0] << 1 | l[1], usc = l[2] << 1 | l[3], opt = l[4] << 1 | l[5];
	if (rf == 0 && usc == 0) {		// a trunked site's control channel (RCCH, outbound CAC): voice assignments
		static uint8_t fr[192], c[20];
		for (int k = 0; k < 192; k++) fr[k] = dibit(s[k]);
		if (nx_cac_get(fr, c) == 0) {
			const uint8_t *m = c + 1;	// after SR
			nxdn.cac_ok++; nxdn.ran = c[0] & 0x3F;
			if ((m[0] & 0x3F) == 0x04 && nxdn.gq_h - nxdn.gq_t < 4) {	// VCALL_ASSGN
				nxdn_grant_t *g = &nxdn.gq[nxdn.gq_h % 4];
				g->group = (m[2] >> 5) == 1; g->src = (uint16_t)(m[3] << 8 | m[4]); g->dst = (uint16_t)(m[5] << 8 | m[6]);
				g->chan = (uint16_t)((m[7] & 3) << 8 | m[8]); g->ofn = (uint16_t)(m[8] << 8 | m[9]);
				nxdn.gq_h++;
			}
		} else nxdn.cac_bad++;
		return;
	}
	if (rf != 2 || usc == 1) return;	// conventional voice (RDCH), not data
	nxdn.active = 1;
	for (int v = 0; v < 4; v++) {
		int voice = v < 2 ? (opt & 2) : (opt & 1);
		if (!voice || usc == 0) continue;	// a FACCH1 in this half, or a call's first / last frame
		if (vf_head - vf_tail >= NVF) break;
		uint8_t *f = vf[vf_head % NVF];
		memset(f, 0, 9);
		int base = 2 * (48 + 36 * v);
		for (int i = 0; i < 72; i++) if (bits[base + i]) f[i >> 3] |= (uint8_t)(0x80 >> (i & 7));
		vf_head++;
		nxdn.voice++;
	}
	(void)n;
}

static fsk4_cfg_t cfg = { 10, fsw, 10, 192, frame, 0, 0, 0 };	// sps 10: 4800 bit/s; 5: 9600

void nxdn_start_rate(int r9600) { cfg.sps = r9600 ? 5 : 10; nxdn_start(); }
void nxdn_start(void)
{
	uint8_t st[9] = { 0, 1, 1, 1, 0, 0, 1, 0, 0 };	// the scrambler: shift right, out the last, fed back last ^ bit 4
	for (int i = 0; i < 182; i++) {
		pn[i] = st[8];
		uint8_t fb = st[8] ^ st[4];
		for (int k = 8; k > 0; k--) st[k] = st[k - 1];
		st[0] = fb;
	}
	vf_head = vf_tail = 0;
	memset(&nxdn, 0, sizeof nxdn);
	fsk4_start(&cfg);
}
void nxdn_samples(const int16_t *x, int n) { fsk4_samples(x, n); }

void nxdn_poll(void)
{
	while (vf_head != vf_tail && voice_room()) {
		static uint8_t b[49];
		static int16_t pcm[CODEC_FRAME];
		if (ambe_decode(vf[vf_tail % NVF], b) < 0) nxdn.bad_frames++;
		codec_decode(b, pcm);
		voice_out(pcm);
		vf_tail++;
	}
	voice_idle_check();
	if (!fsk4_locked()) nxdn.active = 0;
}
