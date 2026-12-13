#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The message and missed-call window on the PC (needs build/sim; OE1PNN bugs 41 and 42): a DMR text opens a window
# (OK reads it in the inbox, # calls back); other messages only with Msg window = All; a DMR private call to your ID
# opens one too, and unanswered for 30 s becomes "Missed call", kept in the inbox; answered (PTT within 30 s), none.
# "scr" prints what is on the screen, "inb" the inbox's newest (count, kind, from, text).
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent $sim "$1" /tmp/msgalert_test.rgb565 | tr -d '\n'; }
rund() { SIM_CODEC=1 SIM_POKE="d=2140001" SIM_FLASH=/nonexistent $sim "$1" /tmp/msgalert_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
DMR="t:500 vfo:438000000 vfomode:1 t:200"
check "a DMR text: its window"                    "$(run "t:500 inbox:3,2141234,Hola t:300 scr")" "ALERT DMR MESSAGE|"
check "  OK: read in the inbox"                    "$(run "t:500 inbox:3,2141234,Hola t:300 ok t:100 scr")" "APP 54|"
check "  #: the Call app, calling back"            "$(run "t:500 inbox:3,2141234,Hola t:300 # t:100 scr")" "APP 26|"
check "  Back: closed"                             "$(run "t:500 inbox:3,2141234,Hola t:300 back t:100 scr")" "HOME|"
check "an APRS message: no window (DMR, calls)"    "$(run "t:500 inbox:0,EA7XYZ,Hola t:300 scr")" "HOME|"
check "  with Msg window = All: its window"        "$(run "t:500 setv:97,1 inbox:0,EA7XYZ,Hola t:300 scr")" "ALERT APRS MESSAGE|"
check "Msg window = Off: none"                     "$(run "t:500 setv:97,2 open:-1 inbox:3,2141234,Hola t:300 scr")" "HOME|"
check "a private call to you: its window"          "$(rund "$DMR dmrcall:2141234,2140001,0,1 t:500 scr")" "ALERT PRIVATE CALL|"
check "  not answered: missed call, in the inbox"  "$(rund "$DMR dmrcall:2141234,2140001,0,1 t:500 dmrcall:2141234,2140001,0,0 t:31000 scr inb")" "ALERT MISSED CALL|1 Call 2141234 Missed private call|"
check "  answered (PTT after it): nothing kept"    "$(rund "$DMR dmrcall:2141234,2140001,0,1 t:500 dmrcall:2141234,2140001,0,0 t:2000 PTT t:300 PTTUP t:31000 scr inb")" "HOME|0 - - -|"
check "a group call: no window"                    "$(rund "$DMR dmrcall:2141234,91,1,1 t:500 scr")" "HOME|"
[ $fails -eq 0 ] && echo "msgalert_test: all passed" || echo "msgalert_test: $fails failed"
exit $fails
