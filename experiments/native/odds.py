"""For journal/native_odds.md. Exact fractions; shares no code with odds.c.

odds.py witness < DUMP      repeat every case of "odds dump": counts, error and bound
odds.py nets NET DIR        part B: draw 300 nets, run each at 50, 200 and 600 pulses with the net tool, a line for each run
"""
import random
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction as Q
from pathlib import Path


def solve(rows, right):
    """x with rows x = right, for several right sides at once."""
    n = len(rows)
    m = [list(map(Q, rows[i])) + list(map(Q, right[i])) for i in range(n)]
    for k in range(n):
        p = next(r for r in range(k, n) if m[r][k])
        m[k], m[p] = m[p], m[k]
        m[k] = [a / m[k][k] for a in m[k]]
        for r in range(n):
            if r != k and m[r][k]:
                f = m[r][k]
                m[r] = [a - f * b for a, b in zip(m[r], m[k])]
    return [row[n:] for row in m]


def witness():
    good = total = 0
    for line in sys.stdin:
        f = line.split()
        w, h = int(f[1]), int(f[2])
        n = w * h
        wires = [tuple(map(int, x.split(">"))) for x in f if ">" in x]
        bits = [int(c) for c in f[f.index("start") + 1]]
        follow = [[0] * n for _ in range(n)]
        for x in range(w):
            for y in range(h):
                if x + 1 < w:
                    follow[y * w + x][y * w + x + 1] += Q(1, 2)
                if y + 1 < h:
                    follow[y * w + x][y * w + w + x] += Q(1, 2)
        for s, d in wires:
            follow[s][d] += 1
        one = [[int(i == j) for j in range(n)] for i in range(n)]
        g = solve([[one[i][j] - follow[i][j] for j in range(n)] for i in range(n)], one)
        bound = max(sum(abs((g[u + w][v] if u + w < n else 0) - (g[u + 1][v] if (u + 1) % w else 0)) for u in range(n)) / 2
                    for v in range(n))
        seen, worst = [0] * n, 0
        for t in range(1, 2001):
            waiting = [0]
            while waiting:
                v = waiting.pop(0)
                seen[v] += 1
                waiting += [d for s, d in wires if s == v]
                if bits[v]:
                    waiting += [v + 1] if (v + 1) % w else []
                else:
                    waiting += [v + w] if v + w < n else []
                bits[v] = 1 - bits[v]
            worst = max(worst, max(abs(seen[v] - t * g[0][v]) for v in range(n)))
        total += 1
        good += (seen == list(map(int, f[f.index("seen") + 1:]))
                 and abs(float(bound) - float(f[f.index("bound") + 1])) < 1e-9
                 and abs(float(worst) - float(f[f.index("error") + 1])) < 1e-9)
    print(f"witness cases {total} the-same {good}")
    return good != total


def drawn(k):
    rng = random.Random(f"odds {k}")
    parts, wires = [], []
    for j in range(rng.randint(2, 5)):
        q = rng.randint(2, 16)
        p = rng.randint(1, q - 1)
        parts.append((p, q))
        if j:
            wires += [(i, j) for i in rng.sample(range(j), min(j, rng.randint(1, 2)))]
        if 2 * p <= q and rng.random() < 1 / 3:
            wires.append((j, j))
    return parts, wires


def net(job):
    tool, folder, k, pulses = job
    parts, wires = drawn(k)
    n = len(parts)
    path = Path(folder) / f"{k}-{pulses}.net"
    path.write_text(f"ticks {pulses * 100 + 4000}\n" + "".join(f"share s{j} {p} {q}\n" for j, (p, q) in enumerate(parts))
                    + "".join(f"wire s{i}.out -> s{j}.in\n" for i, j in wires) + f"input s0.in at 0 every 100 times {pulses}\n")
    # x[j] = what goes into part j: x[j] - sum of p/q x[i] over the wires into j = the pulses put in
    rows = [[Q(int(i == j)) for i in range(n)] for j in range(n)]
    for i, j in wires:
        rows[j][i] -= Q(*parts[i])
    x = [r[0] for r in solve(rows, [[pulses if j == 0 else 0] for j in range(n)])]
    head = f"net {k} pulses {pulses} parts {n} loops {sum(i == j for i, j in wires)}"
    run = subprocess.run([tool, "--line", str(path)], capture_output=True, text=True)
    if run.returncode:
        return f"{head} exit {run.returncode} {run.stdout.strip()[:60]}"
    out = [int(m) for m in re.findall(r"\| s\d+ share .*? out (\d+)", run.stdout)]
    assert len(out) == n
    error = max(abs(out[j] - x[j] * Q(*parts[j])) for j in range(n))
    return f"{head} laid-out agrees {run.stdout.count(' agrees')} error {float(error):.3f}"


def nets(tool, folder):
    jobs = [(tool, folder, k, pulses) for k in range(300) for pulses in (50, 200, 600)]
    with ThreadPoolExecutor(8) as pool:
        for line in pool.map(net, jobs):
            print(line, flush=True)


if __name__ == "__main__":
    sys.exit(witness() if sys.argv[1] == "witness" else nets(*sys.argv[2:4]))
