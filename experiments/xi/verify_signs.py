# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Interval checks of the three signs, truncation errors and planted quartets."""

from argparse import ArgumentParser
from math import comb

from flint import acb, acb_series, arb, arb_series, ctx, fmpz

from check import pair, require
from primes import prime_powers
from signs import certificate, inputs, readings, sizes


def compression_error(m, length):
    rho = 3 + 2*arb(2).sqrt()
    return 4*m*400000*(arb(9)/4)**m/rho**length


def constants():
    a, b = arb(3)/2, arb(8)/5
    require(2 + arb.const_euler() - (4*arb.pi()).log() < arb(1)/20, "zero sum")
    require(26/(5*(1-arb(2)**(-arb(4)/5))) < 13, "odd powers")
    odd = 13*a**4/(2*b**3)*(a/b)**14*(arb(7)/8)**15
    tail = (arb(5)/8)**35*(35*arb(64).log()+2)
    require(odd + tail + 3*arb(2)**(-16) < arb("0.44"), "prime error")
    t = 5*arb.pi()/2
    require((t.sinh()/t).sqrt() < 20 and 1-2**(-arb(1)/13) > arb(1)/20,
            "gamma and eta bounds")
    error = max(compression_error(m, (m+1)//2+12) for m in (35, 36))
    require(error < arb("0.003") and (arb(37)/35)*(arb(9)/4)**2 < 3+2*arb(2).sqrt(),
            "compression error and two-step ratio")
    print(f"Prime bound: odd powers {odd.str(9)}, cutoff {tail.str(9)}")
    print(f"Integer approximation bound at m=35,36: <= {error.str(9)}")


def transform(g, n, h, *, four=False):
    """Unanchored readings from the Taylor series g(z) about 2-z."""
    require(g.prec > h+n+1, "insufficient Taylor order")
    coeff = [1-r*g[r] for r in range(h, h+n+2)]
    return [2*(arb(3)/2)**h*sum(comb(j, r)*(-3)**r*coeff[r] for r in range(j+1))
            for j in range(n-2 if four else n-1, n+2)]


def prime_series(s, m, split):
    """Prime zeta series by Möbius inversion, optionally summing small primes directly."""
    cutoff = 256 if split else 1
    terms = [(-s*arb(p).log()).exp() for p, r in prime_powers(cutoff) if p == r]
    degree = m//4+4 if split else 2*m+20
    g = sum(terms)
    for d in range(1, degree+1):
        mu = int(fmpz(d).moebius_mu())
        if mu:
            large = (d*s).zeta().log() + sum((1-v**d).log() for v in terms)
            g += mu*large/d
    # Bound the omitted derivative on Re(s)=3/2, then integrate the kernel there.
    if split:
        t = arb(3)*(degree+1)/2 - 1
        bound = 4*arb(cutoff)**(-t)*(arb(cutoff).log()/t + 1/t**2)
    else:
        bound = 2*arb(2)**(-3*arb(degree-1)/2)
    return g, 5**m*bound/2


def prime_checks(k, s):
    n, h, m, _ = sizes(k)
    first, second = [prime_series(s, m, split) for split in (False, True)]
    v, w = [transform(g, n, h) for g, _ in (first, second)]
    cutoff = 3**h*5**(n+1)*(m*arb(64).log()+2)/arb(8)**m
    require(first[1]+second[1] < arb("1e-14"), "Möbius truncations")
    for x, y in zip(v, w):
        require(abs(x-y) < first[1]+second[1], "split prime sum")
    values = [x+arb(0, first[1]+cutoff) for x in v]
    require(all(abs(x-(-1)**j) < arb("0.004") for j, x in enumerate(values, n-1)),
            "finite prime readings")
    print(f"k={k} finite primes: " + "  ".join(x.str(10) for x in values))
    # The shifted prime series multiply individual prime weights by p^(-shift).
    base, err = first
    half, half_err = prime_series(s+arb(1)/2, m, False)
    reversed_signs = transform(base+half, n, h)
    require(all(abs(x+(-1)**j)+err+half_err+2*cutoff < arb("0.004")
                for j, x in enumerate(reversed_signs, n-1)), "square-root weight")
    wave, wave_err = prime_series(acb_series([acb(arb(9)/4, 2), -1]), m, False)
    require(wave.prec > m, "truncated shifted prime series")
    real_part = arb_series([wave[i].real for i in range(m+1)])
    adjusted = [x+arb(0, err+wave_err/2+2*cutoff) for x in transform(base+real_part/2, n, h)]
    require(adjusted[0] < 0 and (adjusted[1] > 0 > adjusted[2] if k < 7
                                 else adjusted[1] < 0 < adjusted[2]), "oscillating weight")
    if k == 7:
        print("k=4..7 weights 1+1/sqrt(p): all +-+")
        print("k=7 weights 1+cos(2 log p)/(2 p^(1/4)): " + "  ".join(x.str(9) for x in adjusted))


def compact_series(length):
    weights, exponents, scale = inputs(length)
    z = arb_series([0, arb(1)/scale])
    for r, b in enumerate(exponents, 1):
        require(abs(arb(r).log()*scale-b) < 2, "rational log bound")
    top = sum(w*(b*z).exp() for w, b in zip(weights, exponents))
    return (top/(2-(exponents[1]*z).exp())).log()


def quartet(n, h, height, shift):
    inverse = [1/acb(arb(3)/2+d, height) for d in (-shift, shift)]
    return [4*sum(((arb(3)*u/2)**h*(1-3*u)**j).real for u in inverse)
            for j in (n-1, n, n+1)]


def round_checks(k, bits):
    n, h, m, length = sizes(k)
    ctx.prec, ctx.cap = 3*m+bits, m+1
    s = arb_series([2, -1])
    if k <= 7:
        prime_checks(k, s)
    reference = transform(s.zeta().log(), n, h)
    approximation = compact_series(length)
    compressed = transform(approximation, n, h)
    error = max(abs(x-y) for x, y in zip(reference, compressed))
    require(error < compression_error(m, length), "analytic compression bound")
    require(max(map(abs, compressed)) < arb("1e-12"), "integer signs")
    normalized = [x+(-1)**j for j, x in enumerate(compressed, n-1)]
    require(certificate(normalized, 1) > 0, "integer inequality")
    if k <= 8:
        values, denominator = readings(k)
        for j, (x, v) in enumerate(zip(compressed, values), n-1):
            require((x+(-1)**j).overlaps(arb(v)/denominator), "exact recurrence")
    print(f"k={k} max change from log zeta to integer approximation: {error.str(8)}")
    if k <= 8:
        # Compare a genuine change to the Taylor series with the four spectral terms.
        t, d = arb(237)/100, arb(1)/4
        _, a, b = pair(t, d)
        x = (s-arb(1)/2)**2
        altered = transform(approximation+(1+a*x+b*x*x).log(), n, h)
        delta = [u-v for u, v in zip(altered, compressed)]
        for v, w in zip(delta, quartet(n, h, t, d)):
            require(v.overlaps(w) and abs(v-w) < arb("1e-40"), "quartet formula")
        changed = [(-1)**j + v for j, v in enumerate(altered, n-1)]
        require(changed[0] < 0 < changed[1] and (changed[2] > 0 if k == 8 else changed[2] < 0),
                "three-sign control")
        if k == 8:
            require(certificate(changed, 1) < 0, "integer inequality after addition")
            print("k=8 after adding a quartet at 2.37: " + "  ".join(x.str(8) for x in changed))


def height_checks():
    t = arb(3*10**12)
    rate = 3/(2*t**2*(t/(arb(3)/2)).log())
    require(rate < arb("6e-27"), "extra smoothing rate")
    for k in range(4, 97):
        n = 1 << k
        gap = 4*k*(t/6).log() - 3*(n+1)/(2*t**2)
        require(gap > 0 if k <= 95 else gap < 0, "height bound")
    print(f"Using the published height 3e12: rate bound {rate.str(10)}, rounds 4..95")
    # A toy sequence with just the alternating term and one added quartet.
    for k in (95, 96):
        n, h, _, _ = sizes(k)
        extra = (6*(n+1)+10**27-1)//10**27
        plain, smooth = [quartet(n, exponent, t+1, arb(49)/100) for exponent in (h, h+extra)]
        require(max(map(abs, smooth)) < arb("1e-4000"), "smoothed high quartet")
        require(max(map(abs, plain)) < arb("1e-1800") if k == 95 else min(plain) > arb("1e870"),
                "unsmoothed high quartet")
        print(f"k={k} toy quartet, middle contribution: {plain[1].str(8)};"
              f" after {extra} averages: {smooth[1].str(8)}")


def single_bit():
    # Exact change in each reading from adding 2^-34200 to coefficient 762.
    def change(k, offset):
        n, h, _, _ = sizes(k)
        i = 762-h
        return arb(2*3**h*(-3)**i*comb(n+offset, i))/2**(34200+h)

    earlier = max(change(k, 1) for k in range(4, 95))
    later = change(95, -1)
    require(earlier < arb("0.000001") and later > 7000, "single-bit example")
    print(f"Adding 2^-34200 to v_762: largest shift through k=94 {earlier.str(8)},"
          f" smallest at k=95 {later.str(8)}")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=512, help="guard bits above 3m")
    bits = parser.parse_args().bits
    ctx.prec = bits
    constants()
    height_checks()
    single_bit()
    for k in range(4, 11):
        round_checks(k, bits)
