"""Check the four-key memory of journal/scaling.md in learn.simulate. Two
layout-2 memories (sites 0-8 and 9-17); the key is (r, w). Ticks 0-11:
rectangle 0 reads with w as input and rectangle 1 with r. Ticks 12-23: the
lesson or query, with every pulse entering through a link from an input
signal. Every key and both rectangles' states, for both programs.

Usage: python3 -B -S experiments/routing/verify_scale.py SCALE
"""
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


base, s0, s1 = c["layout"]
lv = c["links"]
lesson_links = [tuple(lv[1 + 4 * k: 5 + 4 * k]) for k in range(lv[0])]
record = (0, 1)
W_YES, W_NO, R_YES, R_NO = (0, 1), (4, 1), (0, D + 1), (4, D + 1)


def key_pulse(a, off):
    return (0 if a else 4, off + 1)  # the gate's input


def field(v):
    return base | (v & 1) << s0 | (v >> 1 & 1) << s1


def wires(kind):
    out = []
    for off, mine, other in ((0, R_NO, R_YES), (D, R_YES, R_NO)):
        if kind == "lesson":
            out += [Wire(*mine, OP + t, off + s) for t, s in pulses("shared")]
            out += [Wire(*other, OP + t, off + s) for t, s in pulses("lesson_complement")]
            out += [Wire(*W_NO, OP + t, off + s) for t, s in pulses("k0")]
            out += [Wire(*W_YES, OP + t, off + s) for t, s in pulses("k1")]
            out += [Wire(OP + t, off + i, OP + u, off + j) for t, i, u, j in lesson_links]
        else:
            out += [Wire(*mine, OP + t, off + s) for t, s in pulses("gate")]
            out += [Wire(*other, OP + t, off + s) for t, s in pulses("query_complement")]
            out += [Wire(*W_YES, OP + 0, off + 1), Wire(*W_NO, OP + 4, off + 1)]
    return tuple(out)


for kind in ("lesson", "query"):
    cases = good = clean = answered = 0
    ws = wires(kind)
    for r in (0, 1):
        for w in (0, 1):
            events = [0] * (2 * OP)
            for t, s in pulses("gate") + [key_pulse(w, 0)]:
                events[t] |= 1 << s
            for t, s in pulses("gate"):
                events[t] |= 1 << (D + s)
            t, s = key_pulse(r, D)
            events[t] |= 1 << s
            program = Program((Grid(3, 3), Grid(3, 3)), tuple(events), ws).check()
            for m0 in range(4):
                for m1 in range(4):
                    cases += 1
                    m = [m0, m1]
                    want = list(m)
                    if kind == "lesson":
                        want[r] = m[r] & ~(1 << w) | record[w] << w
                    try:
                        tr = simulate(program, field(m0) | field(m1) << D)
                    except ValueError:
                        continue
                    clean += ((tr[0].active >> 1 & 1) == w and (tr[4].active >> 1 & 1) == 1 - w and
                              (tr[0].active >> (D + 1) & 1) == r and (tr[4].active >> (D + 1) & 1) == 1 - r)
                    good += tr[-1].bits == field(want[0]) | field(want[1]) << D
                    if kind == "query":
                        got = (tr[OP + 6].active >> 8 & 1) | (tr[OP + 6].active >> (D + 8) & 1)
                        answered += got == (m[r] >> w & 1)
    extra = f"; answer right in {answered}/{cases}" if kind == "query" else ""
    print(f"{kind}: {2 * OP} ticks, {len(ws)} links: {good}/{cases} cases end in the contract's state; "
          f"input signals clean in {clean}/{cases}{extra}")
