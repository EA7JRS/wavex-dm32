#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Mode CW on the PC (needs build/sim): the mode button reaches it after SSB (FM, AM, SSB, CW, P25...), the receiver
# sits 700 Hz below the dial (the carrier gives a 700 Hz note), PTT keys it in the band plan's CW segments only (not
# the beacon segment), and the carrier stays up 0.8 s after the key is let go (semi break-in). "rfhz" prints the
# receiver's frequency, the mode (11 CW) and transmitting. Region not known: Region 1's CW segments.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=0" $sim "$1" /tmp/cw_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "SK1: FM, AM, SSB, then CW"                "$(run 'vfo:144050000 sk1 t:200 sk1 t:200 sk1 t:200 rfhz')" "144049300 11 0|"
check "SK1 from CW: on to P25"                   "$(run 'vfo:144050000 sk1 t:200 sk1 t:200 sk1 t:200 sk1 t:200 rfhz')" "144050000 2 0|"
check "CW: the receiver 700 Hz below the dial"   "$(run 'vfo:432050000 vfomode:11 rfhz')" "432049300 11 0|"
check "CW: PTT keys on 144.050"                  "$(run 'vfo:144050000 vfomode:11 PTT rfhz')" "144049300 11 1|"
check "CW: carrier kept 0.8 s after the key"     "$(run 'vfo:144050000 vfomode:11 PTT PTTUP t:500 rfhz')" "144049300 11 1|"
check "CW: back to receive after the hang"       "$(run 'vfo:144050000 vfomode:11 PTT PTTUP t:900 rfhz')" "144049300 11 0|"
check "CW: not in the beacon segment 144.450"    "$(run 'vfo:144450000 vfomode:11 PTT rfhz')" "144449300 11 0|"
check "CW: not on 145.500 (FM)"                  "$(run 'vfo:145500000 vfomode:11 PTT rfhz')" "145499300 11 0|"
check "FM: the receiver on the dial"             "$(run 'vfo:145500000 vfomode:0 rfhz')" "145500000 0 0|"
[ $fails -eq 0 ] && echo "cw_test: all passed" || echo "cw_test: $fails failed"
exit $fails
