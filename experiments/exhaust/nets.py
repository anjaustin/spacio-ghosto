"""Recount for journal/join_redteam.md in learn.simulate: every case of each whole
written out as a cell file, in the words of `open join ... save`, sharing no code with it.

Usage: python3 -B -S experiments/exhaust/nets.py FILE...
"""
import importlib.util
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
files = sys.argv[1:]
sys.argv = [sys.argv[0], "none", str(here)]
spec = importlib.util.spec_from_file_location("bounds", here / "bounds.py")
bounds = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bounds)

for path in files:
    for q, (taps, final, exhaust, _) in enumerate(bounds.run(Path(path).read_bytes()[:-64])):
        seen = sum(bit << k for k, bit in enumerate(taps))
        print(Path(path).name, q, seen, f"{final:x}", ",".join(f"{t}.{s}.{d}" for t, s, d in exhaust) or "-")
