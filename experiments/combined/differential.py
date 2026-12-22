"""Compare the C simulator with fabric.Frame.run on random frames."""
import random
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Frame, Grid  # noqa: E402

rng = random.Random(20261223)
cases, expect = [], []
for _ in range(20000):
    ticks = rng.choice((10, 12))
    bits = rng.randrange(512)
    inj = [0] * ticks
    for _ in range(rng.randrange(1, 8)):
        inj[rng.randrange(ticks)] |= 1 << rng.choice((0, 1, 2, 3, 6))
    cases.append(f"{ticks} {bits} " + " ".join(map(str, inj)))
    try:
        expect.append((1, Frame(Grid(3, 3), tuple(inj), ()).run(bits).state))
    except ValueError:
        expect.append((0, 0))
out = subprocess.run([sys.argv[1], "check"], input="\n".join(cases) + "\n", capture_output=True, text=True, check=True).stdout.split("\n")
got = [tuple(map(int, line.split())) for line in out if line]
valid = sum(e[0] for e in expect)
print(f"{len(cases)} random frames, {valid} valid in fabric.py, {sum(g == e for g, e in zip(got, expect))} agree")
