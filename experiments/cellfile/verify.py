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
    if len(body) < 16 or body[:4] != b"SGC1":
        return "parse", 0
    ticks, grids, bits, fixed, conds, links, records, holds, taps, starts = struct.unpack_from("<H8BH", body, 4)
    # SGC1 limits in cell.c. In particular an empty outcome table cannot
    # witness a program, and arbitrary input widths must not drive the loop.
    if not (1 <= ticks <= 640 and 1 <= grids <= 8 and bits <= 7 and fixed <= 64 and
            conds <= 16 and links <= 128 and taps <= 8 and 1 <= starts <= 256):
        return "parse", 0
    if records or holds:
        return "protection is outside this witness", 0
    at = 16
    boards = []
    for _ in range(grids):
        boards.append(Grid(body[at], body[at + 1]))
        at += 2
    sites = sum(g.size for g in boards)
    if sites > 384 or any(g.width not in (1, 2, 3, 6) for g in boards):
        return "bad grid", 0
    base = [0] * ticks
    for _ in range(fixed):
        t, s = struct.unpack_from("<HH", body, at)
        if t >= ticks or s >= sites or base[t] >> s & 1:
            return "bad drive", 0
        base[t] |= 1 << s
        at += 4
    when = [struct.unpack_from("<HHBB", body, at + 6 * k) for k in range(conds)]
    if any(t >= ticks or s >= sites or bit >= bits or present > 1 or base[t] >> s & 1
           for t, s, bit, present in when) or any(a[:2] >= b[:2] for a, b in zip(when, when[1:])):
        return "bad conditional drive", 0
    at += 6 * conds
    wires = tuple(Wire(*struct.unpack_from("<HHHH", body, at + 8 * k)) for k in range(links))
    at += 8 * links
    tap = [struct.unpack_from("<HH", body, at + 4 * k) for k in range(taps)]
    if any(t >= ticks or s >= sites for t, s in tap) or any(a[0] > b[0] for a, b in zip(tap, tap[1:])):
        return "bad tap", 0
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


def main(paths):
    if not paths:
        print("usage: verify.py FILE...", file=sys.stderr)
        return 2
    total = cases = 0
    for path in paths:
        try:
            verdict, n = check(path)
        except (OSError, ValueError, IndexError, struct.error) as error:
            verdict, n = f"unreadable: {error}", 0
        print(f"{path}: {verdict}, {n} cases")
        total += verdict == "accepted"
        cases += n
    print(f"{total} of {len(paths)} files accepted, {cases} cases")
    return int(total != len(paths))


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
