"""For journal/native_forget.md: when a wire forgets. Written from the rule; shares no code with the Lean file or the other tools.

forget.py cases S            every shape of at most S sites; every pulse-in site i, source s, destination d; every state. One pulse at a
                             time: the wire's pulse goes in at d after the last pulse has left. A line for each shape, then the totals
forget.py pairs W H          for every i, s, d of statement 1 with i and d ports: the two starts of the Lean proof, as
                             W H i s d b c, sites numbered from the south-west, east along each row, states as hexadecimal numbers
"""
import sys
from concurrent.futures import ProcessPoolExecutor
from math import comb


def pulse(w, h, st, site):
    """The state after one pulse, and the sites it passed as a bit mask."""
    x, y, seen = site % w, site // w, 0
    while x < w and y < h:
        k = y * w + x
        bit = st >> k & 1
        st ^= 1 << k
        seen |= 1 << k
        if bit:
            x += 1
        else:
            y += 1
    return st, seen


def visits(w, h, st, load):
    """What each site sees of a load of pulses, by counts alone: each site sends its pulses north and east in turn."""
    seen = list(load)
    for k in range(w * h):
        n, bit = seen[k], st >> k & 1
        east, north = ((n + 1) // 2, n // 2) if bit else (n // 2, (n + 1) // 2)
        if k % w + 1 < w:
            seen[k + 1] += east
        if k + w < w * h:
            seen[k + w] += north
    return seen


def least(w, h, st, i, s, d, limit):
    for k in range(limit + 1):
        load = [0] * (w * h)
        load[i] += 1
        load[d] += k
        if visits(w, h, st, load)[s] == k:
            return k
    return None


WHAT = ("triples", "states", "forget", "against-1", "never-rest", "never-rest-where-d-is-not-s", "counts", "against-2",
        "pairs-d-s", "against-4")


def shape(wh):
    w, h = wh
    n, line = w * h, dict.fromkeys(WHAT, 0)
    table = [[pulse(w, h, st, site) for st in range(1 << n)] for site in range(n)]
    for s in range(n):
        for d in range(n):
            below = d % w <= s % w and d // w <= s // w
            ends, fired = [None] * (1 << n), [0] * (1 << n)
            for st in range(1 << n):  # where a pulse put in at d ends, and how often the wire fires
                now, k = st, 0
                while k <= 1 << n:
                    now, seen = table[d][now]
                    if not seen >> s & 1:
                        ends[st], fired[st] = now, k
                        break
                    k += 1
            for i in range(n):
                reached, rest = {}, 0
                for st in range(1 << n):
                    mid, seen = table[i][st]
                    k = 0
                    if seen >> s & 1:
                        end, k = ends[mid], fired[mid] + 1
                    else:
                        end = mid
                    if end is None:
                        line["never-rest"] += 1
                        line["never-rest-where-d-is-not-s"] += d != s
                        continue
                    rest += 1
                    reached[end] = reached.get(end, 0) + 1
                    line["counts"] += 1
                    line["against-2"] += least(w, h, st, i, s, d, k) != k
                forgets = len(reached) < rest
                line["triples"] += 1
                line["states"] += 1 << n
                line["forget"] += forgets
                line["against-1"] += forgets != (below and d != s and i % w <= s % w and i // w <= s // w)
                if i == d and below and d != s:
                    a, c = s % w - d % w, s // w - d // w
                    line["pairs-d-s"] += 1
                    line["against-4"] += len(reached) << (a + c) != (1 << n) * ((1 << (a + c)) - comb(a + c, a))
    return line


def cases(most):
    shapes = [(w, h) for w in range(1, most + 1) for h in range(1, most // w + 1)]
    total = dict.fromkeys(WHAT, 0)
    with ProcessPoolExecutor() as pool:
        for (w, h), line in zip(shapes, pool.map(shape, shapes)):
            print(f"shape {w} by {h} " + " ".join(f"{k} {v}" for k, v in line.items()), flush=True)
            for k, v in line.items():
                total[k] += v
    print("all " + " ".join(f"{k} {v}" for k, v in total.items()))


def pairs(w, h):
    n = w * h
    full = (1 << n) - 1
    ports = [k for k in range(n) if k % w == 0 or k // w == 0]
    for s in range(n):
        xs, ys = s % w, s // w
        for d in ports:
            for i in ports:
                xd, yd, xi, yi = d % w, d // w, i % w, i // w
                if d == s or xd > xs or yd > ys or xi > xs or yi > ys:
                    continue
                mx, my = max(xi, xd), max(yi, yd)
                c = 0
                for k in range(n):
                    x, y = k % w, k // w
                    if (mx, my) == (xs, ys):
                        east = x < xs
                    else:
                        east = (x < xs and x != mx) or (x == xs and x == mx and y == my)
                    c |= east << k
                after = pulse(w, h, c, d)[0]
                print(w, h, i, s, d, f"{full ^ pulse(w, h, after, i)[0]:x}", f"{full ^ pulse(w, h, c, i)[0]:x}")


if __name__ == "__main__":
    if sys.argv[1] == "cases":
        cases(int(sys.argv[2]))
    else:
        pairs(int(sys.argv[2]), int(sys.argv[3]))
