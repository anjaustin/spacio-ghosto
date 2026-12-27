# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Moving-center tests using elementary terms, log gamma and finite prime sums."""

from argparse import ArgumentParser
from math import isqrt

from flint import acb, arb, arb_poly, arb_series, ctx

from check import factor, first_negative, require


def prime_powers(k):
    for p in range(2, k+1):
        if all(p % d for d in range(2, isqrt(p)+1)):
            m = p
            while m <= k:
                yield p, m
                m *= p


def entries(k):
    """Hankel part and diagonal allowance; the expansion is in u, not s."""
    require(k >= 3, "cutoff below 3")
    n = k*(k-1).bit_length()  # k ceil(log2 k)
    ctx.cap = 2*n+1
    radius = arb(k*k)/2
    s = arb(1)/2 + arb_series([k*k, radius]).sqrt()
    arch = (s.log() + (s-1).log() - s*arb.pi().log()/2 + (s/2).lgamma()).derivative()
    terms = list(prime_powers(k))
    prime_sum = sum(arb(p).log()*(-s*arb(m).log()).exp() for p, m in terms)
    g = arch - s.derivative()*prime_sum
    require(g.prec >= 2*n, "truncated prime series")
    h = [(-1)**j * g[j] for j in range(1, 2*n)]
    b = radius.sqrt()
    y = b-arb(1)/2
    error = radius/(2*b) * arb(k)**(-y) * (arb(k).log()/y + 1/y**2)
    require(error > 0, "tail bound")
    return h, 2*n*error, len(terms)


def check_filter(k):
    """Check the Chebyshev identity and the bounds used in the argument."""
    x = arb_poly([0, 1])
    prev, cur = arb_poly([]), arb_poly([1])
    for _ in range(1, k):
        prev, cur = cur, 2*(2*x-1)*cur-prev
    g = x*cur*(arb(1)/k)
    require(g.degree() == k and g[0].is_zero(), "filter degree")
    require(sum(abs(v) for v in g(2*x).coeffs()) < 11**k, "coefficient bound")
    for height in (1, 10, 20, 112, 1024):
        delta = arb(1)/4
        t = acb(height, -delta)
        w = k*k/(k*k+t*t)
        r = (k+acb(0, 1)*t)/(k-acb(0, 1)*t)
        v = g(w)
        require(v.overlaps((r**k-r**(-k))/(acb(0, 4)*t)), "filter identity")
        require(delta/(abs(t)*(1+abs(t)**2)) < abs(v) < arb(2).exp()/abs(t),
                "filter bounds")


def run(k):
    h, allowance, count = entries(k)
    _, pivots = factor(h, allowance)
    require(all(d > 0 for d in pivots), f"nonpositive prime test at {k}")
    check_filter(k)
    hits = []
    for height in (10, 20):
        # Controlled addition to the same table; keep the prime tail unchanged.
        t = acb(height, -arb(1)/4)
        z = (arb(k*k)/2)/(k*k+t*t)
        changed = [v + 2*(z**j).real for j, v in enumerate(h, 2)]
        _, bad = factor(changed, allowance)
        hits.append(first_negative(bad))
    print(f"{k:2} {len(pivots):3} {count:2}  {allowance.str(7):<26} positive"
          f"  {hits[0] or '-':>2} {hits[1] or '-':>2}")
    return hits


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=1024)
    ctx.prec = parser.parse_args().bits
    print(f"Arb: {ctx.prec} bits. Last columns: first negative pivot after adding delta=1/4.")
    print(" k   n  #  diagonal allowance         xi        T=10 20")
    results = {k: run(k) for k in range(3, 33)}
    first = [min(k for k, hits in results.items() if hits[j]) for j in range(2)]
    require(first == [16, 26], "first failing cutoffs")
    require(results[16] == [7, None] and results[32] == [10, 13], "addition controls")
