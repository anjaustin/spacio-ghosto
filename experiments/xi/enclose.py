# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Certify the sign of J and of J/Q^2 - 1 with bounded-size integer arithmetic."""

from argparse import ArgumentParser
from math import lcm

from flint import fmpq, fmpz

from signs import certificate, inputs, log_sum, readings, sizes


def require(condition, why):
    if not condition:
        raise ArithmeticError(why)


def fast_inputs(length):
    """The same integers as signs.inputs, using scalar Chebyshev and Horner recurrences."""
    guard = 40
    scale = fmpz(1) << (3*length + guard)
    terms = [(2*scale)//(2*j+1) for j in reversed(range(length))]

    def lower(u, v):
        # Round down after each step. The total error is less than two units.
        require(0 <= 3*u <= v, "atanh argument")
        x, y = u*u, v*v
        value = fmpz(0)
        for term in terms:
            value = term + (x*value)//y
        return (u*value)//v

    ln2 = lower(1, 3)
    common = fmpz(lcm(*range(1, length+1)))
    prev, tail = fmpz(1), fmpz(3)
    for _ in range(1, length):
        prev, tail = tail, 6*tail-prev
    weights, exponents = [], []
    coeff = fmpz(1)
    for i in range(length):
        r = i+1
        tail -= coeff
        weights.append((-1)**i*tail*(common//r)**2)
        coeff, rem = divmod(2*(length**2-i**2)*coeff, r*(2*i+1))
        require(not rem, "Chebyshev coefficient division")
        p = r.bit_length()-1
        u, v = r-(1 << p), r+(1 << p)
        lo = p*ln2 + lower(u, v)
        exponent = lo >> guard
        if (lo+2*(p+1)) >> guard != exponent:
            # Rare ambiguous floor: fall back to the exact rational definition.
            value = p*log_sum(fmpq(1, 3), length) + log_sum(fmpq(u, v), length)
            exponent = (value*(scale >> guard)).floor()
        exponents.append(exponent)
    require(tail == coeff and sum(weights) > 0, "Chebyshev tail")
    return weights, exponents


def log_coefficients(weights, exponents, m, bits, log_bits):
    """Integers approximating 2^bits * r [z^r] log F and a uniform error in those units."""
    norm = sum(weights)
    scale = fmpz(1) << bits
    require(norm > 0, "series constant")
    moments = [fmpz(0) for _ in range(m+1)]
    for w, b in zip(weights, exponents, strict=True):
        sign = 1 if w >= 0 else -1
        term = (abs(w) << bits)//norm
        for j in range(1, m+1):
            term = ((term*b) >> log_bits)//j
            if not term:
                break
            moments[j] += sign*term
    # Propagate the maximum per-term rounding error without evaluating exp or log.
    upper = (max(exponents)+(1 << log_bits)-1) >> log_bits
    radius = worst = 1
    for j in range(1, m+1):
        radius = 1 + (radius*upper+j-1)//j
        worst = max(worst, radius)
    cost = len(weights)*worst
    require(sum(map(abs, moments)) <= scale, "coefficient sum exceeds one")
    require(2*m*m*cost <= scale, "increase working precision")

    # Solve F (log F)' = F'. Once the moment tail is zero it costs nothing.
    order = max((j for j, x in enumerate(moments) if x), default=0)
    out = [fmpz(0)]
    for j in range(1, m+1):
        product = sum(moments[i]*out[j-i] for i in range(1, min(order, j-1)+1))
        out.append(j*moments[j] - (product >> bits))
    require(max(map(abs, out)) <= (m+1)*scale, "log coefficient bound")
    return out, 2*m*(m+1)**2*cost


def enclose(k, guard=256, compare=False, *, four=False):
    """Return integer centers, a common denominator, error radius and bit precision."""
    n, h, m, length = sizes(k)
    weights, exponents = fast_inputs(length)
    if compare:
        w, b, _ = inputs(length)
        require((w, b) == (weights, exponents), "rounded input lists")
    bits = 2*(n+1)+h+6*m.bit_length()+guard
    top, err_top = log_coefficients(weights, exponents, m, bits, 3*length)
    bottom, err_bottom = log_coefficients([2, -1], [0, exponents[1]], m, bits, 3*length)
    scale = fmpz(1) << bits
    den = scale << (h-1)
    factor = fmpz(3)**h
    error = factor*(err_top+err_bottom) << (2*(n+1))
    require(error << guard < den, "reading error budget")
    values = [scale-top[r]+bottom[r] for r in range(h, m+1)]
    centers = []
    for j in range(n-2 if four else n-1, n+2):
        total = fmpz(0)
        weight = fmpz(1)
        for i in range(j+1):
            total += weight*values[i]
            weight = (-3*(j-i)*weight)//(i+1)
        centers.append((-1)**j*den+factor*total)
    if compare:
        exact, q = readings(k, four=four)
        require(all(abs(x*q-y*den) <= error*q for x, y in zip(centers, exact, strict=True)),
                "exact integer reading outside enclosure")
    return centers, den, error, bits


def bounds(centers, den, error):
    """Enclose J/Q^2 with denominator den^2, retaining correlations in the center."""
    x, y, z = centers
    radius = (abs(x)+2*abs(y)+abs(z)+2*error)*error
    center = certificate(centers, den)
    return center-radius, center+radius


def report(k, guard, compare):
    centers, den, error, bits = enclose(k, guard, compare)
    lo, hi = bounds(centers, den, error)
    require(lo > 0, f"positive sign not certified at k={k}")
    unit = den**2
    if hi < unit:
        sign, low, high = "-", unit-hi, unit-lo
    elif lo > unit:
        sign, low, high = "+", lo-unit, hi-unit
    else:
        raise ArithmeticError(f"increase guard bits to separate round {k} from 1")
    power = unit.bit_length()-low.bit_length()
    require(unit < low << power and high << power < 2*unit, "ambiguous size bin")
    print(f"{k:2} {1 << k:6} {bits:6}   +       {sign}    {power:4}", flush=True)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--through", type=int, default=12)
    parser.add_argument("--guard", type=int, default=256)
    parser.add_argument("--compare", action="store_true", help="cross-check full integers through 8")
    args = parser.parse_args()
    require(args.through >= 4 and args.guard > 0, "expected through >= 4 and guard > 0")
    print("D = J/Q^2 - 1. Last column b certifies 2^-b < |D| < 2^(1-b).")
    print(" k      n   bits   J   sign(D)    b")
    for k in range(4, args.through+1):
        report(k, args.guard, args.compare and k <= 8)
