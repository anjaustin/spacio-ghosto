"""Recount for journal/native_fewest.md in learn.simulate: programs exactly as the tool wrote them, sharing
no code with it. Each line is one program of grids, driven pulses and links, with what the tool says it
does: refused, a pulse still inside, or at rest with the final switches and the pulses at every site.

Usage: fewest dump K < designs | python3 -B -S experiments/native/fewest.py
       FEWEST_DUMP=K fewest links N MODE | python3 -B -S experiments/native/fewest.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

programs = same = ticks_run = 0
kinds = {"rest": 0, "refused": 0, "pending": 0, "unbuilt": 0}
for line in sys.stdin:
    f = line.split()
    if not f or f[0] != "prog":
        continue
    n = int(f[1])
    grids = tuple(Grid(int(f[2 + 2 * k]), int(f[3 + 2 * k])) for k in range(n))
    at = 2 + 2 * n
    ticks, start, kind, final = int(f[at]), int(f[at + 1], 16), f[at + 2], int(f[at + 3], 16)
    d, l, a = f.index("D"), f.index("L"), f.index("A")
    events = [0] * ticks
    for item in f[d + 1:l]:
        t, p = item.split(":")
        events[int(t)] |= 1 << int(p)
    links = tuple(Wire(*(int(x) for x in item.split(":"))) for item in f[l + 1:a])
    acts = [int(x) for x in f[a + 1:]]
    programs += 1
    kinds[kind] += 1
    ticks_run += ticks
    try:
        trace = simulate(Program(grids, tuple(events), links).check(), start)
    except ValueError as e:
        told = {"occupied injection": "refused", "undrained circuit": "pending", "overlapping or non-boundary drive": "unbuilt"}
        same += told.get(str(e)) == kind
        continue
    got = [sum(step.active >> s & 1 for step in trace) for s in range(len(acts))]
    same += kind == "rest" and trace[-1].bits == final and got == acts
print(f"recount programs {programs} rest {kinds['rest']} refused {kinds['refused']} pending {kinds['pending']} "
      f"unbuilt {kinds['unbuilt']} ticks {ticks_run} same {same}")
