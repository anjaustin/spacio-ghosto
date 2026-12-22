"""Part 1 of journal/exhaust.md in learn.simulate, with its own reader and
its own geometry: the same line of counts per file as "cell exits".

Usage: python3 -B -S experiments/exhaust/exits.py FILE...
"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

for path in sys.argv[1:]:
    body = Path(path).read_bytes()[:-64]
    ticks, grids, bits, fixed, conds, links, records, holds, taps, starts = struct.unpack_from("<H8BH", body, 4)
    at = 16
    boards = [Grid(body[at + 2 * k], body[at + 2 * k + 1]) for k in range(grids)]
    at += 2 * grids
    base = [0] * ticks
    for k in range(fixed):
        t, s = struct.unpack_from("<HH", body, at + 4 * k)
        base[t] |= 1 << s
    at += 4 * fixed
    when = [struct.unpack_from("<HHBB", body, at + 6 * k) for k in range(conds)]
    at += 6 * conds
    wires = tuple(Wire(*struct.unpack_from("<HHHH", body, at + 8 * k)) for k in range(links))
    at += 8 * links
    tap = [struct.unpack_from("<HH", body, at + 4 * k) for k in range(taps)]
    at += 4 * taps
    sites = sum(g.size for g in boards)
    width = (sites + 7) // 8
    start = [int.from_bytes(body[at + width * k:at + width * (k + 1)], "little") for k in range(starts)]
    # which sites lose a pulse northward, and which eastward
    off_north, off_east, offset = set(), set(), 0
    for g in boards:
        for y in range(g.height):
            for x in range(g.width):
                if y == g.height - 1:
                    off_north.add(offset + y * g.width + x)
                if x == g.width - 1:
                    off_east.add(offset + y * g.width + x)
        offset += g.size
    seen = {}
    for s in range(starts):
        for value in range(1 << bits):
            events = list(base)
            for t, site, bit, present in when:
                if (value >> bit & 1) == present:
                    events[t] |= 1 << site
            trace = simulate(Program(tuple(boards), tuple(events), wires).check(), start[s])
            exhaust, before = [], start[s]
            for t, step in enumerate(trace):
                for i in range(sites):
                    if step.active >> i & 1:
                        b = before >> i & 1
                        if i in (off_east if b else off_north):
                            exhaust.append((t, i, b))
                before = step.bits
            answer = tuple(trace[t].active >> site & 1 for t, site in tap)
            seen[s, value] = (tuple(exhaust), answer, trace[-1].bits)
    cases = len(seen)
    classes = {}
    for (s, value), (exhaust, answer, final) in seen.items():
        classes.setdefault(exhaust, []).append((answer, final))
    apart = sum(len({seen[s, v][0] for v in range(1 << bits)}) == 1 << bits for s in range(starts))
    over_starts = [len({seen[s, v][0] for s in range(starts)}) for v in range(1 << bits)]
    mixed_tap = sum(len({a for a, _ in c}) > 1 for c in classes.values())
    mixed_final = sum(len({f for _, f in c}) > 1 for c in classes.values())
    counts = [len(e) for e, _, _ in seen.values()]
    print(Path(path).name, cases, len(classes), apart, min(over_starts), max(over_starts), mixed_tap, mixed_final,
          min(counts), max(counts))
