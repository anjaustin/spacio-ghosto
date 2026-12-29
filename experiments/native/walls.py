"""For journal/native_walls.md.

walls.py check < DUMP      works each run of `walls dump` out again, one pulse at a time and the truth in fractions
walls.py run WALLS         errors in parallel, then times one after another; a line for each way and setting
"""
import hashlib
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction

# SHA-256 of the sorted inputs (up to " seen") of the 40 published runs,
# joined with a newline. The readings are verified by replay below.
INPUTS = "8319149963a72b8e6a18c909169b75538cdc12a1472420cc97c5a7c4ee54853d"


def one(line):
    """Whether one line of a dump, a run of `walls dump`, is worked out again to the same
    numbers. A line that is not such a run raises ValueError: a grid of no size, no change,
    or a place outside the grid."""
    head, rest = line.split(" walls", 1)
    n, k = map(int, head.split())
    first, rest = rest.split(" changes", 1)
    moves, rest = rest.split(" seen", 1)
    seen, truth = (part.split() for part in rest.split(" truth", 1))
    pair = lambda text: [tuple(map(int, p.split(","))) for p in text.split()]
    initial, changes = pair(first), pair(moves)
    wall, turn, count = set(initial), {}, {}
    if n != 16 or k not in (1, 17, 33, 49) or len(changes) != 40 or len(seen) != n*n or len(truth) != n*n:
        raise ValueError("expected a 16 by 16 run with 40 changes and a reading for every site")
    cells = [(x, y) for y in range(n) for x in range(n)]
    if any(not (0 <= x < n and 0 <= y < n) for x, y in wall) or len(wall) != len(initial):
        raise ValueError("a wall outside the grid, or named twice")
    if any(not (0 <= x < n and 0 <= y < n) for x, y in changes):
        raise ValueError("a change outside the grid")
    if any(not t.isdigit() for t in seen) or any(not re.fullmatch(r"-?\d+(?:\.\d+)?", t) for t in truth):
        raise ValueError("a reading that is not a number")
    want = dict.fromkeys(cells, Fraction(0))
    for cell in changes:
        flow = {(0, 0): Fraction(k)}
        for d in range(2 * n - 1):
            for x in range(max(0, d - n + 1), min(d, n - 1) + 1):
                v = flow.get((x, d - x), Fraction(0))
                want[x, d - x] += v
                ways = [w for w in ((x + 1, d - x), (x, d - x + 1)) if w not in wall]
                for w in ways:
                    flow[w] = flow.get(w, 0) + v / len(ways)
        for _ in range(k):
            x = y = 0
            while x < n and y < n:
                count[x, y] = count.get((x, y), 0) + 1
                ways = [w for w in ((x + 1, y), (x, y + 1)) if w not in wall]
                if not ways:
                    break
                if len(ways) == 2:
                    east = turn.get((x, y), 0)
                    turn[x, y] = 1 - east
                    x, y = ways[0] if east else ways[1]
                else:
                    x, y = ways[0]
        wall ^= {cell}
    return (all(count.get(c, 0) == int(s) for c, s in zip(cells, seen)) and
            all(isinstance(want[c], Fraction) and abs(want[c] - Fraction(t)) < Fraction(1, 10**6)
                for c, t in zip(cells, truth)))


def check():
    lines = sys.stdin.readlines()
    inputs = sorted(line.partition(" seen")[0] for line in lines)
    if len(lines) != 40 or hashlib.sha256("\n".join(inputs).encode()).hexdigest() != INPUTS:
        print("expected ten recorded layouts at each K = 1, 17, 33, 49", file=sys.stderr)
        return 1
    good = 0
    for number, line in enumerate(lines, 1):
        try:
            good += one(line)
        except (ValueError, IndexError) as error:
            print(f"line {number}: {error or 'not a run'}", file=sys.stderr)
            return 1
    print(f"runs {len(lines)} the-same {good}")
    return good != len(lines)


def run(walls):
    read = lambda *a: dict(l.split() for l in subprocess.run([walls, *map(str, a)], capture_output=True, text=True, check=True).stdout.splitlines())
    settings = [(n, k) for n in (16, 64, 256) for k in (1, 16, 256, 4096)] + [(n, k) for n in (16, 64, 256) for k in (2, 4, 8)]
    with ThreadPoolExecutor(8) as pool:
        jobs = {s: [pool.submit(read, "errors", *s, l) for l in range(20)] for s in settings}
        errors = {s: [j.result() for j in js] for s, js in jobs.items()}
    for n, k in settings:
        ns, rows = read("times", n, k), errors[n, k]
        mean = {w: sum(float(r[w]) for r in rows) / len(rows) for w in rows[0]}
        most = {w: max(float(r[w]) for r in rows) for w in rows[0]}
        print(f"n {n} K {k} layouts {len(rows)} differ {sum(int(r['differ/0']) for r in rows)}")
        for w, t in ns.items():
            print(f"  {w} error {mean[w]:.3f} most {most[w]:.3f} ns {t}")
        for goal in ("walk/0", "parity/0"):
            b = next((b for b in range(21) if mean[f"fixed/{b}"] <= mean[goal]), None)
            print(f"  fixed as good as {goal} b {b} error {'-' if b is None else format(mean[f'fixed/{b}'], '.3f')}")
        sys.stdout.flush()


if __name__ == "__main__":
    sys.exit(check() if sys.argv[1:] == ["check"] else run(sys.argv[2]))
