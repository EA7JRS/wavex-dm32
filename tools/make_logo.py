#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The WAVE-X+ logo for the start-up screen, from assets/wavexplus-logo.jpg (the brand sheet): the emblem and the
# "WAVE-X+" word cut out, the sheet's grid taken off (dark and grey to black), scaled (Lanczos and a light unsharp
# mask), each to 256 colours of its own with Floyd-Steinberg error diffusion. Written as src/logo_wavexplus.h: a
# palette in the panel's RGB565 and, for each row, its first lit column, its length and those pixels only (one byte
# each; the black around them is not kept). The subtitle, "by EA7JRS" and the version are drawn as text (boot.c).
# python3 tools/make_logo.py
from PIL import Image, ImageFilter
SRC = 'assets/wavexplus-logo.jpg'
im = Image.open(SRC).convert('RGB')
s = im.width / 2576.0				# (the boxes are on the 2576-wide sheet)
parts = (('emb', (1000, 230, 1580, 910), 170), ('word', (740, 940, 1830, 1130), None))
def clean(img):					# the grid and the dark background to black, the glow kept
	px = img.load()
	for y in range(img.height):
		for x in range(img.width):
			r, g, b = px[x, y]; v = max(r, g, b); lo = min(r, g, b)
			if v < 70 or (v < 120 and v - lo < 40): px[x, y] = (0, 0, 0)
			elif v < 110: f = (v - 70) / 40.0; px[x, y] = (int(r * f), int(g * f), int(b * f))
	return img
def to565(c): return ((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3)
out = []
for name, box, h in parts:
	c = im.crop(tuple(int(v * s) for v in box))
	c = clean(c)
	if h is None: w = 222; h = round(c.height * w / c.width)
	else: w = round(c.width * h / c.height)
	c = c.resize((w, h), Image.LANCZOS).filter(ImageFilter.UnsharpMask(radius=0.8, percent=60, threshold=2))
	px = c.load()
	for y in range(h):				# (the scaling leaves a dim haze: black again)
		for x in range(w):
			if max(px[x, y]) < 24: px[x, y] = (0, 0, 0)
	q = c.quantize(colors=255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
	pal = q.getpalette()[:768]; ix = q.load()
	black = min(range(255), key=lambda i: sum(pal[3 * i:3 * i + 3]))
	x0s, ns, data = [], [], []
	for y in range(h):
		xs = [x for x in range(w) if max(px[x, y]) > 0]
		if not xs: x0s.append(0); ns.append(0); continue
		a0, a1 = xs[0], xs[-1]
		x0s.append(a0); ns.append(a1 - a0 + 1); data += [ix[x, y] for x in range(a0, a1 + 1)]
	out.append((name, w, h, [to565(pal[3 * i:3 * i + 3]) for i in range(len(pal) // 3)], x0s, ns, data))
	c.save('build/logo_%s.png' % name) if __import__('os').path.isdir('build') else None
with open('src/logo_wavexplus.h', 'w') as f:
	f.write('// SPDX-License-Identifier: GPL-3.0-or-later\n// Copyright (C) 2026 Manuel - EA7JRS\n')
	f.write('// The WAVE-X+ logo (assets/wavexplus-logo.jpg) for the start-up screen, made by tools/make_logo.py: do not edit.\n')
	f.write('// Two pictures, each with its own palette (RGB565); row y is <n>_n[y] pixels from column <n>_x0[y], one byte each\n')
	f.write('#pragma once\n#include <stdint.h>\n')
	total = 0
	for name, w, h, pal, x0s, ns, data in out:
		N = name.upper()
		f.write('#define %s_W %d\n#define %s_H %d\n' % (N, w, N, h))
		f.write('static const uint16_t %s_pal[%d] = {' % (name, len(pal)))
		for i, v in enumerate(pal): f.write(('\n\t' if i % 16 == 0 else ' ') + '0x%04X,' % v)
		f.write('\n};\n')
		for arr_name, arr in (('x0', x0s), ('n', ns)):
			f.write('static const uint8_t %s_%s[%d] = {' % (name, arr_name, h))
			for i, v in enumerate(arr): f.write(('\n\t' if i % 32 == 0 else '') + '%d,' % v)
			f.write('\n};\n')
		f.write('static const uint8_t %s_px[%d] = {' % (name, len(data)))
		for i, v in enumerate(data): f.write(('\n\t' if i % 32 == 0 else '') + '%d,' % v)
		f.write('\n};\n')
		total += len(pal) * 2 + 2 * h + len(data)
		print('%s %dx%d, %d pixels kept' % (name, w, h, len(data)))
	print('%d bytes' % total)
