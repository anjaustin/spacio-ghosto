"""Post hoc for journal/exhaust_bounds.md: what the pairs that change the
outcome and keep the exhaust are. Reads lines "name i j class".

Usage: python3 -B -S experiments/exhaust/escapes.py CELLS_DIR < out-pairs-outcome-only.txt
"""
import importlib.util
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
sys.argv, argv = [sys.argv[0], "none", sys.argv[1]], sys.argv
spec = importlib.util.spec_from_file_location("bounds", here / "bounds.py")
bounds = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bounds)

cells = Path(argv[1])
for line in sys.stdin:
    name, i, j, _ = line.split()
    body = (cells / name).read_bytes()[:-64]
    changed = bytearray(body)
    for bit in (int(i), int(j)):
        changed[bit // 8] ^= 1 << bit % 8
    old, new = bounds.read(body), bounds.read(bytes(changed))
    what = []
    for label, k in (("grid", 1), ("fixed pulse", 3), ("conditional pulse", 4), ("link", 5)):
        for n, (a, b) in enumerate(zip(old[k], new[k])):
            if a != b:
                what.append(f"{label} {n}: {tuple(a) if label != 'grid' else (a.width, a.height)} to "
                            f"{tuple(b) if label != 'grid' else (b.width, b.height)}")
    first, second = bounds.run(body), bounds.run(bytes(changed))
    answers = sum(a[0] != b[0] for a, b in zip(first, second))
    finals = sum(a[1] != b[1] for a, b in zip(first, second))
    exhausts = sum(a[2] != b[2] for a, b in zip(first, second))
    print(name, i, j, "|", "; ".join(what), "| cases with a different answer:", answers, "final switches:", finals,
          "exhaust:", exhausts, "of", len(first))
