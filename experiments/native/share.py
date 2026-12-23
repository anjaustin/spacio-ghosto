"""Recount for journal/native_share.md in learn.simulate: one pulse into a divider's column, as `share dump` wrote
each case, sharing no code with that tool. Each case is a program of fixed length with up to two wires, one link a tick.

Usage: share dump QLO QHI N | python3 -B -S experiments/native/share.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

cases = same = 0
for line in sys.stdin:
    f = line.split()
    h, start, entry, nw = int(f[1]), int(f[2], 16), int(f[3]), int(f[4])
    spec = [tuple(int(x) for x in f[5 + 3 * k:8 + 3 * k]) for k in range(nw)]
    rest = f[5 + 3 * nw:]
    ticks, final, exits = int(rest[0]), int(rest[1], 16), [int(x) for x in rest[2:]]
    events = [0] * ticks
    events[0] = 1 << entry
    wires = tuple(Wire(t, src, t + d, dest) for src, dest, d in spec for t in range(ticks - d))
    cases += 1
    trace = simulate(Program((Grid(1, h),), tuple(events), wires).check(), start)
    got, before = [0] * (h + 1), start
    for step in trace:
        for s in range(h):
            if step.active >> s & 1:
                if before >> s & 1:
                    got[1 + s] += 1
                else:
                    got[0] += s + 1 == h
        before = step.bits
    same += (before, got) == (final, exits)
print(f"recount cases {cases} same {same}")
