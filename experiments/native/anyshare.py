"""Recount for journal/native_anyshare.md in learn.simulate: one pulse into a divider or a distributor, as
`anyshare dump` and `anyshare dump-lists` wrote each case, sharing no code with that tool. Each case is a program of
several grids with every wire written as one link for each tick. The final switches and the pulses that leave
north and east from every site must match.

Usage: anyshare dump RULE QLO QHI N | python3 -B -S experiments/native/anyshare.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

cases = same = ticks_run = 0
for line in sys.stdin:
    f = line.split()[1:]
    n = int(f[0])
    shapes = [(int(f[1 + 2 * k]), int(f[2 + 2 * k])) for k in range(n)]
    at = 1 + 2 * n
    ticks, start, entry, nw = int(f[at]), int(f[at + 1], 16), int(f[at + 2]), int(f[at + 3])
    spec = [tuple(int(x) for x in f[at + 4 + 3 * k:at + 7 + 3 * k]) for k in range(nw)]
    at += 4 + 3 * nw
    final, want = int(f[at], 16), [int(x) for x in f[at + 1:]]
    # where each site sits in its own grid: on the top row it has a north exit, on the east column an east exit
    edge = []
    for w, h in shapes:
        edge += [(y + 1 == h, x + 1 == w) for y in range(h) for x in range(w)]
    events = [0] * ticks
    events[0] = 1 << entry
    links = tuple(Wire(t, src, t + d, dest) for src, dest, d in spec for t in range(ticks - d))
    cases += 1
    ticks_run += ticks
    try:
        trace = simulate(Program(tuple(Grid(w, h) for w, h in shapes), tuple(events), links).check(), start)
    except ValueError:
        continue
    got, before = [0] * (2 * len(edge)), start
    for step in trace:
        for s, (top, east) in enumerate(edge):
            if step.active >> s & 1:
                if before >> s & 1:
                    got[2 * s + 1] += east
                else:
                    got[2 * s] += top
        before = step.bits
    same += (before, got) == (final, want)
print(f"recount cases {cases} ticks {ticks_run} same {same}")
