#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# DMR+ in Tools > Reflectors (src/gw.inc), on the PC (needs build/sim): what a short private call goes to. "gwtx"
# prints the last destination sent, p for a private call. Rows on a DMR VFO: 0 DMR+ reflector, 1 Link status (5000),
# 2 Unlink (4000), 3 Gateway prefix, 4 Parrot. SIM_POKE: v0=1 DMR, d the DMR ID, x177 bits 4-7 DMRGateway's prefix (0 none; x[50] before 1.5).
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=1,f=1,d=3136001,$1" $sim "vfo:438500000 open:245 $2 gwtx" /tmp/dmrplus_test.rgb565 | grep -o '|[0-9]*p*|' | tr -d '\n'; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "link reflector 4370: a private call to 4370"  "$(run x177=0 'ok 4 3 7 0 ok')"  "|4370p|"
check "link status: 5000"                             "$(run x177=0 'down ok')"         "|5000p|"
check "unlink: 4000"                                  "$(run x177=0 'down down ok')"    "|4000p|"
check "prefix 9: 94370"                               "$(run x177=144 'ok 4 3 7 0 ok')"  "|94370p|"
check "prefix 9: status 95000"                        "$(run x177=144 'down ok')"         "|95000p|"
check "prefix 9: unlink 94000"                        "$(run x177=144 'down down ok')"    "|94000p|"
check "prefix 8: 84001"                               "$(run x177=128 'ok 4 0 0 1 ok')"  "|84001p|"
check "3999 is not a reflector: nothing sent"         "$(run x177=0 'ok 3 9 9 9 ok')"  "|0p|"
check "5000 is not a reflector: nothing sent"         "$(run x177=0 'ok 5 0 0 0 ok')"  "|0p|"
check "the prefix row: 9 to None, None to 1"      "$(SIM_FLASH=/nonexistent SIM_DUMP=x177 SIM_POKE='v0=1,f=1,d=3136001,x177=144' $sim 'vfo:438500000 open:245 down down down ok' /tmp/dmrplus_test.rgb565 | grep -o 'x177=[0-9]*')$(SIM_FLASH=/nonexistent SIM_DUMP=x177 SIM_POKE='v0=1,f=1,d=3136001' $sim 'vfo:438500000 open:245 down down down ok' /tmp/dmrplus_test.rgb565 | grep -o 'x177=[0-9]*')" "x177=0x177=16"
[ $fails = 0 ] && echo "dmrplus_test: all passed" || { echo "dmrplus_test: $fails failed"; exit 1; }
