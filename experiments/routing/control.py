"""Independent count for route.c's control: added pulses on the first frame of
each list that keep it draining, and that keep its own contract, in learn.simulate.

Usage: python3 -B -S experiments/routing/control.py LAYOUT CLEAR0 SET1 MAXQ
"""
import sys
from itertools import combinations
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

PORTS = (0, 1, 2, 3, 6)
base, s0, s1 = map(int, open(sys.argv[1]).read().split()[:3])
maxq = int(sys.argv[4])


def store(v):
    return (v & 1) << s0 | (v >> 1 & 1) << s1


for path, set1 in ((sys.argv[2], False), (sys.argv[3], True)):
    _, fhex, lhex = open(path).readline().split()
    f, lk = int(fhex, 16), int(lhex, 16)
    link = Wire(lk & 15, lk >> 4 & 15, lk >> 8 & 15, lk >> 12 & 15)
    dest = link.later * 5 + PORTS.index(link.dest)
    free = [s for s in range(60) if not f >> s & 1 and s != dest]
    drains, own = [0] * (maxq + 1), [0] * (maxq + 1)
    for q in range(1, maxq + 1):
        for extra in combinations(free, q):
            events = [0] * 12
            for s in [b for b in range(60) if f >> b & 1] + list(extra):
                events[s // 5] |= 1 << PORTS[s % 5]
            program = Program((Grid(3, 3),), tuple(events), (link,)).check()
            outs = []
            for v in range(4):
                try:
                    outs.append(simulate(program, base | store(v))[-1].bits)
                except ValueError:
                    break
            if len(outs) == 4:
                drains[q] += 1
                want = [base | store(v | 2 if set1 else v & 2) for v in range(4)]
                own[q] += outs == want
    print(f"{path.split('/')[-1]} first frame: drains {drains[1:]}, own contract {own[1:]}")
