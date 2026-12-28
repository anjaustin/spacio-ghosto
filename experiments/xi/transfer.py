# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Recover the prime and Mobius tents using only shorter Mobius sums."""

from argparse import ArgumentParser
from fractions import Fraction as Q
from functools import cache
from itertools import accumulate, combinations
from math import isqrt, prod

from flint import acb, arb, ctx

from check import require
from mass import prime_weights
from merges import show
from signed_carries import ball, mobius, tent


def variation(mu, power=2):
    """Maximum sum of powered changes, with every possible last cut."""
    scores = [(0, 0)]
    for value in accumulate(mu[1:]):
        best = max(cost+abs(value-start)**power for start, cost in scores)
        scores.append((value, best))
    return [v for _, v in scores]


def energy(mu, t):
    """Average over all shifts of the grid, computed both by pairs and by a sweep."""
    ratio = Q(t+1, t)
    h = ball(ratio).log()
    cuts = {}
    result = arb(0)
    for j, a in enumerate(mu[1:], 1):
        if not a:
            continue
        cuts[j/ratio] = cuts.get(j/ratio, 0)+a
        cuts[Q(j)] = cuts.get(Q(j), 0)-a
        result += a*a
        for i in range(int(j/ratio)+1, j):
            result += 2*mu[i]*a*(1-ball(Q(j, i)).log()/h)
    previous = min(cuts)
    value = 0
    area = arb(0)
    for z in sorted(cuts):
        area += value**2*ball(z/previous).log()
        value += cuts[z]
        previous = z
    require(value == 0 and abs(area/h-result) < arb("1e-55"), "grid energy")
    return result


def integral(z):
    """Integral over r >= 1 of T(z/r) dr."""
    if z <= Q(1, 2):
        return arb(0)
    x = ball(z)
    if z <= 1:
        return 2*x*(2*x).log()+1-2*x
    if z < 2:
        return x*((4/x).log()+1)-2
    return x*arb(2).log()


class Tents:
    def __init__(self, size):
        self.logs = [arb(0)]+[arb(j).log() for j in range(1, size+1)]
        self.gamma = arb.const_euler()

    @cache
    def integer(self, z):
        return sum((tent(z/j) for j in range(1, int(2*z)+1)), Q(0))

    @cache
    def difference(self, z):
        return sum(((self.logs[j]+self.gamma)*ball(tent(z/j))-integral(z/j)
                    for j in range(1, int(2*z)+1)), arb(0))

    @cache
    def pair(self, z):
        return sum((self.difference(z/j) for j in range(1, int(2*z)+1)), arb(0))

    def quadratic(self, x, a, b):
        """a,b contain only the two short lists, including a zero in slot 0."""
        linear = absolute = pair = arb(0)
        g = Q(0)
        for row in (a, b):
            for m, v in enumerate(row[1:], 1):
                if v:
                    term = v*self.difference(x/m)
                    linear += term
                    absolute += abs(term)
                    g += v*tent(x/m)
        # Collect the ordered pairs at their product before evaluating either kernel.
        products = {}
        for i, u in enumerate(a[1:], 1):
            if not u:
                continue
            for j, v in enumerate(b[1:], 1):
                if v and i*j <= 2*x:
                    products[i*j] = products.get(i*j, 0)+u*v
        for d, coeff in products.items():
            if coeff:
                pair -= coeff*self.pair(x/d)
                g -= coeff*self.integer(x/d)
        return g, linear, absolute, pair

    def mixed(self, x, row, logp):
        """Use one short inverse and the centered prime measure through z."""
        z = 2*x/len(row)
        require(z <= x/2, "short prime term must vanish")
        result = arb(0)
        for m, u in enumerate(row[1:], 1):
            if not u:
                continue
            t = x/m
            primes = sum((logp[n]*ball(self.integer(t/n))
                          for n in range(2, int(z)+1) if logp[n] > 0), arb(0))
            continuous = sum((integral(t/n)-ball(z)*integral(t/(n*z))
                              for n in range(1, int(2*t)+1)), arb(0))
            result += u*(self.difference(t)-primes+continuous-self.gamma*ball(self.integer(t)))
        return result


