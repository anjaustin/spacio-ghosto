"""Part 2 of journal/exhaust_open.md: for each escape and each declared case,
the visits (tick, site) the original makes and the changed cell does not, and
the reverse.

Usage: python3 -B -S experiments/exhaust/anatomy.py CELLS_DIR < out-one-escapes.txt
"""
import importlib.util
import sys
from collections import Counter
from pathlib import Path

here = Path(__file__).resolve().parent
cells = Path(sys.argv[1])
sys.argv = [sys.argv[0], "none", str(cells)]
spec = importlib.util.spec_from_file_location("bounds", here / "bounds.py")
bounds = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bounds)
from learn import Program, Wire, simulate  # noqa: E402


def visits(ticks, boards, bits, pulses, when, wires, sites, start):
    base = [0] * ticks
    for t, s in pulses:
        base[t] |= 1 << s
    out = []
    for s in start:
        for value in range(1 << bits):
            events = list(base)
            for t, site, bit, present in when:
                if (value >> bit & 1) == present:
                    events[t] |= 1 << site
            trace = simulate(Program(tuple(boards), tuple(events), tuple(wires)).check(), s)
            out.append(({(t, i) for t, step in enumerate(trace) for i in range(sites) if step.active >> i & 1},
                        trace[-1].bits))
    return out


worst = 0
for line in sys.stdin:
    _, name, kind, element, index, a, b, c, d, _ = line.split()
    index, a, b, c, d = int(index), int(a), int(b), int(c), int(d)
    ticks, boards, bits, pulses, when, wires, tap, sites, start, _ = bounds.read((cells / name).read_bytes()[:-64])
    first = visits(ticks, boards, bits, pulses, when, wires, sites, start)
    pulses, when, wires = list(pulses), list(when), list(wires)
    was = None
    if kind == "move-pulse":
        was = tuple(when[index][:2])
        when[index] = (a, b) + tuple(when[index][2:])
    elif kind == "move-delivery":
        was = (wires[index].later, wires[index].dest)
        wires[index] = Wire(wires[index].tick, wires[index].site, a, b)
    elif kind == "add-link":
        wires.append(Wire(a, b, c, d))
    second = visits(ticks, boards, bits, pulses, when, wires, sites, start)
    shapes = Counter()
    example = None
    for (v0, f0), (v1, f1) in zip(first, second):
        lost, gained = sorted(v0 - v1), sorted(v1 - v0)
        shapes[len(lost), len(gained), bin(f0 ^ f1).count("1")] += 1
        worst = max(worst, len(lost) + len(gained))
        if (lost or gained) and example is None:
            example = (lost, gained)
    print(name, kind, element, index, "from", was, "to", (a, b) if kind != "add-link" else (a, b, c, d),
          "| cases by (visits lost, visits gained, final switches changed):",
          ", ".join(f"{k}: {n}" for k, n in sorted(shapes.items())), "| first differing case: lost", example[0], "gained", example[1])
print("most visits that differ in any case of any escape:", worst)
