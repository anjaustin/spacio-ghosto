"""The shared-line test of journal/stacking_line.md in learn.simulate. Two
layout-2 cells in one grid, 6x3 (east) or 3x6 (north), and in two separate
grids (control). Test A runs the query and lesson frames of the scaling
programs in cell 0 from all 16 states; test B counts what the builder refuses
when the same frames are placed in cell 1.

Usage: python3 -B -S experiments/stacking/line.py SCALE
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

TICKS = 24
c = {}
for line in open(sys.argv[1]):
    w = line.split()
    c[w[0]] = list(map(int, w[1:]))


def pulses(name):
    v = c[name]
    return [(v[1 + 2 * k], v[2 + 2 * k]) for k in range(v[0])]


base, s0, s1 = c["layout"]
lv = c["links"]
links = [tuple(lv[1 + 4 * k: 5 + 4 * k]) for k in range(lv[0])]
BOARDS = {"east": (Grid(6, 3),), "north": (Grid(3, 6),), "control": (Grid(3, 3), Grid(3, 3))}
EDGE = {"east": (0, 3, 6), "north": (0, 1, 2), "control": ()}
FRAMES = (("query", 0), ("query", 1), ("lesson", 0), ("lesson", 1))


def site(tiling, cell, local):
    if tiling == "east":
        return local // 3 * 6 + local % 3 + 3 * cell
    return local + 9 * cell


def field(tiling, m):
    out = 0
    for cell in (0, 1):
        v = base | (m[cell] & 1) << s0 | (m[cell] >> 1 & 1) << s1
        for local in range(9):
            out |= (v >> local & 1) << site(tiling, cell, local)
    return out


def frame(kind, a):
    if kind == "query":
        return pulses("gate") + [(0 if a else 4, 1)], []
    return pulses("shared") + pulses("k1" if a else "k0"), links


def build(tiling, cell, kind, a):
    ps, ls = frame(kind, a)
    events = [0] * TICKS
    for t, s in ps:
        events[t] |= 1 << site(tiling, cell, s)
    ws = tuple(Wire(t, site(tiling, cell, i), u, site(tiling, cell, j)) for t, i, u, j in ls)
    return Program(BOARDS[tiling], tuple(events), ws)


for tiling in ("east", "north", "control"):
    for kind, a in FRAMES:
        program = build(tiling, 0, kind, a).check()
        for m0 in range(4):
            for m1 in range(4):
                want0 = m0 if kind == "query" else (m0 & ~(1 << a) | a << a)
                try:
                    tr = simulate(program, field(tiling, (m0, m1)))
                except ValueError as e:
                    print(f"A {tiling} {kind} {a} {m0} {m1} error {e}")
                    continue
                end = tr[-1].bits
                entered = sum(s.active >> site(tiling, 1, x) & 1 for s in tr for x in EDGE[tiling])
                up = (2, 5, 8) if tiling == "east" else (6, 7, 8)
                crossed = 0 if tiling == "control" else sum(
                    (s.active >> site(tiling, 0, x) & 1) and ((s.bits ^ s.active) >> site(tiling, 0, x) & 1) == (tiling == "east")
                    for s in tr for x in up)
                last = max((t for t, s in enumerate(tr) if s.active), default=-1)
                cell0 = int(all((end >> site(tiling, 0, x) & 1) == (field(tiling, (want0, 0)) >> site(tiling, 0, x) & 1)
                                for x in range(9)))
                cell1 = int(all((end >> site(tiling, 1, x) & 1) == (field(tiling, (0, m1)) >> site(tiling, 1, x) & 1)
                                for x in range(9)))
                answer = "-" if kind == "lesson" else int((tr[6].active >> site(tiling, 0, 8) & 1) == (m0 >> a & 1))
                print(f"A {tiling} {kind} {a} {m0} {m1} {end:05x} {entered} {crossed} {last} {cell0} {answer} {cell1}")

for tiling in ("east", "north"):
    ports = {i for i in BOARDS[tiling][0].ports}
    for kind, a in FRAMES:
        ps, ls = frame(kind, a)
        dests = [s for _, s in ps] + [j for _, _, _, j in ls]
        refused = sum(site(tiling, 1, s) not in ports for s in dests)
        try:
            build(tiling, 1, kind, a).check()
            built = 1
        except ValueError:
            built = 0
        print(f"B {tiling} {kind} {a} {refused} {len(dests)} {built}")
