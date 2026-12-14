#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# DMR networks in Tools > Reflectors (src/gw.inc), as G4KLX's DMRGateway takes them, on the PC (needs build/sim): what a
# short private call goes to. "gwtx" prints the last destination sent, p for a private call. Rows on a DMR VFO:
# 0 Unlink TGs (4000), 1 TG status (5000), 2 Parrot, 3 DMR+ reflector, 4 DMR+ status, 5 DMR+ unlink, 6 Gateway prefix,
# 7 XLX reflector, 8 XLX module, 9 XLX status, 10 XLX unlink. SIM_POKE: v0=1 DMR, d the DMR ID, x177 bits 4-7
# DMRGateway's prefix for DMR+ (0 none). XLX: DMRGateway.ini's Base=64000 (Base+4000+nnn links XLXnnn, Base+1..26 the
# module A..Z, Base unlinks, Base+1000 the status).
sim=${SIM:-build/sim}; fails=0
dn() { i=0; s=""; while [ $i -lt $1 ]; do s="$s down"; i=$((i+1)); done; echo "$s"; }
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=1,f=1,d=3136001,$1" $sim "vfo:438500000 open:245 $2 gwtx" /tmp/dmrplus_test.rgb565 | grep -o '|[0-9]*p*|' | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "unlink the talk groups: plain 4000 (BrandMeister, TGIF)" "$(run x177=144 'ok')"                     "|4000p|"
check "talk group status: plain 5000"                  "$(run x177=144 "$(dn 1) ok")"           "|5000p|"
check "DMR+ reflector 4370: a private call to 4370"     "$(run x177=0 "$(dn 3) ok 4 3 7 0 ok")"  "|4370p|"
check "DMR+ status: 5000"                               "$(run x177=0 "$(dn 4) ok")"             "|5000p|"
check "DMR+ unlink: 4000"                               "$(run x177=0 "$(dn 5) ok")"             "|4000p|"
check "prefix 9: 94370"                                 "$(run x177=144 "$(dn 3) ok 4 3 7 0 ok")" "|94370p|"
check "prefix 9: DMR+ status 95000"                     "$(run x177=144 "$(dn 4) ok")"           "|95000p|"
check "prefix 9: DMR+ unlink 94000"                     "$(run x177=144 "$(dn 5) ok")"           "|94000p|"
check "prefix 8: 84001"                                 "$(run x177=128 "$(dn 3) ok 4 0 0 1 ok")" "|84001p|"
check "3999 is not a DMR+ reflector: nothing sent"     "$(run x177=0 "$(dn 3) ok 3 9 9 9 ok")"  "|0p|"
check "5000 is not a DMR+ reflector: nothing sent"     "$(run x177=0 "$(dn 3) ok 5 0 0 0 ok")"  "|0p|"
check "XLX950: 64000 + 4000 + 950 = 68950"              "$(run x177=0 "$(dn 7) ok 9 5 0 ok")"    "|68950p|"
check "XLX module B: 64002"                             "$(run x177=0 "$(dn 8) ok 2 2 ok")"      "|64002p|"
check "XLX module Z: 64026"                             "$(run x177=0 "$(dn 8) ok 9 9 9 9 ok")"  "|64026p|"
check "XLX status: 65000"                               "$(run x177=0 "$(dn 9) ok")"             "|65000p|"
check "XLX unlink: 64000"                               "$(run x177=0 "$(dn 10) ok")"            "|64000p|"
check "XLX: the DMR+ prefix does not apply"             "$(run x177=144 "$(dn 7) ok 9 5 0 ok")"  "|68950p|"
check "the prefix row: 9 to None, None to 1"      "$(SIM_FLASH=/nonexistent SIM_DUMP=x177 SIM_POKE='v0=1,f=1,d=3136001,x177=144' $sim "vfo:438500000 open:245 $(dn 6) ok" /tmp/dmrplus_test.rgb565 | grep -o 'x177=[0-9]*')$(SIM_FLASH=/nonexistent SIM_DUMP=x177 SIM_POKE='v0=1,f=1,d=3136001' $sim "vfo:438500000 open:245 $(dn 6) ok" /tmp/dmrplus_test.rgb565 | grep -o 'x177=[0-9]*')" "x177=0x177=16"
[ $fails = 0 ] && echo "dmrplus_test: all passed" || { echo "dmrplus_test: $fails failed"; exit 1; }
