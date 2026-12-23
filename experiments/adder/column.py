"""Recount for journal/three_adders.md in learn.simulate: the column as `three column-dump` wrote it, rebuilt and
run case by case, sharing no code with that tool. Sum, final switches and every exit must match.

Usage: three DIR column-dump W all|N | python3 -B -S experiments/adder/column.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, simulate  # noqa: E402

boards, pulses, cases = [], [], []
for line in sys.stdin:
    w = line.split()
    if w[0] == "whole":
        width, ticks, sites = (int(x) for x in w[1:])
    elif w[0] == "grid":
        boards.append(Grid(int(w[1]), int(w[2])))
    elif w[0] == "pulse":
        pulses.append(tuple(int(x) for x in w[1:]))
    elif w[0] == "case":
        cases.append((int(w[1]), int(w[2]), int(w[3], 16), int(w[4], 16), w[5]))

g = boards[0]
assert len(boards) == 1 and g.size == sites
off_north = {k for k in range(g.size) if k + g.width >= g.size}
off_east = {k for k in range(g.size) if k % g.width == g.width - 1}
mask = (1 << width) - 1
agree = sums = 0
for value, answer, start, final, exits in cases:
    events = [0] * ticks
    for t, s, b in pulses:
        if value >> b & 1:
            events[t] |= 1 << s
    assert start == (~value & mask) | 1 << width
    trace = simulate(Program(tuple(boards), tuple(events), ()).check(), start)
    exhaust, before = [], start
    for t, step in enumerate(trace):
        for i in range(sites):
            if step.active >> i & 1 and i in (off_east if before >> i & 1 else off_north):
                exhaust.append(f"{t}.{i}.{before >> i & 1}")
        before = step.bits
    seen = ~trace[-1].bits & ((1 << (width + 1)) - 1)
    agree += (seen, trace[-1].bits, ",".join(exhaust) or "-") == (answer, final, exits)
    sums += seen == (value & mask) + (value >> width & mask) + (value >> 2 * width & 1)
print(f"recount column width {width} cases {len(cases)} same {agree} right-sum {sums}")
