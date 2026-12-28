# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Sharing binomial carries and the weighted lower bound in xi_lmm_reflect.md."""

from argparse import ArgumentParser
from math import comb, factorial, gcd, lcm, prod

from flint import acb, arb, ctx

from check import require
from merges import show


def split(n, j, reuse=False):
    """Return top, two factorial denominators. Use the mirrored row once."""
    y = 2*n**3//j
    donor = n+1 if reuse else 3*n+1-j
    a = 2*n**3//(3*donor)
    if 5*j > 9*n and a > y//2:
        return y, a, y-a
    return y, y//2, y//2


def multiple(n, j, reuse=False):
    y, a, b = split(n, j, reuse)
    if a+b == y:
        return comb(y, a)
    require(a+b+1 == y, "odd central top")
    return comb(y, a)*(b+1)


def exact():
    through = 40
    lc = [1]
    for r in range(1, 2*through**2+1):
        lc.append(lcm(lc[-1], r))
    for n in range(2, through+1):
        entries = []
        joint = []
        for j in range(n+1, 2*n+1):
            row = lc[2*n**3//j]//lc[n**3//j]
            y, a, b = split(n, j)
            factor = multiple(n, j)
            require(factor*factorial(a)*factorial(b) == factorial(y), "factorial ratio")
            entries.append(row)
            joint.append(factor)
        target = prod(entries)
        require(prod(joint) % target == 0, f"joint divisibility at {n}")
        if n == 8:
            require(entries[-1]//gcd(entries[-1], joint[-1]) == 37, "missing prime in row 16")
            require(joint[0] % 37 == 0 and entries[0] % 37 != 0, "spare prime in row 9")
            broken = prod(multiple(n, j, True) for j in range(n+1, 2*n+1))
            require(target//gcd(target, broken) == 37, "double use of the same spare prime")
    print(f"Exact factorial and LCM divisibility: 2 <= N <= {through}.")
    print("N=8: row 16 needs row 9's spare 37. Using it twice leaves a deficit of 37.")


def powers():
    # Legendre's sum uses every prime power. Check the inequalities at every
    # integer r in the band, including composites, with interval differences.
    for n in (8, 19, 50, 127, 256, 512, 1024):
        x = n*n
        first = x//2+1
        delta = [0]*(2*x+2)
        for j in range(n+1, 2*n+1):
            y, a, b = split(n, j)
            for k, sign in ((y, 1), (a, -1), (b, -1)):
                for d in range(1, k//first+1):
                    delta[first] += sign
                    delta[k//d+1] -= sign
        supplied = 0
        for r in range(first, 2*x+1):
            supplied += delta[r]
            demand = min(2*n, 2*n**3//r)-max(n, n**3//r)
            require(supplied >= demand, f"carry deficit at {n}, {r}")
    print("Every integer in the band: N=8, 19, 50, 127, 256, 512, 1024.")


def costs():
    print("N  separate bits/N^3  shared bits/N^3")
    for n in (8, 40, 256, 1024):
        separate = shared = arb(0)
        for j in range(n+1, 2*n+1):
            y, a, b = split(n, j)
            top = arb(y+1).lgamma()
            separate += top-2*arb(y//2+1).lgamma()
            shared += top-arb(a+1).lgamma()-arb(b+1).lgamma()
        scale = n**3*arb(2).log()
        require(shared < separate, "strict savings")
        print(n, show(separate/scale), show(shared/scale), sep="  ")


def constants():
    c = arb(2).log()
    tau = (arb(4)/3).root(4)/2
    lower = 2*c-(arb(4)/3).log()**2/(4*c)
    require(1 < 2*tau < 3*tau < 2 < 4*tau, "price breakpoints")
    for k in (2, 3):
        last = 1+arb(k+1).log()-sum((1+(arb(k+1)/i).log())/i for i in range(2, k+1))
        require(0 < last < 1+c, "price maximum")
    for left, high in ((2, 5), (3, 7), (4, None)):
        bound = (3/tau).log() if high is None else sum(arb(1)/k for k in range(2, high+1))
        require((1+c)*bound < 1+(left/tau).log(), "large-top slope")
    require((2-tau)*(1+c) < 4*c, "two large parts")

    def integral(f, a, b):
        v = acb.integral(f, a, b)
        require(v.is_finite() and 0 in v.imag and v.real.rad() < arb("1e-40"), "quadrature")
        return v.real

    # Integrate the actual density against the two pieces of the tent.
    points = [tau, arb(1), 2*tau, 3*tau, arb(2)]
    demand = arb(0)
    for j, k in enumerate((1, 1, 2, 3)):
        def price(u, analytic):
            weight = 1+(u/tau).log(analytic=analytic)
            for i in range(2, k+1):
                weight -= (1+(u/(i*tau)).log(analytic=analytic))/i
            return weight*(2-1/u if j == 0 else 2/u-1)
        demand += integral(price, points[j], points[j+1])
    require(abs(demand/c-lower) < arb("1e-36"), "weighted demand constant")

    def entropy(s, analytic):
        y = 2/s
        a = 2/(3*(3-s))
        b = y-a
        return a*(y/a).log(analytic=analytic)+b*(y/b).log(analytic=analytic)

    shared = 2*(arb(9)/5).log()+integral(entropy, arb(9)/5, 2)/c
    require(arb("1.35644") < lower < shared < arb("1.38126") < 2*c, "order of constants")
    print("Limiting costs in units of N^3 bits:")
    print("  weighted lower bound", show(lower, 12))
    print("  mirrored construction", show(shared, 12))
    print("  separate construction", show(2*c, 12))
    w0 = ((27/(4*arb.pi())).log()-arb.const_euler())/2
    graph = (c+2*w0)*3/arb(2).sqrt()+(arb(3)/2).log()/2*(arb(2).sqrt()+arb(1)/2)
    require(0 < graph < arb("2.257"), "scalar graph comparison constant")
    print("Separate external graph comparison: square-root coefficient < 2.257")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    ctx.prec = parser.parse_args().bits
    exact()
    powers()
    costs()
    constants()
