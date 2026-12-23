"""Recount for journal/native_grid.md in learn.simulate: two pulses into a bare grid, as `grid dump` wrote
each case, sharing no code with that tool. Final state and the count at every exit must match. A case the
tool calls refused must be one the simulator will not run.

Usage: grid dump W H N | python3 -B -S experiments/native/grid.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, simulate  # noqa: E402

cases = same = refused = refused_same = 0
for line in sys.stdin:
    f = line.split()
    w, h, start, p, q, d = int(f[1]), int(f[2]), int(f[3], 16), int(f[4]), int(f[5]), int(f[6])
    kind, final, exits = f[7], int(f[8], 16), [int(x) for x in f[9:]]
    events = [0] * (d + w + h + 2)
    events[0] |= 1 << p
    events[d] |= 1 << q
    cases += 1
    try:
        trace = simulate(Program((Grid(w, h),), tuple(events), ()).check(), start)
    except Exception:
        refused += 1
        refused_same += kind == "refused"
        continue
    got, before = [0] * (w + h), start
    for step in trace:
        for s in range(w * h):
            if step.active >> s & 1:
                x, y = s % w, s // w
                if before >> s & 1:
                    got[w + y] += x + 1 == w
                else:
                    got[x] += y + 1 == h
        before = step.bits
    same += kind != "refused" and (before, got) == (final, exits)
print(f"recount {w}x{h} cases {cases} ran {cases - refused} same {same} would-not-run {refused} of-those-the-tool-refused {refused_same}")
