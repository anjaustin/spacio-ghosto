"""Witness for journal/medium_lane.md: runs each chosen candidate of
experiments/stacking/lane.c from all 16 states in learn.simulate and prints
every tick's activity and the final field.

Usage: python3 -B -S experiments/stacking/lane_run.py PROGRAMS
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

TICKS, BASE, WORD = 24, 240, (3, 1)


def cell(m):
    return BASE | (m & 1) << WORD[0] | (m >> 1 & 1) << WORD[1]


for line in open(sys.argv[1]):
    w = line.split()
    name, (lanes, lb, n) = w[0], map(int, w[1:4])
    v = list(map(int, w[4:]))
    events = [0] * TICKS
    for k in range(n):
        events[v[2 * k]] |= 1 << v[2 * k + 1]
    rest = v[2 * n:]
    wires = tuple(Wire(*rest[1 + 4 * k: 5 + 4 * k]) for k in range(rest[0]))
    program = Program((Grid(3, 6 + lanes),), tuple(events), wires).check()
    for m0 in range(4):
        for m1 in range(4):
            try:
                tr = simulate(program, cell(m0) | lb << 9 | cell(m1) << (9 + 3 * lanes))
            except ValueError as e:
                print(f"{name} {m0} {m1} error")
                continue
            print(f"{name} {m0} {m1} {tr[-1].bits:06x} " + " ".join(f"{s.active:x}" for s in tr))
