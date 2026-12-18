// host test (1.7): each digital mode's own channel fields through the 40-byte record (chans.h, chmode.h)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/chans.h"
#include "../src/chmode.h"
#include "../src/flash.h"
static unsigned char fl[0x30000];
uint8_t port_sect[4096];
int flash_read(uint32_t a, void *b, uint32_t n) { if (a < FLASH_CH || a + n > FLASH_CH_END) { memset(b, 0xFF, n); return 1; } memcpy(b, fl + a - FLASH_CH, n); return 1; }
int flash_save(uint32_t a, const void *b, uint32_t n) { memcpy(fl + a - FLASH_CH, b, n); return 1; }
static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)
static chan_t round_trip(const chan_t *c, uint8_t r[CH_REC]) { chan_t d; chans_encode(c, r); chans_decode(r, &d); return d; }
static chan_t mk(int mode) { chan_t c; memset(&c, 0, sizeof c); strcpy(c.name, "T"); c.rx = c.tx = 441000000; c.digital = (uint8_t)mode; c.cc = 1; c.ts = 1; c.group = 1; return c; }

int main(void)
{
	uint8_t r[CH_REC]; char s[16];
	// base-40
	CHECK(b40_enc("M17-USA", 7) && b40_dec(b40_enc("M17-USA", 7), s, 7) == 7 && !strcmp(s, "M17-USA"), "b40 M17-USA -> %s", s);
	CHECK(b40_dec(b40_enc("w7xxx", 7), s, 7) == 5 && !strcmp(s, "W7XXX"), "b40 lower case -> %s", s);
	CHECK(!b40_enc("TOO-LONG1", 7), "b40: 9 chars in 7");
	CHECK(!b40_enc("BAD*", 7), "b40: bad char");
	CHECK(!b40_enc("", 7) && !b40_enc("   ", 7), "b40: empty");
	CHECK(b40_enc("A", 1) == 1, "b40 A = 1 (M17 order)");

	// a 1.6 record: no fields, tones dropped on a digital channel, nothing read from the spare bytes
	chan_t c = mk(CHM_P25); c.rx_tone = 1000; c.tx_tone = 1000;
	chans_encode(&c, r); r[35] = 0x12; r[38] = 1;
	chan_t d; chans_decode(r, &d);
	CHECK(d.rx_tone == 0 && d.tx_tone == 0, "digital channel keeps tones");
	CHECK(chm_nac_rx(&d) == -1 && chm_own_id(&d) == 0 && !chm_selective(&d) && !chm_any(&d), "old record has fields");
	// FM keeps its tones
	c = mk(CHM_FM); c.rx_tone = 885; c.tx_tone = 0x8000 | 023; d = round_trip(&c, r);
	CHECK(d.rx_tone == 885 && d.tx_tone == (0x8000 | 023), "FM tones %u %u", d.rx_tone, d.tx_tone);

	// P25
	c = mk(CHM_P25); c.tg = 10200; chm_set_nac_rx(&c, 0x293); chm_set_nac_tx(&c, 0x2A0); chm_set_own_id(&c, 3101234); chm_set_selective(&c, 1); c.rxg = 3;
	d = round_trip(&c, r);
	CHECK(r[22] == 0x93 && r[23] == 0x82 && r[24] == 0xA0 && r[25] == 0x82, "P25 NAC bytes %02x %02x %02x %02x", r[22], r[23], r[24], r[25]);
	CHECK(r[28] & 0x80, "P25: byte 28 bit 7");
	CHECK(chm_nac_rx(&d) == 0x293 && chm_nac_tx(&d) == 0x2A0 && chm_own_id(&d) == 3101234 && chm_selective(&d) && d.tg == 10200 && d.rxg == 3, "P25 fields");
	chm_set_nac_rx(&c, 0xF7E); chm_set_nac_tx(&c, -1); d = round_trip(&c, r);
	CHECK(chm_nac_rx(&d) == 0xF7E && chm_nac_tx(&d) == -1, "P25 any / same");
	CHECK(d.cc == 1 && d.ts == 1, "P25 keeps cc/ts bits %d %d", d.cc, d.ts);

	// NXDN
	c = mk(CHM_NXDN96); c.tg = 65000; chm_set_ran_rx(&c, 0); chm_set_ran_tx(&c, 12); chm_set_own_id(&c, 70000); d = round_trip(&c, r);
	CHECK(chm_ran_rx(&d) == 0 && chm_ran_tx(&d) == 12 && chm_own_id(&d) == 0, "NXDN RAN / id over 65519 dropped: %d %d %u", chm_ran_rx(&d), chm_ran_tx(&d), chm_own_id(&d));
	chm_set_own_id(&c, 4321); d = round_trip(&c, r);
	CHECK(chm_own_id(&d) == 4321 && r[35] == (4321 & 255) && r[36] == (4321 >> 8), "NXDN unit id");

	// dPMR
	c = mk(CHM_DPMR); c.tg = 16777215; chm_set_dpmr_cc(&c, 63); chm_set_own_id(&c, 1234567); d = round_trip(&c, r);
	CHECK(chm_dpmr_cc(&d) == 63 && chm_own_id(&d) == 1234567 && d.tg == 16777215, "dPMR");
	// 1.7: dPMR's common ID and its 24 bits on the air: ETSI TS 102 658 table A.2's examples, A.3, A.4
	CHECK(dpmr_id_air(1234567) == 0x1B91FD, "1234567 -> %06X", dpmr_id_air(1234567));
	CHECK(dpmr_id_air(123460) == 0x02C00B, "0123460 -> %06X", dpmr_id_air(123460));
	CHECK(dpmr_id_parse("012345*") == 10012345 && dpmr_id_air(10012345) == 0x02C00A, "012345* -> %06X", dpmr_id_air(10012345));
	CHECK(dpmr_id_parse("468956*") == 10468956 && dpmr_id_air(10468956) == 0x68BF08, "468956* -> %06X", dpmr_id_air(10468956));
	CHECK(dpmr_id_parse("999****") == 11110999 && dpmr_id_air(11110999) == 0xDF6767, "999**** -> %06X", dpmr_id_air(11110999));
	CHECK(dpmr_id_parse("*") == DPMR_ALL && dpmr_id_air(DPMR_ALL) == 0xF833A6, "******* -> %06X", dpmr_id_air(DPMR_ALL));
	CHECK(dpmr_id_parse("0*") == 11111000 && dpmr_id_air(11111000) == 0xF8339C && dpmr_id_air(dpmr_id_parse("9******")) == 0xF833A5, "n****** -> F8339C + n");
	CHECK(dpmr_id_of_air(0x1B91FD) == 1234567 && dpmr_id_of_air(0x02C00A) == 10012345 && dpmr_id_of_air(0xF833A6) == DPMR_ALL &&
	      dpmr_id_of_air(0xF833A1) == 11111005 && dpmr_id_of_air(0xDF6767) == 11110999, "the 24 bits back to the IDs");
	CHECK(dpmr_id_of_air(0xFFFDC0) == (DPMR_RAW | 0xFFFDC0) && dpmr_id_air(DPMR_RAW | 0xFFFDC0) == 0xFFFDC0, "a gateway's address kept as received");
	CHECK(dpmr_id_of_air(0x1B91FD + 4 * 11) == (DPMR_RAW | (0x1B91FD + 4 * 11)), "'*' between digits (12345*7): outside the plan");
	{	// every common ID there is, to the air and back (the plan's 14641000 numbers, and the ten n******)
		int bad = 0; uint32_t last = 0;
		for (uint32_t a = 0; a <= 0xDF6767u; a++) { uint32_t id = dpmr_id_of_air(a); if (!(id & DPMR_RAW) && dpmr_id_air(id) != a) bad++; if (id < 10000000u && id < last) bad++; if (id < 10000000u) last = id; }
		for (uint32_t id = 0; id < 10000000u; id += 7) if (dpmr_id_of_air(dpmr_id_air(id)) != id) bad++;
		for (uint32_t n = 0; n < 10; n++) if (dpmr_id_of_air(dpmr_id_air(11111000u + n)) != 11111000u + n) bad++;
		CHECK(!bad, "each common ID to the air and back: %d wrong", bad);
	}
	{
		char s[24];
		dpmr_id_put(s, 123); CHECK(!strcmp(s, "0000123"), "shown %s", s);
		dpmr_id_put(s, 10123456); CHECK(!strcmp(s, "123456*"), "shown %s", s);
		dpmr_id_put(s, 11111003); CHECK(!strcmp(s, "3******"), "shown %s", s);
		dpmr_id_put(s, DPMR_ALL); CHECK(!strcmp(s, "All call"), "shown %s", s);
		dpmr_id_put(s, DPMR_RAW | 0xFFFDC0); CHECK(!strcmp(s, "ID FFFDC0"), "shown %s", s);
		CHECK(dpmr_id_parse("12*") == 0xFFFFFFFFu && dpmr_id_parse("1234567*") == 0xFFFFFFFFu && dpmr_id_parse("12345678") == 0xFFFFFFFFu &&
		      dpmr_id_parse("1*2") == 0xFFFFFFFFu && dpmr_id_parse("0123456") == 123456 && dpmr_id_parse("123*") == 11110123, "typing: what is a common ID");
	}
	// a call reaches this radio (1234567): to all, to its first digit's all call, a talk group its digits fit, to it
	CHECK(dpmr_id_hits(DPMR_ALL, 1234567) && dpmr_id_hits(11111001, 1234567) && !dpmr_id_hits(11111002, 1234567), "all calls");
	CHECK(dpmr_id_hits(10123456, 1234567) && dpmr_id_hits(11012345, 1234567) && dpmr_id_hits(11110123, 1234567) && !dpmr_id_hits(10123457, 1234567), "talk groups by digits");
	CHECK(dpmr_id_hits(1234567, 1234567) && !dpmr_id_hits(1234568, 1234567) && dpmr_id_hits(DPMR_RAW | 0xFFFDF0, 1234567) && !dpmr_id_hits(DPMR_RAW | 0xFFFDC0, 1234567), "to it; ALLI; not a gateway's");

	// YSF: the TX DG-ID as 1.6 kept it, 00 as 100
	c = mk(CHM_YSF); chm_set_dgid_tx(&c, 0); chm_set_dgid_rx(&c, 42); chm_set_room(&c, 21089); d = round_trip(&c, r);
	CHECK(d.tg == 100 && chm_dgid_tx(&d) == 0 && chm_dgid_rx(&d) == 42 && chm_room(&d) == 21089, "YSF %u %d %d %u", d.tg, chm_dgid_tx(&d), chm_dgid_rx(&d), chm_room(&d));
	c = mk(CHM_YSF); c.tg = 7; d = round_trip(&c, r);
	CHECK(chm_dgid_tx(&d) == 7 && chm_dgid_rx(&d) == 0, "YSF 1.6 DG-ID");

	// M17
	c = mk(CHM_M17); chm_set_can(&c, 7); chm_set_can_only(&c, 1); chm_set_m17_to(&c, M17TO_ECHO);
	CHECK(chm_set_m17_refl(&c, "M17-USA", 'c'), "set m17 refl");
	d = round_trip(&c, r); char nm[8], mod;
	CHECK(chm_can(&d) == 7 && chm_can_only(&d) && chm_m17_to(&d) == M17TO_ECHO, "M17 can/to");
	CHECK(chm_m17_refl(&d, nm, &mod) && !strcmp(nm, "M17-USA") && mod == 'C', "M17 refl %s %c", nm, mod);
	CHECK(r[38] == 'C', "M17 module byte");
	chm_set_m17_refl(&c, 0, 0); d = round_trip(&c, r);
	CHECK(!chm_m17_refl(&d, nm, &mod) && chm_can(&d) == 7, "M17 refl cleared");

	// D-STAR
	c = mk(CHM_DSTAR); CHECK(chm_set_ds_rpt(&c, "W7XXX"), "set rpt"); chm_set_ds_route(&c, 2); chm_set_ds_ur(&c, DSUR_CQ);
	chm_set_ds_refl(&c, DSREFL(DSR_DCS, 999, 26)); d = round_trip(&c, r); char cs[8];
	CHECK(chm_ds_rpt(&d, cs) && !strcmp(cs, "W7XXX") && chm_ds_route(&d) == 2 && chm_ds_ur(&d) == DSUR_CQ, "D-STAR route %s %d %d", cs, chm_ds_route(&d), chm_ds_ur(&d));
	CHECK(chm_ds_refl(&d) == DSREFL(DSR_DCS, 999, 26), "D-STAR refl %x", chm_ds_refl(&d));
	CHECK((r[28] & 0x20) && (r[28] & 0x80), "D-STAR refl bit 16 in byte 28 bit 5");
	chm_set_ds_route(&c, DS_DIRECT); chm_set_ds_refl(&c, DSREFL(DSR_REF, 30, 3)); d = round_trip(&c, r);
	CHECK(chm_ds_route(&d) == DS_DIRECT && chm_ds_refl(&d) == DSREFL(DSR_REF, 30, 3) && !(r[28] & 0x20), "D-STAR direct REF030C");
	chm_set_ds_refl(&c, DSREFL(DSR_REF, 0, 3)); CHECK(chm_ds_refl(&c) == 0, "D-STAR refl 000 refused");
	CHECK(!chm_set_ds_rpt(&c, "TOOLONG8"), "D-STAR rpt 8 chars refused");

	// DMR: the ID, cc/ts untouched by the high bits
	c = mk(CHM_DMR); c.cc = 15; c.ts = 2; c.tg = 3100; chm_set_own_id(&c, 3109999); d = round_trip(&c, r);
	CHECK(d.cc == 15 && d.ts == 2 && d.tg == 3100 && chm_own_id(&d) == 3109999, "DMR");
	CHECK(chm_nac_rx(&d) == -1 && chm_ran_rx(&d) == -1 && chm_can(&d) == -1, "DMR has no other mode's fields");

	// fields of one mode never read as another's (the record keeps the bytes; a different mode reads radio's)
	c = mk(CHM_P25); chm_set_nac_rx(&c, 0x293); c.digital = CHM_NXDN;
	CHECK(chm_ran_rx(&c) == -1, "P25 bytes as NXDN RAN: %d", chm_ran_rx(&c));
	chm_reset(&c); CHECK(!chm_any(&c) && chm_ran_rx(&c) == -1, "reset");

	// damaged bytes: out of range reads as the radio's
	c = mk(CHM_NXDN); chm_set_ran_rx(&c, 5); c.xt[0] = 200; CHECK(chm_ran_rx(&c) == -1, "RAN 199 out of range");
	c = mk(CHM_P25); chm_set_nac_rx(&c, 1); c.xt[1] = 0x90; CHECK(chm_nac_rx(&c) == -1, "NAC with stray bits");

	printf(fails ? "chfields: %d FAILED\n" : "chfields: all passed\n", fails);
	return fails != 0;
}
