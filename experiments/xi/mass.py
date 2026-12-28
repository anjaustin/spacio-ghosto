# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Two-sided mass from an alternating sum. See journal/xi_lmm_mass.md."""

from argparse import ArgumentParser
from fractions import Fraction as Q
from math import isqrt

from flint import acb, arb, ctx

from check import require
from merges import toggles
from signed_carries import ball, cumulative, mobius, tent


def kernel():
    # Check both quadratic pieces, including integer endpoints and the zeros.
    for d in range(1, 11):
        s1 = s2 = 0
        for i in range(d, 512*d+1):
            k = i//d
            if i % d == 0:
                s1 += (-1)**(k-1)*k
                s2 += (-1)**(k-1)*k*k
            y = Q(i, d)
            direct = (s1*y-s2)/y**2
            q = k//2
            formula = ((q+1)*(y-2*q-1) if k % 2 else q*(2*q+1-y))/y**2
            require(0 <= direct == formula <= 1/y, "alternating kernel")
            if y == 2:
                require(s1/y == Q(-1, 2), "dropping the taper at Y=2")
            if 1/y >= Q(1, 2) and 1/y <= Q(3, 4):
                require(direct >= Q(3, 16), "central interval")
    print("Positive kernel: rational grid through 512; removing the taper gives -1/2 at 2.")


def prime_weights(limit):
    logp = [arb(0)]*(limit+1)
    prime = bytearray(limit+1)
    for p in range(2, limit+1):
        # Check primality independently of the prime-power array.
        if any(p % j == 0 for j in range(2, isqrt(p)+1)):
            continue
        prime[p] = 1
        r = p
        while r <= limit:
            logp[r] = arb(p).log()
            r *= p
    return logp, prime


def positive_average(z, walk):
    """Integrate A(u) P(z/u)/u between all changes of the two floors."""
    cuts = sorted({Q(i) for i in range(1, z+1)} | {Q(z, i) for i in range(1, z+1)})
    left = Q(0)
    for a, b in zip(cuts, cuts[1:]):
        k = int(2*z/(a+b))
        d = k//2
        s1 = d+1 if k % 2 else -d
        s2 = (d+1)*(2*d+1) if k % 2 else -d*(2*d+1)
        left += walk[int(a)]*(s1*(b-a)/z-s2*(b*b-a*a)/(2*z*z))
    right = sum((isqrt(i)-2*isqrt(i//2))*Q(2*z-2*i-1, 2*z*z) for i in range(1, z))
    require(left == right, f"positive average at {z}")


def identities():
    limit = 128
    mu = mobius(2*limit)
    logp, prime = prime_weights(2*limit)
    parity = toggles(prime)
    walk = [0]
    for k in range(1, limit+1):
        walk.append(walk[-1]+1-2*parity[k])
    for z in range(2, limit+1):
        positive_average(z, walk)
    print("Positive walk averages: exact integral on both sides for 2 <= Z <= 128.")
    c = arb(2).log()

    def g(v):
        return sum(mu[k]*tent(v/k) for k in range(1, int(2*v)+1))

    def prime_sum(v):
        return sum(logp[k]*ball(tent(v/k)) for k in range(2, int(2*v)+1))

    def all_sum(v):
        return sum(arb(k).log()*ball(tent(v/k)) for k in range(1, int(2*v)+1))

    for j in range(2, 2*limit+1):
        v = Q(j, 2)
        args = [(1 if k % 2 else -1, v/k) for k in range(1, int(2*v)+1)]
        require(sum(s*g(u) for s, u in args) == tent(v)-2*tent(v/2), "Mobius identity")
        require(sum(s*walk[int(u)] for s, u in args)
                == isqrt(int(v))-2*isqrt(int(v/2)), "Liouville identity")
        expected = all_sum(v)-2*all_sum(v/2)
        got = sum(s*prime_sum(u) for s, u in args)
        require(abs(got-expected) < arb("1e-50"), "prime identity")
    logp[2] *= 2
    require(abs(prime_sum(Q(2))-all_sum(Q(2))-c) < arb("1e-50"), "altered prime weight")
    print("All three divisor identities through 128 in half steps; doubling Lambda(2) fails.")
    logp[2] = c
    for n in (2, 4, 8):
        x = n*n
        b = cumulative(n)
        charge = log_b = arb(0)
        for j in range(2, 2*x+1):
            gap = b[j]-n*g(Q(x, j))
            require(gap >= 0, "pointwise excess")
            charge += ball(gap)*arb(j).log()
            log_b += b[j]*arb(j).log()
        require(abs(log_b-n*prime_sum(Q(x))-charge) < arb("1e-50"), "bit loss identity")
    print("Signed quotient: accumulated integer excess matches log(B) - N S(N^2) within 1e-50.")


def taper(t):
    if t <= Q(1, 2):
        return Q(1)
    if t >= Q(3, 4):
        return Q(0)
    z = 4*t-2
    return 1-10*z**3+15*z**4-6*z**5


def transformed(s, y):
    a = b = acb(0)
    for k in range(1, 3*y//4+1):
        t = Q(k, y)
        term = (-1)**(k-1)*ball(taper(t))*ball(t)**(-s)
        a += term
        b += term*ball(t).log()
    return a, b


def controls():
    y = 4096
    first = acb.zeta_zero(1)
    outside = acb(arb(3)/5, 24)
    require(abs(transformed(first, y)[0]) < arb("1e-5"), "cutoff at first zero")
    require(abs(transformed(outside, y)[0]) > 1, "ordinary nonzero point")
    # Modify only the alternating transform, multiplying by 1 + a 2^-s or its square.
    a = arb(7)/4
    planted = acb(a.log(), arb.pi())/arb(2).log()
    pairs = [transformed(planted, y//d) for d in (1, 2, 4)]
    simple = [pairs[0][k]+a*pairs[1][k] for k in (0, 1)]
    double = [simple[k]+a*pairs[1][k]+a*a*pairs[2][k] for k in (0, 1)]
    require(abs(simple[0]) < arb("1e-5") and abs(simple[1]) > 1, "simple inserted zero")
    require(all(abs(v) < arb("1e-5") for v in double), "double inserted zero")
    print(f"Taper at {y}: first zero < 1e-5; 0.6+24i > 1 in modulus.")
    print("Inserted zero: log-weighted magnitude > 1 for one copy and < 1e-5 for two.")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    ctx.prec = parser.parse_args().bits
    kernel()
    identities()
    controls()
