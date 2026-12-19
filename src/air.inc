// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// ---- The VHF air band (108-137 MHz, AM), to listen: the frequencies that are the same everywhere, tuned on the VFO
// in AM with a 25 kHz step. Never transmitted on (rf.c). The frequencies of each airport and control centre differ:
// tune them from the VFO with the step. Included by ui.c.

static const struct { const char *name; uint32_t hz; } air_ch[] = {
	{ "Emergency",   121500000u },		// the guard frequency
	{ "SAR",         123100000u },		// search and rescue, auxiliary
	{ "Air to air",  123450000u },
	{ "NAV VOR/ILS", 108000000u },		// 108-117.975: beacons and landing aids
	{ "COM tower",   118000000u },		// 118-137: voice
	{ "COM ground",  121700000u },
	{ "COM area",    127000000u },
	{ "ACARS",       131725000u },		// data
	{ "ACARS 2",     131525000u },
	{ "ACARS 3",     131825000u },
	{ "VDL 2",       136975000u },		// data
};
#define NAIR ((int)(sizeof air_ch / sizeof air_ch[0]))
static int air_sel;
static void air_row(int i, char *a, char *b) { put_s(a, air_ch[i].name); put_freq(b, air_ch[i].hz, 3); }
static void air_draw(void) { list_draw("Air band", "OK: listen in AM"); }
static void air_open(void) { list_set(NAIR, air_sel, air_row); lst_small = 1; air_draw(); }
static void air_key(int k)
{
	if (list_key(k)) { air_sel = lst_i; return; }
	air_sel = lst_i;
	if (k != K_OK) return;
	vfo_clean();
	settings[SET_MODE].v = 10; *slot(SET_MODE) = 10;		// AM
	radio_set_dmr(10, settings[SET_CC].v, settings[SET_TS].v + 1, TG_OF(settings[SET_TG].v));
	settings[SET_STEP].v = 4; *slot(SET_STEP) = 4; settings_apply(SET_STEP);	// 25 kHz
	settings_dirty();
	radio_vfo(air_ch[air_sel].hz);
	screen = S_HOME; home_draw();
	toast(air_ch[air_sel].name);
}
