"""For journal/native_four.md.

four.py check < DUMP      works each run of `four dump` out again: pulse by pulse, sand cell by cell, the truth by elimination
four.py run FOUR          errors in parallel, then times one after another; a line for each way and setting
"""
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

WAYS = ((0, 1), (1, 0), (0, -1), (-1, 0))


def eliminate(a, b):
    n = len(b)
    for i in range(n):
        p = max(range(i, n), key=lambda r: abs(a[r][i]))
        a[i], a[p], b[i], b[p] = a[p], a[i], b[p], b[i]
        for r in range(i + 1, n):
            f = a[r][i] / a[i][i]
            if f:
                for c in range(i, n):
                    a[r][c] -= f * a[i][c]
                b[r] -= f * b[i]
    for i in reversed(range(n)):
        b[i] = (b[i] - sum(a[i][c] * b[c] for c in range(i + 1, n))) / a[i][i]
    return b


def check():
    runs = good = 0
    for line in sys.stdin:
        head, rest = line.split(" walls", 1)
        n, k = map(int, head.split())
        parts = []
        for word in (" changes", " seen", " sand", " truth"):
            part, rest = rest.split(word, 1)
            parts.append(part.split())
        parts.append(rest.split())
        pair = lambda words: [tuple(map(int, p.split(","))) for p in words]
        wall, moves = set(pair(parts[0])), pair(parts[1])
        cells = [(x, y) for y in range(n) for x in range(n)]
        inside, middle = set(cells), (n // 2, n // 2)
        count, sand, want = dict.fromkeys(cells, 0), dict.fromkeys(cells, 0), dict.fromkeys(cells, 0.0)
        point, chips = dict.fromkeys(cells, 0), dict.fromkeys(cells, 0)
        for cell in moves:
            near = lambda c: [(j, (c[0] + a, c[1] + b)) for j, (a, b) in enumerate(WAYS) if (c[0] + a, c[1] + b) not in wall]
            # The truth: visits v = start + what the neighbours send.
            free = [c for c in cells if c not in wall]
            at = {c: i for i, c in enumerate(free)}
            a = [[float(i == j) for j in range(len(free))] for i in range(len(free))]
            for c in free:
                out = near(c)
                for _, d in out:
                    if d in at:
                        a[at[d]][at[c]] -= 1 / len(out)
            for c, v in zip(free, eliminate(a, [float(c == middle) for c in free])):
                want[c] += k * v
            for _ in range(k):
                c = middle
                while c in inside:
                    count[c] += 1
                    out = dict(near(c))
                    j = next(j % 4 for j in range(point[c] + 1, point[c] + 5) if j % 4 in out)
                    point[c], c = j, out[j]
            def topple():
                while True:
                    ready = [c for c in cells if c not in wall and chips[c] >= len(near(c))]
                    if not ready:
                        return
                    for c in ready:
                        out = near(c)
                        chips[c] -= len(out)
                        sand[c] += len(out)
                        for _, d in out:
                            if d in inside:
                                chips[d] += 1
            chips[middle] += k
            topple()
            if cell not in wall:
                out, j = [d for _, d in near(cell)], 0
                while chips[cell]:
                    chips[cell] -= 1
                    if out[j % len(out)] in inside:
                        chips[out[j % len(out)]] += 1
                    j += 1
            wall ^= {cell}
        runs += 1
        good += ([count[c] for c in cells] == list(map(int, parts[2])) and [sand[c] for c in cells] == list(map(int, parts[3]))
                 and all(abs(want[c] - float(t)) < 1e-6 for c, t in zip(cells, parts[4], strict=True)))
    print(f"runs {runs} the-same {good}")
    return good != runs or not runs


def run(four):
    read = lambda *a: dict(l.split() for l in subprocess.run([four, *map(str, a)], capture_output=True, text=True, check=True).stdout.splitlines())
    with ThreadPoolExecutor(8) as pool:
        jobs = {n: [pool.submit(read, "errors", n, l) for l in range(8 if n == 256 else 20)] for n in (256, 64, 16)}
        errors = {n: [j.result() for j in js] for n, js in jobs.items()}
    for n in (16, 64, 256):
        for k in (1, 4, 16, 64):
            rows = errors[n]
            mean = lambda w: sum(float(r[f"{k}/{w}"]) for r in rows) / len(rows)
            ways = [w.split("/", 1)[1] for w in rows[0] if w.startswith(f"{k}/")]
            ways = [w for w in ways if w not in ("steps/0", "differ/0") and all(f"{k}/{w}" in r for r in rows)]
            goal = mean("walk/0")
            timed = [w for w in ways if w in ("walk/0", "batch/0", "random/0", "sand/0") or mean(w) <= goal]
            ns = read("times", n, k, *timed)
            print(f"n {n} K {k} layouts {len(rows)} differ {sum(int(r[f'{k}/differ/0']) for r in rows)} steps-a-pulse {mean('steps/0'):.1f}")
            for w in ways:
                print(f"  {w} error {mean(w):.3f} most {max(float(r[f'{k}/{w}']) for r in rows):.3f} ns {ns.get(w, '-')}")
            sys.stdout.flush()


if __name__ == "__main__":
    sys.exit(check() if sys.argv[1:] == ["check"] else run(sys.argv[2]))
