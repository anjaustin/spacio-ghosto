# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Finite models for the short-interval argument in xi_windows.md."""

from argparse import ArgumentParser

from flint import acb, arb, ctx

from check import require
from gaps import stencil


def positive(z):
    h = arb.pi()/z.imag
    a = (z.real*h).exp()
    return h, a/(1+a), 1/(1+a)


def signed(z, h):
    scale = 1+(z.real*h).exp()
    return h, -(z*h).exp()/scale, 1/scale


def multiplier(step, z):
    h, a, b = step
    return a+b*(h*z).exp()


def finite():
    # Model a double pole by a linear polynomial times the exponential.
    rho = acb(arb(3)/5, 24)
    high = acb(arb(99)/100, 3*10**12+1)
    low = [rho+acb(0, arb(2)**(-16)), acb(arb(73)/100, 24), acb(rho.real, 72)]
    h = arb(128)**(-2)
    t = arb(1200)
    steps = [signed(rho, h), signed(rho.conjugate(), h), signed(rho.conjugate(), h)]
    for z in low:
        steps.extend((signed(z, h), signed(z.conjugate(), h)))
    steps.append(positive(high))
    weights = stencil(steps)
    require(max(x for x, _ in weights) < arb("0.00055"), "short support")
    require(abs(sum(abs(a) for _, a in weights)-1) < arb("1e-100"), "signed norm")
    # Only the first factor vanishes at rho, so this is H'(rho).
    derivative = h*steps[0][2]*(rho*h).exp()
    for step in steps[1:]:
        derivative *= multiplier(step, rho)
    require(abs(derivative) > arb("1e-45"), "target retained")
    wanted = (rho*t).exp()*derivative

    def signal(u, reflect=False):
        def term(z):
            if reflect:
                z = 1-z.conjugate()
            return (z*u).exp()
        return 2*((u+7)*term(rho)+sum(term(z) for z in low)+term(high)/high.imag**2).real

    # Evaluate the translates of the real signal, including both conjugates.
    def apply(rule, reflect=False):
        return sum(a*signal(t+x, reflect) for x, a in rule)

    recovered = apply(weights)
    require(abs(signal(t)) > abs(wanted)*10**150, "interfering modes")
    require(abs(recovered/wanted-1) < arb("1e-100"), "double pole isolation")
    require(abs((recovered+apply(weights, True))/wanted-1) < arb("1e-45"), "reflections")
    print(f"Double pole: {len(weights)} translates in width < 0.00055; "
          "relative error < 1e-100, < 1e-45 with reflections.")

    once = [positive(z) for z in [rho]+low+[high]]
    twice = [positive(rho)]+once
    rule = stencil(twice)
    require(all(a.real > 0 and a.imag == 0 for _, a in rule), "positive rule")
    require(abs(sum(a for _, a in rule)-1) < arb("1e-100"), "probability")
    require(abs(apply(stencil(once))) > abs(wanted)*10**20, "missing multiplicity")
    require(abs(apply(rule)/wanted) < arb("1e-100"), "positive cancellation")
    both = [signal(t+x)+signal(t+x, True) for x, _ in rule]
    require(min(both) < -abs(wanted) and max(both) > abs(wanted), "both signs")
    print("Positive shifts: one copy for the double pole fails; two copies remove it.")
    print("Controls include equal real parts, equal heights, a 2^-16 gap and height 3*10^12+1.")


def infinite():
    # rho_j = 3/4 - 2^(-j-2) + i Q^j. Enclose the whole positive tail,
    # starting at j+1, also when each pair is included twice.
    q = 2**16
    for j in (1, 4, 10, 20):
        rho = acb(arb(3)/4-arb(2)**(-j-2), q**j)
        width = 2*arb.pi()/(q**j*(q-1))
        a = abs(rho)*width
        require(a*a.exp() < arb("0.000096"), "infinite tail multiplier")
        following = acb(arb(3)/4-arb(2)**(-j-3), q**(j+1))
        require(abs(multiplier(positive(following), following)) < arb("1e-100"),
                "next harmonic removed")
    print("No rightmost pair: full higher tail changes the target multiplier by < 0.000096")
    print("  for j = 1, 4, 10, 20, with every higher pair included twice.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=1536)
    ctx.prec = parser.parse_args().bits
    finite()
    infinite()
