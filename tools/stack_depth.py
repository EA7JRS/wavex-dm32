#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The deepest stack the firmware can use, from GCC's call graphs (-fcallgraph-info=su: each function's own frame and
# what it calls), against the free stack (from __noinit_end in the map to __stack_top). Calls through pointers (the
# fsk4 frame callbacks, the screens' draw functions) are not in the graphs: their callers' depth is a floor, not a
# ceiling. Run by tools/stack_depth.sh, which builds the graphs:  python3 tools/stack_depth.py <dir of .ci> <map>
import glob, re, sys
d, mapf = sys.argv[1], sys.argv[2]
size, edges = {}, {}
for f in glob.glob(d + '/*.ci'):
    for line in open(f, errors='ignore'):
        m = re.match(r'node: \{ title: "([^"]+)" label: "[^\\]+\\n[^\\]*\\n(\d+) bytes', line)
        if m: size[m.group(1)] = int(m.group(2)); continue
        m = re.match(r'node: \{ title: "([^"]+)"', line)
        if m: size.setdefault(m.group(1), 0); continue
        m = re.match(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)"', line)
        if m: edges.setdefault(m.group(1), set()).add(m.group(2))
sys.setrecursionlimit(20000)
memo = {}
def depth(n, path=()):
    if n in memo: return memo[n]
    if n in path: return (0, [])
    best = (0, [])
    for t in edges.get(n, ()):
        r = depth(t, path + (n,))
        if r[0] > best[0]: best = r
    memo[n] = (size.get(n, 0) + best[0], [n] + best[1])
    return memo[n]
names = {k.split(':')[-1]: k for k in size}
src = open('src/irq.S').read() + ''.join(open(f).read() for f in glob.glob('src/*.c') + glob.glob('src/*.inc'))
isrs = sorted(set(re.findall(r'irq_set\(\w+,\s*(\w+)\)', src)))
main, mp = depth('main')
isr = max((depth(names.get(r, r)) for r in isrs), key=lambda x: x[0])
mp_s = ' > '.join(f"{x.split(':')[-1]}({size.get(x, 0)})" for x in mp)
print(f"main: {main} bytes: {mp_s}")
print(f"deepest interrupt: {isr[0]} bytes ({isr[1][0].split(':')[-1]}), and its entry saves 68")
txt = open(mapf).read()
end = int(re.search(r'0x([0-9a-f]+)\s+__noinit_end = \.', txt).group(1), 16)
top = int(re.search(r'__stack_top = 0x([0-9a-fA-F]+)', open('src/link.ld').read()).group(1), 16)
need, free = main + isr[0] + 68, top - end
print(f"needed: {need}  free: {free}  margin: {free - need}")
sys.exit(1 if need > free else 0)
