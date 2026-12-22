"""A second verifier for the cell files of journal/cell_file.md, sharing no
code with experiments/cellfile/cell.c: its own reader, hashlib for both
digests, and learn.simulate for every declared case.

Usage: python3 -B -S experiments/cellfile/verify.py FILE...
"""
import hashlib
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402


def check(path):
    data = Path(path).read_bytes()
    body, outcome, digest = data[:-64], data[-64:-32], data[-32:]
    if hashlib.sha256(data[:-32]).digest() != digest:
        return "file digest", 0
    if body[:4] != b"SGC1":
        return "parse", 0
    ticks, grids, bits, fixed, conds, links, records, holds, taps, starts = struct.unpack_from("<H8BH", body, 4)
    if records or holds:
        return "protection is outside this witness", 0
    at = 16
    boards = []
    for _ in range(grids):
        boards.append(Grid(body[at], body[at + 1]))
        at += 2
    sites = sum(g.size for g in boards)
    base = [0] * ticks
    for _ in range(fixed):
        t, s = struct.unpack_from("<HH", body, at)
        base[t] |= 1 << s
        at += 4
    when = [struct.unpack_from("<HHBB", body, at + 6 * k) for k in range(conds)]
    at += 6 * conds
    wires = tuple(Wire(*struct.unpack_from("<HHHH", body, at + 8 * k)) for k in range(links))
    at += 8 * links
    tap = [struct.unpack_from("<HH", body, at + 4 * k) for k in range(taps)]
    at += 4 * taps
    width = (sites + 7) // 8
    start = [int.from_bytes(body[at + width * k:at + width * (k + 1)], "little") for k in range(starts)]
    if at + width * starts != len(body):
        return "parse", 0
    h = hashlib.sha256()
    for s in start:
        for value in range(1 << bits):
            events = list(base)
            for t, site, bit, present in when:
                if (value >> bit & 1) == present:
                    events[t] |= 1 << site
            try:
                trace = simulate(Program(tuple(boards), tuple(events), wires).check(), s)
            except ValueError:
                return "a run failed", 0
            seen = sum((trace[t].active >> site & 1) << k for k, (t, site) in enumerate(tap))
            h.update(bytes([0, seen]) + trace[-1].bits.to_bytes(width, "little"))
    return ("accepted" if h.digest() == outcome else "outcome digest"), starts << bits


total = cases = 0
for path in sys.argv[1:]:
    verdict, n = check(path)
    print(f"{path}: {verdict}, {n} cases")
    total += verdict == "accepted"
    cases += n
print(f"{total} of {len(sys.argv) - 1} files accepted, {cases} cases")
