# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Bit counts on sparse blocks, local zero isolation and long-run controls."""

from argparse import ArgumentParser
from itertools import groupby
from math import lcm, prod

from flint import acb, arb, ctx

from check import require
from lcm import mellin, perturb, prefix, prime_logs, products


def block(m):
    return range(m, m+m//m.bit_length().bit_length()+1)


def gaps(weights, scale, through, altered=False):
    """Enclose the unused bits, including all downward rounding in the sieve."""
    total = prefix(weights)[0]
    bits = {}
    for n in range(2, through+1):
        lo = products(n, total)[0]
        # There are <= 2*n^3 terms, each losing < 1 or < 2.5 grid units.
        hi = lo+(5 if altered else 2)*n**3
        require(lo//scale == (hi-1)//scale, f"ambiguous bit length at {n}")
        bits[n] = n**3-1-lo//scale
    return bits


def arithmetic(places):
    through = 1000
    scale = 1 << places
    weights = prime_logs(2*through**2, scale)
    bits = gaps(weights, scale, through)
    lc = [1]
    for r in range(1, 2*32**2+1):
        lc.append(lcm(lc[-1], r))
    for n in range(2, 33):
        p = prod(lc[2*n**3//j]//lc[n**3//j] for j in range(n+1, 2*n+1))
        require(bits[n] == n**3-p.bit_length(), "direct bit length")
    require(all(0 <= b < n*n for n, b in bits.items()), "two-sided bit budget")
    print("Bit lengths certified for 2..1000, with exact integer agreement through 32.")
    print("  power   complete blocks   last base range   sum of unused bits / sum of N^2")
    for d in (1, 2, 3):
        m = 2
        while block(m)[-1]**d <= through:
            ns = [u**d for u in block(m)]
            error = sum(abs(bits[n]) for n in ns)
            budget = sum(n*n for n in ns)
            require(error < budget, f"block at {m}, d={d}")
            m += 1
        print(f"{d:7}   {m-2:15}   {m-1:5}..{block(m-1)[-1]:<7}   {error} / {budget}")
    perturb(weights)
    changed = gaps(weights, scale, through, altered=True)
    runs = []
    for fits, group in groupby(changed, key=lambda n: changed[n] >= 0):
        seq = list(group)
        runs.append((fits, seq[0], seq[-1]))
    require(runs[-3:] == [(True, 161, 361), (False, 362, 778), (True, 779, 1000)],
            "altered sequence")
    require(all(changed[n] > n*n for n in block(800)), "large unused capacity")
    print("Altered weights: fits 161..361, misses 362..778, fits 779..1000.")
    print("Every altered index in the block 800..1000 fits with > N^2 unused bits.")


def stencil(steps):
    """Multiply two-point translation operators, explicitly retaining every evaluation."""
    terms = [(arb(0), acb(1))]
    for h, a, b in steps:
        terms = [(x, a*v) for x, v in terms]+[(x+h, b*v) for x, v in terms]
    return terms


def isolate(target, others, cutoff):
    steps = []
    for z in others:
        h = arb.pi()/abs(z.imag-target.imag) if abs(z.imag) > cutoff else arb(1)/cutoff**2
        jump = (z*h).exp()
        scale = (target*h).exp()-jump
        a, b = -jump/scale, 1/scale
        if abs(z.imag) > cutoff:
            require(abs(a)+abs(b) <= 1, "contractive high-frequency step")
        steps.append((h, a, b))
    return stencil(steps)


def average(upper):
    steps = []
    for z in upper:
        h = arb.pi()/z.imag
        x = (h*z.real).exp()
        steps.append((h, x/(1+x), 1/(1+x)))
    return stencil(steps)


def filters():
    """Use a close pair, an equal height, a growth tie and a high quartet."""
    half = arb(1)/2
    target = acb(arb(1)/10, 24)
    far = acb(arb(2)/5, (4*abs(2-(target+half))**2-(arb(11)/10)**2).sqrt())
    upper = [target, target+acb(0, arb(2)**(-16)), acb(arb(23)/100, 24),
             far, acb(arb(49)/100, 3*10**12+1)]
    others = upper[1:]+[z.conjugate() for z in upper]
    signed = isolate(target, others, 64)
    positive = average(upper)
    require(all(w.real > 0 and w.imag == 0 for _, w in positive), "positive average")
    require(abs(sum(w for _, w in positive)-1) < arb("1e-100"), "average mass")
    require(max(x for x, _ in signed) < arb("0.002"), "short isolation interval")
    require(max(x for x, _ in positive) < arb("0.5"), "averaging interval")
    # Check the actual sum of translated real values, independently of the multipliers.
    t = arb(1200)
    modes = [(z, -mellin(z+half)) for z in upper+[target]]  # repeated target
    lower = [(z, -mellin(z+half)) for z in [-v.conjugate() for v in upper+[target]]]

    def signal(u, terms):
        return 2*sum((coef*(z*u).exp()).real for z, coef in terms)

    def apply(weights, terms):
        return sum(w*signal(t+x, terms) for x, w in weights)

    wanted = -2*mellin(target+half)*(target*t).exp()
    require(abs(signal(t, modes)) > abs(wanted)*10**150, "larger interfering modes")
    require(abs(apply(signed, modes)/wanted-1) < arb("1e-60"), "signed isolation")
    require(abs(apply(signed, modes+lower)/wanted-1) < arb("1e-30"), "reflected terms")
    require(abs(apply(positive, modes)) < arb("1e-50"), "annihilation")
    both = [signal(t+x, modes+lower) for x, _ in positive]
    require(min(both) < -abs(wanted) and max(both) > abs(wanted), "two signs")
    print(f"Signed shifts: {len(signed)} evaluations across < 0.002; "
          "target recovered to relative error < 1e-60 before reflections, < 1e-30 with them.")
    print(f"Positive shifts: {len(positive)} evaluations across < 0.5; "
          "right modes average to < 1e-50 in magnitude, both signs present.")


def one_pair():
    """Count model indices between the two quarter thresholds near a late crossing."""
    half, j = arb(1)/2, 1000
    z = acb(arb(1)/10, 24)
    modes = [(s, mellin(s+half)) for s in (z, -z.conjugate())]
    h = modes[0][1]
    x = (((j+half)*arb.pi()-h.arg())/(2*z.imag)).exp()
    width = x**(1-2*z.real)/(8*z.imag*abs(h))
    lo, hi = (int(b.floor().unique_fmpz()) for b in (x-width, x+width))
    t = 2*(x+arb(0, 2*width)).log()
    require(-2*sum((s*v*(s*t).exp()).real for s, v in modes) > 0, "monotone crossing")

    def value(n):
        t = 2*arb(n).log()
        return -2*sum((v*(s*t).exp()).real for s, v in modes)

    def above(level):
        a, b = lo, hi
        require(value(a) < level < value(b), "crossing bracket")
        while b-a > 1:
            mid = (a+b)//2
            y = value(mid)
            require(y < level or y > level, "ambiguous crossing")
            if y > level:
                b = mid
            else:
                a = mid
        return b

    count = above(half/2)-above(-half/2)
    require(abs(count/width-1) < arb("1e-8"), "single pair width")
    print(f"Quartet at 0.6+24i, crossing {j}: {count} model straddles; "
          "width prediction within 1e-8 relative.")


def no_maximum():
    """An infinite quartet model with beta tending to 3/4. See the uniform tail proof."""
    base = 2**16
    require(arb(3)-arb(2)**(arb(3)/4)-arb(2)**(arb(1)/4) > arb("0.12"), "numerator")
    error = 6*(arb(1)/(base-1)+arb(1)/255)*(arb(1)/4).exp()
    require(error < arb("0.031"), "all other right pairs")
    require(arb("0.1")*(arb(1)/2).cos()-error > arb("0.05"), "sign margin")
    print("Infinite model, no rightmost zero: j, log2(start), lower bound on run length")
    for j in (1, 4, 10, 20):
        level = 96*2**j
        t = 2*level*arb(2).log()
        a, height = arb(1)/4-arb(2)**(-j-2), base**j
        z = acb(a, height)
        weight = mellin(z+arb(1)/2)
        size = (a*t).exp()/height**2
        require(size > 1000 and arb("0.1") < abs(weight)*height**2 < 6, "dominant pair")
        # Certify each entire phase interval; use a small angle for the actual cosine.
        phase = (weight*acb(0, height*t).exp()).arg()
        for sign in (-1, 1):
            turn = arb.pi()*(2 if sign == -1 else 3)
            u = (turn-phase)/height
            require(0 < u < 1-arb(1)/(2*height), "phase correction")
            angle = phase+height*u+arb(arb(1)/4, arb(1)/4)
            require(-sign*angle.cos() > arb("0.87"), "whole phase interval")
        print(f"  {j:2}  {level:10}  2^{level-16*j-2} - 1 indices of each sign")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=1024)
    parser.add_argument("--places", type=int, default=96)
    args = parser.parse_args()
    require(args.bits >= max(1024, args.places+128) and args.places >= 80,
            "expected bits >= max(1024, places+128) and places >= 80")
    with ctx.workprec(args.places+128):
        arithmetic(args.places)
    ctx.prec = args.bits
    filters()
    one_pair()
    no_maximum()
