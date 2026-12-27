# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Two products of LCM quotients straddling a power of two. See journal/xi_lcm.md."""

from argparse import ArgumentParser
from math import comb, factorial, lcm, prod

from flint import acb, arb, arb_poly, arb_series, ctx

from check import require
from locate import model
from primes import prime_powers
from signs import sizes
from verify_signs import transform


def prime_logs(limit, scale):
    """At r=p^a store floor(scale*log2(p)); leave all other entries zero."""
    weights = [0]*(limit+1)
    composite = bytearray(limit+1)
    factor = scale/arb(2).log()
    for p in range(2, limit+1):
        if composite[p]:
            continue
        composite[2*p::p] = b"\1"*(limit//p-1)
        lo = scale if p == 2 else (factor*arb(p).log()).floor().unique_fmpz()
        require(lo is not None, f"ambiguous rounding at {p}")
        r = p
        while r <= limit:
            require(weights[r] == 0, f"duplicate power {r}")
            weights[r] = int(lo)
            r *= p
    return weights


def prefix(weights):
    """Cumulative log2 LCM and reciprocal-weight sums, using integer additions."""
    total, reciprocal = [0], [0]
    for r in range(1, len(weights)):
        w = weights[r]
        total.append(total[-1]+w if w else total[-1])
        reciprocal.append(reciprocal[-1]+w//r if w else reciprocal[-1])
    return total, reciprocal


def products(n, total):
    cube = n**3

    def row(j):
        return total[2*cube//j]-total[cube//j]

    common = sum(row(j) for j in range(n+1, 2*n))
    return common+row(2*n), common+row(n)


def tent(x, total, reciprocal):
    """Sum T(x/r) log2(p) over r=p^a, with the two slopes handled separately."""
    return (2*(total[x]-total[x//2])-x*(reciprocal[x]-reciprocal[x//2])
            +2*x*(reciprocal[2*x]-reciprocal[x])-(total[2*x]-total[x]))


def exact_checks(through, weights, total, reciprocal, scale):
    """Rebuild both products by gcd/lcm, independent of the prime-power sieve."""
    lc = [1]
    for r in range(1, 2*through**2+1):
        lc.append(lcm(lc[-1], r))
    for n in range(1, through+1):
        x, cube = n*n, n**3
        terms = []
        for j in range(n, 2*n+1):
            top = 2*cube//j
            q, rem = divmod(lc[top], lc[cube//j])
            require(rem == 0, f"LCM division at {n},{j}")
            require(factorial(top) % (factorial(top//2)**2*q) == 0, "factorial multiple")
            terms.append(q)
        right, left = prod(terms[1:]), prod(terms[:-1])
        require(right < 1 << cube <= left and (n == 1 or left > 1 << cube), f"product at {n}")
        central = comb(2*cube, cube)
        require((right**2 < central) == (n not in (2, 3)), f"central comparison at {n}")
        if n >= 8:
            require(central % (right**2) and right**2 % central, "incomparable divisors")
        for value, lo in zip((right, left), products(n, total), strict=True):
            if value & (value-1) == 0:
                require(lo == scale*(value.bit_length()-1), "power of two")
            else:
                v = arb(value).log()/arb(2).log()*scale
                require(lo < v < lo+2*cube, f"LCM enclosure at {n}")
        # Check the tent and both signed fractional-part corrections in integers.
        direct, error, carry = 0, 0, 1
        for r in range(2, 2*x+1):
            p = lc[r]//lc[r-1]
            if p == 1:
                continue
            if (x//r) % 2:
                carry *= p
            if 2*r <= x:
                continue
            count = min(2*n, 2*cube//r) - max(n, cube//r)
            numerator = 2*r-x if r <= x else 2*x-r
            delta = cube % r if r <= x else -(2*cube % r)
            require(count*r == n*numerator+delta, f"rounding at {n},{r}")
            direct += numerator*(weights[r]//r)
            error += (1 if r <= x else 2)*x
        require(abs(direct-tent(x, total, reciprocal)) <= 2*error, "tent prefix")
        require(carry*factorial(x//2)**2 == factorial(x), f"factorial identity at {n}")
    print(f"Exact gcd/lcm products, rounding identities and factorial check: 1..{through}.")


def scan(through, scale):
    weights = prime_logs(2*through**2, scale)
    total, reciprocal = prefix(weights)
    exact_checks(min(through, 32), weights, total, reciprocal, scale)
    print("   N   bits below (right)   bits above (left)   D(2 log N)    right bias    left bias")
    for n in range(1, through+1):
        x, cube = n*n, n**3
        r, l = products(n, total)
        # Each of n rows sums at most 2*x nonnegative log weights rounded down.
        right = (arb(r+cube, cube)/scale-cube)*arb(2).log()/x
        left = (arb(l+cube, cube)/scale-cube)*arb(2).log()/x
        require(right < 0 and (n == 1 or left > 0), f"straddling at {n}")
        if n >= 4:
            require(2*x*right < -arb(2*cube+1).log(), "central binomial lower bound")
        if n not in {2, 10, 100, 500, through}:
            continue
        # Per term at most (2+2*x) grid units, even with a signed slope.
        s = arb(tent(x, total, reciprocal), 2*x*(2+2*x))/scale
        d = (s-x)*arb(2).log()/n
        below, above = -right*x/arb(2).log(), left*x/arb(2).log()
        print(f"{n:4}   {below.str(12, radius=False):>18}   {above.str(12, radius=False):>17}"
              f"   {d.str(8, radius=False):>11}   {(right-d).str(8, radius=False):>11}"
              f"   {(left-d).str(8, radius=False):>10}")
        for value in (below, above, d, right-d, left-d):
            require(value.rad() < arb("1e-9"), "display precision")
        if n == 1000:
            require(439286 < below < 439287 and 283583 < above < 283584, "bit gaps")
    print(f"Certified P_N < 2^(N^3) < P'_N throughout 2..{through}; P_1=1, P'_1=2.")
    if through >= 4:
        print(f"Squared right product below central binomial throughout 4..{through}; "
              "above at 2 and 3.")


def mellin(s):
    return (3-2**s-2**(1-s))/(s*(1-s))


def constants():
    c, g, pi = arb(2).log(), arb.const_euler(), arb.pi()
    mass = (27/(4*pi)).log()-g
    # Independently sum the first 100 trivial-zero terms in the ramp at 2.
    tail = arb(0, arb(4)**(-100)/3)
    a = 2*(1+g-c)-(2*pi).log()+sum(arb(4)**(-j)/(2*j*(2*j+1)) for j in range(1, 101))+tail
    require(mass.overlaps(3*(2+g-(4*pi).log())-2*a), "total mass")
    require(0 < mass < arb("0.188"), "room below 1/4")
    # The two-label energy of [1,2) in the external comparison.
    cross = 2*c-3*(arb(3)/2).log()
    energy = 2*c-(g+(2*pi).log()+cross)/2
    require((2*energy).overlaps(mass) and 3*mass/arb(2).sqrt() < arb("0.398"),
            "two-row comparison")
    print(f"Tent mass {mass.str(18)}; margin to 1/4 {(arb(1)/4-mass).str(16)}.")
    print(f"External comparison: sqrt(x) coefficient {(3*mass/arb(2).sqrt()).str(15)}.")


def primitive(poly, rate):
    """Find Q such that (exp(-rate*t) Q(t))' = exp(-rate*t) poly(t)."""
    q = [arb(0)]*(poly.degree()+2)
    for i in range(poly.degree(), -1, -1):
        q[i] = ((i+1)*q[i+1]-poly[i])/rate
    return arb_poly(q)


def integrate_tent(v, q1, q2, step):
    """Integrate g(t) K(t-v) using both exponential pieces and the cutoff t=0."""
    def anti(t, sign):
        t = t.max(arb(0))
        a = ((-v/2)-t).exp()*q1(t)
        b = ((v/2)-2*t).exp()*q2(t)
        return 2*a-b if sign < 0 else 2*b-a

    return anti(v, -1)-anti(v-step, -1)+anti(v+step, 1)-anti(v, 1)


def bridge():
    """Compare the integral inversion, including its endpoints, with a Taylor series."""
    n, h, m, _ = sizes(4)
    old_cap = ctx.cap
    try:
        ctx.cap = m+1
        step = arb(2).log()
        data = [(arb(r).log(), arb(p).log(), arb(r)) for p, r in prime_powers(32)]
        series = sum(arb_series([0, t]).exp()*weight/(t*r**2) for t, weight, r in data)
        expected = transform(series, n, h, four=True)
    finally:
        ctx.cap = old_cap

    p, root, stop = arb(3)/2, arb(2).sqrt(), 6
    for j, target in enumerate(expected, n-2):
        poly = arb_poly([0]*(h-1)+[2*p**h*comb(j, i)*(-3)**i/factorial(h+i-1)
                                    for i in range(j+1)])
        g = (arb(1)/4-p**2)*poly+2*p*poly.derivative()-poly.derivative().derivative()
        q1, q2 = primitive(g, 1), primitive(g, 2)

        def f(t):
            t = t.max(arb(0))
            return (-p*t).exp()*poly(t)

        def shifted(i):
            return sum(weight*f(t-i*step)/r.sqrt() for t, weight, r in data)

        integral = arb(0)
        for i in range(-stop, stop+1):
            val = sum(weight*integrate_tent(t-i*step, q1, q2, step)/r.sqrt()
                      for t, weight, r in data)
            require(abs(val-(3*shifted(i)-root*(shifted(i-1)+shifted(i+1)))) < arb("1e-25"),
                    f"corner jumps at {j},{i}")
            integral += val/root**abs(i)
        boundary = sum(shifted(s*stop)-root*shifted(s*(stop+1)) for s in (-1, 1))/root**stop
        recovered = 2*p**h*(-2)**j - (integral-boundary)
        require(abs(recovered-target) < arb("1e-25") < abs(boundary), f"finite inversion at {j}")
    print("Four readings on prime powers <= 32: integral inversion agrees with Taylor to 1e-25; "
          "dropping boundaries fails.")


def perturb(weights):
    """Alter the log weights in place. Each term loses less than 2.5 grid units."""
    for r in range(2, len(weights)):
        if weights[r]:
            log_r = arb(r).log()
            factor = 1+(2*log_r).cos()/(2*arb(r).sqrt().sqrt())
            value = (weights[r]*factor).floor().unique_fmpz()
            require(value is not None, f"ambiguous altered weight at {r}")
            weights[r] = int(value)


def controls():
    """Change the arithmetic weights, then change the zero model separately."""
    scale = 1 << 80
    weights = prime_logs(2*100**2, scale)
    perturb(weights)
    total, _ = prefix(weights)
    misses = []
    for n in range(2, 101):
        gap = products(n, total)[0]-n**3*scale
        # Two downward roundings lose less than 1.5+1 grid units per term.
        if gap > 0:
            misses.append(n)
        else:
            require(gap+5*n**3 < 0, f"uncertain altered weight comparison at {n}")
    require(len(misses) == 45 and misses[0] == 4, "altered positive weights")
    print(f"Altered prime-power weights: first right product failure at {misses[0]} "
          f"({len(misses)} failures through 100).")
    near = acb(arb(3)/5, 24)
    far = acb(arb(9)/10, (4*abs(2-near)**2-(arb(11)/10)**2).sqrt())
    first = acb.zeta_zero(1)
    for planted in ([near], [near, far]):
        ratio, fit = model(first, planted, 24)
        require(ratio > 23 and abs(fit-near) < arb("1e-20"), "planted fit")
        # On the log scale the largest real part controls growth. Take opposite phases.
        z = planted[-1]
        angle = mellin(z).arg()
        for turn in (0, 1):
            t = ((2*10000+turn)*arb.pi()-angle)/z.imag
            change = -2*sum((mellin(w)*((w-arb(1)/2)*t).exp()).real
                            for p in planted for w in (p, 1-p.conjugate()))
            require(change > 100 if turn else change < -100, "opposite tent excursions")
        print(f"Model with {len(planted)} quartet(s): E/V > 23, fit 0.6+24i; "
              f"tent changes of both signs beyond 100 (leading beta {z.real.str(2, radius=False)}).")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--through", type=int, default=1000)
    parser.add_argument("--bits", type=int, default=256)
    parser.add_argument("--places", type=int, default=96, help="fractional binary places")
    args = parser.parse_args()
    require(args.through >= 2 and args.bits >= args.places+96 and args.places >= 80,
            "expected through >= 2 and bits >= places+96 >= 176")
    ctx.prec = args.bits
    scan(args.through, 1 << args.places)
    constants()
    bridge()
    controls()
