# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Arithmetic frequency screening for the signed comparison. See xi_frequencies.md."""

from argparse import ArgumentParser
from fractions import Fraction as Q
from math import comb, factorial

from flint import acb, acb_poly, arb, ctx

from check import require
from merges import show
from signed_carries import ball, mobius, tent


def exponents():
    b = arb(3).sqrt()-1
    d = 3*(1-b)/(2-b)
    v = d*(b-arb(1)/2)/(1-d/2)
    q = d*(b-arb(1)/2)/(1+b*(1-d))
    require(abs(v-(21-12*arb(3).sqrt())) < arb("1e-50"), "variation exponent")
    require(abs(q-(2*arb(3).sqrt()-3)/4) < arb("1e-50"), "cell exponent")
    # Sawtooth, endpoint, and pole terms in the finite approximation to zeta.
    require(arb.pi()/(2*arb.pi()-2)+arb(3)/2 < 3, "screen margin")
    print(f"Maxima at b={show(b, 12)}: variation {show(v, 12)}, cells {show(q, 12)}.")


def boxes(t, h, logs):
    """Approximate sum_{n<=T} n^-s in [1/2,1] x [h,h+1] by a Taylor polynomial."""
    order = 36
    center = acb(arb(3)/4, arb(2*h+1)/2)
    coeff = [acb(0)]*(order+1)
    for ln in logs:
        value = (-center*ln).exp()
        coeff[0] += value
        for k in range(1, order+1):
            value *= -ln/k
            coeff[k] += value
    radius = arb(3)/5
    z = radius*arb(t).log()
    tail = t*z.exp()*z**(order+1)/factorial(order+1)
    require(tail < arb("1e-14"), "Taylor degree insufficient")
    return center, acb_poly(coeff), tail


def flag(t, h, beta, model, multiplier=None):
    """Certify a lower bound on the entire box or a small value in one subbox."""
    center, poly, tail = model
    unit = arb(t)**(-ball(beta))
    pending = [(beta, Q(1), Q(h), Q(h+1), 0)]
    while pending:
        a, b, l, r, depth = pending.pop()
        z = acb(arb(ball((a+b)/2), ball((b-a)/2)), arb(ball((l+r)/2), ball((r-l)/2)))
        value = poly(z-center)+acb(arb(0, tail), arb(0, tail))
        if multiplier is not None:
            value *= multiplier(z)
        if abs(value) > 3*unit:
            continue
        if abs(value) < 4*unit:
            return True
        require(depth < 48, "unresolved box")
        if b-a >= r-l:
            mid = (a+b)/2
            pending.extend([(a, mid, l, r, depth+1), (mid, b, l, r, depth+1)])
        else:
            mid = (l+r)/2
            pending.extend([(a, b, l, mid, depth+1), (a, b, mid, r, depth+1)])
    return False


def screen():
    levels = (Q(3, 5), Q(7, 10), Q(4, 5), Q(9, 10))
    print("Raw unit intervals marked before padding; thresholds 3 and 4 times T^-beta.")
    print("T   beta=.6  .7  .8  .9")
    control = False
    for t in (32, 64, 128, 256):
        logs = [arb(n).log() for n in range(1, t+1)]
        counts = [0]*len(levels)
        for h in range(t, 2*t):
            model = boxes(t, h, logs)
            for k, beta in enumerate(levels):
                marked = flag(t, h, beta, model)
                counts[k] += int(marked)
                if beta == Q(4, 5) and not marked and not control:
                    a = arb(7)/4
                    for j in range(t):
                        planted = acb(a.log(), (2*j+1)*arb.pi())/arb(2).log()
                        if not (h < planted.imag < h+1):
                            continue
                        require(ball(beta) < planted.real < 1, "height control")
                        for multiplicity in (1, 2):
                            def multiplier(s):
                                return (1+a*2**(-s))**multiplicity
                            require(abs(multiplier(planted)) < arb("1e-50"), "inserted zero")
                            require(flag(t, h, beta, model, multiplier), "missed inserted zero")
                        control = (t, h)
                        break
        print(t, *counts, sep="  ")
    require(control, "no clear box for control")
    t, h = control
    print(f"T={t}, [{h},{h+1}], beta=.8: clear, then marked with one or two inserted zeros.")


def taper(z):
    """Coefficients in z of the piece containing z, on [1/2,4)."""
    if 1 <= z < 2:
        return [Q(1)]+[Q(0)]*5
    a, b = (Q(2), Q(-1)) if z < 1 else (Q(-1, 2), Q(2))
    return [sum(c*comb(k, j)*a**j*b**(k-j)
                for k, c in ((3, 10), (4, -15), (5, 6)) if j <= k) for j in range(6)]


