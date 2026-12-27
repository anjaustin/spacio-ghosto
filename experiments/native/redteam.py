"""Independent counter widths, loss propagation and suffix replay checks."""
from functools import lru_cache
from itertools import combinations
from math import comb, gcd
from pathlib import Path
from random import Random
from statistics import median
import sys

from counters import counter_bits


def minors(w, h):
    """Smith factors from gcds of ALL minors, without valuation pivots."""
    # Coefficients of X^i (2-X)^h, truncated at degree w.
    a = [[(-1)**(j-i)*comb(h, j-i)*2**(h-j+i) if i <= j <= i+h else 0
          for j in range(w)] for i in range(w)]

    @lru_cache(None)
    def det(rows, cols):
        if not rows:
            return 1
        return sum((-1)**k*a[rows[0]][j]*det(rows[1:], cols[:k]+cols[k+1:])
                   for k, j in enumerate(cols) if a[rows[0]][j])

    previous, widths, count = 1, [], 0
    for size in range(1, w+1):
        indices = list(combinations(range(w), size))
        divisor = 0
        for rows in indices:
            for cols in indices:
                divisor = gcd(divisor, det(rows, cols))
                count += 1
        ratio, rest = divmod(divisor, previous)
        assert not rest and ratio and not ratio & (ratio-1)
        if ratio > 1:
            widths.append(ratio.bit_length()-1)
        previous = divisor
    assert previous == 1 << (w*h)
    det.cache_clear()
    return tuple(widths[::-1]), count


def members(word):
    while word:
        yield (word & -word).bit_length()-1
        word &= word-1


def clock(w, h, bits, drives, generate=False):
    """Simultaneous shifts. Track the duplicate arrivals before the OR."""
    east = sum(1 << i for i in range(w*h) if i%w != w-1)
    north = (1 << (w*(h-1)))-1
    pending, trace = 0, []
    for t, launch in enumerate(drives):
        if generate:  # only when making the original legal schedule
            launch = drives[t] = launch & ~pending
        assert not launch & pending
        active = launch | pending
        e = (active & bits & east) << 1
        n = (active & ~bits & north) << w
        bits ^= active
        pending = e | n
        trace.append((active, bits, pending, e & n))
    assert not pending
    return trace


def sweep(w, h, start, inputs, loss=None, end=None):
    """Use known losses to settle, or infer the reduced map from the end."""
    incoming, bits = inputs[:], start
    if loss is None:
        loss = [0]*(w*h)
    for s in range(w*h):
        before = (start >> s) & 1
        if end is not None:
            loss[s] = (incoming[s] ^ before ^ (end >> s)) & 1
        n = incoming[s] - loss[s]
        assert n >= 0
        bits ^= (n%2) << s
        east = (n+before)//2
        if s%w+1 < w:
            incoming[s+1] += east
        if s+w < w*h:
            incoming[s+w] += n-east
    return bits, loss


def reduced(w, h, loss):
    result = loss[:]
    for s in range(w*h):
        carry, result[s] = divmod(result[s], 2)
        if s%w+1 < w:
            result[s+1] += carry
        if s+w < w*h:
            result[s+w] += carry
    return result


