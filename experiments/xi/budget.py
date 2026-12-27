# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Bounds for every ordinary LCM block starting through 2^64. See xi_budget.md."""

from argparse import ArgumentParser
from array import array
from itertools import compress
from math import isqrt

from flint import acb, arb, ctx

from check import require
from gaps import block, gaps
from lcm import mellin, perturb, prefix, prime_logs, products, tent
from scale import HEIGHT


START = 8192
LAST = 1 << 64
SPLIT = 10**14
REL = 5000  # denominator of the relative psi allowance
LARGE_REL = 40000


def decompose(weights, scale, altered):
    """Measure the tent and the centered rounding on exactly the same block."""
    total, reciprocal = prefix(weights)
    c = arb(2).log()
    budget = sum(n*n for n in block(800))
    tent_sq, round_sq = arb(0), arb(0)
    for n in block(800):
        # Allow three units per log weight and one further unit when dividing
        # by r, independently of the sign of the slope in the tent.
        x = n*n
        s = arb(tent(x, total, reciprocal), 2*x*(3+2*x))/scale
        right, left = products(n, total)
        mean = arb(right+left, 12*n**3)/(2*scale)
        tent_sq += ((s-x)*c)**2
        round_sq += ((mean-n*s)*c/n)**2
    d, r = (v/budget for v in (tent_sq, round_sq))
    require(0 < r < arb("0.01")**2, "centered fractional parts")
    require(d > 1 if altered else 0 < d < arb("0.2")**2, "tent displacement")
    label = "altered" if altered else "original"
    print(f"  {label} block 800 RMS: tent {d.sqrt().str(8, radius=False)}, "
          f"centered rounding {r.sqrt().str(8, radius=False)}.")


