"""Recount for journal/adder_sparse.md in learn.simulate: the adder as `adder dump-places` wrote it, rebuilt and
run case by case, sharing no code with that tool. For each case the site-ticks with a pulse in the simulator
must be exactly the places the tool's sparse run read a pulse at.

Usage: adder DIR dump-places W STRIDE all|N | python3 -B -S experiments/adder/adder_sparse.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

FIXED = 0xFFFF
boards, pulses, wires, outs, cases, places = [], [], [], [], [], set()
for line in sys.stdin:
    w = line.split()
    if w[0] == "whole":
        width, stride, ticks, sites = (int(x) for x in w[1:])
    elif w[0] == "place":
        places.add((int(w[1]), int(w[2])))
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
        read = set() if w[4] == "-" else {tuple(int(x) for x in p.split(".")) for p in w[4].split(",")}
        cases.append((int(w[1]), int(w[2]), int(w[3], 16), read))

mask = (1 << width) - 1
agree = sums = outside = 0
for value, answer, final, read in cases:
    events = [0] * ticks
    for t, s, b in pulses:
        if b == FIXED or value >> b & 1:
            events[t] |= 1 << s
    trace = simulate(Program(tuple(boards), tuple(events), tuple(wires)).check(), start)
    active = {(t, s) for t, step in enumerate(trace) for s in range(sites) if step.active >> s & 1}
    seen = sum((trace[t].active >> s & 1) << k for k, (t, s) in enumerate(outs))
    outside += len(active - places)
    agree += (seen, trace[-1].bits, active) == (answer, final, read)
    sums += seen == (value & mask) + (value >> width & mask) + (value >> 2 * width & 1)
print(f"recount width {width} stride {stride} places {len(places)} cases {len(cases)} same {agree} right-sum {sums} pulses-outside-places {outside}")
