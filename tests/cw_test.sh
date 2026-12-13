#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Mode CW on the PC (needs build/sim): the mode button reaches it in the Analog list (AM, SSB, CW), the receiver sits 700 Hz below the dial
# (the carrier gives a 700 Hz note), PTT keys it in the band plan's CW segment only, and the carrier stays up 0.8 s
# after the key is let go (semi break-in). "rfhz" prints the receiver's frequency, the mode (11 CW) and transmitting.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=0,x156=$1" $sim "$2" /tmp/cw_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "SK1: FM, then the Analog list, 3 = CW"     "$(run 1 'vfo:144050000 sk1 t:200 3 t:200 rfhz')" "144049300 11 0|"
check "Analog list: SK1 again goes to DV (FM kept)" "$(run 1 'vfo:144050000 sk1 t:200 sk1 t:200 rfhz')" "144050000 0 0|"
check "Analog list: 2 = SSB"                      "$(run 1 'vfo:144050000 sk1 t:200 2 t:200 rfhz')" "144050000 9 0|"
check "SK1 from CW: the DV list (not CW again)"   "$(run 1 'vfo:144050000 setv:0,11 back sk1 t:200 rfhz')" "144049300 11 0|"
check "CW: the receiver 700 Hz below the dial"   "$(run 1 'vfo:432050000 vfomode:11 rfhz')" "432049300 11 0|"
check "CW: PTT keys on 144.050 (Region 1)"       "$(run 1 'vfo:144050000 vfomode:11 PTT rfhz')" "144049300 11 1|"
check "CW: carrier kept 0.8 s after the key"     "$(run 1 'vfo:144050000 vfomode:11 PTT PTTUP t:500 rfhz')" "144049300 11 1|"
check "CW: back to receive after the hang"       "$(run 1 'vfo:144050000 vfomode:11 PTT PTTUP t:900 rfhz')" "144049300 11 0|"
check "CW: not in the beacon segment 144.450"    "$(run 1 'vfo:144450000 vfomode:11 PTT rfhz')" "144449300 11 0|"
check "CW: not in the FM simplex segment"        "$(run 1 'vfo:145500000 vfomode:11 PTT rfhz')" "145499300 11 0|"
check "FM: the receiver on the dial"             "$(run 1 'vfo:145500000 vfomode:0 rfhz')" "145500000 0 0|"
[ $fails -eq 0 ] && echo "cw_test: all passed" || echo "cw_test: $fails failed"
exit $fails
