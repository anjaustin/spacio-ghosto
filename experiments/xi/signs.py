# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""The three signs, using integer and rational arithmetic only. See journal/xi_signs.md."""

from math import comb, lcm

from flint import fmpq, fmpz, fmpz_poly


def sizes(k, extra=0):
    if k < 4 or extra < 0:
        raise ValueError("expected k >= 4 and nonnegative extra smoothing")
    n, h = 1 << k, 4*k + 2 + extra
    m = n + h + 1
    return n, h, m, (m+1)//2 + 12


def log_sum(t, length):
    """First length terms of twice the atanh series at rational t."""
    x = t*t
    result = fmpq(0)
    for j in reversed(range(length)):
        result = result*x + fmpq(2, 2*j+1)
    return t*result


def inputs(length):
    """Integer weights and exponents. The common exponent scale is 2^(3L)."""
    t = fmpz_poly.chebyshev_t(length)(fmpz_poly([1, -2]))
    c, remainder = divmod(t(-1)-t, fmpz_poly([1, 1]))
    if not remainder.is_zero() or c.degree() != length-1:
        raise ArithmeticError("Chebyshev division")
    base = fmpz(lcm(*range(1, length+1)))
    scale = 1 << (3*length)
    ln2 = log_sum(fmpq(1, 3), length)
    weights, exponents = [], []
    for r in range(1, length+1):
        power = r.bit_length()-1
        x = 1 << power
        value = power*ln2 + log_sum(fmpq(r-x, r+x), length)
        exponents.append((value*scale).floor())
        weights.append(c[r-1]*(base//r)**2)
    return weights, exponents, scale


def log_derivatives(weights, exponents, m):
    """Return F(0)^r (log F)^(r)(0) for F(t) = sum w_i exp(b_i t)."""
    zero = sum(weights)
    if zero <= 0:
        raise ArithmeticError("nonpositive constant coefficient")
    powers = weights.copy()
    moments, derivatives = [None], [None]
    scale = fmpz(1)
    for r in range(1, m+1):
        powers = [p*b for p, b in zip(powers, exponents, strict=True)]
        moments.append(scale*sum(powers))
        correction = sum(comb(r-1, i-1)*derivatives[i]*moments[r-i] for i in range(1, r))
        derivatives.append(moments[r] - correction)
        scale *= zero
    return zero, derivatives


def readings(k, extra=0, *, four=False):
    """Return the signed integers and Q. Optionally prepend the reading at n-2."""
    n, h, m, length = sizes(k, extra)
    weights, exponents, scale = inputs(length)
    zero, top = log_derivatives(weights, exponents, m)
    _, bottom = log_derivatives([fmpz(2), fmpz(-1)], [0, exponents[1]], m)
    base = zero*scale
    denominator = fmpz.fac_ui(m-1)*base**m
    # Lift 1-r[z^r] log(F(z/scale)/D(z/scale)) to one denominator.
    values = []
    multiplier = fmpz(1)
    for r in range(m, h-1, -1):
        values.append(denominator - multiplier*(top[r] - zero**r*bottom[r]))
        multiplier *= (r-1)*base
    values.reverse()
    denominator <<= h-1
    sums = []
    for j in range(n-2 if four else n-1, n+2):
        total = sum(comb(j, r)*(-3)**r*values[r] for r in range(j+1))
        sums.append((-1)**j*denominator + 3**h*total)
    return sums, denominator


def certificate(values, denominator):
    """One integer whose positivity at infinitely many rounds would suffice."""
    left, middle, right = values
    return denominator**2 - middle**2 + left*right


if __name__ == "__main__":
    print(" k    n    L  denominator bits  signs  integer > 0")
    for k in range(4, 9):
        n, _, _, length = sizes(k)
        values, denom = readings(k)
        signs = "".join("+" if v > 0 else "-" if v < 0 else "0" for v in values)
        ok = certificate(values, denom) > 0
        if not ok or signs != "-+-" or any(abs(v) >= 2*denom for v in values):
            raise ArithmeticError(f"unexpected readings at k={k}")
        print(f"{k:2} {n:4} {length:4} {denom.bit_length():17}  {signs}    {ok}")
