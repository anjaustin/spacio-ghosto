# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Longest runs and the maximum sum of squared swings. See xi_streaks.md."""

from argparse import ArgumentParser
from array import array
from fractions import Fraction
from functools import cache
from itertools import accumulate, groupby
from math import isqrt
from pathlib import Path
from subprocess import check_output
from typing import NamedTuple

from flint import fmpz

from check import require
from directions import balances, ranges, sample, window
from liouville import prime_flags
from merges import toggles


class Row(NamedTuple):
    m: int
    p: int
    drop: int  # half the score reduction; zero if there is no prime
    value: int
    variation: int

    def missed(self):
        return not self.p or self.drop < 0

    def outside(self):
        return abs(self.value) > self.m**2+1-window(self.m)[1]


def read_rows(engine, limit, mode):
    data = check_output([engine, str(limit), mode])
    rows = [Row(*map(int, line.split())) for line in data.splitlines()]
    require(len(rows) == limit-1, "row count")
    previous = 1
    for m, r in enumerate(rows, 2):
        x = m*m
        require(r.m == m and (r.value-x) % 2 == 0, "square index and parity")
        require(max(r.value**2, previous+2*m-1) <= r.variation <= x*x, "variation bounds")
        previous = r.variation
        lo, hi = window(m)
        p = next((n for n in range(lo, hi+1) if fmpz(n).is_prime()), 0)
        require(r.p == p and (p or not r.drop), f"first prime at {m}")
        if not r.missed():
            require(r.value >= -m-(x+1-p), "lower bound from a pass")
        if p and r.drop <= 0:
            require(r.value <= m+(x+1-p), "upper bound from a nonpositive drop")
    return rows


def small(rows, mode, prime, parity):
    """Try every last cut, and sum the weighted steps directly."""
    cuts = [(0, 0)]
    s, up = 0, True
    for n in range(1, 64**2+1):
        j = n.bit_length()-1
        height = 2**(3*j//4)
        if mode == "actual":
            s += (-1)**parity[n]
        else:
            if mode == "slow":
                up = s < (-1)**j * height
            s += 1 if up and not prime[n] else -1
            if (up and s >= height) or (not up and s <= -height):
                up = not up
        cuts.append((s, max(v+(s-b)**2 for b, v in cuts)))
    for r in rows[:63]:
        x = r.m**2
        require(cuts[x] == (r.value, r.variation), f"all cuts at {x}")
        if r.p:
            drop = sum(cuts[t][0]-cuts[r.m][0]+(x+1-t)*prime[t] for t in range(r.p, x+1))
            require(drop == r.drop, "direct drop")


def previous_run(rows, prime, parity):
    """Reproduce directions.py through its full cutoff."""
    choices, needed = sample(3072, prime)
    saved = balances(parity, prime, needed, 0)
    count = total = 0
    stats = {}
    for t in range(1, len(prime)):
        if prime[t]:
            count += 1
            total += t
        if t in needed:
            stats[t] = count, total
    for m, p in choices.items():
        r = rows[m-2]
        x = m*m
        extra = (x+1)*(stats[x][0]-stats[p-1][0])-(stats[x][1]-stats[p-1][1])
        drop = saved[x][1]-saved[p-1][1]-(x+1-p)*saved[m][0]+extra
        require((r.p, r.drop, r.value) == (p, drop, saved[x][0]), f"old run at {m}")
    require(len(choices) == 3064, "previous number of available primes")


def big_squares(rows, prime, parity):
    """Recover two sums from the square-divisor identity at large arguments."""
    cutoff = 2**20
    plain = array("i", accumulate((1-2*v for v in parity[1:cutoff+1]), initial=0))
    weighted = array("q", accumulate((n*(1-2*parity[n]) for n in range(1, cutoff+1)), initial=0))

    @cache
    def sums(x):
        if x <= cutoff:
            return plain[x], weighted[x]
        m = isqrt(x)
        value, moment = m, m*(m+1)*(2*m+1)//6
        a = 2
        while a <= x:
            q = x//a
            b = x//q
            v, w = sums(q)
            value -= (b+1-a)*v
            moment -= ((a+b)*(b+1-a)//2)*w
            a = b+1
        return value, moment

    for m in (4096, 8192, 16384, 32768):
        r = rows[m-2]
        x, p = m*m, r.p
        v, w = sums(x)
        before, moment = sums(p-1)
        area = (x+1)*v-w-(p*before-moment)
        # Independent segmented sieve for the prime contribution.
        flags = bytearray(b"\1")*(x+1-p)
        for q in range(2, m+1):
            if prime[q]:
                a = (-p) % q
                flags[a::q] = bytes(1+(x-p-a)//q)
        extra = sum(len(flags)-i for i, f in enumerate(flags) if f)
        require((v, area-(x+1-p)*plain[m]+extra) == (r.value, r.drop),
                f"divisor check at {m}")


def summary(rows, mode, m):
    part = rows[:m-1]
    runs = [list(g) for bad, g in groupby(part, Row.missed) if bad]
    total = sum(map(len, runs))
    charge = 0
    for run in runs:
        start = run[0].m-1
        base = part[start-2].value if start > 1 else 1
        charge += max((r.value-base)**2 for r in run)
    v = part[-1].variation
    require(charge <= v, "squared swings on disjoint runs")
    print(mode, m, total, max(map(len, runs)), sum(r.outside() for r in part), charge, v, sep="  ")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, default=Path("build/xi-streaks"))
    engine = parser.parse_args().engine
    prime = prime_flags(3072**2)
    parity = toggles(prime)
    print("M indexes squares. Miss = empty window or negative half-drop.")
    print("Outside = |tally at m^2| > m D_m. Charge = squared swings from preceding passes.")
    print("walk  M  misses  longest  outside  charge  maximum squared variation")
    for mode in ("actual", "slow", "fast"):
        limit = 32768 if mode == "actual" else 3072
        rows = read_rows(engine, limit, mode)
        small(rows, mode, prime, parity)
        for m in (128, 512, 1024, 2048, 3072, 4096, 8192, 16384, 32768):
            if m <= limit:
                summary(rows, mode, m)
        if mode == "actual":
            previous_run(rows, prime, parity)
            big_squares(rows, prime, parity)
            actual = rows
    print("Empty at m =", ranges([r.m for r in actual if not r.p]))
    print("Increases at m =", ranges([r.m for r in actual if r.drop < 0]))
    print("Ties at eligible primes:", sum(bool(r.p) and not r.drop for r in actual))
    print("Positive at m =", ranges([r.m for r in actual if r.value > 0]),
          "with values", [r.value for r in actual if r.value > 0])
    ratio, m = max((Fraction(abs(r.value), r.m), r.m) for r in actual)
    print(f"Largest |tally|/m = {ratio} at m = {m}.")
    print("Tanaka through 10^9; first primes throughout; all cuts through 64^2 on each walk.")
    print("Rechecked 3064 earlier drops and four more via divisor sums through 32768^2.")


if __name__ == "__main__":
    main()
