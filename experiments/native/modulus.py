"""Recount for journal/native_modulus.md in learn.simulate: programs of counters built by rule, as
`modulus dump` wrote them, sharing no code with that tool. Each is one stretch of a count, from rest to rest,
with every wire written as one link for each tick. The final switches and the number of pulses at every
site must match.

Usage: modulus dump LO HI K | python3 -B -S experiments/native/modulus.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

programs = same = single = ticks_run = 0
for line in sys.stdin:
    f = line.split()[1:]
    n = int(f[0])
    grids = tuple(Grid(int(f[1 + 2 * k]), int(f[2 + 2 * k])) for k in range(n))
    at = 1 + 2 * n
    ticks, start, entry, nd = int(f[at]), int(f[at + 1], 16), int(f[at + 2]), int(f[at + 3])
    drives = [int(x) for x in f[at + 4:at + 4 + nd]]
    at += 4 + nd
    nw = int(f[at])
    wires = [tuple(int(x) for x in f[at + 1 + 3 * k:at + 4 + 3 * k]) for k in range(nw)]
    at += 1 + 3 * nw
    final, acts = int(f[at], 16), [int(x) for x in f[at + 1:]]
    events = [0] * ticks
    for t in drives:
        events[t] |= 1 << entry
    links = tuple(Wire(t, src, t + d, dest) for src, dest, d in wires for t in range(ticks - d))
    programs += 1
    single += n == 1
    ticks_run += ticks
    try:
        trace = simulate(Program(grids, tuple(events), links).check(), start)
    except ValueError:
        continue
    got = [sum(step.active >> s & 1 for step in trace) for s in range(len(acts))]
    same += trace[-1].bits == final and got == acts
print(f"recount programs {programs} single {single} chained {programs - single} ticks {ticks_run} same {same}")
