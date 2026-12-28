# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Check the short twisted sums and the Mellin integral in xi_twists.md."""

from argparse import ArgumentParser
from fractions import Fraction as Q
from math import factorial

from flint import acb, arb, ctx

from check import require
from merges import show
from signed_carries import ball, mobius
from transfer import corrected


def short_inverse(y, alpha, copies):
    """Coefficients of 1 / (zeta(s) (1 + alpha 2^-s)^copies)."""
    row = list(map(Q, mobius(y)))
    for _ in range(copies):
        for n in range(2, y+1, 2):
            row[n] -= alpha*row[n//2]
    check = row.copy()
    for _ in range(copies):
        for n in reversed(range(2, y+1, 2)):
            check[n] += alpha*check[n//2]
    for n in range(1, y+1):
        require(sum(check[d] for d in range(1, n+1) if n % d == 0) == int(n == 1),
                "altered divisor inverse")
    return row


def detector(copies, odd):
    """The full new vertical line, including an absolute two-sided tail bound."""
    y, order, height = 8, 24, 96
    alpha = Q(7, 4)
    log2 = arb(2).log()
    rho = acb(ball(alpha).log(), odd*arb.pi())/log2
    row = short_inverse(y, alpha, copies)
    taps = [(ball(a), arb(n).log()) for n, a in enumerate(row[1:], 1) if a]
    u = ball(sum(a/n for n, a in enumerate(row[1:], 1)))
    logy = arb(y).log()

    def product(s):
        short = sum(a*(-s*logn).exp() for a, logn in taps)
        short -= u*((1-s)*logy).exp()*(((2-s)*log2).exp()-1)/(2-s)
        return s.zeta()*(1+ball(alpha)*(-s*log2).exp())**copies*short

    def integrand(v, _):
        # Meromorphic operations only. Balls containing a pole give a nonfinite value.
        s = acb(arb(1)/2, rho.imag)+acb(0, 1)*v
        w = s-rho
        return product(s)*(w*logy).exp()*factorial(order)/w.rising(order+1)

    require(0 < rho.imag < 14 and arb(1)/2 < rho.real < 1, "planted point")
    require(abs(rho.zeta()) > arb("0.001"), "the unaltered function must be nonzero")
    require(abs(product(rho)) < arb("1e-55") if copies else abs(product(rho)) > arb("0.01"),
            "residue control")
    tol = arb("1e-21")
    cuts = (-height, -16, -4, -1, 0, 1, 4, 16, height)
    integral = sum(acb.integral(integrand, a, b, abs_tol=tol, rel_tol=tol)
                   for a, b in zip(cuts, cuts[1:]))/(2*arb.pi())
    # For |v| >= 96: |zeta| <= 4|v|, the extra factor <= 9,
    # and |Q_y| <= 7 times the absolute coefficient sum.
    tail = ball(4*9*7*sum(map(abs, row))*Q(factorial(order), (order-1)*height**(order-1)))
    target = (1-1/arb(y))**order
    error = abs(integral+product(rho)-target)+tail
    require(error < arb("1e-15"), "Mellin inversion with the residue")
    if not copies:
        require(abs(integral-target)-tail > arb("0.01"), "missing residue must be visible")
    radius = arb(0, tail)
    whole = integral+acb(radius, radius)
    print(f"Order {copies}, height {show(rho.imag, 6)}: "
          f"line {show(whole.real)} {show(whole.imag)}i, "
          f"absolute residue {show(abs(product(rho)))}.")
    return error


def twists():
    mu = mobius(256)
    logs = [arb(n).log() for n in range(1, len(mu))]
    total = arb(0)
    for h in (0, 4, 13, 14, 24, 101, 1009):
        value = acb(0)
        peak = arb(0)
        for n, logn in enumerate(logs, 1):
            value += mu[n]*acb(0, -h*logn).exp()
            peak = peak.max(abs(value)/arb(n).sqrt())
        require(1 <= peak <= 16, "short twist range")
        s = acb(arb(1)/2, arb(h)+arb(1)/3)
        # Abel summation for the short polynomial, with the same twist h.
        a = acb(0)
        transformed = acb(0)
        power = acb(0, h)-s
        for n, logn in enumerate(logs, 1):
            a += mu[n]*acb(0, -h*logn).exp()
            term = (power*logn).exp()
            if n < len(logs):
                term -= (power*logs[n]).exp()
            transformed += a*term
        direct = sum(mu[n]*(-s*logn).exp() for n, logn in enumerate(logs, 1))
        total += abs(direct-transformed)
        centered = corrected(len(logs), s, mu)
        print(f"h={h:4}   maximum {show(peak)}   |Q(1/2+i(h+1/3))| {show(abs(centered))}")
    require(total < arb("1e-55"), "accumulated Abel errors")
    print("Twists through 256: sum of absolute Abel errors < 1e-55.")


def differences():
    # Expand the squared norm of the shifted sum, including zero-padding at both ends.
    cost = arb(0)
    for n, t, h in ((32, 1009, 3), (64, 4096, 4), (128, 16384, 5)):
        row = [acb(0, -t*arb(j).log()).exp() for j in range(n+1, 2*n+1)]
        padded = [acb(0)]*(h-1)+row+[acb(0)]*(h-1)
        direct = sum(abs(sum(padded[j:j+h]))**2 for j in range(n+h-1))
        expanded = arb(n*h)
        for d in range(1, h):
            cross = sum(v*w.conjugate() for v, w in zip(row[d:], row))
            expanded += 2*(h-d)*cross.real
        cost += abs(direct-expanded)
        require(h**2*abs(sum(row))**2 < (n+h-1)*expanded, "shifted Cauchy bound")
    require(cost < arb("1e-55"), "absolute differencing errors")
    print("Three shifted-square expansions: sum of absolute errors < 1e-55.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    ctx.prec = parser.parse_args().bits
    differences()
    twists()
    errors = sum(detector(q, odd) for q, odd in ((0, 1), (1, 1), (1, 3), (2, 1)))
    require(errors < arb("1e-15"), "sum of absolute integral errors")
    print("Four vertical integrals: accumulated absolute error including tails < 1e-15.")
