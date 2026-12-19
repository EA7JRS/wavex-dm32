// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Marine VHF channels by group (INT, USA, CAN), tuned on the VFO (FM, 25 kHz). A channel: its number, 1xxx the
// ship's frequency used simplex, 2xxx the coast station's frequency heard only; M_LO 1 W in this group, M_RX receive
// only. Duplex channels tune split (ship TX, coast RX). Sources: ITU-R RR Appendix 18 and M.1084; the USA and Canada
// groups as Icom's IC-M94D lists them. Included by ui.c.
#define M_LO 0x8000u
#define M_RX 0x4000u
static const uint16_t mar_int[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 | M_LO, 16, 17 | M_LO, 18, 19, 1019, 2019, 20, 1020, 2020,
	21, 22, 23, 24, 25, 26, 27, 28, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70 | M_RX, 71, 72, 73, 74, 75 | M_LO, 76 | M_LO, 77, 78, 1078, 2078,
	79, 1079, 2079, 80, 81, 82, 83, 84, 85, 86, 87, 88, 1037, 3076 };
static const uint16_t mar_usa[] = { 1001, 1005, 6, 1007, 8, 9, 10, 11, 12, 13 | M_LO, 14, 15 | M_RX, 16, 17 | M_LO, 1018, 1019, 20, 1020, 1021, 1022,
	1023, 24, 25, 26, 27, 28, 1063, 1065, 1066, 67 | M_LO, 68, 69, 70 | M_RX, 71, 72, 73, 74, 77 | M_LO, 1078, 1079, 1080, 1081, 1082, 1083, 84, 85, 86,
	87, 88, 4008, 4009, 4010 };
static const uint16_t mar_can[] = { 1, 2, 3, 1004, 1005, 6, 1007, 8, 9, 10, 11, 12, 13 | M_LO, 14, 15 | M_LO, 16, 17 | M_LO, 1018, 1019, 20 | M_LO, 1021,
	2021, 1022, 23, 2023, 24, 25, 2025, 26, 27, 28, 2028, 60, 1061, 1062, 1063, 64, 1064, 1065 | M_LO, 1066 | M_LO, 67, 68, 69, 70 | M_RX, 71, 72, 73, 74,
	75 | M_LO, 76 | M_LO, 77 | M_LO, 1078, 1079, 1080, 1081, 1082, 1083, 2083, 84, 85, 86, 87, 88, 4008, 4009, 4010 };
static const struct { const char *name; const uint16_t *ch; uint8_t n; } mar_grp[3] = {
	{ "INT", mar_int, sizeof mar_int / 2 }, { "USA", mar_usa, sizeof mar_usa / 2 }, { "CAN", mar_can, sizeof mar_can / 2 } };
