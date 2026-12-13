#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# Tools > CB: # switches AM / FM (src/extras.inc, saved.x[177] bits 1-2), on the PC (needs build/sim). "open:229" is
# CB radio, "setv:61,n" the CB band row (0 US AM, 1 CEPT FM, 4 UK FM), "cbmod" prints what the receiver was told:
# FM or AM, "+UK" when AM reaches the UK's 27/81 channels too (AM chosen by hand).
sim=${SIM:-build/sim}; fails=0
run() { SIM_FLASH=/nonexistent SIM_POKE="v0=0" $sim "$1 cbmod" /tmp/cbmod_test.rgb565 | grep -o 'cb=[A-Z+]*' | tail -1; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: got $2, want $3"; fails=$((fails+1)); fi; }
check "US band: AM as before"                 "$(run '')"                              "cb=AM"
check "CEPT FM band: FM as before"            "$(run 'setv:61,1')"                     "cb=FM"
check "# in CB radio: FM"                     "$(run 'open:229 #')"                    "cb=FM"
check "# again: AM, the UK channels too"      "$(run 'open:229 # #')"                  "cb=AM+UK"
check "CEPT FM band, #: AM"                   "$(run 'setv:61,1 open:229 #')"          "cb=AM+UK"
check "a new band: its own mode again"        "$(run 'open:229 # # setv:61,1')"        "cb=FM"
check "UK FM band, #: AM"                     "$(run 'setv:61,4 open:229 #')"          "cb=AM+UK"
[ $fails = 0 ] && echo "cbmod_test: all passed" || { echo "cbmod_test: $fails failed"; exit 1; }
