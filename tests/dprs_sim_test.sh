#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# D-PRS on the PC (needs build/sim): with Settings > Share GPS a D-STAR transmission takes our position as a D-PRS
# line; a D-PRS line or an NMEA sentence heard in D-STAR's slow data puts the station on the APRS list. "dprs" the
# line of the last transmission (its first characters; - none), "dprsrx:TNC2" a D-PRS line heard, "dstarnmea:CALL,
# SENTENCE" an NMEA sentence heard, "aprslist" the stations as CALL/kind (5: D-STAR). set:40 is the Share GPS row.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=0" $sim "$1" /tmp/dprs_sim_test.rgb565 | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "Share GPS on: the D-STAR transmission takes a D-PRS line" "$(run 'gps mycall set:40,1 vfo:145375000 vfomode:8 PTT t:300 dprs PTTUP' | cut -c1-5,10-32)" '$$CRC,N0CALL-9>APZWVX,DSTAR*'
check "Share GPS off: none"                       "$(run 'gps mycall vfo:145375000 vfomode:8 PTT t:300 dprs PTTUP')" "-|"
check "no GPS fix: none"                          "$(run 'mycall set:40,1 vfo:145375000 vfomode:8 PTT t:300 dprs PTTUP')" "-|"
check "a D-PRS line heard: on the APRS list"      "$(run 'dprsrx:EA7XYZ-9>API51,DSTAR*:!3631.80N/00617.04W[ID-51 aprslist')" "EA7XYZ-9/5,|"
check "an NMEA sentence heard: the header's callsign on the list" "$(run 'dstarnmea:EA7ABC,$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A aprslist')" "EA7ABC/5,|"
check "an NMEA sentence with a bad checksum: nothing" "$(run 'dstarnmea:EA7ABC,$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6B aprslist')" "|"
[ $fails = 0 ] && echo "dprs_sim_test: all passed" || { echo "dprs_sim_test: $fails failed"; exit 1; }
