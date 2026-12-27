# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Recheck the uniform bounds and compare the finite prime sums with full xi."""

from math import comb

from flint import acb, arb, arb_mat, arb_series, ctx

from primes import entries

N = 64


def hankel():
    # Sum logs of positive factors at the center instead of forming xi itself.
    s = arb_series([arb(1)/2, 1])
    logxi = (s.log() + (1-s).log() + (s/2).lgamma() - s*arb.pi().log()/2
             + (-s.zeta()).log())  # additive constant immaterial
    if logxi.prec < 4*N+1:
        raise ArithmeticError("too few Taylor coefficients")
    h = [(-1)**(k-1)*k*logxi[2*k] for k in range(2, 2*N+1)]
    for n in range(1, N+1):
        matrix = arb_mat([[h[i+j] for j in range(n)] for i in range(n)])
        if not matrix.det() > 0:
            raise ArithmeticError(f"determinant {n} not certified positive")
    print(f"xi from log terms: all {N} leading determinants positive")
    return matrix


def bisect(row):
    """Subdivide a Bernstein polynomial at the midpoint by de Casteljau."""
    left, right = [], []
    while row:
        left.append(row[0])
        right.append(row[-1])
        row = [(x+y)/2 for x, y in zip(row, row[1:])]
    return left, right[::-1]


def verify(matrix, height, edge, limit):
    # Extract odd coefficients by the binomial theorem. Solve H X = C.
    c = arb_mat(N, N)
    for j in range(1, N+1):
        for k in range(j):
            e = 2*k+1 if edge == "right" else 2*j-2*k-1
            c[j-1, k] = (-1)**(e//2)*arb(comb(2*j, e))/(height**(2*j)*(2*height)**e)
    gram = c.transpose()*matrix.solve(c)
    power = [arb(0) for _ in range(2*N)]
    for j in range(N):
        for k in range(N):
            power[j+k+1] += 2*gram[j, k]
    degree = 2*N-1
    full = [sum(power[k]*comb(i, k)/comb(degree, k) for k in range(i+1)) for i in range(degree+1)]
    panels = [quarter for half in bisect(full) for quarter in bisect(half)]
    if not all(x < limit for panel in panels for x in panel):
        raise ArithmeticError(f"bound failed: {height} {edge}")
    print(f"T >= {height}: {edge} edge, {sum(map(len, panels))} coefficients below {limit.str(3, radius=False)}")


def prime_check():
    total = 0
    for k in range(3, 33):
        h, allowance, _ = entries(k)
        n = (len(h)+1)//2
        s = arb(1)/2 + k*arb_series([1, arb(1)/2]).sqrt()
        xi = s*(s-1)/2 * (s/2).gamma() * (-s*arb.pi().log()/2).exp() * s.zeta()
        logxi = xi.log()
        if logxi.prec < 2*n+1:
            raise ArithmeticError("truncated shifted xi")
        for j, v in enumerate(h, 2):
            if not abs(v - (-1)**(j-1)*j*logxi[j]) < allowance/(2*n):
                raise ArithmeticError(f"prime sum at cutoff {k}, moment {j}")
            total += 1
    print(f"prime sums: {total} coefficients within the tail bounds at cutoffs 3..32")

    # An explicit direction for the T=10 control. No matrix factorization.
    h, allowance, _ = entries(16)
    c = [1, 84, -3892, 39247, -133985, 111710, 100000]
    base = sum(h[i+j]*a*b for i, a in enumerate(c) for j, b in enumerate(c))
    base += allowance*sum(a*a for a in c)
    z = 128/(256+acb(10, -arb(1)/4)**2)
    value = sum(a*z**j for j, a in enumerate(c, 1))
    changed = base + 2*(value**2).real
    if not changed < 0 < base:
        raise ArithmeticError("integer witness")
    print(f"k=16 integer witness: original {base.str(10)}, T=10 addition {changed.str(10)}")


if __name__ == "__main__":
    ctx.prec, ctx.cap = 3328, 4*N+1
    h = hankel()
    for side in ("top", "right"):
        verify(h, 112, side, arb("0.48"))
        verify(h, 128, side, arb("0.074"))
    ctx.prec = 1536
    prime_check()
