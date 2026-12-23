"""Recount for journal/native_reset.md in learn.simulate: programs of drives and links exactly as
"reset dump" wrote them, sharing no code with that tool. The tool says beforehand whether the
simulator will refuse a program, end with a pulse still inside, or finish, and with what state.

Usage: reset dump W H N | python3 -B -S experiments/native/reset.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

cases = same = 0
kinds = {"rest": 0, "pending": 0, "refused": 0}
w = h = 0
for line in sys.stdin:
    f = line.split()
    w, h, start, ticks, kind, final = int(f[1]), int(f[2]), int(f[3], 16), int(f[4]), f[5], int(f[6], 16)
    cut = f.index("L")
    events = [0] * ticks
    for d in f[8:cut]:
        t, p = d.split(":")
        events[int(t)] |= 1 << int(p)
    wires = tuple(Wire(*(int(x) for x in l.split(":"))) for l in f[cut + 1:])
    cases += 1
    kinds[kind] += 1
    try:
        trace = simulate(Program((Grid(w, h),), tuple(events), wires).check(), start)
    except ValueError as e:
        same += {"occupied injection": "refused", "undrained circuit": "pending"}.get(str(e)) == kind
        continue
    same += kind == "rest" and trace[-1].bits == final
print(f"recount {w}x{h} cases {cases} rest {kinds['rest']} pending {kinds['pending']} refused {kinds['refused']} same {same}")
