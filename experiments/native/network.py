"""For journal/native_network.md.

network.py check < DUMP      works the runs of `network dump` out again
network.py run NETWORK       both parts, 20 networks a setting; a line for each method
"""
import subprocess
import sys
from collections import deque
from concurrent.futures import ThreadPoolExecutor


def check():
    runs = good = 0
    for line in sys.stdin:
        head, rest = line.split(" links", 1)
        n, goal, k = map(int, head.split())
        links, rest = rest.split(" changes", 1)
        changes, rest = rest.split(" starts", 1)
        starts, costs = rest.split(" costs", 1)
        links = [tuple(map(int, x.split(","))) for x in links.split()]
        changes, starts = list(map(int, changes.split())), list(map(int, starts.split()))
        near = {v: [(i, a + b - v) for i, (a, b, _) in enumerate(links) if v in (a, b)] for v in range(n)}

        def far(up):
            d, todo = {goal: 0}, deque([goal])
            while todo:
                v = todo.popleft()
                for i, w in near[v]:
                    if up[i] and w not in d:
                        d[w] = d[v] + 1
                        todo.append(w)
            return d
        got = []
        for way in ("switches", "fresh", "rise", "mend"):
            up, hops, wire, radio = [bool(x[2]) for x in links], 0, 0, 0
            h, last, queue = far(up), dict.fromkeys(range(n), -1), iter(starts)
            tell = lambda v: sum(up[i] for i, _ in near[v])
            for c in changes:
                for _ in range(k):
                    v = next(queue)
                    while v != goal:
                        ways = [(i, w) for i, w in near[v] if up[i]]
                        if way == "switches":
                            i, w = min(ways, key=lambda x: (x[0] <= last[v], x[0]))
                            last[v] = i
                        else:
                            i, w = min(ways, key=lambda x: (h[x[1]], x[0]))
                            new = h[w] + 1
                            if way == "rise" and new > h[v] or way == "mend" and new != h[v]:
                                h[v] = new
                                wire, radio = wire + tell(v), radio + 1
                        v, hops = w, hops + 1
                up[c] = not up[c]
                if way != "switches" and up[c]:
                    wire, radio = wire + 2, radio + 2
                if way == "fresh":
                    d = far(up)
                    for v in range(n):
                        if d[v] != h[v]:
                            wire, radio = wire + tell(v), radio + 1
                    h = d
            got += [hops, wire, radio]
        runs += 1
        good += got == list(map(int, costs.split()))
    print(f"runs {runs} the-same {good}")
    return good != runs or not runs


def run(tool):
    def read(part, kind, n, s):
        out = subprocess.run([tool, part, kind, str(n), str(s)], capture_output=True, text=True, check=True).stdout
        return {l.split()[0]: list(map(float, l.split()[1:])) for l in out.splitlines()}
    with ThreadPoolExecutor(8) as pool:
        jobs = {(p, kind, n): [pool.submit(read, p, kind, n, s) for s in range(20)]
                for p in ("cost", "load") for kind in ("near", "hub") for n in (16, 64, 256)}
        for (part, kind, n), js in jobs.items():
            rows = [j.result() for j in js]
            for key in rows[0]:
                mean = [sum(r[key][i] for r in rows) / len(rows) for i in range(3)]
                what = "hops {:.3f} wire {:.3f} radio {:.3f}" if part == "cost" else "wait {:.3f} done {:.0f} rate {:.3f}"
                print(part, kind, n, key.replace("/", " "), what.format(*mean), flush=True)


if __name__ == "__main__":
    sys.exit(check() if sys.argv[1:] == ["check"] else run(sys.argv[2]))
