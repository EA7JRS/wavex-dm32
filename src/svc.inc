// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- Personal radio services (on the app screen): PMR446 (16), FRS (22) and GMRS (22, and its 8 repeater pairs,
// +5 MHz), each tuned on the VFO with its width and the power the radio caps it to (radio.c radio_svc_cap). Transmitting
// here needs Settings > Zones & region > TX range > Wide and the licence or rules of each service; GMRS and FRS transmit
// in Region 2 only (rf.c). Included by ui.c.

static uint8_t svc_sel;		// 0 PMR446, 1 FRS, 2 GMRS
static int svc_ch;
static const char *const svc_name[3] = { "PMR446", "FRS", "GMRS" };
static int svc_n(void) { return svc_sel == 0 ? 16 : svc_sel == 1 ? 22 : 30; }
static uint32_t svc_hz(int i)		// (GMRS 22..29: the repeater pairs 15R..22R, heard on 462 MHz)
{
	if (svc_sel == 0) return 446006250u + 12500u * (uint32_t)i;
	if (i >= 22) i -= 7;
	return i < 7 ? 462562500u + 25000u * (uint32_t)i : i < 14 ? 467562500u + 25000u * (uint32_t)(i - 7) : 462550000u + 25000u * (uint32_t)(i - 14);
}
static uint32_t svc_tx(int i) { return svc_sel == 2 && i >= 22 ? svc_hz(i) + 5000000u : svc_hz(i); }
static int svc_wide(int i) { return svc_sel == 2 && !(i >= 7 && i < 14); }	// GMRS 20 kHz but its 467 MHz interstitials; the rest 12.5 kHz
static void svc_row(int i, char *a, char *b)
{
	char *p = put_s(a, "CH ");
	p = put_u(p, (uint32_t)(i >= 22 ? i - 7 : i + 1), 2, '0');
	if (i >= 22) put_s(p, "R");		// (a repeater pair)
	p = put_freq(b, svc_hz(i), 4);
	int was = radio_svc_gmrs(svc_sel == 2), c = radio_svc_cap(svc_tx(i));
	radio_svc_gmrs(was);
	p = put_s(p, c == 0 ? "  1W" : c == 1 ? "  5W" : "  Hi"); put_s(p, svc_wide(i) ? " W" : " N");
}
static void svc_draw(void) { list_draw(svc_name[svc_sel], svc_sel && ui_region() != 2 ? "#: service  RX only outside R2" : "#: PMR446 / FRS / GMRS   OK: tune"); }	// (GMRS / FRS transmit in Region 2 only: rf.c)
static void svc_open(void)
{
	if (svc_ch >= svc_n()) svc_ch = 0;
	list_set(svc_n(), svc_ch, svc_row);
	lst_small = 1;
	svc_draw();
}
static void svc_key(int k)
{
	if (list_key(k)) { svc_ch = lst_i; svc_draw(); return; }
	svc_ch = lst_i;
	if (k == K_HASH || k == K_STAR || k == K_P1 || k == K_P2) { svc_sel = (uint8_t)((svc_sel + (k == K_HASH || k == K_P2 ? 1 : 2)) % 3); svc_ch = 0; svc_open(); return; }
	if (k != K_OK) return;
	vfo_clean();
	settings[SET_MODE].v = 0; *slot(SET_MODE) = 0;
	radio_set_dmr(0, settings[SET_CC].v, settings[SET_TS].v + 1, TG_OF(settings[SET_TG].v));
	settings[SET_BW].v = (uint8_t)svc_wide(svc_ch); *slot(SET_BW) = settings[SET_BW].v; settings_apply(SET_BW);
	settings[SET_STEP].v = 3; *slot(SET_STEP) = 3; settings_apply(SET_STEP);	// 12.5 kHz
	settings_dirty();
	radio_svc_gmrs(svc_sel == 2);
	if (svc_tx(svc_ch) != svc_hz(svc_ch)) radio_split(svc_hz(svc_ch), svc_tx(svc_ch), 0); else radio_vfo(svc_hz(svc_ch));
	screen = S_HOME; home_draw();
	char t[40], b[24], *p = put_s(t, svc_name[svc_sel]); p = put_s(p, " "); svc_row(svc_ch, p, b); toast(t);
}
