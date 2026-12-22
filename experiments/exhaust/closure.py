"""Recount for journal/exhaust_closure.md in learn.simulate: every escape the
one-element sweep printed is rebuilt from the original file with its own
reader and run again. An escape changes an answer or a final switch on some
declared case and keeps the exhaust on every one.

Usage: python3 -B -S experiments/exhaust/closure.py CELLS_DIR < escape lines
"""
import importlib.util
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
cells = Path(sys.argv[1])
sys.argv = [sys.argv[0], "none", str(cells)]
spec = importlib.util.spec_from_file_location("bounds", here / "bounds.py")
bounds = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bounds)
from fabric import Grid  # noqa: E402,F401
from learn import Program, Wire, simulate  # noqa: E402


def run(ticks, boards, bits, pulses, when, wires, tap, sites, start):
    base = [0] * ticks
    for t, s in pulses:
        if base[t] >> s & 1:
            raise ValueError("two pulses in one slot")
        base[t] |= 1 << s
    off_north, off_east, offset = set(), set(), 0
    for g in boards:
        for k in range(g.size):
            if k + g.width >= g.size:
                off_north.add(offset + k)
            if k % g.width == g.width - 1:
                off_east.add(offset + k)
        offset += g.size
    out = []
    for s in start:
        for value in range(1 << bits):
            events = list(base)
            for t, site, bit, present in when:
                if (value >> bit & 1) == present:
                    events[t] |= 1 << site
            trace = simulate(Program(tuple(boards), tuple(events), tuple(wires)).check(), s)
            exhaust, before = [], s
            for t, step in enumerate(trace):
                for i in range(sites):
                    if step.active >> i & 1 and i in (off_east if before >> i & 1 else off_north):
                        exhaust.append((t, i, before >> i & 1))
                before = step.bits
            out.append((tuple(trace[t].active >> site & 1 for t, site in tap), trace[-1].bits, tuple(exhaust)))
    return out


checked = agree = 0
for line in sys.stdin:
    _, name, kind, element, index, a, b, c, d, verdict = line.split()
    index, a, b, c, d = int(index), int(a), int(b), int(c), int(d)
    ticks, boards, bits, pulses, when, wires, tap, sites, start, _ = bounds.read((cells / name).read_bytes()[:-64])
    first = run(ticks, boards, bits, pulses, when, wires, tap, sites, start)
    pulses, when, wires = list(pulses), list(when), list(wires)
    if kind == "move-pulse" and element == "f":
        pulses[index] = (a, b)
    elif kind == "move-pulse":
        when[index] = (a, b) + tuple(when[index][2:])
    elif kind == "move-source":
        wires[index] = Wire(a, b, wires[index].later, wires[index].dest)
    elif kind == "move-delivery":
        wires[index] = Wire(wires[index].tick, wires[index].site, a, b)
    elif kind == "add-pulse":
        pulses.append((a, b))
    elif kind == "add-link":
        wires.append(Wire(a, b, c, d))
    elif kind == "delete":
        del {"f": pulses, "c": when, "l": wires}[element][index]
    try:
        second = run(ticks, boards, bits, pulses, when, wires, tap, sites, start)
    except ValueError as error:
        print("does not run:", line.strip(), error)
        checked += 1
        continue
    answer = any(x[0] != y[0] for x, y in zip(first, second))
    final = any(x[1] != y[1] for x, y in zip(first, second))
    exhaust = any(x[2] != y[2] for x, y in zip(first, second))
    mine = None if exhaust or not (answer or final) else ("answer" if answer else "final")
    checked += 1
    agree += mine == verdict
    print(line.strip(), "| recount:", mine, "| cases with a different final:", sum(x[1] != y[1] for x, y in zip(first, second)),
          "of", len(first))
print(f"{agree} of {checked} escapes recounted the same")