def small_products():
    """Keep one lower bound per eight arguments, using chords of log2."""
    scale = 1 << 24
    stop = block(START)[-1]
    limit = 2*stop**2
    step = 8
    require(limit < 2**28 and limit % step == 0, "size of prefix sieve")
    grid = 1 << 14
    factor = scale/arb(2).log()
    require(factor/(8*grid**2) < 1, "interpolation error")
    table = [0, 0]
    for k in range(2, 2*grid+1):
        if k & (k-1):
            value = (arb(k).log()*factor).floor().unique_fmpz()
            require(value is not None, f"log grid at {k}")
            table.append(int(value))
        else:
            table.append((k.bit_length()-1)*scale)

    odd = bytearray(b"\1")*(limit//2)
    odd[0] = 0
    for p in range(3, isqrt(limit)+1, 2):
        if odd[p//2]:
            odd[p*p//2::p] = bytes((limit-p*p)//(2*p)+1)
    sums = array("Q", [0])*(limit//step+1)

    def add(p):
        shift = max(0, p.bit_length()-15)
        k, rest = divmod(p, 1 << shift)
        weight = shift*scale+table[k]+((table[k+1]-table[k])*rest >> shift)
        r = p
        while r <= limit:
            sums[(r+step-1)//step] += weight
            r *= p

    add(2)
    for p in compress(range(1, limit, 2), odd):
        add(p)
    del odd
    total = 0
    for i, weight in enumerate(sums):
        total += weight
        sums[i] = total

    # Compare the coarse intervals with an independent, finer sieve on an overlap.
    require(max(block(m)[-1] for m in range(2, START)) <= stop, "prefix coverage")
    fine = 1 << 96
    weights = prime_logs(2*1000**2, fine)
    spare = gaps(weights, fine, 1000)
    require(all(0 <= b < n*n for n, b in spare.items()), "first thousand")
    for n in range(800, stop+1):
        cube = n**3
        lo, hi = cube//step, 2*cube//step
        approx = sum(sums[hi//j]-sums[lo//j] for j in range(n+1, 2*n+1))
        # Each endpoint misses at most seven integers. In each difference the
        # two omissions have opposite signs. Per term, the chord loses <3 units.
        err = (step-1)*28*n*scale+6*cube
        lower = cube-1-(approx+err)//scale
        upper = cube-1-(approx-err)//scale
        if n <= 1000:
            require(lower <= spare[n] <= upper, f"overlap at {n}")
        else:
            require(0 <= lower <= upper < n*n, f"prefix at {n}")
    print(f"Direct sieve: 0 <= B_N < N^2 for 2..{stop}; two enclosures agree on 800..1000.")
    print(f"  B_{stop} in [{lower}, {upper}]; sieve limit {limit}.")
    del sums
    decompose(weights, fine, altered=False)
    perturb(weights)
    decompose(weights, fine, altered=True)
    altered = gaps(weights, fine, 1000, altered=True)
    budget = sum(n*n for n in block(800))
    error = sum(abs(altered[n]) for n in block(800))
    require(error > budget, "altered block should fail")
    print(f"Altered weights: block 800 fails, {error} > {budget}.")


# Coefficients in millionths for a majorant of |t-1/3| on [0,1].
COS = (187257, 68657, 26732, 31225, 23363, 13381, 11573, 6403)
SIN = (-189768, -24763, -26359, -20922, -6013, -4972, -3746, 469)


def majorant():
    amplitudes = [arb(a*a+b*b).sqrt()/10**6 for a, b in zip(COS, SIN, strict=True)]
    curvature = (2*arb.pi())**2*sum(h*h*c for h, c in enumerate(amplitudes, 1))
    cells = 2048
    loss = curvature/(8*cells**2)
    for k in range(cells+1):
        t = arb(k)/cells
        value = arb(298200)
        for h, (a, b) in enumerate(zip(COS, SIN, strict=True), 1):
            angle = 2*h*t
            value += a*angle.cos_pi()+b*angle.sin_pi()
        gap = value/10**6-abs(t-arb(1)/3)
        require(gap > loss, f"trigonometric majorant at {k}")
    print(f"Rounding majorant certified over {cells} cells, including both jump limits.")
    return amplitudes


def middle_rounding(m, b, amplitudes):
    """Sum near-integer derivative costs and count the gaps by prime mass."""
    a = 1+arb(1)/b
    e = arb(1)/REL
    high, low = a*a*(1+e), 1-e
    # On [n,n+1] we have n >= (1-1/m)y, including the last partial cell.
    norm = arb(m)/b*(1+arb(1)/b+arb(1)/(3*b*b))*(1-arb(1)/m)**2
    result = (3+5*e)/2*arb("0.2982")+2*e+arb(1)/m**2
    for h, amplitude in enumerate(amplitudes, 1):
        j = 3*h
        interior = sum(arb(j)/k for k in range(j+1, 2*j))
        pieces = 3*(high-low/2+(high-low)*interior)/norm
        theta = (2*pieces/(3*arb.pi())).sqrt()
        require(0 < theta < arb(1)/2, "derivative split")
        near = arb(0)
        for k in range(j, 2*j+1):
            left = j if k == j else k-theta
            right = 2*j if k == 2*j else k+theta
            near += 3*j*((1+e)/left-low/right)
        result += amplitude*(near+2*pieces/(arb.pi()*theta))
    return result


def centered_rounding(kappa):
    """Weighted RMS bound for log(sqrt(P P')) - n S(n^2), divided by n^2."""
    m, b, a = arb(SPLIT), 7, arb(5)/4
    cut = 10**5
    degree, delta = cut**2, arb(1)/cut
    require(12*a*a*degree/m < arb(1)/2 and 2*a**4 < 3*arb.pi(), "derivative range")
    log2m = m.log()/arb(2).log()
    require(1+(1+log2m).log()/arb(2).log() < b, "width at the split")
    size = (2*a*a*m*m).log()
    gram = 3*a*(kappa*size*(a*a+2*(1+m.log()))*b/m).sqrt()
    coeff = (1+arb(cut).log())/arb.pi()+1/arb.pi()**2
    mean = delta/2+1/(arb.pi()**2*delta*degree)
    return gram*coeff+3*kappa*mean


def zero_counts():
    """Constants for the Gaussian row bound, total count and high tail."""
    h, pi = arb(HEIGHT), arb.pi()
    l = h.log()
    require(4*(-arb(3)/4).exp() < 2, "Poisson kernel")
    require(2*(arb(2).log()/4+(1+arb(2).log())/2) < arb("2.4"), "log derivative at 2")
    require(4/h+arb("2.4")+arb("1.5") < arb("5.02"), "log derivative allowance")
    require((1+2/h)*(l+7) < 2*(-arb(1)/4).exp()*l, "zero count")
    require(pi.sqrt()*(arb(1)/2).exp()*(1+arb("5.02")/l) < arb("3.5"),
            "Gaussian row sum")
    return 8*(l+1)/h


def psi_bounds(tail):
    """Büthe on the initial range, then slopes of the explicit ramp."""
    require(arb("0.94")*arb(2).sqrt()/START < arb(1)/REL, "small psi range")
    require(2+arb.const_euler()-(4*arb.pi()).log() < arb("0.047"), "ramp mass")
    y, delta = arb(10**19), arb(1)/50000
    err = arb("0.047")/y.sqrt()+tail+3/y
    slope = delta/(2*(1-delta))+(2+2/delta)*err
    require(slope < arb(1)/LARGE_REL and SPLIT**2//2 > y, "large psi range")
    require(6*(2+arb(2).log())+3*arb(2).log() < 20, "variation over a unit cell")


def low_zeros(tail):
    """Average the absolute cosines of just the first twenty pairs on unit cells."""
    half = arb(1)/2
    mass = (27/(4*arb.pi())).log()-arb.const_euler()
    partial = arb(0)
    for j in range(1, 21):
        rho = acb.zeta_zero(j)
        require(rho.real == half and 14 < rho.imag < 80, "low zero")
        partial += 2*mellin(rho).real
    mean = 2/arb.pi()
    angle = mean.acos()
    swing = 2*(angle.sin()-mean*angle)
    # Unit cells [n,n+1], increasing weight y^2, b=4.
    a = arb(5)/4+arb(1)/START
    cosine = mean*(1+arb(1)/START)**2+swing*4*a**3/28
    require(cosine < arb("0.78") and partial > arb("0.139"), "cosine saving")
    # The omitted mass in the identity may have either sign.
    trivial = 4/arb(START)**5
    full = mass+6*tail+trivial
    require(full < arb("0.1876"), "quarter margin")
    return full-(1-cosine)*partial, full


def high_zeros(limit):
    """Weighted RMS of the high zeros on the union of the unit cells."""
    height, m = arb(HEIGHT), arb(limit)
    l = height.log()
    require(47+10+170/l < 64, "zero density constants")
    for b in range(4, 8):
        a = 1+arb(1)/b
        require(2*(a+arb(1)/START).log() < arb(1)/2, "Gaussian window")
        require(b*a**2*(a+arb(1)/START)/2 < arb("5.25"), "log change of variable")
    rate = 4*m.log()
    require(rate > 3*(height*l).log(), "layer integral")
    layers = height/(64*l*m**2)+rate/(rate-3*(height*l).log())
    p = 1+4/l
    require(p < 4, "tail integrability")
    scale = arb("3.5")*72*64*l**3*m**2*layers
    return (arb("5.25")*scale/height**4*4/(4-p)).sqrt()


def bounds():
    arithmetic = centered_rounding(arb(2))
    require(arithmetic < arb("0.00042"), "elementary RMS allowance")
    print("All m >= 10^14: centered rounding RMS < 0.00042 by the elementary bound.")
    tail = zero_counts()
    psi_bounds(tail)
    amps = majorant()
    short, low = low_zeros(tail)
    e = arb(1)/LARGE_REL
    centered = centered_rounding(1+e)
    require(centered < arb("0.00029"), "refined RMS allowance")
    extra = centered+9*e/4+10*e
    print("Block starts            rounding + cell   low + trivial     high      score cap")
    for first, last, b in ((START, 2**15-1, 4), (2**15, 2**31-1, 5),
                           (2**31, SPLIT-1, 6), (SPLIT, LAST, None)):
        require(block(first)[-1] < first*2 and last.bit_length().bit_length() <= 7, "width")
        if b is not None:
            require(first.bit_length().bit_length() == last.bit_length().bit_length() == b,
                    "block denominator")
        if b is None:
            rounding = arb(1)/4+extra+arb(1)/first**2
        else:
            rounding = middle_rounding(first, b, amps)+arb(10)/REL
        verified = short if b == 4 else low
        high = high_zeros(SPLIT if b else LAST)
        cap = (rounding+verified+high)/arb(2).log()
        require(cap < 1, f"block margin {first}")
        print(f"  {first}..{last}:")
        print(" "*23+" ".join(f"{v.str(8, radius=False):>13}"
                            for v in (rounding, verified, high, cap)))
    require(rounding+low+high_zeros(2*LAST) > arb(2).log(), "range control")
    print("All starts 8192..2^64 pass the bound. Doubling the last cutoff exhausts it.")
    for end, target in [(10**17, "0.001"), (10**18, "0.04")]:
        bad = ((arb(5)/4)*(extra+high_zeros(end))/(arb(1)/4-low))**2
        require(bad < arb(target), f"straddles through {end}")
        print(f"  Starts 10^14..10^{len(str(end))-1}: fraction missing a straddle < {target}.")


def planted():
    """The same verified height alone cannot work forever in a quartet model."""
    z = acb(arb(95)/100, HEIGHT+1)
    h = abs(mellin(z))
    early = 2*h*((arb(5)/4*LAST)**(2*z.real-1)+1)
    m = 10**33
    a = arb(5)/4
    require(2*z.imag/(arb.pi()*m) < arb(1)/2, "monotone phase differences")
    cos2 = arb(1)/2-5*a**3/z.imag
    require(m.bit_length().bit_length() <= 10, "model width")
    late = 2*h*(m**(2*z.real-1)*cos2-1)
    require(early < arb("0.000001") and late > 100, "model margins")
    print("Model quartet at 0.95+i(H+1): < 1e-6 through the last block; "
          "mean absolute contribution > 100 at 10^33.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=192)
    args = parser.parse_args()
    require(args.bits >= 192, "expected at least 192 bits")
    ctx.prec = args.bits
    bounds()
    planted()
    small_products()
