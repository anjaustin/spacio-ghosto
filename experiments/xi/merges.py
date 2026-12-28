# /// script
# requires-python = ">=3.10"
# dependencies = ["python-flint==0.9.0"]
# ///
"""Check every prime merge and compare with a positive approximation. See xi_merges.md."""

from argparse import ArgumentParser
from dataclasses import dataclass
from pathlib import Path
from subprocess import check_output

from flint import arb, ctx

from check import require
from liouville import bounds, factors, prime_flags


def show(value, places=8):
    """Only print a decimal when the entire Arb ball unambiguously rounds to it."""
    scale = 10**places
    z = (value*scale + arb(1)/2).floor().unique_fmpz()
    require(z is not None, f"ambiguous decimal {value}")
    a, b = divmod(abs(int(z)), scale)
    return f"{'-' if z < 0 else ''}{a}.{b:0{places}d}"


def toggles(prime):
    """Independent of the factor table: toggle parity at every prime power."""
    parity = bytearray(len(prime))
    flip = bytes([1, 0])+bytes(range(2, 256))
    p = prime.find(b"\1")
    while p != -1:
        q = p
        while q < len(prime):
            parity[q::q] = parity[q::q].translate(flip)
            q *= p
        p = prime.find(b"\1", p+1)
    return parity


def changes(k, engine, prime):
    """Positive change means a larger score. Each prime must occur exactly once."""
    lines = iter(check_output([engine, str(k)]).splitlines())
    marker, grouped = map(int, next(lines).split())
    require(marker == 0 and grouped > 0, "engine header")
    deltas = {}
    p = prime.find(b"\1", k*k+1)
    for line in lines:
        q, delta = map(int, line.split())
        require(p == q, f"missing or extra prime at {p}")
        deltas[p] = delta
        p = prime.find(b"\1", p+1)
    require(p == -1, "truncated merge list")
    return grouped, deltas


def brute_force(k, grouped, deltas):
    """Assign ordered pairs directly, with trial division for all labels."""
    n, x = bounds(k)
    rows = []
    for i in range(n+1, x+1):
        fs = list(factors(i))
        label = {p for p in fs if p > k*k and fs.count(p) % 2}
        rows.append((i, (-1)**len(fs), label))
    expected = dict.fromkeys(deltas, 0)
    expected[0] = 0
    for i, u, b in rows:
        for j, v, c in rows:
            expected[max(b ^ c, default=0)] += (x+1-max(i, j))*u*v
    require(expected.pop(0) == grouped and expected == deltas, "ordered pairs")