def short_row(y):
    """A discrete correction at y+1 removes the pole at 1."""
    row = mobius(y)
    value = sum(Q(row[n], n) for n in range(1, y+1))
    row.append(-(y+1)*value)
    require(sum(Q(row[n], n) for n in range(1, y+2)) == 0, "pole correction")
    return row


def multiply(rows, length):
    values = {1: Q(1)}
    for row in rows:
        nxt = {}
        for m, a in values.items():
            for n, b in enumerate(row[1:length//m+1], 1):
                if b:
                    nxt[m*n] = nxt.get(m*n, 0)+a*b
        values = nxt
    return values


def many(lengths):
    """Expand the subset formula coefficientwise, including the first omitted term."""
    edge = prod(y+1 for y in lengths)
    rows = [short_row(y) for y in lengths]
    one = [0]+[1]*edge
    approx = [Q(0)]*(edge+1)
    for size in range(1, len(rows)+1):
        for subset in combinations(rows, size):
            for n, value in multiply([*subset]+[one]*(size-1), edge).items():
                approx[n] += (-1)**(size-1)*value
    truth = mobius(edge)
    require(approx[:edge] == truth[:edge], "short inverse")
    defect = prod(truth[y+1]-row[y+1] for y, row in zip(lengths, rows))
    require(truth[edge]-approx[edge] == defect != 0, "first omitted coefficient")
    print(f"Cutoffs {lengths}: exact through {edge-1}, first omitted coefficient error {defect}.")


def repeat(y, k):
    """F_{j+1}=Q+(1-zeta Q)F_j. Clear the denominator at each step."""
    row = short_row(y)
    edge = (y+1)**k
    den = row[-1].denominator
    taps = [(n, int(a*den)) for n, a in enumerate(row) if a]
    f = [0]*(edge+1)
    for j in range(k):
        # This is 1-zeta F_j, scaled by den**j.
        residual = [0]*(edge+1)
        residual[1] = den**j
        for n, a in enumerate(f):
            if a:
                for m in range(n, edge+1, n):
                    residual[m] -= a
        f = [v*den for v in f]
        for n, a in taps:
            for m in range(1, edge//n+1):
                f[n*m] += a*residual[m]
    truth = mobius(edge)
    require(all(a == b*den**k for a, b in zip(f[:-1], truth)), "equal lengths")
    defect = truth[edge]-Q(f[edge], den**k)
    require(defect == (truth[y+1]-row[-1])**k != 0, "first missed product")
    print(f"{k} copies through {y}: exact through {edge-1}, first error {defect}.")
    return [v//den**k for v in f[:-1]]


def band_exponents():
    """Endpoint powers after paying for every dyadic frequency band."""
    for k, p, prime, expected in ((2, 6, 1, 0), (3, 2, 1, 0), (4, 2, 1, Q(2, 3)),
                                  (2, 3, 0, Q(-1, 2))):
        power = -2+Q(k-1+prime, 6)+k*(1-Q(1, p))
        require(power == expected, "variation exponents")
    for k, prime, expected in ((5, 0, -1), (8, 0, Q(-1, 2)), (10, 1, 0), (11, 1, Q(1, 6))):
        power = -1+Q(max(k-1+prime-4, 0), 6)
        require(power == expected, "twist exponents")


def corrected(y, s, row):
    # The normalized continuous correction is supported on [y,2y].
    poly = sum(a*n**(-s) for n, a in enumerate(row[1:], 1))
    u = sum(Q(a, n) for n, a in enumerate(row[1:], 1))
    return poly-ball(u)*y**(1-s)*(2**(2-s)-1)/(2-s)


def centers():
    # Large twists, a zeta zero and a nearby ordinary point exercise the same formula.
    points = [acb.zeta_zero(1), acb(arb(3)/5, 24), acb(-1, 1009)]
    rows = [(n, mobius(n)) for n in (13, 19, 23, 31)]
    require(sum(abs(corrected(n, acb(1), row)) for n, row in rows) < arb("1e-55"),
            "centering at the pole")
    for s in points:
        z = s.zeta()
        values = [corrected(n, s, row) for n, row in rows]
        lhs = sum((-z)**(k-1)*sum(prod(part) for part in combinations(values, k))
                  for k in range(1, len(rows)+1))
        require(abs(1-z*lhs-prod(1-z*v for v in values)) < arb("1e-50"), "subset expansion")
    print("Four continuous corrections vanish at 1; subset identity error < 1e-50 at three points.")


def main():
    band_exponents()
    inputs = (16, 32, 64, 128)
    size = 2*inputs[-1]**2
    logp, _ = prime_weights(size)
    full = mobius(size)
    tents = Tents(size)
    c = arb(2).log()
    total = arb(0)
    print("X   cutoff   squared variation   S(X)-Xlog2   linear   sum|linear|   quadratic")
    for n in inputs:
        x = Q(n*n)
        y = isqrt(2*n*n)
        row = mobius(y)
        v = variation(row)
        g, linear, absolute, pair = tents.quadratic(x, row, row)
        true_g = sum(full[d]*tent(x/d) for d in range(1, int(2*x)+1))
        true_prime = sum(logp[d]*ball(tent(x/d)) for d in range(2, int(2*x)+1))-c*int(x)
        require(g == true_g, "Mobius transfer")
        total += abs(linear+pair-true_prime)
        total += abs(tents.mixed(x, row, logp)-true_prime)
        require(absolute > abs(linear), "sum of absolute charges")
        print(int(x), y, v[-1], *(show(z) for z in (true_prime, linear, absolute, pair)), sep="  ")
        if n == 32:
            # 2X=2048; both exact decompositions must work with unequal cutoffs too.
            alt, l2, _, p2 = tents.quadratic(x, mobius(16), mobius(128))
            require(alt == true_g, "unequal lengths")
            total += abs(l2+p2-true_prime)
            changed = row.copy()
            changed[2] *= -1
            wrong, l3, _, p3 = tents.quadratic(x, changed, row)
            require(wrong != true_g and abs(l3+p3-true_prime) > 1, "altered inverse")
            # Alter a prime that neither short row reaches.
            require(logp[1009] > 0 and ball(tent(x/1009))*logp[1009] > 6, "altered prime")
            altered = true_prime+ball(tent(x/1009))*logp[1009]
            require(abs(linear+pair-altered) > 6, "prime control")
        if n == 128:
            # Here 2X = 32^3. Use the centered, three-list expansion.
            triple = repeat(32, 3)
            require(sum(triple[d]*tent(x/d) for d in range(1, size+1)) == true_g, "cubic tent")
            total += abs(sum(triple[d]*tents.difference(x/d) for d in range(1, size+1)
                             if triple[d])-true_prime)
    require(total < arb("1e-55"), "accumulated prime error")
    print("Exact Mobius tents; quadratic, mixed and cubic prime errors total < 1e-55.")
    print("Flipping mu(2) in one copy fails; doubling Lambda(1009) leaves both short rows unchanged.")
    row = mobius(1024)
    score = variation(row)[-1]
    energies = [energy(row, 2**r) for r in range(11)]
    require(all(0 < e < score for e in energies), "variation envelope")
    require(abs(energies[-1]-sum(map(abs, row))) < arb("1e-55"), "unit steps")
    print(f"Cutoff 1024, squared variation {score}; mean grid costs at T=1,2,4,...,1024:")
    print(*(show(e, 4) for e in energies))
    powers = [score, variation(row, 3)[-1], variation(row, 6)[-1]]
    require(powers[0]**3 >= powers[1]**2 >= powers[2], "decreasing variation norms")
    print("Maximum sums of powers 2, 3, 6 at 1024:", *powers)
    for lengths in ((13, 19), (7, 10, 13), (5, 6, 7, 8)):
        many(lengths)
    for k in (5, 8, 10):
        repeat(2, k)
    centers()


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    ctx.prec = parser.parse_args().bits
    main()
