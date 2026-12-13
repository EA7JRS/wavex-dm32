#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Sides A and B and dual watch on the PC (needs build/sim; OE1PNN bugs 25, 29, 34 and point 31). Each side keeps its
# own settings (tones, squelch, mode, CW too); dual watch puts B's whole state on the receiver when B is heard, also
# with a DMR side in use or a DMR B, keeps B for the hold time, and PTT talks on A or on the side heard. "rvab" prints
# dual watch (0 off, 1 on, 2 B on the receiver), the side on the receiver (name, Hz, mode, TX tone, squelch) and the
# other side (name, Hz, mode, receive tone); "rfhz" the receiver's frequency, the mode and transmitting.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/dual_test.rgb565 | tr -d '\n'; }
runc() { SIM_CODEC=1 SIM_FLASH=/nonexistent $sim "$1" /tmp/dual_test.rgb565 | tr -d '\n'; }	# DMR: no call made up
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
last() { echo "$1" | awk -F'|' '{ print $(NF-1) "|" }'; }
DUAL="open:213 ok open:-1"	# the DUAL app, OK: dual watch on, home

r=$(run "t:100 vfo:145500000 setv:5,10 setv:66,10 setv:1,2 open:-1 tap:* t:100 vfo:438000000 setv:5,0 setv:66,0 setv:1,7 open:-1 tap:* t:100 rvab")
check "A and B: each side its own tone and squelch (A back)" "$r" "0 VFO 145500000 0 t915 sq2 / VFO 438000000 0 t0|"
r=$(run "t:100 vfo:145500000 setv:5,10 setv:66,10 setv:1,2 open:-1 tap:* t:100 vfo:438000000 setv:5,0 setv:66,0 setv:1,7 open:-1 tap:* t:100 tap:* t:100 rvab")
check "  and B's own when swapped again"                      "$r" "0 VFO 438000000 0 t0 sq7 / VFO 145500000 0 t915|"
r=$(run "t:100 vfo:145500000 tap:* t:100 vfo:144050000 setv:0,11 open:-1 tap:* t:100 tap:* t:100 rfhz")
check "CW kept on its side (it came back as FM)"               "$r" "144049300 11 0|"

r=$(run "t:100 vfo:145500000 $DUAL st:0,156800000,-60 t:1000 rvab")
check "dual watch: B heard, B's state on the receiver"        "$r" "2 MARINE 16 156800000 0 t0 sq4 / VFO 145500000 0 t0|"
r=$(run "t:100 vfo:145500000 $DUAL st:0,156800000,-60 t:1000 st:0,156800000,-128 t:2000 rvab")
check "  B kept 3 s after it goes quiet (Dual hold)"           "$(last "$r")" "2 MARINE 16 156800000 0 t0 sq4 / VFO 145500000 0 t0|"
r=$(run "t:100 vfo:145500000 $DUAL st:0,156800000,-60 t:1000 st:0,156800000,-128 t:3500 rvab")
check "  then A again"                                          "$(last "$r")" "1 VFO 145500000 0 t0 sq4 / MARINE 16 156800000 0 t0|"
r=$(run "t:100 vfo:145500000 setv:95,3 $DUAL st:0,156800000,-60 t:1000 st:0,156800000,-128 t:300 rvab")
check "  Dual hold Short: A again at once"                      "$(last "$r")" "1 VFO 145500000 0 t0 sq4 / MARINE 16 156800000 0 t0|"
r=$(run "t:100 vfo:145500000 $DUAL st:0,156800000,-60 t:500 up t:20 rvab")
check "  a key while B is heard: A again (and the key acts on A)" "$(last "$r")" "1 VFO 145512500 0 t0 sq4 / MARINE 16 156800000 0 t0|"

r=$(runc "t:100 vfo:145500000 vfomode:1 $DUAL t:2000 st:0,156800000,-60 t:1500 rvab")
check "DMR in use, quiet: B (FM) is looked at and heard (bug 25)" "$r" "2 MARINE 16 156800000 0 t0 sq4 / VFO 145500000 1 t0|"
r=$(run "t:100 vfo:145500000 vfomode:1 $DUAL t:2000 st:0,156800000,-60 t:1500 rvab")
check "  a DMR call on A: B is left alone"                      "$r" "1 VFO 145500000 1 t0 sq4 / MARINE 16 156800000 0 t0|"
r=$(run "t:100 vfo:145500000 tap:* t:100 vfo:438000000 vfomode:1 tap:* t:100 $DUAL st:0,438000000,-60 t:1500 rfhz")
check "B on DMR: a call there, B's DMR decoder on it"          "$r" "438000000 1 0|"
r=$(runc "t:100 vfo:145500000 tap:* t:100 vfo:438000000 vfomode:1 tap:* t:100 $DUAL st:0,438000000,-60 t:1000 rvab t:1000 rvab")
check "B on DMR: a carrier and no call: A again after 1.5 s"   "$(last "$r")" "1 VFO 145500000 0 t0 sq4 / VFO 438000000 1 t0|"

r=$(run "t:100 vfo:145500000 $DUAL st:0,146520000,-60 tap:* t:100 vfo:146520000 tap:* t:100 t:500 PTT t:200 rfhz")
check "PTT while B is heard: on A (Dual TX: Side A)"           "$r" "145500000 0 1|"
r=$(run "t:100 vfo:145500000 setv:96,1 $DUAL st:0,146520000,-60 tap:* t:100 vfo:146520000 tap:* t:100 t:500 PTT t:200 rfhz")
check "  Dual TX: Heard: on B"                                  "$r" "146520000 0 1|"

r=$(run "t:100 zone:0 open:243 t:100 back t:100 rvab")
check "SSTV left: the channel it was on, not the VFO (bug 29)" "$r" "0 2M CALL 146520000 0 t0 sq4 / MARINE 16 156800000 0 t0|"
[ $fails -eq 0 ] && echo "dual_test: all passed" || echo "dual_test: $fails failed"
exit $fails
