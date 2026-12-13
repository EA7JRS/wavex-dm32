#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The firmware's deepest stack against the stack it has (needs a firmware build: make, for build/wavex-dm32.map).
# Each source compiled again with -fcallgraph-info=su into a temporary directory; tools/stack_depth.py adds it up.
set -e
d=$(mktemp -d)
SRC=$(make -pn 2>/dev/null | grep "^SRC *=" | head -1 | sed 's/^SRC *= *//')
FAST=$(make -pn 2>/dev/null | grep "^FAST *=" | head -1 | sed 's/^FAST *= *//')
CF="-DC2_SCRATCH_EXTERNAL -mcpu=ck803s -ffunction-sections -fdata-sections -ffreestanding -fno-builtin -std=gnu11 -w -Isrc -fcallgraph-info=su"
for f in $SRC; do
	case $f in *.S) continue;; esac
	echo "$FAST" | grep -qw "$f" && continue
	b=$(echo $f | tr '/' '_' | sed 's/\.c$//')
	csky-elf-gcc $CF -Os -c $f -o $d/$b.o -dumpbase $d/$b.c
done
for f in $FAST; do
	b=$(echo $f | tr '/' '_' | sed 's/\.c$//')
	csky-elf-gcc $CF -O2 -fno-tree-loop-distribute-patterns -c $f -o $d/$b.o -dumpbase $d/$b.c
done
python3 tools/stack_depth.py $d build/wavex-dm32.map; r=$?
rm -rf $d
exit $r
