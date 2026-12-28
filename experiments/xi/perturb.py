# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Change the tail of the prime weights, the inverse, and the averages together."""

from argparse import ArgumentParser
from fractions import Fraction as Q
from math import comb

from flint import acb, arb, ctx

from check import require
from mass import prime_weights
from merges import show
from signed_carries import ball, cumulative, mobius, tent


def convolution(a, b):
    size = len(a)-1
    out = [0]*(size+1)
    for i in range(1, size+1):
        for j in range(1, size//i+1):
            out[i*j] += a[i]*b[j]
    return out


def changes(cut, logp, prime, heights):
    """Construct the weights by log differentiation and the inverse by convolution."""
    size = len(logp)-1
    altered = logp.copy()
    rough = bytearray([1])*(size+1)
    for p in range(2, size+1):
        if not prime[p]:
            continue
        if p <= cut:
            for k in range(p, size+1, p):
                rough[k] = 0
            continue
        n = p
        for _ in range(5):
            ln = arb(n).log()
            change = 2*sum((t*ln).cos() for t in heights)/arb(n).root(3)
            require(abs(change) < arb(1)/2, "positive tail bound")
            if n <= size:
                altered[n] *= 1-change
            n *= p
    # The coefficients of the product of the shifted, truncated Euler products.
    extra = [0, 1]+[0]*(size-1)
    for gamma in heights:
        z = acb(-arb(1)/3, gamma)
        a = [acb(0)]+[acb(n)**z if rough[n] else acb(0) for n in range(1, size+1)]
        extra = convolution(extra, convolution(a, [v.conjugate() for v in a]))
    require(all(abs(z.imag) < arb("1e-50") for z in extra[1:]), "nonreal coefficients")
    extra = [z.real for z in extra]
    ordinary = mobius(size)
    inverse = convolution(ordinary, extra)
    weights = [arb(0), arb(1)]+[arb(0)]*(size-1)
    for n in range(1, size+1):
        if n > 1:
            weights[n] /= arb(n).log()
        require(weights[n] > 0, "nonpositive sample weight")
        for r in range(2, size//n+1):
            weights[r*n] += weights[n]*altered[r]
    unit = convolution(inverse, weights)
    require(sum(abs(z) for z in unit[2:])+abs(unit[1]-1) < arb("1e-50"), "inverse")
    require(sum(abs(weights[n]-1)+abs(inverse[n]-ordinary[n])+abs(altered[n]-logp[n])
                for n in range(1, cut+1)) < arb("1e-50"), "initial agreement")
    return altered, weights, inverse, extra


def interpolation(inverse):
    """The jumps of the slope in the coordinate 2v occur only at k, 2k, 4k."""
    slope = arb(0)
    values = [arb(0)]
    for i in range(1, len(inverse)):
        values.append(values[-1]+slope)
        jump = inverse[i]
        if i % 2 == 0:
            jump -= 3*inverse[i//2]
        if i % 4 == 0:
            jump += 2*inverse[i//4]
        slope += jump/i

    def g(v):
        i = int(2*v)
        if i == len(values)-1:
            return values[i]
        return values[i]+ball(2*v-i)*(values[i+1]-values[i])

    return g


def price(n, cut, data, q):
    altered, weights, inverse, extra = data
    x = n*n
    g = interpolation(inverse)
    direct = sum(inverse[i]*ball(tent(Q(x, i))) for i in range(1, 2*x+1))
    require(abs(g(Q(x))-direct) < arb("1e-50"), "interpolation")
    b = cumulative(n)
    charge = cost = prime = arb(0)
    for j in range(2, 2*x+1):
        l, r = Q(x, j), Q(x, j-1)
        if 2*r > cut:
            # Only cells containing a changed weight need new ceilings.
            points = [l, r]+[Q(i, 2) for i in range(int(2*l)+1, int(2*r)+1)]
            peak = n*g(l)
            for v in points:
                peak = peak.max(n*g(v))
            ceiling = peak.ceil().unique_fmpz()
            require(ceiling is not None, "ambiguous cell maximum")
            b[j] = int(ceiling)
        gap = b[j]-n*g(l)
        require(gap > -arb("1e-50"), "negative cell gap")
        weight = weights[j]*arb(j).log()
        charge += gap*weight
        cost += b[j]*weight
        prime += altered[j]*ball(tent(l))
    require(abs(cost-n*prime-charge) < arb("1e-50"), "altered price identity")
    left = right = arb(0)
    for j in range(q+1):
        factor = comb(q, j)*arb(2).root(3)**(2*j)
        for k in range(1, 2*x//2**j+1):
            v = Q(x, k*2**j)
            left += factor*(-1)**(k-1)*g(v)
            right += factor*extra[k]*ball(tent(v)-2*tent(v/2))
    require(abs(left-right) < arb("1e-50"), "altered alternating identity")
    return prime, charge


def detector(index, targets, small, q):
    """Value at the target after removing the pole against a zero of the same order."""
    gamma = targets[index]
    s = acb(arb(2)/3, gamma)
    require(abs(s.zeta()) > arb("1e-10"), "unresolved ordinary value")
    require(abs(1+arb(2).root(3)**2*2**(-s)) < arb("1e-50"), "missed mode")
    h = (3-2**s-2**(1-s))/(s*(1-s))
    value = (1-2**(1-s))*h*arb(2).log()**q
    for j, t in enumerate(targets):
        for sign in (1, -1):
            if index == j and sign == 1:
                z = acb(1)
                factor = acb(1)
            else:
                z = acb(1, gamma-sign*t)
                factor = z.zeta()
            for p in small:
                factor *= 1-p**(-z)
            value *= factor**q
    require(abs(value) > arb("1e-12"), "canceled detector")
    return abs(value)


def squarefree(data, prime, heights):
    """Check the second construction, including powers above the main sample range."""
    altered, weights, inverse, _ = data
    size = len(weights)-1
    u = [arb(1) for _ in range(size+1)]
    for p in range(2, size+1):
        if not prime[p]:
            continue
        factor = altered[p]/arb(p).log()
        r = p
        while r <= size:
            for j in range(r, size+1, r):
                u[j] *= factor
            r *= p
    # No square of a changed prime occurs through 2048. The two inverses agree here.
    ordinary = mobius(size)
    require(sum(abs(inverse[j]-ordinary[j]*u[j])+abs(weights[j]-u[j])
                for j in range(1, size+1)) < arb("1e-50"), "squarefree signs")
    p = 521
    require(prime[p] and u[p] > 0, "power control")
    # Local coefficients from the log derivative for W and its inverse.
    lam = [arb(0)]+[1-2*sum((k*t*arb(p).log()).cos() for t in heights)/arb(p**k).root(3)
                    for k in range(1, 6)]
    w, inv, correction = [arb(1)], [arb(1)], [arb(1)]
    for k in range(1, 6):
        w.append(sum(lam[i]*w[k-i] for i in range(1, k+1))/k)
        inv.append(-sum(lam[i]*inv[k-i] for i in range(1, k+1))/k)
        correction.append(w[k]-u[p]*w[k-1])
        got = sum(correction[i]*inv[k-i] for i in range(k+1))
        require(abs(got+int(k == 1)*u[p]) < arb("1e-50"), "prime power correction")
    require(abs(correction[1]) < arb("1e-50") and abs(correction[2]) > arb("1e-8"),
            "correction must start at the square")


def controls():
    n, cut = 32, 512
    logp, prime = prime_weights(2*n*n)
    small = [p for p in range(2, cut+1) if prime[p]]
    base = sum(logp[k]*ball(tent(Q(n*n, k))) for k in range(2, 2*n*n+1))
    t, u = (j*arb.pi()/arb(2).log() for j in (13, 15))
    print(f"N={n}, unchanged through {cut}, relative changes < 1/2; original S={show(base)}.")
    print("case   altered S   nonnegative charge   |detector| at each distinct target")
    for name, targets, q in (("simple", [t], 1), ("double", [t], 2), ("tied", [t, u], 1)):
        heights = targets*q
        data = changes(cut, logp, prime, heights)
        value, charge = price(n, cut, data, q)
        squarefree(data, prime, heights)
        require(abs(base-value) > arb("1e-5"), "ineffective perturbation")
        readings = [show(detector(i, targets, small, q), 12) for i in range(len(targets))]
        print(name, show(value), show(charge), *readings, sep="  ")
    print("Summed inverse error, price error and alternating identity error each < 1e-50.")
    require((arb(54)/2**40).exp()-1 < arb("5e-11"), "mean square bound")
    print("Sign-preserving inverse through 2048; correction at 521^2 through 521^5.")
    print("With cutoff 2^120 the mean squared change is < 5e-11 at every scale.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    ctx.prec = parser.parse_args().bits
    controls()
