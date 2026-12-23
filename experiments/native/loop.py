"""Recount for journal/native_loop.md in learn.simulate: a grid with one wire, as `loop dump` wrote each
case, sharing no code with that tool. Each case is a program of fixed length. The tool says beforehand
whether the simulator will refuse it, end with a pulse still inside, or finish, and with what state and exits.

Usage: loop dump W H N | python3 -B -S experiments/native/loop.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

cases = same = 0
kinds = {"rest": 0, "pending": 0, "refused": 0}
for line in sys.stdin:
    f = line.split()
    w, h, start = int(f[1]), int(f[2]), int(f[3], 16)
    p, count, spacing, src, dest, d, ticks = (int(x) for x in f[4:11])
    kind, final, exits = f[11], int(f[12], 16), [int(x) for x in f[13:]]
    events = [0] * ticks
    for k in range(count):
        events[k * spacing] |= 1 << p
    wires = tuple(Wire(t, src, t + d, dest) for t in range(ticks - d))
    cases += 1
    kinds[kind] += 1
    try:
        trace = simulate(Program((Grid(w, h),), tuple(events), wires).check(), start)
    except ValueError as e:
        same += {"occupied injection": "refused", "undrained circuit": "pending"}.get(str(e)) == kind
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
    same += kind == "rest" and (before, got) == (final, exits)
print(f"recount {w}x{h} cases {cases} rest {kinds['rest']} pending {kinds['pending']} refused {kinds['refused']} same {same}")
