"""Witness for journal/logic_basis.md: runs each gate of basis-gates.txt in
all four cases of (a, b) in learn.simulate, with the copies driven directly,
and prints every tick's activity, the final bits and whether the output site
and tick equals the function.

Usage: python3 -B -S experiments/basis/gates.py GATES
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

TICKS = 12
for line in open(sys.argv[1]):
    name, rest = line.split("|")
    v = list(map(int, rest.split()))
    w, h, bits = v[:3]
    p, kinds = 3, []
    for _ in range(3):
        n = v[p]
        kinds.append([(v[p + 1 + 2 * k], v[p + 2 + 2 * k]) for k in range(n)])
        p += 1 + 2 * n
    wires = (Wire(*v[p + 1: p + 5]),) if v[p] else ()
    p += 1 + 4 * v[p]
    ot, os_, f = v[p: p + 3]
    for case in range(4):
        a, b = case & 1, case >> 1
        events = [0] * TICKS
        for t, s in kinds[0] + (kinds[1] if a else []) + (kinds[2] if b else []):
            events[t] |= 1 << s
        try:
            tr = simulate(Program((Grid(w, h),), tuple(events), wires).check(), bits)
        except ValueError:
            print(f"{name} {a} {b} error")
            continue
        right = int((tr[ot].active >> os_ & 1) == (f >> case & 1) and tr[-1].bits == bits)
        print(f"{name} {a} {b} {tr[-1].bits:x} {right} " + " ".join(f"{s.active:x}" for s in tr))
