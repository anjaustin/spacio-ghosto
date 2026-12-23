"""Recount for journal/native_reverse.md in learn.simulate: each program as `reverse dump` or `reverse adder-dump`
wrote it, sharing no code with that tool. A line is one program: the grid, the starting switches, the pulses
driven, and what the tool says the final switches and the count at every exit will be. Both must match.

Usage: reverse dump W H N | python3 -B -S experiments/native/reverse.py
       reverse adder-dump W N | python3 -B -S experiments/native/reverse.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, simulate  # noqa: E402

cases, same = {}, {}
for line in sys.stdin:
    told, drives = line.split(":")
    f = told.split()
    kind, w, h, start, ticks, final = f[1], int(f[2]), int(f[3]), int(f[4], 16), int(f[5]), int(f[6], 16)
    exits = [int(x) for x in f[7:]]
    events = [0] * ticks
    for d in drives.split():
        t, s = d.split(".")
        events[int(t)] |= 1 << int(s)
    trace = simulate(Program((Grid(w, h),), tuple(events), ()).check(), start)
    got, before = [0] * (w + h), start
    for step in trace:
        for s in range(w * h):
            if step.active >> s & 1:
                x, y = s % w, s // w
                if before >> s & 1:
                    got[w + y] += x + 1 == w
                else:
                    got[x] += y + 1 == h
        before = step.bits
    cases[kind] = cases.get(kind, 0) + 1
    same[kind] = same.get(kind, 0) + ((before, got) == (final, exits))
print(f"recount {w}x{h}", " ".join(f"{k} {cases[k]} same {same[k]}" for k in cases))
