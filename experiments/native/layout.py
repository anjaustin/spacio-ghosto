"""Recount for journal/native_layout.md in learn.simulate: the programs the layout tool wrote, as `layout dump`
gave them, sharing no code with that tool. The tool says beforehand whether the simulator will refuse to
build the program, refuse it when run, end with a pulse inside, or finish, and with what switches and exits.

Usage: layout dump FIRST COUNT | python3 -B -S experiments/native/layout.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

cases = same = 0
kinds = {"rest": 0, "refused": 0, "pending": 0, "unbuilt": 0}
for line in sys.stdin:
    f = line.split()
    ticks, n = int(f[3]), int(f[4])
    at = 5
    shapes, start, base = [], 0, 0
    for _ in range(n):
        w, h, bits = int(f[at]), int(f[at + 1]), int(f[at + 2], 16)
        shapes.append((w, h, base))
        start |= bits << base
        base += w * h
        at += 3
    events = [0] * ticks
    drives = int(f[at]); at += 1
    clash = False
    for _ in range(drives):
        t, s = int(f[at]), int(f[at + 1]); at += 2
        clash |= bool(events[t] >> s & 1)
        events[t] |= 1 << s
    links = int(f[at]); at += 1
    wires = []
    for _ in range(links):
        wires.append(Wire(*(int(x) for x in f[at:at + 4]))); at += 4
    kind = f[at]; at += 1
    cases += 1
    kinds[kind] += 1
    if clash:
        same += kind == "unbuilt"
        continue
    try:
        program = Program(tuple(Grid(w, h) for w, h, _ in shapes), tuple(events), tuple(wires)).check()
    except ValueError:
        same += kind == "unbuilt"
        continue
    try:
        trace = simulate(program, start)
    except ValueError as e:
        same += {"occupied injection": "refused", "undrained circuit": "pending"}.get(str(e)) == kind
        continue
    got, before, want = [], start, []
    for w, h, b in shapes:
        want.append(int(f[at], 16)); at += 1
        want.extend(int(x) for x in f[at:at + w + h]); at += w + h
    exits = {b: [0] * (w + h) for w, h, b in shapes}
    for step in trace:
        for w, h, b in shapes:
            for s in range(w * h):
                if step.active >> (b + s) & 1:
                    x, y = s % w, s // w
                    if before >> (b + s) & 1:
                        exits[b][w + y] += x + 1 == w
                    else:
                        exits[b][x] += y + 1 == h
        before = step.bits
    for w, h, b in shapes:
        got.append(before >> b & ((1 << (w * h)) - 1))
        got.extend(exits[b])
    same += kind == "rest" and got == want
print(f"recount cases {cases} rest {kinds['rest']} refused {kinds['refused']} pending {kinds['pending']} unbuilt {kinds['unbuilt']} same {same}")
