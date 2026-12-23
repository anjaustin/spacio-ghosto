"""Recount for journal/native_regulator.md in learn.simulate: programs as `regulator dump` wrote them, sharing no code
with that tool. The tool says beforehand whether the simulator will refuse to build the program, refuse a pulse,
end with a pulse still inside, or finish, and then with what switches and what sum over the whole trace.

Usage: regulator dump N MODE ... 2>/dev/null | python3 -B -S experiments/native/regulator.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

WORDS = {"overlapping or non-boundary drive": "unbuilt", "occupied injection": "refused", "undrained circuit": "pending"}
cases = same = 0
kinds = {"rest": 0, "pending": 0, "refused": 0, "unbuilt": 0}
for line in sys.stdin:
    f = line.split()
    ticks, start, kind, final, total = int(f[1]), int(f[2], 16), f[3], int(f[4], 16), int(f[5])
    grids = tuple(Grid(int(f[8 + 2 * g]), int(f[9 + 2 * g])) for g in range(int(f[7])))
    at = 8 + 2 * len(grids)  # the word D, then how many pulses are driven, then a tick and a site for each
    events = [0] * ticks
    for d in range(int(f[at + 1])):
        events[int(f[at + 2 + 2 * d])] |= 1 << int(f[at + 3 + 2 * d])
    at += 2 + 2 * int(f[at + 1])  # the word L, then how many links, then tick, source, landing tick and destination for each
    wires = tuple(Wire(*(int(x) for x in f[at + 2 + 4 * i:at + 6 + 4 * i])) for i in range(int(f[at + 1])))
    cases += 1
    kinds[kind] += 1
    try:
        trace = simulate(Program(grids, tuple(events), wires).check(), start)
    except ValueError as e:
        same += WORDS.get(str(e)) == kind
        continue
    got = sum((step.active * 1000003 + step.bits) * (t + 1) for t, step in enumerate(trace)) % (1 << 64)
    same += kind == "rest" and (trace[-1].bits, got) == (final, total)
print(f"recount cases {cases} rest {kinds['rest']} pending {kinds['pending']} refused {kinds['refused']} unbuilt {kinds['unbuilt']} same {same}")
