# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Fit the dominant conjugate pair from four neighboring integer readings."""

from argparse import ArgumentParser

from flint import acb, arb, ctx, fmpz_mpoly_ctx

from check import require
from enclose import enclose
from scale import HEIGHT, remainder
from signs import sizes
from verify_signs import compact_series, compression_error, transform


def minors(row):
    """The common scale of the four readings cancels in all fitted quantities."""
    a, b, c, d = row
    e, f, cross = b*b-a*c, c*c-b*d, b*c-a*d
    v = (b-c)**2 - (a-b)*(c-d)
    return e, f, cross, v, 4*e*f-cross**2


def algebra():
    """Check the fit symbolically for Re((x+iy)(u+iv)^j), j=0,1,2,3."""
    u, v, x, y = fmpz_mpoly_ctx.get(("u", "v", "x", "y")).gens()
    a, b = x, u*x-v*y
    c = 2*u*b-(u*u+v*v)*a
    d = 2*u*c-(u*u+v*v)*b
    e, f, cross, diff, disc = minors([a, b, c, d])
    require(e == v*v*(x*x+y*y) and f == e*(u*u+v*v), "pair minors")
    require(cross == 2*u*e and diff == e*((1-u)**2+v*v), "pair difference")
    require(disc == 4*v*v*e**2, "pair discriminant")
    # These identities hold for arbitrary readings, with no recurrence assumed.
    e, f, cross, diff, disc = minors([u, v, x, y])
    require(diff == e+f-cross, "first-difference identity")
    require((3*diff-3*(f-e))**2+9*disc == 36*e*diff, "distance identity")


def locate(row):
    e, f, cross, v, disc = minors(row)
    require(v.overlaps(e+f-cross), "first-difference identity")
    require(e > 0 and v > 0 and disc > 0, "no certified conjugate pair")
    beta = arb(1)/2 + 3*(f-e)/(2*v)
    height = 3*disc.sqrt()/(2*v)
    fit = acb(beta, height)
    require((9*e/v).overlaps(abs(2-fit)**2), "distance identity")
    return e/v, fit


def direct(k, guard):
    centers, den, err, _ = enclose(k, guard, compare=k <= 8, four=True)
    # n-2 is even. Remove the alternating term in integers before converting.
    row = [(arb(x-(-1)**i*den)+arb(0, err))/den for i, x in enumerate(centers)]
    if k <= 10:
        n, h, m, length = sizes(k)
        old_cap = ctx.cap
        try:
            ctx.cap = m+1
            with ctx.workprec(3*m+guard+ctx.prec):
                ref = transform(compact_series(length), n, h, four=True)
                require(all(x in y for x, y in zip(ref, row, strict=True)), f"Taylor check at {k}")
        finally:
            ctx.cap = old_cap
    return row


def contribution(zero, k):
    n, h, _, _ = sizes(k)
    q = (arb(3)/2)/(2-zero)
    w = 1-2*q
    return [4*(q**h*w**j).real for j in range(n-2, n+2)]


def direct_checks(through, guard):
    rows = {}
    print("Direct integer enclosures: k, E/V, fitted real part, fitted height", flush=True)
    for k in range(4, through+1):
        rows[k] = row = direct(k, guard)
        if k < 7:
            e, _, _, v, disc = minors(row)
            require(disc < 0, "early discriminant")
            if k == 6:
                require(e > 0 > v, "round 6 must fail the inequality")
            print(f"{k:2}  no conjugate fit (negative discriminant)", flush=True)
        else:
            ratio, z = locate(row)
            require(22 < ratio < 23, f"integer ratio at {k}")
            print(f"{k:2}  {ratio.str(15)}  {z.real.str(15)}  {z.imag.str(15)}", flush=True)
    return rows


def uniform_bound(first):
    """Check the constants for the all-round implication from RH, starting at 11."""
    n, h, m, length = sizes(11)
    q = (arb(3)/2)/(2-first)
    w = 1-2*q
    r = arb(21)/200
    delta = arb(2)/10**6
    require(abs(q) > r and (h-2)/(2*arb(1).exp()*(n-2)) < arb(1)/200, "decay bases")
    require((arb(9)/4)/(1+arb(2).sqrt()) < arb(47)/50
            and 2*(arb(47)/50)**n < r**4, "compression ratio")
    other = (arb(9)/40)*(arb(3)/40)**(h-2)
    trivial = (arb(9)/8)*(arb(1)/200)**(h-2)
    require(other+trivial+compression_error(m, length) < 4*r**h*delta, "round 11 bound")
    e = w.imag**2
    v = e*abs(1-w)**2
    require(70*(4*delta+2*delta**2) < arb("0.0008") < min(e-22*v, 23*v-e),
            "strict margins for the two multipliers")


def finite_checks(first, rows):
    limit = abs(2-first)**2/9
    require(22 < limit < 23 and arb(20).zeta_nzeros() == 1
            and first.real == arb(1)/2 and 14 < first.imag < 15, "first zero")
    print(f"First-zero distance squared / 9: {limit.str(18)}")
    for k in range(11, 96):
        err = arb(0, remainder(k, four=True))
        row = [x+err for x in contribution(first, k)]
        ratio, fit = locate(row)
        require(22 < ratio < 23, f"finite-height ratio at {k}")
        if k in rows:
            require(all(x in y for x, y in zip(rows[k], row, strict=True)),
                    f"direct enclosures at {k}")
    require(abs(fit-first) < arb("1e-50"), "round 95 fit")
    print("Published finite height: 22 < E/V < 23 throughout 11..95; "
          "fit within 1e-50 of first zero at 95.")
    if 11 in rows:
        print(f"All four direct intervals inside finite-height intervals: 11..{min(95, max(rows))}.")


def model(first, planted, k):
    # Add each upper-half-plane zero and its reflection; conjugates are implicit.
    zeros = [first]
    for z in planted:
        zeros.extend([z, 1-z.conjugate()])
    row = [sum(terms) for terms in zip(*(contribution(z, k) for z in zeros), strict=True)]
    return locate(row)


def controls(first):
    plant = acb(arb(99)/100, HEIGHT+1)
    for k, target in ((95, first), (96, plant)):
        ratio, fit = model(first, [plant], k)
        require(abs(fit-target) < arb("1e-30"), f"high quartet at {k}")
        require(22 < ratio < 23 if k == 95 else ratio > 10**24, "height jump")
        print(f"Model k={k}: E/V {ratio.str(17)}, beta {fit.real.str(8)}, "
              f"height {fit.imag.str(20)}")
    # Both right-hand zeros have the same |w|; the second has half the |q|.
    near = acb(arb(3)/5, 24)
    far = acb(arb(9)/10, (4*abs(2-near)**2-(arb(11)/10)**2).sqrt())
    _, fit = model(first, [near, far], 24)
    require(abs(fit-near) < arb("1e-20"), "tie between growth rates")
    print("Tied-growth model k=24: fit within 1e-20 of 0.6 + 24i.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--through", type=int, default=10, help="last direct round")
    parser.add_argument("--guard", type=int, default=256)
    parser.add_argument("--bits", type=int, default=512, help="interval precision")
    args = parser.parse_args()
    require(args.through >= 7 and args.guard > 0, "expected through >= 7 and guard > 0")
    ctx.prec = args.bits
    algebra()
    direct_rows = direct_checks(args.through, args.guard)
    first_zero = acb.zeta_zero(1)
    uniform_bound(first_zero)
    finite_checks(first_zero, direct_rows)
    controls(first_zero)
