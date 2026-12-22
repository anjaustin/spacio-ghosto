"""Check the routed composite of journal/routing.md in learn.simulate: router
(sites 0-8), memory (9-17) and, if present, the inverter (18 and 19) in one
program. Every input, router state and memory state, and both values of the
inverter's upper site.

Usage: python3 -B -S experiments/routing/verify.py COMPOSITE

A composite with "target 0" and "source input" teaches the router itself:
the input's own pulse picks the lesson (journal/closed_loop.md).
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

KEY = {0: (4, 1), 1: (0, 1)}  # the gate's input: the pulse at site 1, on tick 4 for 0 and tick 0 for 1
D, X, Y = 9, 18, 19
c = {}
for line in open(sys.argv[1]):
    w = line.split()
    c[w[0]] = w[1] if w[0] in ("route", "source") else list(map(int, w[1:]))


def pulses(name):
    v = c[name]
    return [(v[1 + 2 * k], v[2 + 2 * k]) for k in range(v[0])]


base, s0, s1 = c["layout"]
route, delta = c["route"], c["offset"][0]
yes, no = tuple(c["yes"]), tuple(c["no"])
inv = c["inverter"][0] if "inverter" in c else None
target = c["target"][0] * D if "target" in c else D  # offset of the rectangle the lesson runs in
by_input = c.get("source") == "input"
lv = c["links"]
lesson_links = [tuple(lv[1 + 4 * k: 5 + 4 * k]) for k in range(lv[0])]
ticks = max(12, delta + 12, inv + 5 if inv is not None else 0)
record = (0, 1)


def field(v):
    return base | (v & 1) << s0 | (v >> 1 & 1) << s1


cases = good = answered = inverted = 0
for a in (0, 1):
    events = [0] * ticks
    for t, s in pulses("router") + [KEY[a]]:
        events[t] |= 1 << s
    for t, s in pulses("base"):
        events[delta + t] |= 1 << (target + s)
    wires = [Wire(delta + t, target + i, delta + u, target + j) for t, i, u, j in lesson_links]
    wires += [Wire(*yes, delta + t, target + s) for t, s in pulses("routed_yes")]
    wires += [Wire(*no, delta + t, target + s) for t, s in pulses("routed_no")]
    boards = (Grid(3, 3), Grid(3, 3), Grid(1, 2))  # the inverter is idle when unused, and must return
    if inv is not None:
        events[inv + 1] |= 1 << X
        events[inv + 3] |= 1 << X
        wires += [Wire(*yes, inv, X), Wire(*yes, inv + 2, X), Wire(inv + 2, Y, inv + 4, Y)]
    program = Program(boards, tuple(events), tuple(wires)).check()
    for uv in range(4):
        for dv in range(4):
            for y in (0, 1):
                cases += 1
                ans = a if by_input else uv >> a & 1
                key = ans if route == "i" else 1 - ans
                if target == D:
                    uw, dw = uv, dv & ~(1 << key) | record[key] << key
                else:
                    uw, dw = uv & ~(1 << key) | record[key] << key, dv
                rest = y << Y
                try:
                    tr = simulate(program, field(uv) | field(dv) << D | rest)
                except ValueError:
                    continue
                answered += (tr[yes[0]].active >> yes[1] & 1) == ans
                inverted += (tr[no[0]].active >> no[1] & 1) == 1 - ans
                good += tr[-1].bits == field(uw) | field(dw) << D | rest
print(f"{'router lesson by input' if by_input else 'routed lesson by answer'}, "
      f"route ({route}), offset {delta}, {ticks} ticks, {len(pulses('routed_yes')) + len(pulses('routed_no'))} routing links, "
      f"{len(lesson_links)} lesson links{', inverter with 3 links' if inv is not None else ''}: "
      f"{good}/{cases} cases end in the contract's state; yes signal right in {answered}/{cases}, "
      f"no signal right in {inverted}/{cases}")
