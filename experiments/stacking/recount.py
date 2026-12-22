"""An independent recount for journal/medium_lane.md, added as a red-team
check. It has its own simulator and its own reading of the conditions, and
recounts: the flush drain for every frame (up to 3 pulses), the one-row lane's
candidates that pass all four frames with 4 pulses, and the signal search.

Usage: python3 -B -S experiments/stacking/recount.py SCALE
"""
import sys
from itertools import combinations

c = {}
for line in open(sys.argv[1]):
    w = line.split()
    c[w[0]] = list(map(int, w[1:]))
TICKS = 24


def pulses(name):
    v = c[name]
    return [(v[1 + 2 * k], v[2 + 2 * k]) for k in range(v[0])]


base, s0, s1 = c["layout"]
lv = c["links"]
LINKS = [tuple(lv[1 + 4 * k: 5 + 4 * k]) for k in range(lv[0])]
FRAMES = [(pulses("gate") + [(4, 1)], []), (pulses("gate") + [(0, 1)], []),
          (pulses("shared") + pulses("k0"), LINKS), (pulses("shared") + pulses("k1"), LINKS)]


def cell(m):
    return base | (m & 1) << s0 | (m >> 1 & 1) << s1


def run(lanes, bits, drives, links):
    """Returns (final bits, pulses that crossed into cell 1 as a set of (tick, column)) or None."""
    rows = 6 + lanes
    here = set()
    entries = set()
    extra = {}
    for t in range(TICKS):
        new = {s for u, s in drives if u == t} | extra.get(t, set())
        if here & new:
            return None
        here |= new
        nxt = set()
        for s in here:
            x, y = s % 3, s // 3
            if bits >> s & 1:
                if x < 2:
                    nxt.add(s + 1)
            elif y + 1 < rows:
                nxt.add(s + 3)
                if y + 1 == 3 + lanes:
                    entries.add((t + 1, x))
            bits ^= 1 << s
        for u, i, v, j in links:
            if u == t and i in here:
                extra.setdefault(v, set()).add(j)
        here = nxt
    return None if here else (bits, entries)


def passes(lanes, lb, aux, f):
    drives, links = FRAMES[f]
    c1 = 9 + 3 * lanes
    untouched = True
    for m0 in range(4):
        want = m0 if f < 2 else (m0 & ~(1 << (f - 2)) | (f - 2) << (f - 2))
        for m1 in range(4):
            r = run(lanes, cell(m0) | lb << 9 | cell(m1) << c1, drives + aux, links)
            if r is None or r[0] != cell(want) | lb << 9 | cell(m1) << c1:
                return False, False
            untouched = untouched and not r[1]
    return True, untouched


def slots(lanes):
    c1 = 9 + 3 * lanes
    return [(t, s) for s in [9 + 3 * r for r in range(lanes)] + [c1, c1 + 3, c1 + 6] for t in range(16)]


for f, name in enumerate(("query0", "query1", "lesson0", "lesson1")):
    counts, clean = [0] * 4, 0
    for k in range(4):
        for aux in combinations(slots(0), k):
            ok, untouched = passes(0, 0, list(aux), f)
            counts[k] += ok
            clean += ok and untouched
    print(f"flush drain, {name}, by pulses 0 to 3: {counts}; with nothing entering cell 1: {clean}")

all4 = clean = 0
for lb in range(8):
    for aux in combinations(slots(1), 4):
        aux = list(aux)
        untouched = True
        for f in range(4):
            ok, u = passes(1, lb, aux, f)
            if not ok:
                break
            untouched = untouched and u
        else:
            all4 += 1
            clean += untouched
print(f"one-row lane, all four frames with 4 pulses: {all4}; with nothing entering cell 1: {clean}")

for lanes in range(3):
    yes = no = settings = 0
    for lb in range(1 << 3 * lanes):
        seen, valid = [], True
        for a in range(2):
            for m0 in range(4):
                r = run(lanes, cell(m0) | lb << 9 | cell(0) << (9 + 3 * lanes), FRAMES[a][0], [])
                valid = valid and r is not None
                if valid:
                    seen.append((m0 >> a & 1, r[1]))
        if not valid:
            continue
        settings += 1
        every = set().union(*(e for _, e in seen))
        yes += any(all((p in e) == bool(ans) for ans, e in seen) for p in every)
        no += any(all((p in e) != bool(ans) for ans, e in seen) for p in every)
    print(f"signal, lane of {lanes}: {settings} settings drain, {yes} carry yes, {no} carry no")
