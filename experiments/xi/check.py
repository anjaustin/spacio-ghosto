# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Finite Hankel tests for xi and deliberately altered functions. See journal/xi.md."""

from argparse import ArgumentParser
from math import comb, factorial

from flint import (acb, acb_poly, arb, arb_mat, arb_poly, arb_series, ctx,
                   fmpq, fmpq_mat, fmpq_series)

N = 64


def require(condition, message):
    if not condition:
        raise ArithmeticError(message)


def pair(t, delta):
    """Coefficients in x=(s-1/2)^2 for the zeros 1/2 +/- delta +/- it."""
    a, b = t*t, delta*delta
    return [1, 2*(a-b)/(a+b)**2, 1/(a+b)**2]


def sequence(f, n):
    """m_2,...,m_{2n} from F'/F, without summing a list of zeros."""
    g = f.derivative()/f
    require(g.prec >= 2*n, "truncated input series")
    return [(-1)**k * g[k] for k in range(1, 2*n)]


def matrix(h, n, kind=arb_mat):
    return kind([[h[i+j] for j in range(n)] for i in range(n)])


def exact_controls():
    x = fmpq_series([0, 1])
    base = (1+x)**2
    off = fmpq_series(pair(2, fmpq(1, 4)))
    cases = [
        ("on line", base * fmpq_series(pair(2, fmpq(0))), "++0"),
        ("one quartet", base * off, "++-0"),
        ("same quartet twice", base * off**2, "++-0"),
        ("two distinct quartets", base * off * fmpq_series(pair(3, fmpq(1, 4))), "++--+0"),
    ]
    for name, f, expected in cases:
        h = sequence(f, 8)
        dets = [matrix(h, j+1, fmpq_mat).det() for j in range(len(expected))]
        signs = "".join("+" if d > 0 else "-" if d < 0 else "0" for d in dets)
        require(signs == expected, name)
        print(f"rational: {name}, leading determinant signs {signs}")

    # Omitting division by the Taylor factorials hides this quartet at every order.
    h = sequence(base * off, 8)
    raw = [factorial(k+1)*v for k, v in enumerate(h)]
    require(all(matrix(raw, j, fmpq_mat).det() > 0 for j in range(1, 9)), "raw derivatives")
    print("rational: raw derivatives pass 1..8 on the one-quartet example")


def xi_series():
    """Compute xi(1/2+u), then keep its even coefficients as a series in x=u^2."""
    s = arb_series([arb(1)/2, 1])
    xi = s*(s-1)/2 * (-arb.pi().log()*s/2).exp() * (s/2).gamma() * s.zeta()
    require(xi.prec >= 4*N+1 and xi[0] > 0, "xi series")
    require(all(0 in xi[k] for k in range(1, 4*N, 2)), "broken symmetry")
    f = arb_series([xi[2*k] for k in range(2*N+1)], 2*N+1)
    # Changing variables before or after taking the log derivative must agree.
    g = xi.derivative()/xi
    for k, h in enumerate(sequence(f, N), 1):
        require(h.overlaps((-1)**k * g[2*k+1]/2), f"moment {k+1}")
    return f


