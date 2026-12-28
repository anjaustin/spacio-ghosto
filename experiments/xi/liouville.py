# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Running prime-factor parity and a smoothed divisor identity. See xi_liouville.md."""

from argparse import ArgumentParser
from array import array
from fractions import Fraction
from math import comb, factorial, isqrt, prod

from flint import acb, arb, ctx

from check import require


def bounds(k):
    start = 4**k
    return start, 4*k*start


def labels(k):
    """Entry n is lambda(n) times the product of its odd-exponent primes above k^2."""
    _, x = bounds(k)
    a = array("i", [0])*(x+1)
    for p in range(2, isqrt(x)+1):
        if not a[p]:
            # Any prime factor will do. Overwrite these factors from left to right.
            a[p*p::p] = array("i", [p])*((x-p*p)//p+1)
    a[1] = 1
    for n in range(2, x+1):
        p = a[n] or n
        z = -a[n//p]
        if p > k*k:
            z = z*p if z % p else z//p
        a[n] = z
    return a


def sign(z):
    return 1 if z > 0 else -1


def prime_flags(x):
    flags = bytearray(b"\1")*(x+1)
    flags[:2] = b"\0\0"
    for p in range(2, isqrt(x)+1):
        if flags[p]:
            flags[p*p::p] = bytes((x-p*p)//p+1)
    return flags


def scores(k, a):
    start, x = bounds(k)
    prime = prime_flags(x)
    by_class = array("i", [0])*(x+1)
    walk = changed = separate = singles = 0
    area = energy = grouped = halfway = altered = 0
    for n in range(start+1, x+1):
        b, step = abs(a[n]), sign(a[n])
        walk += step
        changed += step*sign(a[b])
        separate += 2*by_class[b]*step+1
        by_class[b] += step
        area += abs(walk)
        energy += walk*walk
        grouped += separate
        if n > x//2:
            singles += prime[n]
        halfway += (walk+singles)**2+singles
        altered += changed*changed
    require(separate == sum(s*s for s in by_class), "last sum of squares")
    require(area*area <= (x-start)*energy, "Cauchy-Schwarz")
    return area, energy, grouped, halfway, altered


def factors(n):
    p = 2
    while p*p <= n:
        while not n % p:
            yield p
            n //= p
        p += 1
    if n > 1:
        yield n


def check_pairs(k, a, totals):
    start, x = bounds(k)
    entries = []
    primes = set()
    for n in range(start+1, x+1):
        fs = list(factors(n))
        odd = {p for p in fs if p > k*k and fs.count(p) % 2}
        primes.update(odd)
        s = (-1)**len(fs)
        small = (-1)**sum(p <= k*k for p in fs)
        require(s*prod(odd) == a[n], "trial division")
        entries.append((n, s, small, odd))

    full = grouped = altered = 0
    for m, u, v, b in entries:
        for n, r, s, c in entries:
            weight = x+1-max(m, n)
            full += weight*u*r
            altered += weight*v*s
            if b == c:
                require(u*r == v*s, "same group after changing large primes")
                grouped += weight*u*r
    require((full, grouped, altered) == (totals[1], totals[2], totals[4]), "ordered pairs")

    if k == 1:
        # Average the actual square sum over every large-prime sign assignment.
        ps = sorted(primes)
        total = 0
        for mask in range(1 << len(ps)):
            negative = {p for i, p in enumerate(ps) if mask >> i & 1}
            walk = 0
            for _, _, small, b in entries:
                walk += small*(-1)**len(negative & b)
                total += walk*walk
        require(total == grouped*(1 << len(ps)), "sign average")


def merges(k, a, totals):
    """Merge labels one prime at a time; B has the sign from the prime removed."""
    start, x = bounds(k)
    label = [abs(z) for z in a]
    prime = prime_flags(x)
    energy, grouped = totals[1:3]
    correlation = arb(0)
    ratio = Fraction(1)
    up = down = 0
    for p in range(k*k+1, x+1):
        if p == x//2+1:
            require(grouped == totals[3], "halfway identity")
        if not prime[p]:
            continue
        even, odd = [0]*(x+1), [0]*(x+1)
        dot = total = 0
        for t in range(start+1, x+1):
            b, s = label[t], sign(a[t])
            if b % p:
                dot += s*odd[b]
                even[b] += s
            else:
                b //= p
                label[t] = b
                require(s == -sign(a[t//p]), "prime dilation sign")
                dot -= s*even[b]
                odd[b] -= s
            total += dot
        r = Fraction(2*total, grouped)
        require(-1 <= r < 1, "merge correlation")
        correlation += arb(r.numerator)/r.denominator
        ratio *= 1-r
        grouped -= 2*total
        up += r < 0
        down += r > 0
    require(grouped == energy and ratio == Fraction(energy, totals[2]), "merge product")
    print(f"  k={k}: {up} increases, {down} decreases, sum r_p "
          f"{correlation.str(9, radius=False)}, E/G {ratio}")


def cutoff(k):
    """Exact survival probabilities for a sum of k independent uniforms."""
    start, x = bounds(k)
    h, width = x//2, 2*start
    den = factorial(k)*width**k
    coeff = [(-1)**i*comb(k, i) for i in range(k+1)]
    w = [den-sum(c*max(0, t-h-i*width)**k for i, c in enumerate(coeff))
         for t in range(x+1)]
    require(w[h] == den and w[x] == 0, "cutoff endpoints")
    require(all(u >= v for u, v in zip(w, w[1:])), "cutoff monotonicity")
    require(all(w[t]+w[x+h-t] == den for t in range(h, x+1)), "cutoff reflection")
    return [arb(num)/den for num in w]


def filtered(k, planted):
    """Check a finite rearrangement both with the true signs and with a double zero."""
    start, x = bounds(k)
    a, w = labels(k), cutoff(k)
    multiplier = Fraction(7, 4) if planted else Fraction(0)
    c, lam = [0], [0]
    for n in range(1, x+1):
        c.append(1 if n % 2 else -1)
        lam.append(Fraction(sign(a[n])))
        for m, factor in ((2, 2*multiplier), (4, multiplier**2)):
            if not n % m:
                c[n] += factor*(1 if (n//m) % 2 else -1)
                lam[n] -= factor*lam[n//m]

    # The product of the two modified Dirichlet series has unchanged coefficients.
    conv = [0]*(x+1)
    for d in range(1, x+1):
        for j in range(1, x//d+1):
            conv[d*j] += lam[d]*c[j]
    for m in range(1, isqrt(x)+1):
        conv[m*m] -= 1
        if 2*m*m <= x:
            conv[2*m*m] += 2
    require(not any(conv), "square coefficient identity")

    if planted:
        s = acb((arb(7)/4).log(), arb.pi())/arb(2).log()
    else:
        s = acb.zeta_zero(1)
    scale = arb(multiplier.numerator)/multiplier.denominator
    eta = (1-acb(2)**(1-s))*s.zeta()
    require(abs(eta*(1+scale*acb(2)**(-s))**2) < arb("1e-40"), "zero check")
    if planted:
        require(abs(eta) > arb("0.01"), "planted factor is necessary")

    power = [acb(0)]+[acb(n)**(-s) for n in range(1, x+1)]
    left = [z*q.numerator/q.denominator for z, q in zip(power, lam)]
    right = [z*q.numerator/q.denominator for z, q in zip(power, c)]
    terms = [left[d]*sum(right[j]*w[j*d] for j in range(1, x//d+1))
             for d in range(1, x+1)]
    squares = sum(power[m*m]*w[m*m] for m in range(1, isqrt(x)+1))
    squares -= 2*sum(power[2*m*m]*w[2*m*m] for m in range(1, isqrt(x//2)+1))
    require(abs(sum(terms)-squares) < arb("1e-40"), "smoothed identity")
    split = start//4 if planted else start
    old = abs(sum(terms[:split]))
    total = abs(squares)
    require(old < total/10, "finite cutoff effect")
    name = "inserted double zero" if planted else "first zeta zero"
    print(f"  {name}: |d <= {split} part| {old.str(8, radius=False)}, "
          f"|whole| {total.str(8, radius=False)}")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    ctx.prec = parser.parse_args().bits
    print("Liouville signs, reset at N=4^k; last index X=4kN; small primes through k^2.")
    print("k   X   sum |walk|   sum walk^2   grouped squares   at X/2   changed sum walk^2")
    for k in range(1, 10):
        a = labels(k)
        totals = scores(k, a)
        if k <= 3:
            check_pairs(k, a, totals)
        print(k, bounds(k)[1], *totals, sep="   ")
    print("Trial division and all ordered pairs through k=3; all sign assignments at k=1.")
    print("Successive prime merges, excluding unchanged scores from the two counts:")
    for k in range(1, 5):
        a = labels(k)
        merges(k, a, scores(k, a))
    print("Exact divisor convolutions and interval checks of the smoothed sums at k=4:")
    filtered(4, False)
    filtered(4, True)


if __name__ == "__main__":
    main()
