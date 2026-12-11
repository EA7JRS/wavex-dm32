// SPDX-License-Identifier: GPL-3.0-or-later
// WaveX DM-32: the RDA5807 broadcast FM receiver on two GPIO pins (I2C, open drain, about 100 kHz).
// Random-access address 0x11: write a register number, then 16-bit words; reads the same way.
#include "rf.h"
#include "mini.h"
#include "hw.h"
#include "board.h"

#define PIN_SDA	0x19
#define PIN_SCL	0x1A
#define ADDR	0x11

static uint16_t r02, r03, r05 = 0x88AF;	// int mode, seek threshold 8, LNA port 2, volume 15
static int on;
static uint8_t band;			// 2 = 76-108 MHz, 3 = 65-76 MHz

static void scl(int v) { pin_out(PIN_SCL, v); delay_us(5); }
static void sda(int v) { if (v) pin_input(PIN_SDA); else pin_out(PIN_SDA, 0); delay_us(5); }
static void start(void) { sda(1); scl(1); sda(0); scl(0); }
static void stop(void) { sda(0); scl(1); sda(1); }
static int byte_out(uint8_t b)
{
	for (int i = 7; i >= 0; i--) { sda((b >> i) & 1); scl(1); scl(0); }
	sda(1); scl(1);
	int ack = !pin_get(PIN_SDA);
	scl(0);
	return ack;
}
static uint8_t byte_in(int ack)
{
	uint8_t b = 0;
	sda(1);
	for (int i = 0; i < 8; i++) { scl(1); b = (uint8_t)((b << 1) | (pin_get(PIN_SDA) ? 1 : 0)); scl(0); }
	sda(!ack); scl(1); scl(0); sda(1);
	return b;
}
static int rd(uint8_t reg, uint16_t *v)
{
	start();
	int ok = byte_out(ADDR << 1) && byte_out(reg);
	if (ok) {
		start();
		ok = byte_out((ADDR << 1) | 1);
		if (ok) { uint8_t h = byte_in(1); uint8_t l = byte_in(0); *v = (uint16_t)(h << 8 | l); }
	}
	stop();
	return ok;
}

// Writes go out in the chip's sequential mode (address 0x10: registers 02, 03, ... in order), which every RDA5807
// variant takes; some ignore random-access writes, which left the radio stuck on the first station.
static uint16_t r04, r07;
static int seeking;
static int wr_all(void)
{
	uint16_t w[6] = { r02, r03, r04, r05, 0x0000, r07 };
	start();
	int ok = byte_out(0x10 << 1);
	for (int i = 0; ok && i < 6; i++) ok = byte_out((uint8_t)(w[i] >> 8)) && byte_out((uint8_t)w[i]);
	stop();
	return ok;
}

