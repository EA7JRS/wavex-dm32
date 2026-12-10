# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# WaveX DM-32 APRS: src/aprs_syms.h from the aprs.fi symbol sheets (github.com/hessu/aprs-symbols, by Heikki Hannikainen
# OH7LZB; see its COPYRIGHT.md: attribution asked). Usage: gen_aprs_syms.py <dir with aprs-symbols-48-0.png and -1.png> <size> <out>
# The overlay characters 0-9 and A-Z (sheet 2) follow as a third table, drawn over an alternate symbol.
# Each symbol is size x size pixels, one byte each: the low 6 bits a colour of a shared 64-colour palette, the top 2 the
# coverage (0 clear .. 3 solid), so the edges blend into whatever is behind.
import sys
from PIL import Image
src, n, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
cells = []
for sheet in (0, 1):
    im = Image.open(f'{src}/aprs-symbols-48-{sheet}.png').convert('RGBA')
    for i in range(96):
        x, y = (i % 16) * 48, (i // 16) * 48
        cells.append(im.crop((x, y, x + 48, y + 48)).resize((n, n), Image.LANCZOS))
ov = Image.open(f'{src}/aprs-symbols-48-2.png').convert('RGBA')
for ch in '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ':
    i = ord(ch) - 33
    x, y = (i % 16) * 48, (i // 16) * 48
    cells.append(ov.crop((x, y, x + 48, y + 48)).resize((n, n), Image.LANCZOS))
strip = Image.new('RGB', (n * len(cells), n))
for k, c in enumerate(cells):
    bg = Image.new('RGB', (n, n), (0, 0, 0)); bg.paste(c, (0, 0), c); strip.paste(bg, (k * n, 0))
q = strip.quantize(63, method=Image.MEDIANCUT, dither=Image.NONE)
pal = q.getpalette()[:63 * 3]
idx = q.load()
rows = []
for k, c in enumerate(cells):
    a = c.split()[3].load()
    b = []
    for y in range(n):
        for x in range(n):
            cov = (a[x, y] * 3 + 127) // 255
            b.append((cov << 6) | (idx[k * n + x, y] if cov else 0))
    rows.append(b)
with open(out, 'w') as f:
    f.write('// SPDX-License-Identifier: GPL-3.0-or-later\n// WaveX DM-32 APRS symbols, made by tools/gen_aprs_syms.py from the aprs.fi symbol set (hessu/aprs-symbols,\n'
            '// Heikki Hannikainen OH7LZB): the primary table (/) then the alternate (\\\\), codes \'!\' to \'~\' and one spare each.\n#pragma once\n')
    f.write(f'#define APRS_SYM_N {n}\nstatic const uint16_t aprs_sym_pal[64] = {{ ')
    f.write(', '.join('0x%04X' % (((pal[3*i] >> 3) << 11) | ((pal[3*i+1] >> 2) << 5) | (pal[3*i+2] >> 3)) for i in range(63)) + ', 0 };\n')
    f.write(f'static const uint8_t aprs_sym_px[192][{n * n}] = {{\n')
    for b in rows[:192]: f.write('\t{' + ','.join(str(v) for v in b) + '},\n')
    f.write('};\n')
    f.write(f'static const uint8_t aprs_sym_ov[36][{n * n}] = {{\t// overlays 0-9, A-Z\n')
    for b in rows[192:]: f.write('\t{' + ','.join(str(v) for v in b) + '},\n')
    f.write('};\n')
