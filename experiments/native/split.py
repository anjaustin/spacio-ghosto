"""For journal/native_split.md: parts A, B and D. A line for each list, then the tallies.

split.py lists        everything
split.py check        the unevenness and the column again, the long way, on short lists
"""
import random
import sys
from bisect import bisect_right
from concurrent.futures import ProcessPoolExecutor
from itertools import accumulate


def column(m, owner):
    """Request k leaves by the exit that is the number of ones at the low end of k, at most m."""
    def leaves(k):
        e = 0
        while e < m and k >> e & 1:
            e += 1
        return e
    return [owner[leaves(k)] for k in range(1 << m)]


def tree(weights):
    q = sum(weights)
    m = max(1, (q - 1).bit_length())
    ends = list(accumulate(weights))
    order = [int(f"{k:0{m}b}"[::-1], 2) for k in range(1 << m)]
    return [bisect_right(ends, leaf) for leaf in order if leaf < q]


def robin(weights):
    q, have, out = sum(weights), [0] * len(weights), []
    for _ in range(q):
        have = [a + b for a, b in zip(have, weights)]
        best = have.index(max(have))
        have[best] -= q
        out.append(best)
    return out


def swings(order, weights):
    """For each destination the least and the most its count is ahead of its share, in q-ths, after any number of requests."""
    q, out = sum(weights), []
    for i, w in enumerate(weights):
        at = low = high = 0
        for d in order:
            at += (q if d == i else 0) - w
            low, high = min(low, at), max(high, at)
        out.append((low, high))
    return out


def uneven(order, weights):
    return max(high - low for low, high in swings(order, weights)) / sum(weights)


def wait(pick, weights, gaps):
    """One at a time at each destination, each request there taking 0.9 q / w mean gaps."""
    q = sum(weights)
    takes = [0.9 * q / w for w in weights]
    free, now, total = [0.0] * len(weights), 0.0, 0.0
    for k, gap in enumerate(gaps):
        now += gap
        d = pick(k)
        start = max(now, free[d])
        total += start - now
        free[d] = start + takes[d]
    return total / len(gaps)


def blocks(order, weights, rng):
    q, taken, have, sent = len(order), 0, [[0, 0] for _ in range(8)], [0] * len(weights)
    worst = 0
    for t in range(1, 100001):
        worker = have[rng.randrange(8)]
        if worker[0] == worker[1]:
            worker[:] = [taken, taken + 64]
            taken += 64
        sent[order[worker[0] % q]] += 1
        worker[0] += 1
        worst = max(worst, max(abs(s * q - t * w) for s, w in zip(sent, weights)))
    return worst / q


def one(job):
    kind, k = job
    rng = random.Random(f"split {kind} {k}")
    if kind == "column":
        m = rng.randint(3, 7)
        n = rng.randint(2, min(8, m + 1))
        while True:
            owner = [rng.randrange(n) for _ in range(m + 1)]
            if len(set(owner)) == n:
                break
        size = [1 << (m - 1 - e) for e in range(m)] + [1]
        weights = [sum(s for s, o in zip(size, owner) if o == i) for i in range(n)]
        ours = column(m, owner)
    else:
        weights = [rng.randint(1, 16) for _ in range(rng.randint(2, 8))]
        ours = tree(weights)
    other, q = robin(weights), sum(weights)
    exact = all(len(o) == q and all(o.count(i) == w for i, w in enumerate(weights)) for o in (ours, other))
    ends = list(accumulate(weights))
    drawn = [bisect_right(ends, rng.randrange(q)) for _ in range(200000)]
    gaps = [rng.expovariate(1) for _ in range(200000)]
    return (kind, k, weights, exact, uneven(ours, weights), uneven(other, weights), uneven(drawn[:100000], weights),
            wait(lambda i: ours[i % q], weights, gaps), wait(lambda i: other[i % q], weights, gaps),
            wait(lambda i: drawn[i], weights, gaps), blocks(ours, weights, rng), blocks(other, weights, rng))


def lists():
    with ProcessPoolExecutor() as pool:
        rows = list(pool.map(one, [(kind, k) for kind in ("column", "tree") for k in range(200)], chunksize=4))
    for r in rows:
        print(f"{r[0]} {r[1]} weights {','.join(map(str, r[2]))} exact {'yes' if r[3] else 'no'} "
              f"uneven {r[4]:.3f} {r[5]:.3f} {r[6]:.1f} wait {r[7]:.3f} {r[8]:.3f} {r[9]:.3f} blocks {r[10]:.2f} {r[11]:.2f}")
    for kind in ("column", "tree"):
        t = [r for r in rows if r[0] == kind]
        mid = lambda c: sorted(r[c] for r in t)[len(t) // 2]
        print(f"all {kind}: lists {len(t)} exact {sum(r[3] for r in t)}"
              f" | uneven, medians: {kind} {mid(4):.3f} robin {mid(5):.3f} random {mid(6):.1f};"
              f" {kind} less {sum(r[4] < r[5] - 1e-9 for r in t)}, the same {sum(abs(r[4] - r[5]) < 1e-9 for r in t)},"
              f" more {sum(r[4] > r[5] + 1e-9 for r in t)}; random over the worse of the two, least {min(r[6] / max(r[4], r[5]) for r in t):.1f}"
              f" | wait, medians: {kind} {mid(7):.2f} robin {mid(8):.2f} random {mid(9):.2f};"
              f" both under random {sum(max(r[7], r[8]) < r[9] for r in t)}, within 5% of robin {sum(abs(r[7] / r[8] - 1) <= .05 for r in t)},"
              f" over 5% less {sum(r[7] < .95 * r[8] for r in t)}, over 5% more {sum(r[7] > 1.05 * r[8] for r in t)}"
              f" | blocks: most over the list's own {max(max(r[10] / r[4], r[11] / r[5]) for r in t):.2f}, medians {mid(10):.2f} {mid(11):.2f}")


def check():
    rng, good = random.Random(7), 0
    for _ in range(300):
        m = rng.randint(1, 5)
        owner = list(range(m + 1))
        bits, seen = [0] * m, []
        for _ in range(1 << m):  # the switches themselves
            e = 0
            while e < m:
                bits[e] ^= 1
                if bits[e]:
                    break
                e += 1
            seen.append(e)
        weights = [rng.randint(1, 5) for _ in range(rng.randint(2, 4))]
        q, order = sum(weights), rng.choice((tree, robin))(weights)
        long = order * 3
        slow = max(abs(long[a:b].count(i) - (b - a) * w / q) for i, w in enumerate(weights)
                   for a in range(q) for b in range(a, a + 2 * q))
        good += seen == column(m, owner) and abs(slow - uneven(order, weights)) < 1e-9
    print(f"check 300 the-same {good}")
    return good != 300


if __name__ == "__main__":
    sys.exit(check() if sys.argv[1:] == ["check"] else lists())
