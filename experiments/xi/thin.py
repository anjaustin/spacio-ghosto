# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Check the square-indexed prime rule on a finite prefix. See journal/xi_signs.md."""

from argparse import ArgumentParser
from math import comb, factorial, isqrt

from flint import arb, arb_series, ctx

from check import require
from signs import sizes


def primes_through(limit):
    sieve = bytearray([1])*(limit+1)
    for p in range(2, isqrt(limit)+1):
        if sieve[p]:
            sieve[p*p::p] = bytes(1+(limit-p*p)//p)
    return [p for p in range(2, limit+1) if sieve[p]]


def kernel_constants():
    a, b = arb(3)/2, arb(23)/16
    require((3*arb(17)/(16*b*b)).exp() < 5 and (18/(16*b)).exp() < 3, "kernel bounds")
    factor = 30*(17*a/32+a*a/arb.pi())
    require(factor < 50, "square-index bound")
    print(f"Square-index bound: {factor.str(9)} n^2 < 50 n^2")


def prefix_check():
    n, h, m, _ = sizes(4)
    ctx.cap = m+1
    primes = primes_through(10**6)
    count = len(primes)
    keep = isqrt(count)
    require((count, primes[-1], keep) == (78498, 999983, 280), "sieve")
    sums = [arb(0) for _ in range(n+2)]
    # All primes: sum the log moments, with no large pole term to subtract.
    for p in primes:
        u = arb(p).log()
        power = u**h/p**2
        for i in range(n+2):
            sums[i] += power
            power *= u
    full = [v/factorial(h+i-1) for i, v in enumerate(sums)]
    s = arb_series([2, -1])
    for end in (True, False):
        # Only one prime per complete block: expand the finite Dirichlet series.
        sample = arb_series([])
        weights = {(r*r if end else (r-1)**2+1): 2*r-1 for r in range(1, keep+1)}
        for rank, weight in weights.items():
            p = primes[rank-1]
            sample += weight*(-s*arb(p).log()).exp()
        require(sample.prec > m, "sample Taylor order")
        total = 0
        for rank in range(1, count+1):
            total += weights.get(rank, 0)
            require((total-rank)**2 <= 4*rank, "count discrepancy")
        changes = [(h+i)*sample[h+i]-v for i, v in enumerate(full)]
        shifts = [-2*(arb(3)/2)**h*sum(comb(j, i)*(-3)**i*changes[i] for i in range(j+1))
                  for j in (n-1, n, n+1)]
        require(max(map(abs, shifts)) < arb("0.001"), "finite prefix shift")
        side = "last" if end else "first"
        print(f"k=4 prefix through 10^6, {side} of each block ({keep} of {count}), shifts:")
        print("  ".join(x.str(9) for x in shifts))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=512)
    ctx.prec = parser.parse_args().bits
    kernel_constants()
    prefix_check()