def rectangles():
    rng = Random(0x3126B0)
    total = merged = repeated = downstream = wrong = late = 0
    for w, h in ((1, 384), (2, 3), (3, 3), (6, 4), (2, 192), (3, 128), (6, 64)):
        depth = [i%w+i//w for i in range(w*h)]
        ports = sum(1 << i for i in range(w*h) if i < w or not i%w)
        for trial in range(64):
            start = rng.getrandbits(w*h)
            drives = [rng.getrandbits(w*h) & ports for _ in range(72)] + [0]*depth[-1]
            full = clock(w,h,start,drives,generate=True)
            for c in (0, 1, 17, 53):
                tail = [0]*(len(drives)-c)
                loss = [0]*(w*h)
                inputs = [0]*(w*h)
                for t, drive in enumerate(drives):
                    for s in members(drive):
                        if t-depth[s] < c:
                            inputs[s] += 1
                            late += t > c
                        else:
                            tail[t-c] |= 1 << s
                    for s in members(full[t][3]):
                        if t+1-depth[s] < c:
                            loss[s] += 1
                past, _ = sweep(w,h,start,inputs,loss)
                # Read the same field on the original space-time diagonal.
                diagonal = sum(((full[c+d-1][1] if c+d else start) >> s & 1) << s
                               for s, d in enumerate(depth))
                assert past == diagonal, (w,h,trial,c)
                replay = clock(w,h,past,tail)
                assert replay[depth[-1]:] == full[c+depth[-1]:], (w,h,trial,c)
                _, decoded = sweep(w,h,start,inputs,end=past)
                assert decoded == reduced(w,h,loss)
                total += 1
                merged += any(loss)
                repeated += max(loss) > 1
                downstream += decoded != [n%2 for n in loss]
                wrong += sweep(w,h,start,inputs)[0] != past
    assert 0 < downstream <= repeated <= merged < total and wrong and late
    print(f"cuts: {total} exact, {late} late old launches, {merged} with losses, {repeated} with repeated losses")
    print(f"cuts: {downstream} reduced maps differ from local parities, {wrong} wrong fields ignoring losses")


def controls():
    # At c=1 a pulse from site 1 at t=0 meets the one from site 4
    # at t=1. Both labels are -1; a cutoff by launch tick separates them.
    full = clock(2,3,16,[2,16,0,0,0])
    past = clock(2,3,16,[2,0,0,0])[-1][1]
    wrong = clock(2,3,past,[16,0,0,0])
    assert full[1][3] == 32 and (full[-1][1],wrong[-1][1]) == (42,10)
    # On a 1 x 4 the last old pulse can still be active at c+D-1.
    full = clock(1,4,0,[1,0,0,0,0])
    replay = clock(1,4,15,[0]*4)
    assert full[3] != replay[2] and full[4] == replay[3]
    print("controls: cutting by launch tick leaves 10 instead of 42; one tick before c+D can differ")


def observations(path):
    lines = Path(path).read_text().splitlines()
    assert lines[-1] == "all masks and snapshots agree"
    rounds = int(lines[0].split()[2])
    assert rounds == 16
    headings = [i for i, line in enumerate(lines) if "ns/query:" in line]
    assert len(headings) == 26
    result = {}
    for i in headings:
        names = lines[i].split(" ns/query: ")[1].split()
        rows = [r.split() for r in lines[i+1:i+1+2*rounds]]
        assert [r[0] for r in rows] == ["wall", "cpu"]*rounds
        assert all(len(r) == len(names)+1 for r in rows)
        values = [list(map(float, r[1:])) for r in rows]
        assert all(min(r) > 0 for r in values)
        assert lines[i] not in result
        result[lines[i]] = values
    return result


def timings(paths):
    """Compute ratios inside each run. Compare elapsed times in matched rows."""
    logs = [observations(path) for path in paths]
    assert all(log.keys() == logs[0].keys() for log in logs)
    for heading in logs[0]:
        print(heading)
        wall, ratios = [], []
        for log in logs:
            rows = log[heading]
            wall.extend(rows[::2])
            for k, clock in enumerate(("wall", "cpu")):
                medians = [median(col) for col in zip(*rows[k::2])]
                print(clock, *(f"{x:.3f}" for x in medians))
                if not k:
                    ratios.append(medians[0]/medians[-1])
        wins = [sum(r[j] < min(r[:j]+r[j+1:]) for r in wall) for j in range(len(wall[0]))]
        print("first/last wall:", *(f"{x:.3f}" for x in ratios))
        print("strict fastest:", *wins, "of", len(wall))


def check():
    shapes = determinants = 0
    for width in (1, 2, 3, 6):
        for height in range(1, 384//width+1):
            bits, n = minors(width,height)
            assert bits == counter_bits(width,height), (width,height,bits)
            shapes += 1
            determinants += n
    print(f"widths: {determinants} exact minors, all {shapes} supported shapes agree")
    rectangles()
    controls()


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("keep assertions enabled")
    if len(sys.argv) == 1:
        check()
    elif len(sys.argv) >= 3 and sys.argv[1] == "timings":
        timings(sys.argv[2:])
    else:
        sys.exit("usage: redteam.py [timings PATH ...]")
