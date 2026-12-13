#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Tools > Marine DSC (src/dscapp.inc), on the PC (needs build/sim): PTT never transmits on channel 70, in the app or
# tuned there by hand; the same PTT on 2 m does. "txst" prints whether the radio is transmitting.
sim=${SIM:-build/sim}; fails=0
tx() { SIM_FLASH=/nonexistent $sim "$1 PTT txst PTTUP" /tmp/dscapp_test.rgb565 | grep -o 'tx=[01]'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "PTT on 145.500: transmits (the test works)"  "$(tx vfo:145500000)"          "tx=1"
check "PTT in Marine DSC: nothing"                  "$(tx open:248)"               "tx=0"
check "PTT in Marine DSC from 145.500: nothing"     "$(tx 'vfo:145500000 open:248')" "tx=0"
check "PTT on 156.525 by hand: nothing"             "$(tx vfo:156525000)"          "tx=0"
[ $fails = 0 ] && echo "dscapp_test: all passed" || { echo "dscapp_test: $fails failed"; exit 1; }
