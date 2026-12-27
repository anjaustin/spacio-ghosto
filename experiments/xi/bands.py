# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Three bands of primes, 2k+3 integer sums. See journal/xi_bands.md."""

from argparse import ArgumentParser
from fractions import Fraction
from math import comb, isqrt, lcm

from flint import acb, arb, ctx

from budget import LAST, high_zeros, low_zeros, zero_counts
from check import require
from lcm import mellin, prefix, prime_logs, products


def primes(lo, hi):
    sieve = bytearray(b"\1")*hi
    for p in range(2, isqrt(hi-1)+1):
        if sieve[p]:
            sieve[p*p::p] = bytes((hi-1-p*p)//p+1)
    return [p for p in range(lo, hi) if sieve[p]]


def size(k):
    d = 2*k
    scale = 1 << (7*k+8)
    common = lcm(*range(1, d+3))
    return d, 1 << d, scale, common


def table(k, ps):
    """All accumulators after the first two use exactly the same three signs."""
    d, x, scale, _ = size(k)
    totals = [0]*(d+3)
    factor = scale/arb(2).log()
    for p in ps:
        base, multiplier = (x//2, 1) if p < x else (x, -3) if p < 2*x else (2*x, 2)
        require(base <= p < 2*base, "band")
        raw = (factor*arb(p).log()).floor().unique_fmpz()
        require(raw is not None, f"logarithm of {p}")
        v = int(raw)*x//p
        w = v*(p-base)//base
        if base == x:
            totals[0] += v+2*w
            totals[1] -= v
        elif base == 2*x:
            totals[0] -= 2*w
            totals[1] += 2*v
        for i in range(2, d+3):
            w = w*(p-base)//base
            totals[i] += multiplier*w
    require(max(map(abs, totals)) <= 4*x*6*(d+2)*scale, "counter size")
    return totals


def column(k, j, totals):
    d, x, scale, common = size(k)
    a, b = common//(d+1), common*(j+1)//((d+1)*(d+2))
    value = a*totals[0]+b*totals[1]-x*scale*(a+b)
    for i in range(j, d+1):
        div = (i+1)*(i+2)
        require(common % div == 0, "ramp denominator")
        coeff = (-1)**(i-j)*comb(d, j)*comb(d-j, i-j)
        value += coeff*(common//div)*totals[i+2]
    return Fraction(value, (1 << k)*scale*common)


def direct(k, j, terms, *, main=True):
    """Integrate the two slopes separately, using rational endpoints per prime."""
    d, x, _, _ = size(k)
    coeff = [(-1)**i*comb(d, j)*comb(d-j, i) for i in range(d-j+1)]

    def integral(lo, hi, a, b):
        lo = max(lo, 0)
        hi = min(hi, 1)
        if lo >= hi:
            return 0
        return sum(c*(a*Fraction(hi**(i+1)-lo**(i+1), i+1)
                      + b*Fraction(hi**(i+2)-lo**(i+2), i+2))
                   for i, c in enumerate(coeff, j))

    value = -arb(x)*((d+2)+(j+1))/((d+1)*(d+2)) if main else arb(0)
    for r, p in terms:
        s = Fraction(r, x)
        left = integral(s/2-1, s-1, 2-s, 2)
        right = integral(s-1, 2*s-1, 2*s-1, -1)
        area = (left+right)/s
        value += (arb(p).log()/arb(2).log())*area.numerator/area.denominator
    return value/(1 << k)


def bit_comparison(k, totals):
    """Compare the same middle columns on the two LCM products and prime table."""
    d, x, _, _ = size(k)
    m, scale = 1 << k, 1 << 96
    total = prefix(prime_logs(4*x, scale))[0]
    bits = {}
    for n in range(m, isqrt(2*x)+1):
        lo = sum(products(n, total))
        require(lo//scale == (lo+4*n**3-1)//scale, f"paired bit length {n}")
        bits[n] = lo//scale+1-2*n**3
    powers = []
    for p in primes(2, 2*m+1):
        r = p*p
        while r < 4*x:
            if r >= x//2:
                powers.append((r, p))
            r *= p
    width = k//k.bit_length()
    for j in range(k-width, k+width+1):
        numerator = sum(value*(n*n-x)**j*(2*x-n*n)**(d-j) for n, value in bits.items())
        weighted = Fraction(comb(d, j)*numerator, m**3*x**d)
        delta = weighted-column(k, j, totals)
        missing = direct(k, j, powers, main=False)
        error = arb(delta.numerator)/delta.denominator
        require(abs(error-missing) < arb("0.001") and error > arb("0.01"),
                f"paired bits versus prime powers at {k}/{j}")
    print(f"Paired bit lengths {m}..{max(bits)}: all {2*width+1} middle columns within "
          "0.001 after restoring the prime powers; all off by > 0.01 without them.")


def finite():
    print("  k   primes   counters   max over all columns    index")
    for k in range(2, 10):
        d, x, _, _ = size(k)
        ps = primes(x//2, 4*x)
        totals = table(k, ps)
        scores = [column(k, j, totals) for j in range(d+1)]
        if k <= 4:
            for j, value in enumerate(scores):
                approx = arb(value.numerator)/value.denominator
                loss = (d+5)*arb(2)**(-2*k-4)
                integral = direct(k, j, ((p, p) for p in ps))
                require(abs(integral-approx) < loss, f"tent integral {k}/{j}")
        worst, j = max((abs(v), i) for i, v in enumerate(scores))
        require(worst < 1, f"round {k}")
        print(f"{k:3} {len(ps):8} {len(totals):9} {float(worst):22.10f} {j:8}")
    require(abs(column(k, k, [2*v for v in totals])) > 1, "doubled weights")
    print("Direct rational integration agrees within the rounding bound for k=2..4.")
    print("Doubling the completed table makes the middle column fail at k=9.")
    bit_comparison(k, totals)


def remaining():
    c = arb(2).log()
    low = low_zeros(zero_counts())[1]+arb(4)/512**5
    high = high_zeros(LAST)
    require(4*(c*c-arb(1)/4).exp() < arb("5.25"), "longer Gaussian window")
    k = 9
    m = arb(1 << k)
    powers = 2*(2+2*k*(4/m)**(arb(1)/3))
    cap = ((arb(2).sqrt()*low+powers)/(2*k+1)+high/arb(2*k+1).sqrt())/c+1/(2*m)
    require(cap < arb("0.921"), "finite table bound")
    print("All columns for k=9..64: analytic cap < 0.921 (overlaps the sieve at 9).")
    d, x, scale, _ = size(64)
    bits = (4*x*6*(d+2)*scale).bit_length()+1
    storage = (bits*(d+3)+7)//8
    require(storage < 10*1024, "packed table")
    print(f"k=64: {d+3} signed counters, <= {bits} bits each, <= {storage} packed bytes.")


def moment(k, j, rho):
    # Expand at t=1 and integrate (1-t)^i by the beta integral. After i=256
    # the ratio in absolute value is below 0.6 for every power used here.
    require(abs(rho) < 50 and 0 <= j <= 2*k, "moment series")
    term = acb(1)
    total = term
    for i in range(ctx.prec):
        term *= (i-rho)*(2*k-j+1+i)/(2*(i+1)*(2*k+2+i))
        total += term
    err = arb(0, 2*abs(term))
    return 2**rho*(total+acb(err, err))/(2*k+1)


def adjoint(k, weights, rho, target):
    """Coefficients of (L* - rho)/(target - rho) on a Bernstein polynomial."""
    d = 2*k
    result = {}

    def add(j, v):
        result[j] = result.get(j, 0)+v/(target-rho)

    for j, w in weights.items():
        require(0 < j < d, "endpoint terms")
        add(j, -(1+rho)*w)
        for h, sign in [(j-1, -1), (j, 1)]:
            add(h, sign*(d-h)*w)
            add(h+1, sign*2*(h+1)*w)
    return result


def models():
    k = 256
    target = acb(arb(3)/5, 24)
    others = [target.conjugate(), target+arb(1)/32, target+acb(0, 1)/128,
              acb(arb(7)/8, 42), acb(arb(7)/8, -42)]
    weights = {k: acb(1)}
    for rho in others:
        weights = adjoint(k, weights, rho, target)
    require(max(abs(j-k) for j in weights) <= k//k.bit_length(), "central columns")
    exact = moment(k, k, target)
    for index, z in enumerate([target, *others]):
        got = sum(w*moment(k, j, z) for j, w in weights.items())
        require(abs(got-(exact if index == 0 else 0)) < arb("1e-32"), "adjoint isolation")
    print("11 middle columns at k=256 preserve one power and remove five others to < 1e-32.")

    # Rotate a conjugate pair until its middle integral vanishes exactly.
    k = 1024
    h = mellin(target)
    amplitude = -h*arb(2)**(k*(2*target.real-1))
    mid = amplitude*moment(k, k, target)
    phase = acb(0, 1)*mid.conjugate()/abs(mid)
    center = 2*(phase*mid).real
    neighbor = 2*(phase*amplitude*moment(k, k+1, target)).real
    require(abs(center) < arb("1e-25") and abs(neighbor) > arb("1e40"), "one-column control")
    print("Rotated pair at k=1024: middle column vanishes, adjacent magnitude > 1e40.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=384)
    args = parser.parse_args()
    require(args.bits >= 384, "expected at least 384 bits")
    ctx.prec = args.bits
    finite()
    remaining()
    models()
