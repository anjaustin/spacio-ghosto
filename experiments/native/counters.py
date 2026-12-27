"""Counter widths of a bare switch grid. See journal/native_counters.md.

    python3 -B -S experiments/native/counters.py W H
    python3 -B -S experiments/native/counters.py check [PATH_TO_COUNTERS_CHECK]

All widths are in bits, largest first. No limit from the runtime's grid sizes.
"""
import subprocess
import sys
from pathlib import Path


def twos(n):
    """Exponent of two in a nonzero integer, of either sign."""
    return (n & -n).bit_length() - 1


def ones(n):
    return bin(n).count("1")


def fact(n):
    """Exponent of two in n!"""
    return n - ones(n)


def period(w):
    """Least period of the w widths minus the height, including zero-bit slots."""
    if w < 1:
        raise ValueError("width must be positive")
    return 1 << max((k + twos(k) for k in range(1, w)), default=0)


def general(m, n):
    """m <= n. One pivot per counter, using only valuations of coefficients."""
    # For unused column j, cost[j] = -fact(j) + sum(twos(j-p) for p in used).
    cost = {j: -fact(j) for j in range(m)}
    used = []
    bits = []
    for t in range(n, n + m):
        least, pivot = min((cost[j] + ones(t - j), j) for j in cost)
        bits.append(fact(t) - sum(twos(t - p) for p in used) + least)
        used.append(pivot)
        del cost[pivot]
        for j in cost:
            cost[j] += twos(j - pivot)
    return tuple(reversed(bits))


def six(h):
    """Six-wide table, with a signed remainder -7 through 8."""
    q, r = divmod(h + 7, 16)
    r -= 7
    a = (0, 2, 1, 2)[q % 4]
    delta = (
        (a, a, 0, 0, -a, -a),
        (5, a - 1, -1, -1, -1, -a - 1),
        (4, 4, -2, -2, -2, -2),
        (5, 3, 1, -3, -3, -3),
        (4, 4, 0, 0, -4, -4),
        (4, 3, 2, -1, -3, -5),
        (3, 3, 1, 1, -4, -4),
        (4, 2, 1, 0, -2, -5),
        (3, 3, 0, 0, -3, -3),
    )[abs(r)]
    if r < 0:
        delta = tuple(-d for d in reversed(delta))
    return tuple(h + d for d in delta if h + d)


def counter_bits(w, h):
    m, n = sorted((w, h))
    if m < 1:
        raise ValueError("both sides must be positive")
    if n <= m + 1:
        return tuple(1 + fact(n + i) - fact(m - i - 1) for i in reversed(range(m)))
    if m == 6:
        return six(n)
    return general(m, n)


def check(checker=None):
    if not __debug__:
        raise RuntimeError("run checks without -O")
    three = ((0, 0, 0), (3, 0, 0), (4, 2, 0), (4, 4, 1),
             (5, 4, 3), (7, 4, 4), (8, 6, 4), (8, 8, 5))
    assert [period(w) for w in (1, 2, 3, 6)] == [1, 2, 8, 64]
    for w in (3, 6):
        for h in range(1, period(w) + 1):
            if w == 3:
                q, r = divmod(h, 8)
                expected = tuple(8*q + b for b in three[r] if q or b)
            else:
                expected = six(h)
            assert general(*sorted((w, h))) == expected, (w, h)
    for m in range(1, 65):
        for n in (m, m + 1):
            assert general(m, n) == counter_bits(m, n), (m, n)
    print("widths 3 and 6: both complete periods agree; squares and adjacent sides through 64 agree")

    for m in range(1, 21):
        p = period(m)
        for n in range(m, m + 24):
            bits = general(m, n)
            assert len(bits) == m and sum(bits) == m*n and min(bits) > 0, (m, n)
            assert general(m, n + p) == tuple(b + p for b in bits), (m, n)
            assert (bits == (n,) * m) == (n % p == 0), (m, n)
            if m % 2 == n % 2 == 0:
                assert bits[::2] == bits[1::2], (m, n)
    print("480 rectangles: sizes, period shifts, equal widths and even-side pairs agree")

    lines = Path(__file__).with_name("out-rect-bare.txt").read_text().splitlines()
    assert len(lines) == 103
    for line in lines:
        shape = line.split()[1]
        sizes = line.split(" counters ")[1].split(" product-is-")[0]
        expected = tuple(int(s[2:]) for s in sizes.split())
        assert counter_bits(*map(int, shape.split("x"))) == expected, shape
    print("out-rect-bare.txt:", len(lines), "shapes agree")

    if checker:
        rows = subprocess.check_output([checker], text=True).splitlines()
        shapes = set()
        states = edges = 0
        for line in rows:
            w, h, reached, *bits = map(int, line.split())
            assert reached == 1 << (w*h) and tuple(bits) == counter_bits(w, h), line
            assert (w, h) not in shapes, line
            shapes.add((w, h))
            states += reached
            edges += reached * w
        assert shapes == {(w, h) for w in range(1, 21) for h in range(1, 20//w + 1)}
        print("single pulses:", len(shapes), "shapes,", states, "states,", edges, "south-port edges agree")


if __name__ == "__main__":
    args = sys.argv[1:]
    if args[:1] == ["check"] and len(args) <= 2:
        check(*args[1:])
    elif len(args) == 2 and all(s.isdecimal() and int(s) > 0 for s in args):
        w, h = map(int, args)
        print(f"{w}x{h}:", " x ".join(f"2^{e}" for e in counter_bits(w, h)))
    else:
        sys.exit(__doc__)
