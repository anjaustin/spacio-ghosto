"""Arrivals at a site never depend on its own switch, so a fixed frame changes a
site the same way whatever it held: it can toggle a bit but never set one.
Random frames on larger rectangles, every site, both values. Uses fabric.py."""
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Frame, Grid  # noqa: E402

rng = random.Random(20261224)
frames = checked = same_change = 0
for w, h in ((3, 3), (4, 4), (5, 3), (3, 5), (6, 6)):
    grid = Grid(w, h)
    ports = sorted(set(grid.ports))
    for _ in range(4000):
        ticks = w + h + rng.randrange(2, 10)
        inj = [0] * ticks
        for _ in range(rng.randrange(1, 12)):
            inj[rng.randrange(ticks - w - h + 1)] |= 1 << rng.choice(ports)
        frame = Frame(grid, tuple(inj), ())
        bits = rng.randrange(1 << grid.size)
        try:
            frame.run(bits)
        except ValueError:
            continue
        frames += 1
        for s in range(grid.size):
            runs = []
            for b in (0, 1):
                start = bits & ~(1 << s) | b << s
                try:
                    runs.append((start ^ frame.run(start).state) >> s & 1)
                except ValueError:
                    runs.append(None)
            if None in runs:
                continue
            checked += 1
            same_change += runs[0] == runs[1]
print(f"{frames} valid random frames, {checked} site checks, the site changed the same way for both values in {same_change}")
