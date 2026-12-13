// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// DSC on channel 70 (src/dsc.c): the 10-bit words; calls built as M.493 sends them (a distress alert, a relay to all
// ships, an individual call proposing a channel, an urgency all-ships call) read back; then over the air: the dot
// pattern, phasing and time diversity, as 1200 baud FSK (1300 / 2100 Hz) at 8 kHz with noise, FM pre-emphasis, an
// offset of the bit clock, and a burst of errors that only the RX copy survives.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/dsc.h"
static int fails, n;
static void check(const char *what, int ok) { n++; if (!ok) { printf("FAIL %s\n", what); fails++; } else printf("ok   %s\n", what); }

static int put_mmsi(uint8_t *s, int k, const char *m) { for (int i = 0; i < 4; i++) s[k++] = (uint8_t)((m[2 * i] - '0') * 10 + m[2 * i + 1] - '0'); s[k++] = (uint8_t)((m[8] - '0') * 10); return k; }
static int put_pos(uint8_t *s, int k, int q, int la, int lam, int lo, int lom)	// quadrant, degrees and minutes
{
	char d[11]; snprintf(d, sizeof d, "%d%02d%02d%03d%02d", q, la, lam, lo, lom);
	for (int i = 0; i < 5; i++) s[k++] = (uint8_t)((d[2 * i] - '0') * 10 + d[2 * i + 1] - '0');
	return k;
}
static int ecc(uint8_t *s, int k) { int x = 0; for (int i = 1; i < k; i++) x ^= s[i]; s[k++] = (uint8_t)x; return k; }
static int alert(uint8_t *s)	// distress alert from 224123456, sinking, 36 31N 006 17W at 10:42, then FM voice
{
	int k = 0; s[k++] = 112; s[k++] = 112; k = put_mmsi(s, k, "224123456"); s[k++] = 105; k = put_pos(s, k, 1, 36, 31, 6, 17);
	s[k++] = 10; s[k++] = 42; s[k++] = 100; s[k++] = 127; return ecc(s, k);
}
static int relay(uint8_t *s)	// coast station 002241078 relays it to all ships
{
	int k = 0; s[k++] = 116; s[k++] = 116; s[k++] = 112; k = put_mmsi(s, k, "002241078"); s[k++] = 112; k = put_mmsi(s, k, "224123456");
	s[k++] = 105; k = put_pos(s, k, 1, 36, 31, 6, 17); s[k++] = 10; s[k++] = 42; s[k++] = 100; s[k++] = 127; return ecc(s, k);
}
static int indiv(uint8_t *s)	// 224987650 calls 224123450, routine, FM simplex on channel 72, ack requested
{
	int k = 0; s[k++] = 120; s[k++] = 120; k = put_mmsi(s, k, "224123450"); s[k++] = 100; k = put_mmsi(s, k, "224987650");
	s[k++] = 100; s[k++] = 126; s[k++] = 90; s[k++] = 0; s[k++] = 72; s[k++] = 126; s[k++] = 126; s[k++] = 126; s[k++] = 117; return ecc(s, k);
}
static int urgent(uint8_t *s)	// all ships, urgency, from coast station 002240993, channel 16
{
	int k = 0; s[k++] = 116; s[k++] = 116; s[k++] = 110; k = put_mmsi(s, k, "002240993");
	s[k++] = 100; s[k++] = 126; s[k++] = 90; s[k++] = 0; s[k++] = 16; s[k++] = 126; s[k++] = 126; s[k++] = 126; s[k++] = 127; return ecc(s, k);
}
// the bits on the air: dot pattern, DX (6 phasing, the call, EOS twice more) interleaved with RX (111..104, the call)
static int air(const uint8_t *msg, int k, uint8_t *bits)
{
	int dx[64], rx[64], nd = 0, nr = 0, nb = 0;
	for (int i = 0; i < 6; i++) dx[nd++] = 125;
	for (int i = 0; i < k; i++) dx[nd++] = msg[i];
	dx[nd++] = msg[k - 2]; dx[nd++] = msg[k - 2];
	for (int i = 111; i >= 104; i--) rx[nr++] = i;
	for (int i = 0; i < k; i++) rx[nr++] = msg[i];
	for (int i = 0; i < 40; i++) bits[nb++] = (uint8_t)(i % 2 == 0);
	for (int i = 0; i < nd; i++) for (int t = 0; t < 2; t++) {
		int sym = t ? (i < nr ? rx[i] : 0) : dx[i];
		if (t && i >= nr) continue;
		int w = dsc_codeword(sym); for (int b = 9; b >= 0; b--) bits[nb++] = (uint8_t)((w >> b) & 1);
	}
	return nb;
}
static unsigned rnd = 1;
static double gauss(void) { double s = 0; for (int i = 0; i < 12; i++) { rnd = rnd * 1103515245u + 12345u; s += (rnd >> 8 & 0xFFFF) / 65536.0; } return s - 6; }
// FSK at 8 kHz: amplitude amp, noise sigma, pre-emphasis (2100 Hz louder: x tilt), a baud error in ppm, and the DX copy
// of symbols [hit, hit+3) wiped out by a burst
static void send(const uint8_t *msg, int k, double amp, double sigma, double tilt, double ppm, int hit)
{
	static uint8_t bits[4000]; static int16_t pcm[64000];
	int nb = air(msg, k, bits);
	if (hit >= 0) { int at = 40 + 20 * (6 + hit); for (int i = 0; i < 30; i++) bits[at + i + (i / 10) * 10] ^= (uint8_t)((i * 7) & 1 ? 1 : 0); }	// DX symbols hit, RX ones left
	double spb = 8000.0 / (1200.0 * (1 + ppm * 1e-6)), ph = 0; int ns = 0;
	for (int i = 0; i < 800; i++) pcm[ns++] = (int16_t)(sigma * 2000 * gauss());
	for (int s = 0; s < (int)(nb * spb); s++) {
		int b = bits[(int)(s / spb)];
		ph += 2 * M_PI * (b ? 1300.0 : 2100.0) / 8000;
		double a = amp * (b ? 1 : tilt);
		pcm[ns++] = (int16_t)(2000 * (a * sin(ph) + sigma * gauss()));
	}
	for (int i = 0; i < 800; i++) pcm[ns++] = (int16_t)(sigma * 2000 * gauss());
	for (int i = 0; i < ns; i += 256) dsc_samples(pcm + i, ns - i < 256 ? ns - i : 256);
}
int main(void)
{
	int bad = 0;
	for (int s = 0; s < 128; s++) if (dsc_symbol_of(dsc_codeword(s)) != s) bad++;
	check("every symbol's 10-bit word reads back", !bad);
	check("a word with a bit wrong is caught", dsc_symbol_of(dsc_codeword(100) ^ 0x100) < 0);
	uint8_t m[48]; dsc_call_t c; int k; char t[12];
	k = alert(m);
	check("distress alert: valid", dsc_parse(m, k, &c));
	check("  from 224123456, sinking, then FM", c.fmt == DSC_FMT_DISTRESS && c.self == 224123456 && c.nature == 105 && c.sub == 100 && c.cat == DSC_CAT_DISTRESS);
	check("  36 31N 006 17W at 1042", c.has_pos && c.lat_e5 == 3651666 && c.lon_e5 == -628333 && c.utc == 1042);
	check("  an alarm", dsc_alarm(&c) && dsc_ship(&c) == 224123456);
	k = relay(m);
	check("relay: valid, by 002241078 about 224123456", dsc_parse(m, k, &c) && c.self == 2241078 && c.distress == 224123456 && c.tc1 == 112 && c.has_pos && dsc_ship(&c) == 224123456 && dsc_alarm(&c));
	check("  002241078 is a coast station", !strcmp(dsc_mmsi_kind(c.self), "coast station") && !strcmp((dsc_mmsi(t, c.self), t), "002241078"));
	k = indiv(m);
	check("individual call: valid, to 224123450, channel 72, ack requested", dsc_parse(m, k, &c) && c.fmt == DSC_FMT_INDIV && c.addr == 224123450 && c.self == 224987650 && c.rx_ch == 72 && !c.tx_ch && c.eos == DSC_EOS_REQ && !dsc_alarm(&c));
	k = urgent(m);
	check("urgency to all ships: valid, channel 16, an alarm", dsc_parse(m, k, &c) && c.cat == DSC_CAT_URGENCY && c.rx_ch == 16 && dsc_alarm(&c));
	m[5] ^= 1;
	check("a symbol changed: the ECC refuses it", !dsc_parse(m, k, &c));
	k = alert(m); m[1] = 116;
	check("format specifiers that disagree: refused", !dsc_parse(m, k, &c));
	k = alert(m); m[9] = 69; m[10] = 90;	// the position "1363100617" (13 63 10 06 17) made "1369900617": 99 minutes
	k = ecc(m, k - 1);
	check("a position out of range: refused", !dsc_parse(m, k, &c));

	// channels and calls for us
	check("ch 16: 156.800, ch 72: 156.625 (simplex)", dsc_ch_hz(16) == 156800000 && dsc_ch_hz(72) == 156625000);
	check("ch 26: a ship hears 161.900 (duplex)", dsc_ch_hz(26) == 161900000);
	check("ch 1078: 156.925 simplex, 2078: 161.525", dsc_ch_hz(1078) == 156925000 && dsc_ch_hz(2078) == 161525000);
	check("ch 70: 156.525; 30 is not a channel", dsc_ch_hz(70) == DSC_CH70_HZ && !dsc_ch_hz(30));
	k = indiv(m); dsc_parse(m, k, &c);
	check("an individual call to 224123450: for 224123450", dsc_for_me(&c, 224123450, 0, 0, 0));
	check("  not for 224123451, nor without an MMSI", !dsc_for_me(&c, 224123451, 0, 0, 0) && !dsc_for_me(&c, 0, 0, 0, 0));
	{ uint8_t a[24]; int j = 0; a[j++] = 102; a[j++] = 102; a[j++] = 13; a[j++] = 70; a[j++] = 7; a[j++] = 2; a[j++] = 2;	// area NW corner 37N 007W, 2 x 2 degrees (to 35N 005W)
	  a[j++] = 108; j = put_mmsi(a, j, "002241078"); a[j++] = 100; a[j++] = 126; a[j++] = 90; a[j++] = 0; a[j++] = 16; a[j++] = 126; a[j++] = 126; a[j++] = 126; a[j++] = 127; j = ecc(a, j);
	  check("area call 37N 007W 2x2: valid", dsc_parse(a, j, &c) && c.has_area && c.area_la == 37 && c.area_lo == -7 && c.area_dla == 2 && c.area_dlo == 2);
	  check("  for a ship at 36 31N 006 17W, not at 38N", dsc_for_me(&c, 224123450, 1, 3651666, -628333) && !dsc_for_me(&c, 224123450, 1, 3800000, -628333));
	  check("  not without a position", !dsc_for_me(&c, 224123450, 0, 0, 0)); }

	// over the air
	dsc_tick_s(100);
	k = alert(m); send(m, k, 0.5, 0.0, 1.0, 0, -1);
	check("over the air, clean: the alert heard", ndsc == 1 && dsc_list[0].c.self == 224123456 && dsc_list[0].c.nature == 105 && dsc_new() == 0);
	send(m, k, 0.5, 0.0, 1.0, 0, -1);
	check("  sent again: counted, not new", ndsc == 1 && dsc_list[0].count == 2 && dsc_new() < 0);
	k = relay(m); send(m, k, 0.5, 0.15, 2.5, 0, -1);
	check("relay with noise and pre-emphasis (2100 Hz 8 dB up)", ndsc == 2 && dsc_list[1].c.distress == 224123456 && dsc_new() == 1);
	k = indiv(m); send(m, k, 0.5, 0.1, 1.0, 3000, 4);
	check("individual call, bit clock 3000 ppm off, a burst on three DX symbols", ndsc == 3 && dsc_list[2].c.rx_ch == 72);
	k = urgent(m); send(m, k, 0.3, 0.06, 0.5, -2000, -1);
	check("urgency, weaker, 2100 Hz 6 dB down, clock -2000 ppm", ndsc == 4 && dsc_list[3].c.cat == DSC_CAT_URGENCY);
	{ int heard0 = ndsc; uint32_t c0 = dsc_calls; for (int i = 0; i < 40; i++) { static int16_t z[8000]; for (int j = 0; j < 8000; j++) z[j] = (int16_t)(3000 * gauss()); dsc_samples(z, 8000); }
	  char w[80]; snprintf(w, sizeof w, "40 s of noise: nothing taken as a call (%u read, all refused)", (unsigned)(dsc_calls - c0)); check(w, ndsc == heard0); }
	// how far it goes: noise from 0.1 up, 10 alerts each
	for (int si = 0; si < 5; si++) {
		double sg = 0.1 + 0.05 * si; int got = 0;
		for (int r = 0; r < 10; r++) { k = alert(m); m[14] = (uint8_t)r; k = ecc(m, k - 1); uint32_t before = dsc_calls - dsc_bad; dsc_tick_s(1000 + 1000 * (uint32_t)(si * 10 + r)); send(m, k, 0.5, sg, 1.0, 0, -1); if (dsc_calls - dsc_bad > before) got++; }
		printf("     noise %.2f (SNR %.1f dB in 8 kHz): %d of 10\n", sg, 20 * log10(0.5 / sqrt(2) / sg), got);
		if (si == 0) check("noise 0.1: all 10", got == 10);
		if (si == 1) check("noise 0.15: 8 or more", got >= 8);
	}
	printf(fails ? "dsc_test: %d of %d FAILED\n" : "dsc_test: all %d passed\n", fails ? fails : n, n);
	return fails != 0;
}
