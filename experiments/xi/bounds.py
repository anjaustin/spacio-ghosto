# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Check the analytic bounds and the effect of shortening the prime sum."""

from argparse import ArgumentParser
from math import factorial, isqrt

from flint import acb, arb, arb_series, ctx

from check import require
from primes import entries, prime_powers


def constants():
    # Im log Gamma is continuous here; reducing it modulo 2*pi would be wrong.
    b = 23*arb.pi()/4
    gamma = 2*acb(arb(1)/4, b/2).lgamma().imag/b - arb.pi().log()
    log2 = arb(2).log()
    primes = 18*(log2/2**12 + (log2/11 + arb(1)/121)/2**11)
    margin = gamma - primes
    require(margin > arb(9)/1000, "small-degree bound")
    r = 2 - arb(3).sqrt()
    rho = 1/r + (1/r**2-1).sqrt()
    decay = rho.log()/(4*log2) - 1/arb(2).sqrt()
    growth = 1/arb(2).sqrt() - 8*arb(11).log()/30
    require(decay > 0 and growth > 0, "exponent comparison")
    print(f"degree <= k/23: gamma {gamma.str(12)}, prime cost <= {primes.str(12)}")
    print(f"margin {margin.str(12)}")
    print(f"exponent gaps: subspace {decay.str(12)}, shortened sum {growth.str(12)}")


def fourier(k, coeffs, u):
    """Transform at u >= 0 by residues at t=ik; coeffs are for P(z)^2."""
    v = k*u
    total = arb(0)
    for m, d in enumerate(coeffs[1:], 1):
        poly = sum(factorial(m-1+j)*v**(m-1-j) /
                   (factorial(j)*factorial(m-1-j)*2**j) for j in range(m))
        total += d*poly/(2**(2*m-1)*factorial(m-1))
    return arb.pi()*k*(-v).exp()*total


def cutoff_control():
    k = 16
    c = [-14, 1030, -18209, 114852, -256636, 93970, 100000]
    coeffs = [0]*(2*len(c)+1)
    for i, a in enumerate(c, 1):
        for j, b in enumerate(c, 1):
            coeffs[i+j] += a*b

    h, allowance, _ = entries(k)
    base = sum(d*h[j-2] for j, d in enumerate(coeffs) if j >= 2)
    base += allowance*sum(a*a for a in c)
    ctx.cap = len(coeffs)
    s = arb(1)/2 + k*arb_series([1, arb(1)/2]).sqrt()
    reduced = base
    for p, r in prime_powers(k):
        # Two derivations of the individual prime-power term: Taylor and Fourier.
        u = arb(r).log()
        direct = -s.derivative()*arb(p).log()*(-s*u).exp()
        require(direct.prec >= len(coeffs)-1, "truncated derivative")
        term = sum((-1)**(j-1)*d*direct[j-1] for j, d in enumerate(coeffs) if j >= 2)
        dual = -arb(p).log()*fourier(k, coeffs, u)/(2*arb.pi()*arb(r).sqrt())
        require(term.overlaps(dual) and abs(term-dual) < arb("1e-30"), f"power {r}")
        if r > isqrt(k):
            reduced -= dual
    require(reduced < 0 < base, "short-cutoff control")
    print(f"k=16, original allowance: powers <= 16 {base.str(12)}, <= 4 {reduced.str(12)}")
    print("All 10 prime-power terms agree by Taylor expansion and Fourier transform.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=512)
    ctx.prec = parser.parse_args().bits
    constants()
    cutoff_control()
