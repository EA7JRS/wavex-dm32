#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The APRS symbols of the aprs.fi set by Heikki Hannikainen OH7LZB (github.com/hessu/aprs-symbols, 24 x 24 PNGs in
# tools/aprs-symbols with their COPYRIGHT.md), turned into the firmware's table: each symbol with its own 16 colours
# (RGB565 and a 0..15 alpha) and 4 bits a pixel; the primary table, the alternate one and the overlay characters.
# Left out: the three brand logos of the set (/M Apple, /Z Windows, \K Kenwood); the radio writes their code instead.
# The names: from the APRS symbol index (github.com/hessu/aprs-symbol-index, CC BY-SA 4.0; tools/aprs-symbols/symbols.csv),
# shortened (up to the first comma, or ours where that says less).
#   python3 tools/gen_aprs_syms.py src/aprs_syms.h src/aprs_symnames.h [preview.png]
import sys
from PIL import Image

OUT, NAMES, PREVIEW = sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else None
S = 24
BASE = __file__.rsplit("/", 1)[0] + "/aprs-symbols/aprs-symbols-24-%d.png"
SKIP = {(0, 'M'), (0, 'Z'), (1, 'K')}

def cell(im, k): x, y = (k % 16) * S, (k // 16) * S; return im.crop((x, y, x + S, y + S))
def quant(c):	# 16 RGBA colours: (palette [(rgb565, a15)], 4-bit pixels)
	px = list(c.getdata())
	if not any(p[3] for p in px): return None
	q = c.quantize(16, method=Image.Quantize.FASTOCTREE)
	pal = q.getpalette("RGBA")[:64]
	idx = list(q.getdata())
	out = []
	for i in range(16):
		r, g, b, a = pal[4 * i:4 * i + 4] if 4 * i + 3 < len(pal) else (0, 0, 0, 0)
		out.append(((r >> 3) << 11 | (g >> 2) << 5 | b >> 3, (a * 15 + 127) // 255))
	return out, idx

import csv
NAMED = {r["CODE"] for r in csv.DictReader(open(__file__.rsplit("/", 1)[0] + "/aprs-symbols/symbols.csv"), delimiter="\t") if r["DESCRIPTION"].strip()}
syms, index, seen = [], [[0xFF] * 94 for _ in range(3)], {}
for t in range(3):
	im = Image.open(BASE % t).convert("RGBA")
	for k in range(94):
		if (t, chr(33 + k)) in SKIP: continue
		if t < 2 and "/\\"[t] + chr(33 + k) not in NAMED: continue	# a code the index has no symbol for (the set draws a cross there)
		r = quant(cell(im, k))
		if not r: continue
		key = (tuple(r[0]), tuple(r[1]))
		if key in seen: index[t][k] = seen[key]; continue	# (the set's mark for an unused code is the same picture)
		seen[key] = index[t][k] = len(syms); syms.append(r)
assert len(syms) < 255

with open(OUT, "w") as f:
	f.write("// SPDX-License-Identifier: GPL-3.0-or-later\n// The APRS symbols of the aprs.fi set (github.com/hessu/aprs-symbols, Heikki Hannikainen OH7LZB; per-symbol\n"
	        "// sources and licences in tools/aprs-symbols/COPYRIGHT.md), made by tools/gen_aprs_syms.py. Do not edit.\n"
	        "// Each: 16 colours (RGB565, alpha 0..15) and 24 x 24 pixels of 4 bits, low nibble first.\n#pragma once\n")
	f.write("#define APRS_SYM_N %d\n#define APRS_SYMS %d\n" % (S, len(syms)))
	f.write("typedef struct { uint16_t c[16]; uint8_t a[16]; uint8_t px[%d]; } aprs_symbol_t;\n" % (S * S // 2))
	f.write("static const uint8_t aprs_sym_index[3][94] = {	// [0] primary, [1] alternate, [2] overlay characters; 255 none\n")
	for t in range(3): f.write("\t{ " + ",".join(str(v) for v in index[t]) + " },\n")
	f.write("};\nstatic const aprs_symbol_t aprs_symbols[APRS_SYMS] = {\n")
	for pal, idx in syms:
		px = [idx[i] | idx[i + 1] << 4 for i in range(0, S * S, 2)]
		f.write("\t{ { %s }, { %s }, { %s } },\n" % (",".join(str(c) for c, _ in pal), ",".join(str(a) for _, a in pal), ",".join(str(v) for v in px)))
	f.write("};\n")

# the names
SHORT = {'/o': "EOC", '/u': "Truck 18 wheels", '/n': "Node", '/(': "Mobile satellite", '/`': "Dish antenna", '/I': "TCP/IP",
         '\\#': "Digipeater", '\\0': "IRLP/EchoLink/WIRES", '\\8': "WiFi node", '\\c': "RACES/CERT/SATERN", '/$': "Phone",
         '\\.': "Ambiguous", '\\)': "Firenet MEO", '/@': "Hurricane path", '/\\': "DF triangle", '/c': "Incident post", '\\\'': "Crash site"}
import csv
names = [[None] * 94 for _ in range(2)]
for row in csv.DictReader(open(__file__.rsplit("/", 1)[0] + "/aprs-symbols/symbols.csv"), delimiter="\t"):
	code, d = row["CODE"], row["DESCRIPTION"].strip()
	if len(code) != 2 or code[0] not in "/\\" or not d: continue
	n = SHORT.get(code, d.split(",")[0].strip().replace("Numbered circle: ", "Circle "))[:20]
	names[code[0] == "\\"][ord(code[1]) - 33] = n
def cstr(v): return '"' + v.replace("\\", "\\\\").replace('"', '\\"') + '"'
with open(NAMES, "w") as f:
	f.write("// SPDX-License-Identifier: GPL-3.0-or-later\n// The APRS symbols' names, from the APRS symbol index (github.com/hessu/aprs-symbol-index, OH7LZB, CC BY-SA 4.0),\n"
	        "// shortened; made by tools/gen_aprs_syms.py. Do not edit.\n#pragma once\n")
	f.write("static const char *const aprs_sym_names[2][94] = {	// [0] primary (/), [1] alternate (\\\\ and the overlays); 0 none\n")
	for t in range(2): f.write("\t{ " + ", ".join(cstr(n) if n else "0" for n in names[t]) + " },\n")
	f.write("};\n")

if PREVIEW:	# the three tables as the radio draws them, on the card colour, at 3 x
	bg = (28, 28, 30); out = Image.new("RGB", (16 * S * 3, 6 * S * 3 * 3 + 20), bg)
	for t in range(3):
		for k in range(94):
			i = index[t][k]
			if i == 0xFF: continue
			pal, idx = syms[i]
			c = Image.new("RGB", (S, S))
			for p in range(S * S):
				v, a = pal[idx[p]]; rgb = ((v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3)
				c.putpixel((p % S, p // S), tuple((rgb[j] * a + bg[j] * (15 - a)) // 15 for j in range(3)))
			out.paste(c.resize((S * 3, S * 3), Image.NEAREST), ((k % 16) * S * 3, t * (6 * S * 3 + 10) + (k // 16) * S * 3))
	out.save(PREVIEW)
