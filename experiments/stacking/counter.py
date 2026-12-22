"""A row of three switches driven from its west end counts in binary: after k
pulses it holds (start + k) mod 8. A check added after the run of
journal/medium_lane.md.

Usage: python3 -B -S experiments/stacking/counter.py
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid  # noqa: E402
from learn import Program, simulate  # noqa: E402

good = cases = 0
for start in range(8):
    for k in range(1, 17):
        events = [0] * (4 * k + 4)
        for i in range(k):
            events[4 * i] = 1
        cases += 1
        good += simulate(Program((Grid(3, 1),), tuple(events), ()).check(), start)[-1].bits == (start + k) % 8
print(f"a row of 3 switches holds (start + pulses) mod 8 in {good}/{cases} cases")