def walks(k, parity, deltas):
    n, x = bounds(k)
    exponent = max(a for a in range(k+1) if a**3 <= k*k)
    stride = 1 << exponent
    candidates = [p for p in deltas if x//2 < p <= 3*x//4]
    changed = set(candidates[stride-1::stride])
    value = energy = shift = altered = half = count = 0
    for t in range(n+1, x+1):
        value += 1-2*parity[t]
        energy += value*value
        if t > x//2 and t in deltas:
            count += 1
            if t in changed:
                shift += 2
        altered += (value+shift)**2
        half += (value+count)**2+count
    return value, energy, half, changed, altered


def early(grouped, deltas, x):
    start = grouped
    total = arb(0)
    for p, delta in deltas.items():
        if p > x//2:
            break
        require(-grouped < delta <= grouped, "early merge range")
        total -= arb(delta)/grouped
        grouped += delta
    loss = (arb(start)/grouped).log()-total
    require(loss >= 0, "early logarithm loss")
    return grouped, total, loss


@dataclass
class Tail:
    total: arb
    loss: arb
    negative: arb
    error: arb
    peak: int
    ratio: arb
    drop: int
    before: int
    from_peak: arb


def late(x, parity, deltas, value, energy, half, changed):
    """Undo one singleton at a time; no repeated scan over running balances."""
    value += 2*len(changed)
    score = energy
    suffix = weighted = ordinary = proxy = 0
    total = negative = error = arb(0)
    best, denom, peak, last = -1, 1, None, None
    for t in range(x, x//2, -1):
        suffix += value
        sign = -1 if t in changed else 1
        value -= sign*(1-2*parity[t])
        if t not in deltas:
            continue
        h = x+1-t
        drop = 2*(h+sign*(suffix+weighted))
        if not changed:
            require(drop == -deltas[t], f"singleton formula at {t}")
        weighted += sign*h
        score += drop
        require(-score <= drop < score, "late merge range")
        r = arb(drop)/score
        total += r
        if drop < 0:
            negative -= r
        if drop*denom >= best*score:
            best, denom, peak, last = drop, score, t, total
        ordinary += h
        proxy += 2*ordinary
        error += abs(r-arb(2*ordinary)/(energy+proxy))
    require(score == half, "halfway score from singleton merges")
    loss = (arb(half)/energy).log()-total
    require(loss >= 0 and error >= negative, "late error accounting")
    logx = arb(x).log()
    predicted = (6*energy*logx**2).root(3)
    return Tail(total, loss, negative, error, peak, (x+1-peak)/predicted, best, denom, last)


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--bits", type=int, default=256)
    parser.add_argument("--engine", type=Path, default=Path("build/xi-merges"))
    args = parser.parse_args()
    ctx.prec = args.bits
    previous = Path(__file__).with_name("out-liouville.txt").read_text().splitlines()
    print("All primes k^2 < p <= X. Early through X/2; late above X/2.")
    print("k  primes  early sum r  late sum r  whole sum r  early log loss  late log loss")
    peaks = []
    for k in range(1, 10):
        x = bounds(k)[1]
        prime = prime_flags(x)
        grouped, deltas = changes(k, args.engine, prime)
        if k <= 3:
            brute_force(k, grouped, deltas)
        parity = toggles(prime)
        value, energy, half, changed, altered = walks(k, parity, deltas)
        old = list(map(int, previous[k+1].split()))
        require([k, x, energy, grouped, half] == old[:2]+old[3:6], "saved scores")
        mid, a, da = early(grouped, deltas, x)
        require(mid == half, "halfway score from earlier merges")
        tail = late(x, parity, deltas, value, energy, half, set())
        total = a+tail.total
        require(abs((arb(grouped)/energy).log()-(total+da+tail.loss)) < arb("1e-40"),
                "logarithm identity")
        require(total >= -arb(k).sqrt(), "finite signed target")
        print(k, len(deltas), *(show(z) for z in (a, tail.total, total, da, tail.loss)), sep="  ")
        peaks.append((k, tail.peak, x+1-tail.peak, show(tail.ratio), show(tail.negative),
                      show(tail.error), show(tail.from_peak)))

    print("k  peak p  h=X+1-p  h/predicted  late negative mass  sum |r-proxy|  sum from peak")
    for row in peaks:
        print(*row, sep="  ")
    print(f"k=9 actual peak r = {tail.drop}/{tail.before}; E = {energy}.")
    predicted_loss = 2*arb.pi()/arb(3).sqrt()*(arb(x).log()/(3*energy)).root(3)
    print(f"  Score before peak / E {show(arb(tail.before)/energy)}; "
          f"predicted loss {show(predicted_loss)}.")
    other = late(x, parity, deltas, value, altered, half, changed)
    require(a+other.total < -arb(k).sqrt(), "altered signs must miss the finite target")
    print(f"k=9 changed {len(changed)} primes in (X/2,3X/4]; same early merges.")
    print(f"  E = {altered}; whole sum r {show(a+other.total)}; "
          f"late negative mass {show(other.negative)}.")
    print(f"  Peak p = {other.peak}; h = {x+1-other.peak}; "
          f"h/predicted {show(other.ratio)}; sum |r-proxy| {show(other.error)}.")
    print("All ordered pairs through k=3; independent parity sieve and every late drop through 9.")


if __name__ == "__main__":
    main()