// RDS: the station's name (programme service, 8 characters, group 0) and its radio text (group 2A, 64)
static char rds_ps[9], rds_rt[65], ps_buf[8];
static uint8_t rds_have;		// which of the four name pieces have come
static char ps_cand[4][2], ps_last[8]; static uint8_t ps_changes, ps_dynamic; static uint16_t ps_groups; static uint32_t rt_cand[16]; static uint8_t rt_ab;
static uint16_t rds_pi, pi_cand; static uint8_t pi_n;	// the station's PI code (block A), once seen 3 times alike
static uint16_t g_last[3]; static uint8_t g_have;	// 1.3: the group read last (blocks B, C, D): the same again is not a new group
uint16_t bcast_pi(void) { return rds_pi; }		// 0 until known
// US stations (RBDS): the PI code gives the call letters. K: 4096-21671, W: 21672-39247, three base-26 letters
static char rds_call[5];
static void pi_call(uint16_t pi)
{
	rds_call[0] = 0;
	unsigned v = pi;
	if (v >= 4096 && v <= 21671) { rds_call[0] = 'K'; v -= 4096; }
	else if (v >= 21672 && v <= 39247) { rds_call[0] = 'W'; v -= 21672; }
	else return;
	rds_call[1] = (char)('A' + v / 676); rds_call[2] = (char)('A' + v / 26 % 26); rds_call[3] = (char)('A' + v % 26); rds_call[4] = 0;
}
const char *bcast_call(void) { return rds_call; }	// four letters, or "" until known (or not a US code)
int bcast_rds(const char **ps, const char **rt)	// 1 if something new came in since the last call
{
	uint16_t a = 0, b = 0, B = 0, C = 0, D = 0;
	int news = 0;
	*ps = ps_dynamic ? "" : rds_ps; *rt = rds_rt;
	if (!on || !rd(0x0A, &a) || !(a & 0x8000)) return 0;		// RDSR: a group is ready
	if (!rd(0x0B, &b) || !rd(0x0D, &B) || !rd(0x0E, &C) || !rd(0x0F, &D)) return 0;
	// 1.3: the chip shows a group until the next one is in (87 ms later) and this runs every 10 ms: the same three
	// blocks again are the same group, not another one (GitHub #34: the name's pieces were counted twice and the
	// pass thrown away, every time)
	if (g_have && B == g_last[0] && C == g_last[1] && D == g_last[2]) return 0;
	g_last[0] = B; g_last[1] = C; g_last[2] = D; g_have = 1;
	if (++ps_groups >= 228) { ps_groups = 0; ps_changes = 0; }	// ~20 s of groups (11.4 a second): the change count starts over
	if (!(b & 0x000C)) {					// block A clean (BLERA): the PI code
		uint16_t A = 0;
		if (rd(0x0C, &A)) {
			// 3 alike to learn it; once known, a different code has to come 12 times running (a bad block
			// once showed another station's letters)
			int need = rds_pi ? 12 : 3;
			if (A == rds_pi) pi_n = 0;
			else if (A == pi_cand) { if (pi_n < need && ++pi_n == need) { rds_pi = A; pi_call(A); news = 1; } }
			else { pi_cand = A; pi_n = 1; }
		}
	}
	if ((b & 0x0003) > 1) return news;		// block B: clean, or one or two bits put right (1.3: those count too)
	// Blocks C and D have no error flags on this chip: each piece counts only when it comes twice alike
	int type = B >> 12, ver_b = (B >> 11) & 1;
	if (type == 0) {
		int seg = B & 3;
		char c1 = (char)(D >> 8), c2 = (char)(D & 0xFF);
		if (c1 < 32 || c1 > 126) c1 = ' ';
		if (c2 < 32 || c2 > 126) c2 = ' ';
		// The name only from whole passes: pieces 0, 1, 2, 3 in order, and the same 8 letters two passes running.
		// Stations that scroll text through the name ("KAROL G", "BBY WOW"...) change it every second or so:
		// half-old half-new names never pass, and a name that changes 3 times in 20 s is hidden (the text line
		// under it carries the same song)
		if (seg == 0) { rds_have = 1; ps_buf[0] = c1; ps_buf[1] = c2; }
		else if (rds_have == (1u << seg) - 1) { ps_buf[seg * 2] = c1; ps_buf[seg * 2 + 1] = c2; rds_have |= (uint8_t)(1 << seg); }
		else rds_have = 0;			// a piece missed: this pass doesn't count
		if (rds_have == 15) {
			rds_have = 0;
			if (!memcmp(ps_last, ps_buf, 8)) {
				if (memcmp(rds_ps, ps_buf, 8)) {
					if (rds_ps[0]) { ps_changes++; if (ps_changes >= 3) ps_dynamic = 1; }
					memcpy(rds_ps, ps_buf, 8); rds_ps[8] = 0; news = 1;
				}
			}
			memcpy(ps_last, ps_buf, 8);
		}
	} else if (type == 2 && !ver_b) {
		int seg = B & 15, ab = (B >> 4) & 1;
		uint32_t v = (uint32_t)C << 16 | D;
		if (ab != rt_ab) { rt_ab = (uint8_t)ab; memset(rds_rt, 0, sizeof rds_rt); memset(rt_cand, 0, sizeof rt_cand); news = 1; }	// a new text
		if (rt_cand[seg] != v) { rt_cand[seg] = v; return news; }
		rt_cand[seg] = 0;
		char ch[4] = { (char)(C >> 8), (char)C, (char)(D >> 8), (char)D };
		for (int i = 0; i < 4; i++) {
			char c = ch[i];
			if (c == 13) { c = 0; memset(&rds_rt[seg * 4 + i], 0, sizeof rds_rt - 1 - (unsigned)(seg * 4 + i)); }	// the end of the text
			else if (c < 32 || c > 126) c = ' ';
			if (rds_rt[seg * 4 + i] != c) { rds_rt[seg * 4 + i] = c; news = 1; }
			if (!c) break;
		}
		for (int i = 0; i < seg * 4; i++) if (!rds_rt[i]) rds_rt[i] = ' ';	// pieces not here yet: spaces, not the end
	}
	return news;
}

