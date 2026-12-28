# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Signed factorial multiples with a nonnegative floor sum. See xi_lmm_signed.md."""

from argparse import ArgumentParser
from fractions import Fraction as Q
from math import ceil, factorial, lcm, prod

from flint import acb, arb, ctx

from check import require
from merges import show


def tent(v):
    return max(0, min(2*v-1, 2-v))


def mobius(limit):
    mu = [0, 1]+[0]*(limit-1)
    for i in range(1, limit+1):
        for j in range(2*i, limit+1, i):
            mu[j] -= mu[i]
    return mu


def cumulative(n):
    """Ceil the maximum on each cell, using integer slopes in q = 2X/t."""
    z = 2*n*n
    mu = mobius(z)
    scale = lcm(*range(1, z+1))
    b = [0]*(z+2)
    d = value = slope = prev = 0
    for t in range(z, 0, -1):
        end, rem = divmod(z, t)
        best = prev
        while d < end:
            d += 1
            value += slope
            # Each mu(k)*T(q/(2k)) changes slope at k, 2k, 4k.
            change = mu[d]
            if d % 2 == 0:
                change -= 3*mu[d//2]
            if d % 4 == 0:
                change += 2*mu[d//4]
            slope += change*(scale//d)
            best = max(best, -((-n*value)//scale))
        prev = -((-n*(t*value+rem*slope))//(t*scale))
        if t < z:
            b[t+1] = max(best, prev)
    b[1] = -sum(b[2:])
    return b


def direct(n):
    """Rational evaluation of every cell maximum and integral of its excess."""
    x = n*n
    mu = mobius(2*x)

    def inverse(t):
        return sum(mu[k]*tent(x/(k*t)) for k in range(1, int(2*x/t)+1))

    b = [0]*(2*x+2)
    harmonic = Q(0)
    error = arb(0)
    for j in range(2, 2*x+1):
        harmonic += Q(1, j-1)
        points = {Q(j), Q(j-1)}
        points.update(Q(2*x, k) for k in range(2*x//j+1, 2*x//(j-1)+1))
        samples = [(t, inverse(t)) for t in sorted(points)]
        b[j] = ceil(n*max(g for _, g in samples))
        for (l, gl), (r, gr) in zip(samples, samples[1:]):
            # On this segment the inverse is alpha + beta/t.
            beta = (gl-gr)/(1/l-1/r)
            alpha = gl-beta/l
            gap = ball((b[j]-n*alpha)*(r-l))-ball(n*beta)*ball(r/l).log()
            require(gap > -arb("1e-50"), "negative segment integral")
            error += ball(harmonic)*gap
    b[1] = -sum(b[2:])
    return b, error


def ball(q):
    return arb(q.numerator)/q.denominator


def differences(b):
    a = [0]+[b[j]-b[j+1] for j in range(1, len(b)-1)]
    require(sum(j*v for j, v in enumerate(a)) == 0, "unbalanced factorial ratio")
    return a


def pieces(n, a):
    """All constant pieces on one period, keeping both sides of every jump."""
    jumps = {Q(0): 0, Q(1): 0, Q(1, n*n): 0}
    for j, v in enumerate(a):
        if v:
            for i in range(1, j):
                p = Q(i, j)
                jumps[p] = jumps.get(p, 0)+v
    points = sorted(jumps)
    value = 0
    for l, r in zip(points, points[1:]):
        value += jumps[l]
        required = n*max(tent(n*n*l), tent(n*n*r))
        yield l, r, value, required


def divides(n, b):
    """Check even composite r individually, with the exact row demand."""
    x = n*n
    for r in range(2, 2*x+1):
        supply = sum(b[r:2*x+1:r])
        need = max(0, min(2*n, 2*n**3//r)-max(n, n**3//r))
        require(supply >= need, f"divisibility at {n}, {r}")


def checks():
    lc = [1]
    for k in range(1, 2*24**2+1):
        lc.append(lcm(lc[-1], k))
    for n in range(2, 25):
        b = cumulative(n)
        a = differences(b)
        divides(n, b)
        p = prod(lc[2*n**3//j]//lc[n**3//j] for j in range(n+1, 2*n+1))
        top = prod(j**v for j, v in enumerate(b) if v > 0)
        bot = prod(j**(-v) for j, v in enumerate(b) if v < 0)
        require(top % (p*bot) == 0, "exact LCM multiple")
        if n <= 8:
            direct_b, error = direct(n)
            require(direct_b == b, "integer sweep vs rational inversion")
            numer = prod(factorial(j)**v for j, v in enumerate(a) if v > 0)
            denom = prod(factorial(j)**(-v) for j, v in enumerate(a) if v < 0)
            require(numer*bot == denom*top, "factorial expansion")
            area = Q(0)
            for l, r, v, need in pieces(n, a):
                require(v >= need, "real majorant")
                if v:
                    area += v*(1/l-1/r)
            require(abs(ball(area)-n**3*arb(2).log()-error) < arb("1e-45"), "period error")
    print("Exact LCM multiple: 2 <= N <= 24; rational maxima and every real cut through 8.")
    print("Cell integrals with harmonic weights match the first-period error within 1e-45.")
    # Invert the exact integer demands, omitting the real majorant.
    n = 4
    z = 2*n*n
    mu = mobius(z)
    need = [0]+[max(0, min(2*n, 2*n**3//r)-max(n, n**3//r)) for r in range(1, z+1)]
    b = [0]+[sum(mu[k]*need[j*k] for k in range(1, z//j+1)) for j in range(1, z+2)]
    require(all(sum(b[r::r]) == need[r] for r in range(1, z+1)), "exact inverse")
    bad = [(l, r, v) for l, r, v, _ in pieces(n, differences(b)) if v < 0]
    require(bad and bad[0] == (Q(2, 9), Q(5, 21), -1), "negative interval")
    l, r, v = bad[0]
    print(f"N={n} control: exact integer demands, but the floor sum is {v} on [{l}, {r}).")


def costs(n):
    b = cumulative(n)
    a = differences(b)
    divides(n, b)
    log_b = area = charged = absolute = arb(0)
    for j in range(2, len(a)):
        if a[j] or b[j]:
            lj = arb(j).log()
            log_b += b[j]*lj
            area += j*a[j]*lj
            charged += abs(a[j])*(1+lj)
            if a[j]:
                absolute += abs(a[j])*abs(arb(j+1).lgamma()-j*lj+j)
    charged += abs(a[1])
    absolute += abs(a[1])
    scale = n**3*arb(2).log()
    require(abs(log_b-area) < absolute < charged, "sum of absolute Stirling errors")
    require(area-scale > arb("0.0026954")*n*n, "first zero bound")
    return log_b/scale, area/scale, (area+charged)/scale


def moment():
    """Integrate a full period and its translates using Hurwitz zeta."""
    n = 4
    a = differences(cumulative(n))
    rho = acb.zeta_zero(1)
    other = acb(arb(3)/5, 24)
    transform = (3-2**rho-2**(1-rho))/(rho*(1-rho))
    lower = abs(transform)/(4*arb("1.5").zeta())
    require(arb("0.0026954") < lower < arb("0.0026955"), "first zero constant")
    cells = [(ball(l), ball(r), v) for l, r, v, _ in pieces(n, a) if v]
    area = sum(v*(r.digamma()-l.digamma()) for l, r, v in cells)
    main = sum(j*v*arb(j).log() for j, v in enumerate(a) if v)
    require(abs(area-main) < arb("1e-45"), "period integral at 1")
    for s in (rho, other):
        integral = sum(v*(s.zeta(l)-s.zeta(r)) for l, r, v in cells)/s
        predicted = s.zeta()*sum(v*arb(j)**s for j, v in enumerate(a) if v)/s
        require(abs(integral-predicted) < arb("1e-45"), "period Mellin transform")
        if s is rho:
            require(abs(integral) < arb("1e-45"), "zero annihilation")
        else:
            require(abs(integral) > arb("1e-4"), "planted point is not a zero")
    print("Period integrals at 1, first zero and 0.6+24i agree within 1e-45.")
    print("First zero: coefficient of N^2 in the lower bound (rounded):", show(lower, 12))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    ctx.prec = parser.parse_args().bits
    checks()
    moment()
    print("N  log2(multiple)/N^3  area/(N^3 log 2)  with absolute error charge")
    for size in (4, 8, 16, 32, 64, 128):
        print(size, *(show(v) for v in costs(size)), sep="  ")
