"""Recount for journal/exhaust_faults.md in learn.simulate. Reads the lines of
"cell faults FILE BACKEND list" on standard input, rebuilds each listed
variant from the original file with its own reader, runs every case and
compares the answer, the final switches and the exhaust with the original's.

Usage: ... | python3 -B -S experiments/exhaust/faults.py CELLS_DIR [EVERY]
       EVERY: for query8.cell, recount only every EVERYth listed variant
"""
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402


def run(body):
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
            out.append((tuple(trace[t].active >> site & 1 for t, site in tap), trace[-1].bits, tuple(exhaust)))
    return out


cells = Path(sys.argv[1])
every = int(sys.argv[2]) if len(sys.argv) > 2 else 1
original, checked, agree, seen = {}, 0, 0, {}
for line in sys.stdin:
    name, bit, section, *rest = line.split()
    seen[name] = seen.get(name, 0) + 1
    if name == "query8.cell" and seen[name] % every:
        continue
    if name not in original:
        body = (cells / name).read_bytes()[:-64]
        original[name] = (body, run(body))
    body, first = original[name]
    changed = bytearray(body)
    changed[int(bit) // 8] ^= 1 << int(bit) % 8
    second = run(bytes(changed))
    if len(second) != len(first):
        mine = ["cases"]
    else:
        mine = [str(int(any(a[k] != b[k] for a, b in zip(first, second)))) for k in range(3)]
    checked += 1
    agree += mine == rest
    if mine != rest:
        print("differs:", line.strip(), "recount", " ".join(mine))
print(f"{agree} of {checked} listed variants recounted the same")
