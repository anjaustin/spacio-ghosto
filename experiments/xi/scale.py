# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Enclose J/Q^2 - 1 using the first zero and the published finite-height theorem."""

from argparse import ArgumentParser
from pathlib import Path

from flint import acb, arb, ctx

from check import require
from signs import sizes
from verify_signs import compression_error


HEIGHT = 3*10**12


def remainder(k, *, four=False):
    n, h, m, length = sizes(k)
    a = arb(3)/2
    # Beyond the verified height we allow Re(rho) all the way up to 1.
    high = (a/HEIGHT)**(h-2)*(3*arb(n+1)/(2*HEIGHT**2)).exp()
    verified = (a/20)**(h-2)
    require(high < verified, f"high zeros at round {k}")
    first = n-2 if four else n-1
    trivial = arb(9)/8*((h-2)/(2*arb(1).exp()*first))**(h-2)
    return arb(9)/40*verified + trivial + compression_error(m, length)


def deviation(k, q, w):
    n, h, _, _ = sizes(k)
    error = arb(0, remainder(k))
    left, mid, right = [4*(q**h*w**j).real+error for j in (n-1, n, n+1)]
    # Expand the determinant about (-1,1,-1) to avoid cancelling two ones.
    return left*right-mid**2-left-2*mid-right


def size_bin(d):
    b = (-abs(d).log()/arb(2).log()).ceil().unique_fmpz()
    require(b is not None and 1 < abs(d)*2**int(b) < 2, "unresolved size bin")
    require(abs(d) < arb("0.02"), "positive margin")
    return "+" if d > 0 else "-", int(b)


def height_gap(k, height, right_edge):
    n = 1 << k
    t = arb(height)
    return 4*k*(2*t/3).log() - 3*(right_edge-arb(1)/2)*(n+1)/t**2


def next_round():
    # A sufficient condition only. No zero count in this box is assumed or computed.
    a = height_gap(96, HEIGHT, arb(91)/100)
    b = height_gap(96, 33*10**11, arb(1))
    require(a > 48 and b > arb("0.1"), "round 96 rectangle")
    print(f"Round 96 conditional gaps: {a.str(10)} and {b.str(10)}")
    lo, hi = HEIGHT, 33*10**11
    while hi-lo > 1:
        t = (lo+hi)//2
        if height_gap(96, t, arb(1)) > 0:
            hi = t
        else:
            lo = t
    require(height_gap(96, lo, arb(1)) < 0 < height_gap(96, hi, arb(1)), "height threshold")
    print(f"First integral height passing the unrestricted gap at k=96: {hi}")


def run(compare):
    zero = acb.zeta_zero(1)
    require(arb(20).zeta_nzeros() == 1 and zero.real == arb(1)/2 and 14 < zero.imag < 15,
            "first zero isolation")
    q = arb(3)/2/(2-zero)
    w = 1-2*q
    require(1 in abs(w) and 0 in zero.zeta(), "critical line and zero enclosure")
    print(f"First height {zero.imag.str(20)}, conditional decay factor {(abs(q)**4).str(16)}")
    print("D = J/Q^2 - 1. Each pair of sign and b gives 2^-b < |D| < 2^(1-b).")
    bins = {}
    for k in range(11, 96):
        d = deviation(k, q, w)
        bins[k] = size_bin(d)
    for start in range(11, 96, 10):
        stop = min(95, start+9)
        line = " ".join(f"{sign}{b}" for sign, b in (bins[k] for k in range(start, stop+1)))
        print(f"k={start}..{stop}: {line}")
    print(f"D at k=95: {d.str(18)}")
    if compare:
        rows = [line.split() for line in Path(compare).read_text().splitlines()[2:]]
        matches = [int(row[0]) for row in rows if int(row[0]) in bins]
        require(matches and matches == list(range(11, matches[-1]+1)), "missing direct checks")
        for k, _, _, sign, delta, power in rows:
            if int(k) in bins:
                require(sign == "+" and (delta, int(power)) == bins[int(k)], f"direct round {k}")
        print(f"Direct integer enclosures and first-zero estimates agree on bins {matches}.")
    next_round()


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=512)
    parser.add_argument("--compare", type=Path, help="compare with an enclose.py transcript")
    args = parser.parse_args()
    ctx.prec = args.bits
    run(args.compare)
