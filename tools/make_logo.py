#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The APRS+ logo for the start-up screen: assets/aprsplus-logo.png (transparent) cropped to the logo and its glow, put on
# the start-up screen's black, scaled to H rows (Lanczos, then a light unsharp mask for the small size), and cut to the
# panel's own RGB565 with Floyd-Steinberg error diffusion (no banding in the glows). Written as src/logo_aprsplus.h:
# each row's first lit column and its length, and the pixels of those spans only (the black around them is not kept).
# python3 tools/make_logo.py [height]
import sys
from PIL import Image, ImageFilter
H = int(sys.argv[1]) if len(sys.argv) > 1 else 196
im = Image.open('assets/aprsplus-logo.png').convert('RGBA')
a = im.split()[3]
x0, y0, x1, y1 = a.point(lambda v: 255 if v > 40 else 0).getbbox()
m = (y1 - y0) // 30					# room for the glow
im = im.crop((max(0, x0 - m), max(0, y0 - m), min(im.width, x1 + m), min(im.height, y1 + m)))
W = round(im.width * H / im.height)
bg = Image.new('RGBA', im.size, (0, 0, 0, 255))
rgb = Image.alpha_composite(bg, im).convert('RGB').resize((W, H), Image.LANCZOS)
rgb = rgb.filter(ImageFilter.UnsharpMask(radius=0.8, percent=60, threshold=2))
src = [[list(rgb.getpixel((x, y))) for x in range(W)] for y in range(H)]
bits = (5, 6, 5)
out = [[0] * W for _ in range(H)]
for y in range(H):					# Floyd-Steinberg to 5-6-5
	for x in range(W):
		p = src[y][x]; q = []
		for c in range(3):
			v = min(255, max(0, round(p[c])))
			lv = (1 << bits[c]) - 1
			n = round(v * lv / 255); q.append(n)
			e = p[c] - n * 255 / lv
			if x + 1 < W: src[y][x + 1][c] += e * 7 / 16
			if y + 1 < H:
				if x > 0: src[y + 1][x - 1][c] += e * 3 / 16
				src[y + 1][x][c] += e * 5 / 16
				if x + 1 < W: src[y + 1][x + 1][c] += e * 1 / 16
		out[y][x] = (q[0] << 11) | (q[1] << 5) | q[2]
lit = rgb.load()
x0s, ns, px = [], [], []
for y in range(H):
	xs = [x for x in range(W) if max(lit[x, y]) > 6]
	if not xs: x0s.append(0); ns.append(0); continue
	a0, a1 = xs[0], xs[-1]
	x0s.append(a0); ns.append(a1 - a0 + 1); px += out[y][a0:a1 + 1]
with open('src/logo_aprsplus.h', 'w') as f:
	f.write('// SPDX-License-Identifier: GPL-3.0-or-later\n// Copyright (C) 2026 Manuel - EA7JRS\n')
	f.write('// The APRS+ logo (assets/aprsplus-logo.png) for the start-up screen, made by tools/make_logo.py: do not edit.\n')
	f.write('// RGB565; row y is logo_n[y] pixels from column logo_x0[y], one after another in logo_px\n#pragma once\n#include <stdint.h>\n')
	f.write('#define LOGO_W %d\n#define LOGO_H %d\n' % (W, H))
	for name, arr in (('logo_x0', x0s), ('logo_n', ns)):
		f.write('static const uint8_t %s[%d] = {' % (name, H))
		for i, v in enumerate(arr): f.write(('\n\t' if i % 32 == 0 else '') + '%d,' % v)
		f.write('\n};\n')
	f.write('static const uint16_t logo_px[%d] = {' % len(px))
	for i, v in enumerate(px): f.write(('\n\t' if i % 16 == 0 else ' ') + '0x%04X,' % v)
	f.write('\n};\n')
print('%dx%d, RGB565, %d pixels kept, %d bytes' % (W, H, len(px), 2 * len(px) + 2 * H))
