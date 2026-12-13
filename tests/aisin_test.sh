#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# AIS from a receiver on the cable (src/ais.c, aprs.c's aprs_heard_ais, src/aisin.inc), on the PC (needs build/sim):
# "ais:<sentence>" goes the way port.c sends the cable's sentences; "aisdemo": a ship coming at you 1.5 nm north, its
# name, an AIS-SART 3 nm east. "alerts" prints the alerts waiting, "nsta" the stations in the APRS list.
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=0,$1" $sim "$2" /tmp/aisin_test.rgb565 | tr '|' '\n' | grep "$3"; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "AIS alarm off: the SART alone"          "$(run x175=0 'gps aisdemo t:300 alerts' alerts=)" "alerts=1:AIS-SART ACTIVE"
check "AIS alarm CPA 1 nm: collision and SART" "$(run x175=2 'gps aisdemo t:300 alerts' alerts=)" "alerts=2:AIS COLLISION RISK"
check "CPA 0.5 nm: the ship comes to 0 nm"     "$(run x175=1 'gps aisdemo t:300 alerts' alerts=)" "alerts=2:AIS COLLISION RISK"
check "no GPS fix: no collision alarm"          "$(run x175=2 'aisdemo t:300 alerts' alerts=)" "alerts=1:AIS-SART ACTIVE"
check "ten ships: the nearest eight kept"       "$(run x175=0 "gps ais:!AIVDM,1,1,,A,15M2oq0P00re>SPGCSd00?v00000,0*43 ais:!AIVDM,1,1,,A,15M2oq@P00re>SPGD:h00?v00000,0*51 ais:!AIVDM,1,1,,A,15M2oqPP00re>SPGDil00?v00000,0*16 ais:!AIVDM,1,1,,A,15M2oqhP00re>SPGEHp00?v00000,0*12 ais:!AIVDM,1,1,,A,15M2or0P00re>SPGEwt00?v00000,0*72 ais:!AIVDM,1,1,,A,15M2or@P00re>SPGFW000?v00000,0*65 ais:!AIVDM,1,1,,A,15M2orPP00re>SPGG>400?v00000,0*19 ais:!AIVDM,1,1,,A,15M2orhP00re>SPGGm800?v00000,0*7E ais:!AIVDM,1,1,,A,15M2os0P00re>SPGHL<00?v00000,0*0D ais:!AIVDM,1,1,,A,15M2os@P00re>SPGI3@00?v00000,0*7F  nsta" nsta=)" "nsta=8"
check "the SART gets in over eight ships"       "$(run x175=0 "gps ais:!AIVDM,1,1,,A,15M2oq0P00re>SPGCSd00?v00000,0*43 ais:!AIVDM,1,1,,A,15M2oq@P00re>SPGD:h00?v00000,0*51 ais:!AIVDM,1,1,,A,15M2oqPP00re>SPGDil00?v00000,0*16 ais:!AIVDM,1,1,,A,15M2oqhP00re>SPGEHp00?v00000,0*12 ais:!AIVDM,1,1,,A,15M2or0P00re>SPGEwt00?v00000,0*72 ais:!AIVDM,1,1,,A,15M2or@P00re>SPGFW000?v00000,0*65 ais:!AIVDM,1,1,,A,15M2orPP00re>SPGG>400?v00000,0*19 ais:!AIVDM,1,1,,A,15M2orhP00re>SPGGm800?v00000,0*7E ais:!AIVDM,1,1,,A,15M2os0P00re>SPGHL<00?v00000,0*0D ais:!AIVDM,1,1,,A,15M2os@P00re>SPGI3@00?v00000,0*7F  ais:!AIVDM,1,1,,A,1>M;\`h>P00reQp\`GBt\`00?v00000,0*07 t:300 nsta alerts" 'nsta=\|alerts=' | tr '\n' ' ')" "nsta=8 alerts=1:AIS-SART ACTIVE "
[ $fails = 0 ] && echo "aisin_test: all passed" || { echo "aisin_test: $fails failed"; exit 1; }
