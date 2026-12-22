"""Compare the link simulator with learn.simulate, the repository's link
simulator, on random 12-tick frames in a 3x3 rectangle.

Usage: python3 -B -S experiments/links/differential.py build/links/links
"""
import random
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

PORTS = (0, 1, 2, 3, 6)
rng = random.Random(20261225)
cases, expect, nlinks = [], [], []
for n in range(20000):
    bits = rng.randrange(512)
    base, pulses = [0] * 12, []
    for _ in range(rng.randrange(1, 8)):
        t, s = rng.randrange(12), rng.choice(PORTS)
        if not base[t] >> s & 1:
            base[t] |= 1 << s
            pulses.append((t, s))
    used, links = list(base), []
    for _ in range(n % 4):
        t = rng.randrange(11)
        u, i, j = rng.randrange(t + 1, 12), rng.randrange(9), rng.choice(PORTS)
        if not used[u] >> j & 1:
            used[u] |= 1 << j
            links.append(Wire(t, i, u, j))
    program = Program((Grid(3, 3),), tuple(base), tuple(links)).check()
    try:
        expect.append((1, simulate(program, bits)[-1].bits))
    except ValueError:
        expect.append((0, 0))
    nlinks.append(len(links))
    cases.append(f"{bits} {len(pulses)} " + " ".join(f"{t} {s}" for t, s in pulses)
                 + f" {len(links)} " + " ".join(f"{w.tick} {w.site} {w.later} {w.dest}" for w in links))

out = subprocess.run([sys.argv[1], "check"], input="\n".join(cases) + "\n",
                     capture_output=True, text=True, check=True).stdout.split("\n")
got = [tuple(map(int, line.split())) for line in out if line]
assert len(got) == len(cases)
ref = sum(g[:2] == e for g, e in zip(got, expect))
one = [(g, e) for g, e, k in zip(got, expect, nlinks) if k == 1]
fast = sum(g[2:] == e for g, e in one)
print(f"{len(cases)} random frames with 0 to 3 links, {sum(e[0] for e in expect)} valid in learn.simulate; "
      f"reference simulator agrees on {ref}; with exactly one link, {len(one)} frames, "
      f"the fast search's path agrees on {fast}")
