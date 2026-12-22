"""Recounts for journal/exhaust_bounds.md in learn.simulate, with its own
reader, geometry and exhaust.

  bounds.py pairs CELLS_DIR < lines "name i j class"    recount two-bit variants
  bounds.py grains CELLS_DIR FILE...                    distinct values of each grain
  bounds.py eleven CELLS_DIR < out-faults-list.txt      the faults seen by nothing
"""
import struct
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402


def read(body):
    ticks, grids, bits, fixed, conds, links, records, holds, taps, starts = struct.unpack_from("<H8BH", body, 4)
    at = 16
    where = {"grids": at}
    boards = [Grid(body[at + 2 * k], body[at + 2 * k + 1]) for k in range(grids)]
    at += 2 * grids
    where["fixed"] = at
    pulses = [struct.unpack_from("<HH", body, at + 4 * k) for k in range(fixed)]
    at += 4 * fixed
    where["conditional"] = at
    when = [struct.unpack_from("<HHBB", body, at + 6 * k) for k in range(conds)]
    at += 6 * conds
    where["links"] = at
    wires = tuple(Wire(*struct.unpack_from("<HHHH", body, at + 8 * k)) for k in range(links))
    at += 8 * links
    where["end"] = at
    tap = [struct.unpack_from("<HH", body, at + 4 * k) for k in range(taps)]
    at += 4 * taps
    sites = sum(g.size for g in boards)
    width = (sites + 7) // 8
    start = [int.from_bytes(body[at + width * k:at + width * (k + 1)], "little") for k in range(starts)]
    return ticks, boards, bits, pulses, when, wires, tap, sites, start, where


def run(body, keep=False):
    """Per case: answer, final switches, exhaust (and the trace if keep)."""
    ticks, boards, bits, pulses, when, wires, tap, sites, start, _ = read(body)
    base = [0] * ticks
    for t, s in pulses:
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
            trace = simulate(Program(tuple(boards), tuple(events), wires).check(), s)
            exhaust, before = [], s
            for t, step in enumerate(trace):
                for i in range(sites):
                    if step.active >> i & 1 and i in (off_east if before >> i & 1 else off_north):
                        exhaust.append((t, i, before >> i & 1))
                before = step.bits
            out.append((tuple(trace[t].active >> site & 1 for t, site in tap), trace[-1].bits, tuple(exhaust),
                        trace if keep else None))
    return out


def grains(exhaust):
    return (exhaust, tuple(sorted(Counter((s, d) for _, s, d in exhaust).items())),
            tuple(sorted(Counter((t, d) for t, _, d in exhaust).items())),
            (sum(d == 0 for *_, d in exhaust), sum(d for *_, d in exhaust)), len(exhaust))


mode, cells = sys.argv[1], Path(sys.argv[2])
if mode == "grains":
    for path in sys.argv[3:]:
        g = [grains(case[2]) for case in run(Path(path).read_bytes()[:-64])]
        print(Path(path).name, len(g), "|", *[len({x[k] for x in g}) for k in range(5)])
elif mode == "pairs":
    original, checked, agree = {}, 0, 0
    for line in sys.stdin:
        name, i, j, verdict = line.split()
        if name not in original:
            body = (cells / name).read_bytes()[:-64]
            original[name] = (body, run(body))
        body, first = original[name]
        changed = bytearray(body)
        for bit in (int(i), int(j)):
            changed[bit // 8] ^= 1 << bit % 8
        second = run(bytes(changed))
        outcome = any(a[:2] != b[:2] for a, b in zip(first, second))
        exhaust = any(a[2] != b[2] for a, b in zip(first, second))
        mine = ["neither", "outcome", "exhaust", "both"][outcome + 2 * exhaust] if len(first) == len(second) else "cases"
        checked += 1
        agree += mine == verdict
        if mine != verdict:
            print("differs:", line.strip(), "recount", mine)
    print(f"{agree} of {checked} listed pairs recounted the same")
elif mode == "eleven":
    names = ["tick", "source site", "later tick", "destination site"]
    for line in sys.stdin:
        name, bit, section, *flags = line.split()
        if section not in ("grids", "fixed", "conditional", "links") or flags != ["0", "0", "0"]:
            continue
        body = (cells / name).read_bytes()[:-64]
        where = read(body)[9]
        byte = int(bit) // 8
        changed = bytearray(body)
        changed[byte] ^= 1 << int(bit) % 8
        if section == "grids":
            k = (byte - where["grids"]) // 2
            print(name, "bit", bit, "grid", k, "width" if (byte - where["grids"]) % 2 == 0 else "height",
                  body[byte], "to", changed[byte], "| pulses in the cell:", len(read(body)[3]) + len(read(body)[4]))
            continue
        k, field = divmod(byte - where["links"], 8)
        acts = []
        for b in (body, bytes(changed)):
            wire = read(b)[5][k]
            acts.append(sum(case[3][wire.tick].active >> wire.site & 1 for case in run(b, keep=True)))
        old, new = read(body)[5][k], read(bytes(changed))[5][k]
        print(name, "bit", bit, "link", k, names[field // 2], tuple(old), "to", tuple(new),
              "| cases in which its source is active:", acts[0], "before,", acts[1], "after")