static uint8_t mar_g = 0xFF;
static int mar_sel;
// ITU-R RR Appendix 18: the frequency a ship hears on a marine VHF channel (0 none). 1xxx simplex on the ship's
// frequency, 2xxx the coast frequency (RX only); the rest simplex or duplex per the channel.
static uint32_t mar_ch_hz(int ch)
{
	int coast = 0;
	if (ch >= 2000 && ch < 3000) { coast = 2; ch -= 2000; } else if (ch >= 1000 && ch < 2000) { coast = 1; ch -= 1000; }
	uint32_t hz;
	if (ch >= 1 && ch <= 28) hz = 156000000u + 50000u * (uint32_t)ch;
	else if (ch >= 60 && ch <= 88) hz = 156025000u + 50000u * (uint32_t)(ch - 60);
	else return 0;
	static const uint8_t simplex[] = { 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 87, 88 };
	int sx = 0; for (unsigned i = 0; i < sizeof simplex; i++) if (simplex[i] == ch) sx = 1;
	if (coast == 2 || (!coast && !sx)) hz += 4600000u;
	return hz;
}
static int mar_n(void) { if (mar_g > 2) mar_g = (uint8_t)(ui_region() == 2 ? 1 : 0); return mar_grp[mar_g].n; }
static uint16_t mar_code(int i) { int n = mar_n(); return mar_grp[mar_g].ch[i >= 0 && i < n ? i : 0]; }
static uint32_t mar_ship(int base) { return base == 37 ? 157850000u : mar_ch_hz(1000 + base); }
static uint32_t mar_rx_of(uint16_t c)
{
	static const uint32_t wx[3] = { 161650000u, 161775000u, 163275000u };
	int n = c & 0xFFF;
	if (n >= 4008) return wx[(n - 4008) % 3];
	if (n == 3076) return 161425000u;
	if (n >= 2000) return mar_ship(n - 2000) + 4600000u;
	return n >= 1000 ? mar_ship(n - 1000) : mar_ch_hz(n);
}
static uint32_t mar_tx_of(uint16_t c)	// where a ship sends on it (0: receive only)
{
	int n = c & 0xFFF;
	if ((c & M_RX) || n >= 4008 || (n >= 2000 && n < 3000)) return 0;
	return n == 3076 ? 161425000u : mar_ship(n % 1000);
}
static char *mar_put_ch(char *p, uint16_t c)	// "CH 16", "CH 1019", "M1", "WX 8"
{
	int n = c & 0xFFF;
	if (n == 1037 || n == 3076) { *p++ = 'M'; *p++ = n == 1037 ? '1' : '2'; *p = 0; return p; }
	if (n >= 4008) { p = put_s(p, "WX "); return put_u(p, (uint32_t)(n - 4000), 1, ' '); }
	p = put_s(p, "CH "); return put_u(p, (uint32_t)n, 2, '0');
}
static const char *mar_role(int ch)
{
	switch (ch) {
	case 6:  return "Safety";    case 8:  return "Ship-Ship"; case 9:  return "Call";
	case 10: return "SAR";       case 11: case 12: case 14: return "Port"; case 13: return "Bridge";
	case 15: case 17: return "On board"; case 16: return "Distress"; case 67: return "Safety";
	case 70: return "DSC";       case 72: return "Ship-Ship"; case 73: return "SAR";
	case 75: case 76: return "Guard 1W"; case 77: return "Ship-Ship";
	}
	return 0;
}
static void marvfo_row(int i, char *a, char *b)
{
	uint16_t c = mar_code(i); int ch = c & 0xFFF;
	char *p = mar_put_ch(a, c);
	const char *r = ch < 100 ? mar_role(ch) : ch >= 2000 && ch < 3000 ? "RX only" : ch == 1037 || ch == 3076 ? "Marina UK" : 0;
	if (!r && (c & M_RX)) r = "RX only";
	if (!r && (c & M_LO)) r = "1W";
	if (r) { p = put_s(p, " "); put_s(p, r); }
	put_freq(b, mar_rx_of(c), 3);
}
static void marvfo_draw(void)
{
	char hint[48], *p = put_s(hint, "0:"); p = put_s(p, mar_grp[mar_g > 2 ? 0 : mar_g].name); put_s(p, "   OK: tune");
	list_draw("Marine CH", hint);
}
static void marvfo_open(void)
{
	if (mar_sel >= mar_n() || !mar_sel) { mar_sel = 0; for (int i = 0; i < mar_n(); i++) if ((mar_code(i) & 0xFFF) == 16) mar_sel = i; }	// channel 16 to start
	list_set(mar_n(), mar_sel, marvfo_row);
	lst_small = 1;
	marvfo_draw();
}
static void marvfo_key(int k)
{
	if (list_key(k)) { mar_sel = lst_i; marvfo_draw(); return; }
	mar_sel = lst_i;
	if (k == K_0 || k == K_HASH || k == K_STAR || k == K_P1 || k == K_P2) {	// the group: INT, USA, CAN; keep the channel number, or 16
		int was = mar_code(mar_sel) & 0xFFF, at = -1, c16 = 0;
		mar_g = (uint8_t)((mar_g + 1) % 3);
		for (int i = 0; i < mar_n(); i++) { int c = mar_code(i) & 0xFFF; if (c == was) at = i; if (c == 16) c16 = i; }
		list_set(mar_n(), at >= 0 ? at : c16, marvfo_row); lst_small = 1; mar_sel = lst_i;
		marvfo_draw(); return;
	}
	if (k != K_OK) return;
	uint16_t c = mar_code(mar_sel); uint32_t rx = mar_rx_of(c), tx = mar_tx_of(c);
	vfo_clean();
	settings[SET_MODE].v = 0; *slot(SET_MODE) = 0;
	radio_set_dmr(0, settings[SET_CC].v, settings[SET_TS].v + 1, TG_OF(settings[SET_TG].v));
	settings[SET_BW].v = 1; *slot(SET_BW) = 1; settings_apply(SET_BW);		// 25 kHz FM
	settings[SET_STEP].v = 4; *slot(SET_STEP) = 4; settings_apply(SET_STEP);	// 25 kHz
	settings_dirty();
	if (tx && tx != rx) radio_split(rx, tx, 0); else radio_vfo(rx);
	screen = S_HOME; home_draw();
	char t[32], *p = put_s(t, "Marine "); mar_put_ch(p, c); toast(t);
}
