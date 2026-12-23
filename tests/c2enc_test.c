// The M17 voice encoder's pitch and voicing (1.8 test8), on made-up signals shaped like the radio's microphone: 20 dB
// under full scale with a DC offset, mains hum and hiss. A voice (a pulse train through two formants, its pitch
// gliding) must come out voiced at its own period; hum, hiss and an offset alone must not come out voiced at all
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "../src/c2/codec2_fixed_3200.h"
static unsigned rnd = 7;
static double noise(void) { double s = 0; for (int i = 0; i < 4; i++) { rnd = rnd * 1103515245u + 12345u; s += (double)((rnd >> 16) & 0x7FFF) / 16384.0 - 1.0; } return s / 2; }
static int ungray(int g) { int b = g; while (g >>= 1) b ^= g; return b; }
static int run(const char *name, int voice, int want_voiced_pct_min, int want_voiced_pct_max)
{
	static struct CODEC2 e; codec2_fixed_3200_init(&e);
	double y1[2] = { 0 }, y2[2] = { 0 }, ph = 0; int frames = 250, vh = 0, off = 0, cmp = 0;
	static double per_at[250];
	for (int f = 0; f < frames; f++) {
		short s[160]; unsigned char b[8];
		double per = 60 + 50.0 * f / frames;	// 133 Hz down to 73 Hz
		per_at[f] = per;
		for (int i = 0; i < 160; i++) {
			double t = (f * 160 + i) / 8000.0, x = 0;
			ph += 1.0 / per; if (ph >= 1) { ph -= 1; x = 1; }
			const double fr[2] = { 500, 1500 }, bw[2] = { 80, 120 }; double v = 0;
			for (int k = 0; k < 2; k++) { double r = exp(-M_PI * bw[k] / 8000), c = 2 * r * cos(2 * M_PI * fr[k] / 8000); double *y = k ? y2 : y1; double o = x + c * y[0] - r * r * y[1]; y[1] = y[0]; y[0] = o; v += o; }
			double m = 900 + 60 * sin(2 * M_PI * 60 * t) + 40 * sin(2 * M_PI * 120 * t) + 25 * noise();
			if (voice) m += 500 * v;
			s[i] = (short)m;
		}
		codec2_fixed_3200_encode(&e, b, s);
		int v0 = b[0] >> 7, v1 = (b[0] >> 6) & 1, wi = ungray(((b[0] & 0x3F) << 1) | (b[1] >> 7));
		if (f >= 10) { vh += v0 + v1; if (voice && v1 && f >= 12) { double w = 2 * M_PI / 160 + (2 * M_PI / 20 - 2 * M_PI / 160) * wi / 128, p = 2 * M_PI / w; cmp++; if (fabs(p - per_at[f - 1]) > 0.05 * p + 2) off++; } }
	}
	int pct = 100 * vh / (2 * (frames - 10)), ok = pct >= want_voiced_pct_min && pct <= want_voiced_pct_max && off * 50 <= cmp;
	printf("  %-28s voiced %3d %% of halves, period off in %d of %d: %s\n", name, pct, off, cmp, ok ? "PASS" : "FAIL");
	return !ok;
}
int main(void)
{
	int bad = run("a voice on a quiet, humming mic", 1, 95, 100);
	bad += run("hum, hiss and DC alone", 0, 0, 0);
	if (bad) return 1;
	printf("M17 voice encoder: pitch and voicing PASS\n");
	return 0;
}
