"""Post hoc for journal/exhaust.md: how many pulses cross each boundary of the
four-cell chain, over the 512 states of cell 0, for each key and setting.

Usage: python3 -B -S experiments/exhaust/reach.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, simulate  # noqa: E402

N, TICKS, MASK = 4, 40, (1 << 64) - 1
for setting in ("base", "random"):
    for key in (0, 1):
        events = [0] * TICKS
        for t, s in [(1, 3), (2, 0), (6, 0), (7, 2), (9, 6), (0 if key else 4, 1)]:
            events[t] |= 1 << s
        program = Program((Grid(3, 3 * N),), tuple(events), ()).check()
        rest, rng = 0, 20261222 + N
        for j in range(1, N):
            rng ^= rng << 13 & MASK
            rng ^= rng >> 7
            rng ^= rng << 17 & MASK
            rest |= ((rng & 511) if setting == "random" else 240) << 9 * j
        into = [[] for _ in range(N)]  # into[j]: pulses entering cell j from below, per state
        east = []
        for s in range(512):
            count, out, before = [0] * N, 0, rest | s
            for step in simulate(program, rest | s):
                for i in range(9 * N):
                    if step.active >> i & 1:
                        b, y, x = before >> i & 1, i // 3, i % 3
                        if not b and y % 3 == 2 and y // 3 + 1 < N:
                            count[y // 3 + 1] += 1
                        if b and x == 2:
                            out += 1
                before = step.bits
            for j in range(1, N):
                into[j].append(count[j])
            east.append(out)
        print(setting, key, "| pulses into cell 1, 2, 3 (fewest to most):",
              ", ".join(f"{min(into[j])} to {max(into[j])}" for j in range(1, N)),
              "| leave eastward:", f"{min(east)} to {max(east)}", "| injected: 6")
