"""Part 2 of journal/exhaust.md in learn.simulate: the same lines as chain.c.

Usage: python3 -B -S experiments/exhaust/chain.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, simulate  # noqa: E402

TICKS = 40
FRAME = [(1, 3), (2, 0), (6, 0), (7, 2), (9, 6)]
MASK = (1 << 64) - 1

for n in (2, 3, 4):
    for setting in ("base", "random"):
        for key in (0, 1):
            events = [0] * TICKS
            for t, s in FRAME + [(0 if key else 4, 1)]:
                events[t] |= 1 << s
            program = Program((Grid(3, 3 * n),), tuple(events), ()).check()
            rest, rng = 0, 20261222 + n
            for j in range(1, n):
                rng ^= rng << 13 & MASK
                rng ^= rng >> 7
                rng ^= rng << 17 & MASK
                rest |= ((rng & 511) if setting == "random" else 240) << 9 * j
            crossing, down, last, failures = {}, {}, {}, 0
            for s in range(512):
                try:
                    trace = simulate(program, rest | s)
                except ValueError:
                    failures += 1
                    crossing[s] = down[s] = last[s] = None
                    continue
                c, d, e, before = [], [], [], rest | s
                for t, step in enumerate(trace):
                    for i in range(9 * n):
                        if step.active >> i & 1:
                            b, y, x = before >> i & 1, i // 3, i % 3
                            if not b and y == 2:
                                c.append((t, x))
                            if (x == 2) if b else (y == 3 * n - 1):
                                if y >= 3:
                                    d.append((t, i, b))
                                if y >= 3 * (n - 1):
                                    e.append((t, i, b))
                    before = step.bits
                crossing[s] = tuple(c)
                down[s] = (trace[-1].bits >> 9, tuple(d))
                last[s] = (trace[-1].bits >> 9 * (n - 1), tuple(e))
            pairs = [(s, s ^ 1 << b) for s in range(512) for b in range(9) if s < s ^ 1 << b]
            differ = [sum(x[a] != x[b] for a, b in pairs) for x in (crossing, down, last)]
            leak = sum(crossing[a] == crossing[b] and down[a] != down[b] for a, b in pairs)
            print(n, setting, key, failures, "|", len(set(crossing.values())), len(set(down.values())),
                  len(set(last.values())), "|", differ[0], differ[1], differ[2], "of", len(pairs), "|", leak)
