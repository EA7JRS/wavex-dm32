#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The donation QR code for the About screen (paypal.me/ea7jrs), as rows of bits: src/qr_donate.h (needs python3-qrcode
# only to make it again).  python3 tools/make_qr.py
import qrcode
URL = 'https://paypal.me/ea7jrs'
q = qrcode.QRCode(border=0, error_correction=qrcode.constants.ERROR_CORRECT_L)
q.add_data(URL); q.make(fit=True)
m = q.get_matrix(); n = len(m)
with open('src/qr_donate.h', 'w') as f:
	f.write('// SPDX-License-Identifier: GPL-3.0-or-later\n// Copyright (C) 2026 Manuel - EA7JRS\n')
	f.write('// The QR code of %s for the About screen, made by tools/make_qr.py: do not edit. Row y, bit x (from bit 0)\n' % URL)
	f.write('#pragma once\n#include <stdint.h>\n#define QR_N %d\nstatic const uint32_t qr_donate[QR_N] = {\n' % n)
	for row in m: f.write('\t0x%08X,\n' % sum(1 << x for x, v in enumerate(row) if v))
	f.write('};\n')
print(n, 'modules')
