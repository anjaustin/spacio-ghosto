"""Recount for journal/native_rect.md in learn.simulate: programs as rect bare-dump and rect dump wrote them, sharing no code
with that tool. Each is one stretch of pulses into a grid, bare or with wires, from rest to rest, with every wire written as one
link for each tick. The final switches and the number of pulses at every site must match.

Usage: rect bare-dump W H K | python3 -B -S experiments/native/rect.py
       rect dump K < designs | python3 -B -S experiments/native/rect.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

programs = same = wired = ticks_run = 0
for line in sys.stdin:
    f = line.split()[1:]
    w, h, ticks, start, nd = int(f[0]), int(f[1]), int(f[2]), int(f[3], 16), int(f[4])
    drives = [(int(f[5 + 2 * k]), int(f[6 + 2 * k])) for k in range(nd)]
    at = 5 + 2 * nd
    nw = int(f[at])
    wires = [tuple(int(x) for x in f[at + 1 + 3 * k:at + 4 + 3 * k]) for k in range(nw)]
    at += 1 + 3 * nw
    final, acts = int(f[at], 16), [int(x) for x in f[at + 1:]]
    events = [0] * ticks
    for t, site in drives:
        events[t] |= 1 << site
    links = tuple(Wire(t, src, t + d, dest) for src, dest, d in wires for t in range(ticks - d))
    programs += 1
    wired += nw > 0
    ticks_run += ticks
    try:
        trace = simulate(Program((Grid(w, h),), tuple(events), links).check(), start)
    except ValueError:
        continue
    got = [sum(step.active >> s & 1 for step in trace) for s in range(len(acts))]
    same += trace[-1].bits == final and got == acts
print(f"recount programs {programs} bare {programs - wired} wired {wired} ticks {ticks_run} same {same}")
