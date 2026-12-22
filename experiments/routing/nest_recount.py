"""An independent recount for journal/nesting.md, added as a red-team check.
It has its own simulator, which moves one pulse at a time by the rule, and its
own reading of the conditions. It recounts, for the lesson pair and the gate of
SCALE, every list of harmless sets, the two-bit and three-bit searches, and
the pairs: how many there are, and for 20 drawn by a fixed generator whether
a one-bit complement exists and whether any split leaves both bits a part
with a harmless set.

Usage: python3 -B -S experiments/routing/nest_recount.py SCALE CLEAR0 SET1
"""
import random
import sys
from itertools import combinations, product
from multiprocessing import Pool

PORTS = (0, 1, 2, 3, 6)
SLOTS = [(t, s) for t in range(12) for s in PORTS]
c = {}
for line in open(sys.argv[1]):
    w = line.split()
    c[w[0]] = list(map(int, w[1:]))
BASE, S0, S1 = c["layout"]


def pulses(name):
    v = c[name]
    return [(v[1 + 2 * k], v[2 + 2 * k]) for k in range(v[0])]


def cell(m):
    return BASE | (m & 1) << S0 | (m >> 1 & 1) << S1


def run(bits, drives, links):
    """One 3x3 cell for 12 ticks. Returns (bits, probe seen) or None."""
    here, extra, probe = set(), {}, False
    for t in range(12):
        new = {s for u, s in drives if u == t} | extra.get(t, set())
        if here & new:
            return None
        here |= new
        probe = probe or (t == 6 and 8 in here)
        for u, i, v, j in links:
            if u == t and i in here:
                extra.setdefault(v, set()).add(j)
        nxt = set()
        for s in here:
            if bits >> s & 1:
                if s % 3 < 2:
                    nxt.add(s + 1)
            elif s < 6:
                nxt.add(s + 3)
            bits ^= 1 << s
        here = nxt
    return None if here else (bits, probe)


def harmless(drives, kws, links, quiet):
    for kw in kws:
        for m in range(4):
            r = run(cell(m), drives + kw, links)
            if r is None or r[0] != cell(m) or (quiet and r[1]):
                return False
    return True


def chunk(job):
    part, kws, links, quiet, free, size, first = job
    out = []
    if size == 0:
        return [()] if harmless(part, kws, links, quiet) else []
    for rest in combinations(free[first + 1:], size - 1):
        y = (free[first],) + rest
        if harmless(part + list(y), kws, links, quiet):
            out.append(y)
    return out


def lists(pool, z, kws, links, quiet, reserved, bound):
    """For each part of z (as a bit mask over z in slot order): the harmless sets, by size."""
    free = [x for x in SLOTS if x not in reserved]
    z = sorted(z)
    jobs, keys = [], []
    for r in range(1 << len(z)):
        part = [z[i] for i in range(len(z)) if r >> i & 1]
        for size in range(bound + 1):
            for first in range(len(free) if size else 1):
                jobs.append((part, kws, links, quiet, free, size, first))
                keys.append((r, size))
    got = {}
    for key, found in zip(keys, pool.map(chunk, jobs, chunksize=4)):
        got.setdefault(key, []).extend(found)
    return z, got


def search(k, z, got, kws, links, quiet, bound):
    """The fewest complement pulses in total, how many solutions have that total, in how many splits."""
    full = (1 << len(z)) - 1
    best = None
    for owner in product(range(k), repeat=len(z)):
        x = [sum(1 << i for i in range(len(z)) if owner[i] == b) for b in range(k)]
        xs = [[z[i] for i in range(len(z)) if owner[i] == b] for b in range(k)]
        options = [[y for size in range(bound + 1) for y in got.get((full & ~x[b], size), [])] for b in range(k)]
        counts = {}
        for ys in product(*options):
            flat = [p for y in ys for p in y]
            if len(set(flat)) != len(flat):
                continue
            ok = True
            for miss in range(1, 1 << k):
                if bin(miss).count("1") < 2:
                    continue
                drives = [p for b in range(k) for p in (ys[b] if miss >> b & 1 else xs[b])]
                if not harmless(drives, kws, links, quiet):
                    ok = False
                    break
            if ok:
                counts[len(flat)] = counts.get(len(flat), 0) + 1
        if counts:
            total = min(counts)
            if best is None or total < best[0]:
                best = [total, 0, 0]
            if total == best[0]:
                best[1] += counts[total]
                best[2] += 1
    return best


def pair_rows(x):
    out = []
    fc, lc = CLEAR[x]
    for y, (fs, ls) in enumerate(SET):
        if lc == ls or (lc[2], lc[3]) == (ls[2], ls[3]):
            continue
        both = fc | fs
        if (lc[2], lc[3]) in both or (ls[2], ls[3]) in both or len(fc ^ fs) != 4:
            continue
        links = [lc, ls]
        good = True
        for m in range(4):
            a = run(cell(m), list(fc), links)
            b = run(cell(m), list(fs), links)
            if a is None or b is None or a[0] != cell(m & 2) or b[0] != cell(m | 2):
                good = False
                break
        if good:
            out.append((x, y))
    return out


def load(path):
    out = []
    for line in open(path):
        _, f, l = line.split()
        f, l = int(f, 16), int(l, 16)
        out.append((frozenset(SLOTS[i] for i in range(60) if f >> i & 1), (l & 15, l >> 4 & 15, l >> 8 & 15, l >> 12 & 15)))
    return out


CLEAR, SET = load(sys.argv[2]), load(sys.argv[3])

if __name__ == "__main__":
    lv = c["links"]
    links = [tuple(lv[1 + 4 * i: 5 + 4 * i]) for i in range(lv[0])]
    with Pool() as pool:
        a, k0, k1 = pulses("shared"), pulses("k0"), pulses("k1")
        reserved = set(a + k0 + k1) | {(u, j) for _, _, u, j in links}
        z, got = lists(pool, a, [k0, k1], links, False, reserved, 4)
        print("lesson lists:", {r: [len(got.get((r, s), [])) for s in range(5)] for r in range(16) if any(got.get((r, s)) for s in range(5))})
        for k in (2, 3):
            print(f"lesson, {k} bits:", search(k, z, got, [k0, k1], links, False, 4))
        g = pulses("gate")
        keys = [[(4, 1)], [(0, 1)]]
        zq, gotq = lists(pool, g, keys, [], True, set(g) | {(4, 1), (0, 1)}, 5)
        print("query lists:", {r: [len(gotq.get((r, s), [])) for s in range(6)] for r in range(32) if any(gotq.get((r, s)) for s in range(6))})
        for k in (2, 3):
            print(f"query, {k} bits:", search(k, zq, gotq, keys, [], True, 5))
        pairs = [p for rows in pool.map(pair_rows, range(len(CLEAR)), chunksize=16) for p in rows]
        print("pairs with 4 routing links:", len(pairs))
        for index in sorted(random.Random(20261222).sample(range(1, len(pairs) + 1), 20)):
            x, y = pairs[index - 1]
            (fc, lc), (fs, ls) = CLEAR[x], SET[y]
            shared, only0, only1 = sorted(fc & fs), sorted(fc - fs), sorted(fs - fc)
            res = set(fc | fs) | {(lc[2], lc[3]), (ls[2], ls[3])}
            zp, gp = lists(pool, shared, [only0, only1], [lc, ls], False, res, 4)
            has = {r for r, _ in gp if gp[(r, _)]}
            full = (1 << len(zp)) - 1
            print(index, int(any(r in has and (full & ~r) in has for r in range(full + 1))), int(0 in has))
