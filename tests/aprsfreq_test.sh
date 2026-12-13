#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Settings > Zones & region > APRS > Custom (src/ui.c, src/wx11.inc), on the PC (needs build/sim): picking Custom opens
# the entry, the frequency typed in kHz is the APRS frequency (kept in the APRS settings, aprs_cfg.custom_hz), out of 144-148 MHz is refused,
# Back with none typed goes back to the first. "setv:60,11" sets the APRS row (60) to Custom; "aprshz" prints it.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=0" $sim "$1 aprshz" /tmp/aprsfreq_test.rgb565 | grep -o 'aprs=[0-9]*' | tail -1; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "a preset: Europe 144.800"                "$(run 'setv:60,1')"                                   "aprs=144800000"
check "Custom: India's 144.630 typed"           "$(run 'setv:60,11 back back back back back back 1 4 4 6 3 0 ok')"   "aprs=144630000"
check "Custom: 145.525 typed"                   "$(run 'setv:60,11 back back back back back back 1 4 5 5 2 5 ok')"   "aprs=145525000"
check "out of 2 m (432.500): refused"          "$(run 'setv:60,11 back back back back back back 4 3 2 5 0 0 ok back')" "aprs=144390000"
check "out of range (50.000): refused, not kept" "$(run 'setv:60,11 back back back back back back 5 0 0 0 0 ok back')" "aprs=144390000"
check "Back with none typed: the first again"   "$(run 'setv:60,11 back back back back back back back')"            "aprs=144390000"
[ $fails = 0 ] && echo "aprsfreq_test: all passed" || { echo "aprsfreq_test: $fails failed"; exit 1; }