def pieces(y):
    """Exact polynomials in z=v/Y for the tapered g, one per half-step in v."""
    mu = mobius(8*y)
    u = [Q(0)]
    for k in range(1, len(mu)):
        u.append(u[-1]+Q(mu[k], k))
    values = [sum(mu[k]*tent(Q(i, 2*k)) for k in range(1, i+1))
              for i in range(y, 8*y+1)]
    result = []
    variation = Q(0)
    for i, (left, right) in enumerate(zip(values, values[1:]), y):
        l, r = Q(i, 2*y), Q(i+1, 2*y)
        slope = 2*u[i]-3*u[i//2]+u[i//4]
        require(slope == 2*(right-left), "neighboring Mobius sums")
        if 1 <= l < 2:
            variation += abs(right-left)
        w = taper(l)
        a, b = left-l*y*slope, y*slope
        coeff = [a*v+b*t for v, t in zip(w+[Q(0)], [Q(0)]+w)]
        result.append((l, r, coeff))
    return result, variation


def projection(y):
    """Parseval prices *all* the omitted derivatives, including frequencies above the run."""
    polys, variation = pieces(y)
    energy = Q(0)
    ends = []
    for l, r, coef in polys:
        # Integrate |z G'(z)|^2 dz/z exactly. Collect endpoint terms in the Mellin integral.
        for j in range(1, len(coef)):
            for k in range(1, len(coef)):
                energy += (j*k*coef[j]*coef[k]*(r**(j+k)-l**(j+k))/(j+k))
        ends.append((ball(l).log(), ball(r).log(),
                     [(ball(c*l**k), ball(c*r**k)) for k, c in enumerate(coef)]))
    print(f"Y={y}, exact half-step slopes and energy; variation on [Y,2Y] {show(ball(variation))}.")
    print("H   upper allowance for variation of all omitted modes on [Y,2Y] (rounded up)")
    tail = ball(energy)
    modes = [acb(0)]
    for h in range(1, 257):
        ih = acb(0, h)
        recip = [1/(k-ih) for k in range(7)]
        total = acb(0)
        for l, r, coefficients in ends:
            zl, zr = (-ih*l).exp(), (-ih*r).exp()
            total += sum((b*zr-a*zl)*w for (a, b), w in zip(coefficients, recip))
        c = total/(2*arb.pi())
        modes.append(c)
        tail -= 4*arb.pi()*h*h*abs(c)**2
        require(tail > 0, "negative derivative tail")
        if h in (16, 64, 256):
            allowance = (arb(2).log()*tail).sqrt()
            upper = (allowance*10**8).ceil().unique_fmpz()
            require(upper is not None and allowance < arb(upper)/10**8, "upper rounding")
            print(f"{h}   {show(arb(upper)/10**8)}")
    cell_bounds(y, polys, modes, tail)


def cell_bounds(y, polys, modes, tail):
    """Bound the summed cell oscillation of the remainder, with the actual log weights."""
    x = 16*y
    series = acb_poly(modes)

    def residual(v):
        z = v/y
        coef = polys[int(2*v)-y][2]
        actual = ball(sum(c*z**k for k, c in enumerate(coef)))
        return actual-2*series(acb(0, ball(z).log()).exp()).real

    sampled = sum_weights = arb(0)
    for j in range(9, 17):
        l, r = Q(x, j), Q(x, j-1)
        lo = hi = residual(l)
        for v in [r]+[Q(i, 2) for i in range(int(2*l)+1, int(2*r)+1)]:
            value = residual(v)
            lo, hi = lo.min(value), hi.max(value)
        weight = 1+arb(j).log()
        sampled += (hi-lo)*weight
        sum_weights += weight
    uniform = 2*sum_weights*(tail/(arb.pi()*(len(modes)-1))).sqrt()
    variation = (1+arb(16).log())*(tail*arb(2).log()).sqrt()
    require(0 < sampled < uniform < variation, "cell oscillation bounds")
    lower = int((sampled*10**6).floor().unique_fmpz())
    upper = int((uniform*10**6).ceil().unique_fmpz())
    print(f"X={x}, cells 9..16, H=256: weighted residual oscillations sum between "
          f"{show(arb(lower)/10**6, 6)} and {show(arb(upper)/10**6, 6)}.")


def no_rightmost():
    # On [-2pi,0] the total norm cost of the exponential Taylor tails is < 1.
    pi = arb.pi()
    constant = (2-(pi/8).exp())*(-11*pi/8).exp()/arb(2).sqrt()
    require(constant > arb(1)/250, "infinite model norm")
    log_x = 2**20
    j = 10
    lower = (arb(3)/4-arb(2)**(-j-2))*log_x-32*j+constant.log()/arb(2).log()
    require(lower > arb("0.749")*log_x, "infinite model size")
    print("No largest growth exponent: at X=2^(2^20) a peak exceeds X^.749.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    ctx.prec = parser.parse_args().bits
    exponents()
    screen()
    projection(64)
    no_rightmost()
