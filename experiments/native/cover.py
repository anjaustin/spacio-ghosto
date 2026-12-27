"""For journal/native_cover.md.

cover.py check < DUMP      follows every step of `cover dump`: is it one the method may take, and are the measures right
cover.py run COVER         20 layouts a setting; a line for each method
"""
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor


def distances(start, open_, ways):
    d, edge = {start: 0}, [start]
    while edge:
        edge2 = []
        for v in edge:
            for w in ways(v):
                if w not in d:
                    d[w] = d[v] + 1
                    edge2.append(w)
        edge = edge2
    return d


def follow(line):
    head, rest = line.split(" open", 1)
    n, s, way = head.split()
    n, s = int(n), int(s)
    cells, rest = rest.split(" path", 1)
    path, rest = rest.split(" worst", 1)
    worst, rest = rest.split(" cover", 1)
    cover, mean = rest.split(" mean")
    open_, path = set(map(int, cells.split())), path.split()
    width = n + 2
    ways = lambda c: [d for d in (c + width, c + 1, c - width, c - 1) if d in open_]
    c = int(path[0])
    last, count, since, turn, seen = {c: 0}, {c: 1}, {}, {}, {c}
    age = lambda d, t: t - max(last.get(d, 0), since.get(d, 0))
    period, size = (n * n // 4, 16) if way == "mark-4" else (n * n, 4)
    t, target, bad, covered, looks = 0, None, 0, None, []
    steps = sum(not p.startswith("~") for p in path) - 1
    i = 1
    while i < len(path):
        go, t = int(path[i]), t + 1
        i += 1
        near = ways(c)
        ok = go in near
        if way == "switches":
            order = (c + width, c + 1, c - width, c - 1)
            k = turn.get(c, 3)
            k = next(j % 4 for j in range(k + 1, k + 5) if order[j % 4] in open_)
            turn[c] = k
            ok &= go == order[k]
        elif way == "oldest":
            ok &= last.get(go, -1) == min(last.get(d, -1) for d in near)
        elif way == "fewest":
            ok &= count.get(go, 0) == min(count.get(d, 0) for d in near)
        elif way.startswith("mark"):
            old = lambda d: (t // period - last.get(d, 0) // period) % size
            ok &= old(go) == max(map(old, near))
        elif way == "nearest":
            if not open_ - seen:
                seen = {c}
            d = distances(c, open_, ways)
            goal = min(d[v] for v in open_ - seen)
            back = distances(go, open_, ways)
            ok &= any(d[v] == goal and back[v] == goal - 1 for v in open_ - seen)
        elif way == "worth":
            if target is None or target == c or target not in open_:
                d = distances(c, open_, ways)
                best = max(age(v, t) / d[v] for v in open_ if v != c)
                target = min(v for v in open_ if v != c and age(v, t) / d[v] == best)
            d = distances(target, open_, ways)
            ok &= d[go] == d[c] - 1
        bad += not ok
        c = go
        last[c], count[c] = t, count.get(c, 0) + 1
        seen.add(c)
        if covered is None and all(v in last for v in open_):
            covered = t
        if i < len(path) and path[i].startswith("~"):
            v = int(path[i][1:])
            i += 1
            bad += not s or t % s != 0 or v == c
            open_ ^= {v}
            if v in open_:
                since[v] = t
            bad += len(distances(c, open_, ways)) != len(open_)
            if covered is None and all(v in last for v in open_):
                covered = t
        if t > steps // 2 and t % n == 0:
            ages = [age(v, t) for v in open_]
            looks.append((max(ages), sum(ages) / len(ages)))
    a, b = (sum(x) / len(looks) for x in zip(*looks))
    return not bad and abs(a - float(worst)) < 1e-6 and abs(b - float(mean)) < 1e-6 and (steps if covered is None else covered) == int(cover)


def check():
    with_way = {}
    for line in sys.stdin:
        with_way.setdefault(line.split()[2], []).append(follow(line))
    for way, good in with_way.items():
        print(f"{way} runs {len(good)} good {sum(good)}")
    return not with_way or not all(map(all, with_way.values()))


def run(tool):
    def read(n, s, l):
        out = subprocess.run([tool, "run", str(n), str(s), str(l)], capture_output=True, text=True, check=True).stdout
        return {x.split()[0]: list(map(float, x.split()[1:])) for x in out.splitlines()}
    with ThreadPoolExecutor(8) as pool:
        jobs = {(n, s): [pool.submit(read, n, s, l) for l in range(20)] for n in (16, 32, 64) for s in (1, 16, 256, 0)}
        for (n, s), js in jobs.items():
            rows = [j.result() for j in js]
            for way in rows[0]:
                m = [sum(r[way][i] for r in rows) / len(rows) for i in range(4)]
                print(f"n {n} S {s or 'never'} {way} worst {m[0]:.3f} cover {m[1]:.3f} mean {m[2]:.3f} never-covered {m[3] * len(rows):.0f}", flush=True)


if __name__ == "__main__":
    sys.exit(check() if sys.argv[1:] == ["check"] else run(sys.argv[2]))