int bcast_probe(void)
{
	pin_out(PIN_SCL, 1);
	pin_input(PIN_SDA);
	uint16_t id = 0;
	if (!rd(0x00, &id)) return 0;
	return (id >> 8) == 0x58 ? id : 0;
}

static uint16_t chan(uint32_t khz)
{
	uint32_t base;
	if (khz < 76000) { band = 3; base = 65000; } else { band = 2; base = 76000; }
	return (uint16_t)((khz - base) / 50);
}
void bcast_tune(uint32_t khz)
{
	if (!on) return;
	r02 &= ~(0x0100 | 0x0200);			// a tune ends a seek
	seeking = 0;
	r03 = (uint16_t)(chan(khz) << 6 | band << 2 | 0x2);	// 50 kHz spacing
	r07 = (uint16_t)((r07 & ~0x0200) | (band == 3 ? 0x0200 : 0));
	uint16_t t = r03; r03 |= 0x10; wr_all(); r03 = t;	// the tune bit only in this write
	memset(rds_ps, 0, sizeof rds_ps); memset(rds_rt, 0, sizeof rds_rt); rds_have = 0; rds_pi = pi_cand = 0; pi_n = 0; g_have = 0; rds_call[0] = 0; memset(ps_cand, 0, sizeof ps_cand); memset(ps_last, 0, sizeof ps_last); ps_changes = ps_dynamic = 0; ps_groups = 0; memset(rt_cand, 0, sizeof rt_cand);	// a new station: its own name
}

int bcast_on(uint32_t khz)
{
	if (!bcast_probe()) return 0;
	r02 = 0xC000 | 0x0008 | 0x0004 | 0x0001;	// audio driven, unmuted, RDS on, new method, enabled; 32.768 kHz crystal
	r03 = 0; r04 = 0x0000;		// 75 us de-emphasis (the Americas)
	r07 = (0x10 << 10) | 0x0002;	// soft blend
	r02 |= 0x0002; wr_all();	// soft reset
	delay_ms(5);
	r02 &= ~0x0002; wr_all();
	delay_ms(60);
	on = 1;
	bcast_tune(khz);
	pin_out(PIN_AMP, 1);
	return 1;
}

void bcast_off(void)
{
	if (on) { r02 &= ~(0x0001 | 0x0100 | 0x4000); wr_all(); }
	on = 0; seeking = 0;
	pin_out(PIN_AMP, 0);
}

void bcast_seek(int up)
{
	if (!on) return;
	r02 &= ~(0x0200 | 0x0080);		// wrap at the band edge
	r02 |= 0x0100 | (up ? 0x0200 : 0);
	wr_all();
	seeking = 1;
}

void bcast_volume(int v)
{
	r05 = (uint16_t)((r05 & ~0xF) | (v < 0 ? 0 : v > 15 ? 15 : v));
	if (on) wr_all();
}

// done is set only when a seek has just finished: then khz is the station it found
int bcast_status(uint32_t *khz, int *rssi, int *stereo, int *done)
{
	uint16_t a = 0, b = 0;
	if (!on || !rd(0x0A, &a) || !rd(0x0B, &b)) return 0;
	uint32_t base = band == 3 ? 65000 : 76000;
	*khz = base + (uint32_t)(a & 0x3FF) * 50;
	*stereo = (a & 0x0400) != 0;
	*rssi = b >> 9;
	*done = 0;
	if (seeking && (a & 0x4000)) {
		seeking = 0; *done = 1;
		r02 &= ~(0x0100 | 0x0200);
		r03 = (uint16_t)((r03 & 0x3F) | (a & 0x3FF) << 6);
		wr_all();
	}
	return 1;
}
