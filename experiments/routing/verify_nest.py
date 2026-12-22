"""Check the nested query of journal/nesting.md in learn.simulate: 2^k
layout-2 cells, cell c at sites 9c to 9c+8. Ticks 0-11: cell 0 reads with w as
input and cell 1+b with address bit b. Ticks 12-23: every pulse enters through
a link from an input signal. Every key from every state (k = 2), or CASES
cases drawn by a fixed generator.

Usage: python3 -B -S experiments/routing/verify_nest.py NEST [CASES]
"""
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

D, OP = 9, 12
c = {}
for line in open(sys.argv[1]):
    w = line.split()
    c[w[0]] = list(map(int, w[1:]))


def pulses(name):
    v = c[name]
    return [(v[1 + 2 * k], v[2 + 2 * k]) for k in range(v[0])]


K = c["bits"][0]
CELLS = 1 << K
base, s0, s1 = c["layout"]


def field(m):
    return sum((base | (v & 1) << s0 | (v >> 1 & 1) << s1) << D * i for i, v in enumerate(m))


def signal(cell, yes):
    return (0 if yes else 4, D * cell + 1)


wires = []
for cell in range(CELLS):
    off = D * cell
    for b in range(K):
        mine = cell >> b & 1
        wires += [Wire(*signal(1 + b, mine), OP + t, off + s) for t, s in pulses(f"query_x{b}")]
        wires += [Wire(*signal(1 + b, 1 - mine), OP + t, off + s) for t, s in pulses(f"query_y{b}")]
    wires += [Wire(*signal(0, 1), OP + 0, off + 1), Wire(*signal(0, 0), OP + 4, off + 1)]
wires = tuple(wires)

every = [(key, state) for key in range(2 * CELLS) for state in range(4 ** CELLS)]
if len(sys.argv) > 2:
    every = random.Random(20261222).sample(every, int(sys.argv[2]))
good = clean = answered = 0
programs = {}
for key, state in every:
    w, r = key & 1, key >> 1
    if key not in programs:
        events = [0] * (2 * OP)
        inputs = [w] + [r >> b & 1 for b in range(K)]
        for cell, a in enumerate(inputs):
            for t, s in pulses("gate") + [signal(0, a)]:
                events[t] |= 1 << (D * cell + s)
        programs[key] = Program((Grid(3, 3),) * CELLS, tuple(events), wires).check(), inputs
    program, inputs = programs[key]
    m = [state >> 2 * i & 3 for i in range(CELLS)]
    try:
        tr = simulate(program, field(m))
    except ValueError:
        continue
    clean += all((tr[0].active >> (D * cell + 1) & 1) == a and (tr[4].active >> (D * cell + 1) & 1) == 1 - a
                 for cell, a in enumerate(inputs))
    good += tr[-1].bits == field(m)
    answered += any(tr[OP + 6].active >> (D * cell + 8) & 1 for cell in range(CELLS)) == bool(m[r] >> w & 1)
n = len(every)
print(f"query, {K} address bits: {2 * OP} ticks, {len(wires)} links: {good}/{n} cases return every cell; "
      f"answer right in {answered}/{n}; input signals clean in {clean}/{n}")
