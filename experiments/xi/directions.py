# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""One late merge per square. Integer calculations only. See xi_directions.md."""

from array import array
from itertools import accumulate, groupby
from math import isqrt

from check import require
from liouville import bounds, labels, prime_flags, sign
from merges import toggles


def window(m):
    b = m.bit_length()
    exponent = max(a for a in range(b+1) if a**3 <= b*b)
    h = m << exponent
    x = m*m
    return max(x//2+1, x+1-2*h), x+1-h


def sample(limit, prime):
    """Choose the first eligible prime before looking at the running sums."""
    choices = {}
    needed = {0}
    for m in range(2, limit+1):
        lo, hi = window(m)
        p = prime.find(b"\1", lo, hi+1) if lo <= hi else -1
        if p != -1:
            choices[m] = p
            needed.update((m, p-1, m*m))
    return choices, needed


def balances(parity, prime, needed, bias):
    """Store the two running sums only at query points."""
    value = area = 0
    saved = {0: (0, 0)}
    # floor(t^(3/4)) advances by one when t^3 reaches the next fourth power.
    target, next_power = 0, 1
    for t in range(1, len(prime)):
        if bias:
            if t*t*t >= next_power:
                target += 1
                next_power = (target+1)**4
            step = -1 if prime[t] or value >= bias*target else 1
        else:
            step = 1-2*parity[t]
        value += step
        area += value
        if t in needed:
            saved[t] = value, area
    if bias:
        require(target == isqrt(isqrt((len(prime)-1)**3)), "control threshold")
        require(abs(value-bias*target) <= 6, "control drift")
    return saved


def check_square(m, p, parity, prime, expected):
    """Independently sum all group squares before and after the merge."""
    x = m*m
    walk = singles = before = after = 0
    for t in range(m+1, x+1):
        walk += 1-2*parity[t]
        if t >= p:
            singles += prime[t]
        before += (walk+singles)**2+singles
        other = singles-(t >= p)
        after += (walk+other)**2+other
    require(before-after == 2*expected, f"square score at {m}")


def check_all(k, prime, choices, drops):
    """Use the factor sieve, divisors grouped by quotient and direct weighted steps."""
    a = labels(k)
    prefix = array("i", accumulate((sign(a[t]) for t in range(1, len(a))), initial=0))
    for m in range(2, isqrt(len(a)-1)+1):
        x = m*m
        first = 1
        convolution = 0
        while first <= x:
            q = x//first
            last = x//q
            convolution += ((last % 2)-((first-1) % 2))*prefix[q]
            first = last+1
        require(convolution == m-2*isqrt(x//2), f"alternating divisor sum at {m}")
        if m in choices:
            p = choices[m]
            weighted = sum((x+1-i)*(sign(a[i])+prime[i]) for i in range(p, x+1))
            require((x+1-p)*(prefix[p-1]-prefix[m])+weighted == drops[m],
                    f"weighted steps at {m}")


def ranges(indices):
    spans = []
    for _, run in groupby(enumerate(indices), key=lambda pair: pair[1]-pair[0]):
        values = [m for _, m in run]
        spans.append(str(values[0]) if len(values) == 1 else f"{values[0]}..{values[-1]}")
    return ", ".join(spans)


def main():
    k = 9
    limit = isqrt(bounds(k)[1])
    require(limit**2 == bounds(k)[1], "square endpoint")
    prime = prime_flags(limit**2)
    parity = toggles(prime)
    choices, needed = sample(limit, prime)
    require(limit in choices, "last endpoint has no prime")
    # Prefix prime counts and sums give the extra area from unmerged primes.
    count = total = 0
    primes = {0: (0, 0)}
    for t in range(1, len(prime)):
        if prime[t]:
            count += 1
            total += t
        if t in needed:
            primes[t] = count, total

    print("First eligible prime at each endpoint m^2, reset at m; ties count as passes.")
    print("M  empty windows  decreases or ties  increases  all misses  floor(sqrt(M))")
    drops = {}
    for bias in (0, -1, 1):
        saved = balances(parity, prime, needed, bias)
        bad = []
        empty = checked = 0
        for m in range(2, limit+1):
            if m not in choices:
                empty += 1
            else:
                p = choices[m]
                x = m*m
                h = x+1-p
                count = primes[x][0]-primes[p-1][0]
                total = primes[x][1]-primes[p-1][1]
                half_drop = (saved[x][1]-saved[p-1][1]-h*saved[m][0]
                             +(x+1)*count-total)
                if half_drop < 0:
                    bad.append(m)
                else:
                    require(saved[x][0] >= -m-h, "one-sided balance")
                if not bias:
                    drops[m] = half_drop
                    if m <= 128 or m == limit:
                        check_square(m, p, parity, prime, half_drop)
                        checked += 1
            if not bias and m in (128, 256, 512, 1024, 2048, limit):
                print(m, empty, m-1-empty-len(bad), len(bad), empty+len(bad), isqrt(m), sep="  ")
        if not bias:
            check_all(k, prime, choices, drops)
            print(f"Increases at m = {ranges(bad)}.")
            print(f"Direct before/after square sums at {checked} endpoints.")
            print(f"Second sieve: {limit-1} alternating divisor sums and {len(drops)} weighted drops.")
            print(f"Last endpoint: p = {p}; drop = {2*half_drop}; L_0(m^2) = {saved[x][0]}.")
        else:
            require(len(bad) == (len(choices) if bias < 0 else 0), "drift control")
            print(f"Drift {bias:+d} times t^(3/4): {len(bad)} increases in {len(choices)} tests; "
                  f"final balance {saved[limit**2][0]}.")


if __name__ == "__main__":
    main()
