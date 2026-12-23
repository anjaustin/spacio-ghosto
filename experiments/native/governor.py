"""Recount for journal/native_governor.md, sharing no code with governor.c. Lines as "governor dump" wrote them.

A line marked runtime is a program of the runtime's rule and is run in learn.simulate: the tool says beforehand whether
the simulator will refuse to build it, refuse a pulse, end with a pulse still inside, or finish, and then with what
switches and what sum over the whole trace. A line marked wait or merge is a run under one of the two rules that are
not the runtime's; this script has its own few lines for them.

Usage: governor dump N MODE ... 2>/dev/null | python3 -B -S experiments/native/governor.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

WORDS = {"overlapping or non-boundary drive": "unbuilt", "occupied injection": "refused", "undrained circuit": "pending"}


def other(rule, shapes, events, wires, bits, ticks):
    """A pulse put at a port waits while one is arriving or another goes in; or becomes one with whatever arrives."""
    north, east, base = {}, {}, 0
    for w, h in shapes:
        for y in range(h):
            for x in range(w):
                i = base + y * w + x
                north[i] = i + w if y + 1 < h else None
                east[i] = i + 1 if x + 1 < w else None
        base += w * h
    waiting, landing, arriving, total = [0] * base, {}, set(), 0
    fire = {}
    for t, src, later, dst in wires:
        fire.setdefault((t, src), []).append((later, dst))
    for t in range(ticks):
        for s in range(base):
            waiting[s] += (events[t] >> s & 1) + landing.get((t, s), 0)
        here = set(arriving)
        for s in range(base):
            if not waiting[s]:
                continue
            if rule == "merge":
                waiting[s] = 0
                here.add(s)
            elif s not in arriving:
                waiting[s] -= 1
                here.add(s)
        arriving = set()
        active = 0
        for s in here:
            to = east[s] if bits >> s & 1 else north[s]
            if to is not None:
                arriving.add(to)
            active |= 1 << s
            for later, dst in fire.get((t, s), ()):
                landing[(later, dst)] = landing.get((later, dst), 0) + 1
        bits ^= active
        total += (active * 1000003 + bits) * (t + 1)
    return ("pending" if arriving or any(waiting) else "rest"), bits, total % (1 << 64)


cases = same = 0
kinds = {"runtime": 0, "wait": 0, "merge": 0}
for line in sys.stdin:
    f = line.split()
    rule, ticks, start, kind, final, total = f[1], int(f[2]), int(f[3], 16), f[4], int(f[5], 16), int(f[6])
    shapes = [(int(f[9 + 2 * g]), int(f[10 + 2 * g])) for g in range(int(f[8]))]
    at = 9 + 2 * len(shapes)  # the word D, then how many pulses are driven, then a tick and a site for each
    events = [0] * ticks
    for d in range(int(f[at + 1])):
        events[int(f[at + 2 + 2 * d])] |= 1 << int(f[at + 3 + 2 * d])
    at += 2 + 2 * int(f[at + 1])  # the word L, then how many links, then tick, source, landing tick and destination for each
    links = [tuple(int(x) for x in f[at + 2 + 4 * i:at + 6 + 4 * i]) for i in range(int(f[at + 1]))]
    cases += 1
    kinds[rule] += 1
    if rule != "runtime":
        got = other(rule, shapes, events, links, start, ticks)
        same += got[0] == kind and (kind != "rest" or got[1:] == (final, total))
        continue
    try:
        trace = simulate(Program(tuple(Grid(w, h) for w, h in shapes), tuple(events), tuple(Wire(*l) for l in links)).check(), start)
    except ValueError as e:
        same += WORDS.get(str(e)) == kind
        continue
    got = sum((step.active * 1000003 + step.bits) * (t + 1) for t, step in enumerate(trace)) % (1 << 64)
    same += kind == "rest" and (trace[-1].bits, got) == (final, total)
print(f"recount cases {cases} runtime-rule {kinds['runtime']} wait-rule {kinds['wait']} merge-rule {kinds['merge']} same {same}")