def factor(h, diagonal=0):
    """Unpivoted LDL^T for the Hankel matrix plus a scalar times the identity."""
    lower, pivots = [], []
    for i in range((len(h)+1)//2):
        row = []
        for j in range(i):
            dot = sum(a*b*d for a, b, d in zip(row, lower[j], pivots))
            row.append((h[i+j]-dot)/pivots[j])
        pivot = h[2*i] + diagonal - sum(a*a*d for a, d in zip(row, pivots))
        require(pivot.is_finite() and (pivot > 0 or pivot < 0),
                f"undecided pivot {i+1}; increase precision")
        lower.append(row)
        pivots.append(pivot)
    return lower, pivots


def first_negative(values):
    return next((j for j, v in enumerate(values, 1) if v < 0), None)


def ratios(lower, pivots, t, delta):
    """All leading determinant ratios after adding a quartet, from one solve."""
    z = acb(t, -delta)**(-2)
    solved = []
    a = b = c = arb(0)
    for j, (row, d) in enumerate(zip(lower, pivots), 1):
        u = z**j - sum(x*y for x, y in zip(row, solved))
        solved.append(u)
        a += u.real**2/d
        b += u.imag**2/d
        c += u.real*u.imag/d
        r = (1+2*a)*(1-2*b) + 4*c*c
        require(r.is_finite() and (r > 0 or r < 0), f"undecided ratio {j}")
        yield r


def additions(f, lower, pivots):
    cases = [(40, 0, None)]
    cases += [(t, 250, k) for t, k in [(10, 4), (20, 8), (40, 18), (60, 33),
                                       (80, 46), (100, 62), (160, None)]]
    cases += [(108, 499, None), (110, 499, 64), (112, 499, None)]
    for t, thousandths, expected in cases:
        delta = arb(thousandths)/1000
        predicted = list(ratios(lower, pivots, t, delta))
        # Recompute from the modified Taylor series, without the update formula.
        h = sequence(f * arb_series(pair(t, delta)), N)
        _, changed = factor(h)
        r = arb(1)
        for j, (p, q) in enumerate(zip(pivots, changed)):
            r *= q/p
            require(r.overlaps(predicted[j]) and r*predicted[j] > 0, f"ratio {j+1}")
        hit = first_negative(predicted)
        require(hit == expected, f"unexpected first failure for {t}, {thousandths}")
        result = f"first negative at {hit}" if hit else f"positive through {N}"
        print(f"added: T={t:3}, delta={thousandths}/1000, {result}")


def edge_polynomial(inverse, start, step):
    """2 b^T H^-1 b along w=start+t*step, as a polynomial in t^2."""
    w = acb_poly([start, step])
    c = arb_mat(N, N)
    for j in range(1, N+1):
        v = w**(2*j)
        require(all(v[k].imag.is_zero() for k in range(0, 2*j+1, 2)), "edge parity")
        for k in range(j):
            c[j-1, k] = v[2*k+1].imag
    gram = 2*c.transpose()*inverse*c
    p = [arb(0) for _ in range(2*N)]
    for i in range(N):
        for j in range(N):
            p[i+j+1] += gram[i, j]
    return arb_poly(p)


def bernstein_max(p):
    """Bound p on [0,1] using four panels and all Bernstein coefficients."""
    degree = 2*N-1
    require(p.degree() <= degree, "wrong edge degree")
    upper = arb(0)
    for k in range(4):
        panel = p(arb_poly([arb(k)/4, arb(1)/4]))
        scaled = [panel[j]/comb(degree, j) for j in range(degree+1)]
        for i in range(degree+1):
            coefficient = sum(comb(i, j)*scaled[j] for j in range(i+1))
            require(coefficient.is_finite(), "undecided Bernstein coefficient")
            upper = upper.max(coefficient)
    return upper


def blind_region(inverse, height, limit, copies):
    # w=1/(T-i delta). On the two axes b=Im(w^2,...,w^(2N)) vanishes.
    x, y = acb(arb(1)/height), acb(0, arb(1)/(2*height**2))
    top = edge_polynomial(inverse, y, x)
    right = edge_polynomial(inverse, x, y)
    corner = arb_mat([[((x+y)**(2*j)).imag] for j in range(1, N+1)])
    actual = (2*corner.transpose()*inverse*corner)[0, 0]
    require(top(1).overlaps(actual) and right(1).overlaps(actual), "corner disagreement")
    for name, p in (("top", top), ("right", right)):
        bound = bernstein_max(p)
        require(bound < limit and copies*limit < 1, f"failed bound at {height}")
        print(f"T >= {height}, {name} edge: max Bernstein coefficient {bound.str(10)}")
    print(f"T >= {height}: up to {copies} added quartets preserve positivity through {N}")


def altered(f):
    """Replace twelve on-line factors while matching eight Taylor coefficients."""
    def height(k):
        z = acb.zeta_zero(k)
        require(z.real == arb(1)/2 and z.imag > 22, f"zero {k}")
        return z.imag

    anchors = [height(j) for j in range(3, 22, 2)]
    u, v = height(22), height(23)
    delta = arb(1)/4
    t = (u*v-delta**2).sqrt()
    require(u < t and t < v, "new quartet height")
    a = arb_poly([1])
    for r in anchors:
        a *= arb_poly([1, 1/r**2])
    old = a * arb_poly([1, 1/u**2]) * arb_poly([1, 1/v**2])
    new_pair = arb_poly(pair(t, delta))
    quotient = arb_series(old)/arb_series(new_pair)
    b = arb_poly([quotient[k] for k in range(9)] + [0, a[10]])
    # x=1/4 corresponds to both s=0 and s=1.
    x = arb(1)/4
    b[9] = (old(x)/new_pair(x) - b(x))/x**9
    new = b*new_pair
    require(all(0 in (old-new)[k] for k in range(9)) and 0 not in (old-new)[9],
            "matching orders")
    require(old[12].overlaps(new[12]) and old(x).overlaps(new(x)), "normalization")

    # Ten sign changes in ten disjoint open intervals exhaust the degree.
    cuts = [22**2] + [(r*r+s*s)/2 for r, s in zip(anchors, anchors[1:])] + [u*u]
    require(all(l < r for l, r in zip(cuts, cuts[1:])), "anchor order")
    require(all((-1)**k * b(-c) > 0 for k, c in enumerate(cuts)), "root brackets")
    modified = f*arb_series(new)/arb_series(old)
    h = sequence(modified, N)
    _, pivots = factor(h)
    hit = first_negative(pivots)
    require(hit == 41 and matrix(h, hit).det() < 0, "altered xi")
    print(f"replacement: 10 bracketed on-line pairs, new quartet at T={t.str(12)}")
    print(f"replacement: matches through x^8, first negative at {hit}, pivot {pivots[hit-1].str(10)}")


def prime_side():
    """A different center: x=a^2+R*u. Bound the omitted prime powers on |u|=1."""
    a = 1024
    radius = arb(a*a)/2
    s = arb(1)/2 + arb_series([a*a, radius], 2*N+1).sqrt()
    arch = (s.log() + (s-1).log() - s*arb.pi().log()/2 + (s/2).lgamma()).derivative()
    primes = sum(arb(p).log()*(-s*arb(p).log()).exp() for p in (2, 3))
    g = arch - s.derivative()*primes
    b = (a*a-radius).sqrt()
    y = b-arb(1)/2
    tail = radius/(2*b) * arb(3)**(-y) * (arb(3).log()/y + 1/y**2)
    require(g.prec >= 2*N and 0 < tail < arb("4e-346"), "prime tail")
    h = [(-1)**k * g[k] + arb(0, tail.abs_upper()) for k in range(1, 2*N)]
    _, pivots = factor(h)
    require(all(d > 0 for d in pivots), "shifted xi")
    z = radius/(a*a+acb(10, -arb(1)/4)**2)
    _, changed = factor([v + 2*(z**j).real for j, v in enumerate(h, 2)])
    require(all(d > 0 for d in changed), "shifted control")
    # Cross-check only: neither factorization above uses a zeta evaluation.
    direct = arch + s.zeta().log().derivative()
    require(all(v.contains((-1)**k * direct[k]) for k, v in enumerate(h, 1)), "prime check")
    print(f"s=1024.5: primes 2,3; coefficient tail bound {tail.str(10)}")
    print(f"s=1024.5: xi and the T=10, delta=1/4 addition both positive through {N}")


def main(bits):
    ctx.prec, ctx.cap = bits, 4*N+1
    exact_controls()
    print(f"Arb: {bits} bits, xi through degree {4*N} about 1/2")
    f = xi_series()
    h = sequence(f, N)
    lower, pivots = factor(h)
    require(all(d > 0 for d in pivots), "xi: nonpositive pivot")
    determinant = arb(1)
    for j, d in enumerate(pivots, 1):
        determinant *= d
        if j in (1, 2, 4, 8, 16, 32, 64):
            direct = matrix(h, j).det()
            require(direct > 0 and direct.overlaps(determinant), f"determinant {j}")
            print(f"xi: n={j:2}, pivot {d.str(12)}, determinant {direct.str(12)}")
    print(f"xi: all {N} pivots strictly positive")
    additions(f, lower, pivots)
    inverse = matrix(h, N).inv()
    blind_region(inverse, 112, arb(48)/100, 2)
    blind_region(inverse, 128, arb(74)/1000, 13)
    altered(f)
    prime_side()


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=3072)
    main(parser.parse_args().bits)
