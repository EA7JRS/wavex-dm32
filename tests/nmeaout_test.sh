#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# NMEA out (src/nmeaout.inc), on the PC (needs build/sim): with SIM_NMEA the cable is in NMEA out and the sim prints
# what goes out. Waypoints off / GPWPL / Kenwood (x[174]), DSC calls as $CDDSC, the GO TO destination as $GPRMB.
sim=${SIM:-build/sim}; fails=0
out() { SIM_FLASH=/nonexistent SIM_NMEA=1 SIM_POKE="v0=0,$1" $sim "$2" /tmp/nmeaout_test.rgb565 | tr '|' '\n' | grep '^NMEA:'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "waypoints off: none"                 "$(out x174=0 'gps mycall aprsdemo t:4000' | grep -c WPL)" "0"
check "GPWPL: the six stations, once each"  "$(out x174=1 'gps mycall aprsdemo t:4000' | grep -c GPWPL)" "6"
check "Kenwood: with the symbol"            "$(out x174=2 'gps mycall aprsdemo t:4000' | grep -c 'PKWDWPL.*,K2ABC-9,/>\*')" "1"
check "406: the alert as a waypoint, not the self-test" "$(out x174=1 'gps open:247 b406demo t:3000' | grep -c GPWPL)" "1"
check "DSC: the two calls heard"            "$(out x174=0 'gps open:248 dscdemo t:2000' | grep -c '^NMEA:\$CDDSC')" "2"
check "DSC distress: format 12, ship, nature, position" "$(out x174=0 'gps open:248 dscdemo t:2000' | grep -c 'CDDSC,12,2241234560,12,05,00,1403007351,')" "1"
check "GO TO: RMB every 2 s (3 in 5.5 s)"    "$(out x174=0 'gpsmove mycall aprsemerg t:500 ok t:5000' | grep -c GPRMB)" "3"
check "not in other cable modes"            "$(SIM_FLASH=/nonexistent $sim 'gps open:248 dscdemo t:2000' /tmp/nmeaout_test.rgb565 | grep -c NMEA)" "0"
[ $fails = 0 ] && echo "nmeaout_test: all passed" || { echo "nmeaout_test: $fails failed"; exit 1; }
