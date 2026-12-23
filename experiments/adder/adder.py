"""Recount for journal/adder.md in learn.simulate: the adder as `adder dump` wrote it,
rebuilt and run case by case, sharing no code with that tool.

Usage: adder DIR dump W STRIDE all|N | python3 -B -S experiments/adder/adder.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

FIXED = 0xFFFF
boards, pulses, wires, outs, cases = [], [], [], [], []
for line in sys.stdin:
    w = line.split()
    if w[0] == "whole":
        width, stride, ticks, sites = (int(x) for x in w[1:])
    elif w[0] == "grid":
        boards.append(Grid(int(w[1]), int(w[2])))
    elif w[0] == "pulse":
        pulses.append(tuple(int(x) for x in w[1:]))
    elif w[0] == "link":
        wires.append(Wire(*(int(x) for x in w[1:])))
    elif w[0] == "out":
        outs.append((int(w[1]), int(w[2])))
    elif w[0] == "start":
        start = int(w[1], 16)
    elif w[0] == "case":
        cases.append((int(w[1]), int(w[2]), int(w[3], 16), w[4]))

off_north, off_east, offset = set(), set(), 0
for g in boards:
    for k in range(g.size):
        if k + g.width >= g.size:
            off_north.add(offset + k)
        if k % g.width == g.width - 1:
            off_east.add(offset + k)
    offset += g.size
assert offset == sites

mask = (1 << width) - 1
agree = sums = 0
for value, answer, final, exits in cases:
    events = [0] * ticks
    for t, s, b in pulses:
        if b == FIXED or value >> b & 1:
            events[t] |= 1 << s
    trace = simulate(Program(tuple(boards), tuple(events), tuple(wires)).check(), start)
    exhaust, before = [], start
    for t, step in enumerate(trace):
        for i in range(sites):
            if step.active >> i & 1 and i in (off_east if before >> i & 1 else off_north):
                exhaust.append(f"{t}.{i}.{before >> i & 1}")
        before = step.bits
    seen = sum((trace[t].active >> s & 1) << k for k, (t, s) in enumerate(outs))
    agree += (seen, trace[-1].bits, ",".join(exhaust) or "-") == (answer, final, exits)
    sums += seen == (value & mask) + (value >> width & mask) + (value >> 2 * width & 1)
print(f"recount width {width} stride {stride} cases {len(cases)} same {agree} right-sum {sums}")
