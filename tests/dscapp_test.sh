#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Tools > Marine DSC (src/dscapp.inc), on the PC (needs build/sim): PTT never transmits on channel 70, in the app or
# tuned there by hand; the same PTT on 2 m does. "txst" prints whether the radio is transmitting. Your MMSIs (#, kept
# in x[178..185]) and Auto channel (*, x[177]): "dscdemo" hears a distress alert then a call to 224123450 on ch 72;
# "rxhz" prints the frequency.
sim=${SIM:-build/sim}; fails=0
tx() { SIM_FLASH=/nonexistent $sim "$1 PTT txst PTTUP" /tmp/dscapp_test.rgb565 | grep -o 'tx=[01]'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "PTT on 145.500: transmits (the test works)"  "$(tx vfo:145500000)"          "tx=1"
check "PTT in Marine DSC: nothing"                  "$(tx open:248)"               "tx=0"
check "PTT in Marine DSC from 145.500: nothing"     "$(tx 'vfo:145500000 open:248')" "tx=0"
check "PTT on 156.525 by hand: nothing"             "$(tx vfo:156525000)"          "tx=0"
M="x178=58,x179=218,x180=91,x181=13"	# 224123450
hz() { SIM_FLASH=/nonexistent SIM_POKE="$1" $sim "gps open:248 $2" /tmp/dscapp_test.rgb565 | grep -o 'hz=[0-9]*' | tr '\n' ' '; }
check "MMSI 1 typed: kept in x[178..181]"           "$(SIM_FLASH=/nonexistent SIM_DUMP=x178,x179,x180,x181 $sim 'open:248 # 2 2 4 1 2 3 4 5 0 ok ok' /tmp/dscapp_test.rgb565 | tr '\n' ' ')" "x178=58 x179=218 x180=91 x181=13 "
check "a short MMSI is not kept"                    "$(SIM_FLASH=/nonexistent SIM_DUMP=x178 $sim 'open:248 # 2 2 4 ok back back' /tmp/dscapp_test.rgb565 | tr '\n' ' ')" "x178=0 "
check "Auto channel off: stays on channel 70"       "$(hz $M 'dscdemo rxhz')"                 "hz=156525000 "
check "Auto channel on: to ch 16 for the distress"  "$(hz $M,x177=1 'dscdemo rxhz')"         "hz=156800000 "
check "# in the alert: ch 16; Back: ch 70 again"    "$(hz $M 'dscdemo # rxhz back rxhz')"    "hz=156800000 hz=156525000 "
check "# on the call for you: its channel 72"       "$(hz $M 'dscdemo back back ok # rxhz')" "hz=156625000 "
check "PTT while listening on ch 16: nothing"       "$(SIM_FLASH=/nonexistent SIM_POKE=$M $sim 'gps open:248 dscdemo # PTT txst PTTUP' /tmp/dscapp_test.rgb565 | grep -o 'tx=[01]')" "tx=0"
[ $fails = 0 ] && echo "dscapp_test: all passed" || { echo "dscapp_test: $fails failed"; exit 1; }
