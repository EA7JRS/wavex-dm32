#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# 1.7: dPMR transmit with the channel's own settings (radio.c, needs build/sim). "dpmrch:name,Hz,Talk to,My ID,colour
# code" makes a dPMR channel (-1: the radio's colour code); "dpmrtx" prints what PTT sent: our ID > the ID called (the
# 24 bits on the air) and the colour code; "why" what PTT said. IDs are kept as the 7 digits a dPMR radio shows (ETSI
# TS 102 658 annex A: 7654321 is AAFDBB, 1234567 1B91FD, 0000042 00002E, 123456* 1B9200, the all call F833A6).
# SIM_CODEC gives the voice codec (once the simulator's DMR has run: the VFO on DMR first); your ID here 2345678 (3463F4).
sim=${SIM:-build/sim}; fails=0
C="vfo:146520000 t:100"
run() { SIM_FLASH=/nonexistent SIM_CODEC=1 SIM_POKE="v0=1,d=${D:-2345678}$2" $sim "$C $1" /tmp/dpmrtx_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
r=$(run "dpmrch:A,446100000,1234567,7654321,5 PTT t:200 rfhz dpmrtx PTTUP t:800 rfhz")
check "the channel's own: 7654321 calls 1234567, colour code 5; PTT up ends it" "$r" "446100000 5 1|AAFDBB>1B91FD cc5|446100000 5 0|"
r=$(run "dpmrch:A,446100000,1234567,7654321,5 PTT t:200 PTTUP PTT t:300 rfhz")
check "PTT again while the over ends: a new over follows" "$r" "446100000 5 1|"
r=$(run "dpmrch:A,446100000,0,0,-1 PTT t:200 dpmrtx")
check "the radio's: your ID calls all, colour code 0" "$r" "3463F4>F833A6 cc0|"
r=$(run "dpmrch:A,446100000,16777215,42,63 PTT t:200 dpmrtx")
check "Talk to All call, My ID 0000042, colour code 63" "$r" "00002E>F833A6 cc63|"
r=$(run "dpmrch:A,446100000,10123456,0,-1 PTT t:200 dpmrtx")
check "a talk group, 123456*" "$r" "3463F4>1B9200 cc0|"
r=$(run "set:0,5 vfo:446100000 t:100 PTT t:200 dpmrtx")
check "the VFO in dPMR: your ID calls all" "$r" "3463F4>F833A6 cc0|"
r=$(D=10000000 run "dpmrch:A,446100000,1234567,0,5 PTT why rfhz dpmrtx")
check "no ID of yours (and none on the channel): not sent, and why" "$r" "Set your dPMR ID (Contacts)|446100000 5 0|000000>000000 cc0|"
r=$(SIM_FLASH=/nonexistent $sim "dpmrch:A,446100000,1234567,7654321,5 PTT why rfhz dpmrtx" /tmp/dpmrtx_test.rgb565 | tr -d '\n')
check "no voice codec: not sent, and why" "$r" "No voice codec installed|446100000 5 0|000000>000000 cc0|"
[ $fails = 0 ] && echo "dpmrtx_test: all passed" || { echo "dpmrtx_test: $fails failed"; exit 1; }
