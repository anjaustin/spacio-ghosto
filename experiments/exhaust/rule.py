"""Part 1 of journal/exhaust_clear.md: do the escapes obey the rule? For each
escape (one change or two) and each declared case in which a visit differs:
the first and last tick with a differing visit, whether the active sites are
equal on every later tick, and whether a site whose switch ends different is
visited later in either run.

Usage: python3 -B -S experiments/exhaust/rule.py CELLS_DIR < escape lines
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


def traces(ticks, boards, bits, pulses, when, wires, start):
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
            out.append(simulate(Program(tuple(boards), tuple(events), tuple(wires)).check(), s))
    return out


def apply(parts, change):
    kind, element, index, a, b, c, d = change
    pulses, when, wires = parts
    if kind == "delete":
        del {"f": pulses, "c": when, "l": wires}[element][index]
    elif kind == "move-pulse" and element == "f":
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


escapes = cases_differing = broken = 0
spans = Counter()
for line in sys.stdin:
    w = line.split()
    name = w[1]
    changes = [(w[k], w[k + 1]) + tuple(int(x) for x in w[k + 2:k + 7]) for k in range(2, len(w) - 1, 7)]
    ticks, boards, bits, pulses, when, wires, tap, sites, start, _ = bounds.read((cells / name).read_bytes()[:-64])
    first = traces(ticks, boards, bits, pulses, when, wires, start)
    parts = (list(pulses), list(when), list(wires))
    if len(changes) == 2 and changes[0][0] == "delete" and (changes[1][0] != "delete" or changes[1][2] > changes[0][2]):
        changes.reverse()
    for change in changes:
        apply(parts, change)
    second = traces(ticks, boards, bits, *parts, start)
    escapes += 1
    here_spans, here_broken = Counter(), 0
    for a, b in zip(first, second):
        differ = [t for t in range(ticks) if a[t].active != b[t].active]
        if not differ:
            if a[-1].bits != b[-1].bits:
                here_broken += 1  # a switch differs with no differing visit
            continue
        cases_differing += 1
        last = differ[-1]
        left = a[-1].bits ^ b[-1].bits
        later_equal = all(a[t].active == b[t].active for t in range(last + 1, ticks))
        read_again = any((a[t].active | b[t].active) & left for t in range(last + 1, ticks))
        here_spans[last - differ[0] + 1] += 1
        here_broken += (not later_equal) or read_again or last == ticks - 1
    spans.update(here_spans)
    broken += here_broken
    print(name, " ".join(w[2:-1]), "| ticks spanned by differing visits:", dict(sorted(here_spans.items())), "| cases that break the rule:", here_broken)
print("escapes", escapes, "| cases with a differing visit", cases_differing, "| ticks spanned:", dict(sorted(spans.items())),
      "| cases that break the rule", broken)
