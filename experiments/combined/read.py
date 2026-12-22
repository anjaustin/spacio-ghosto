"""Is the 3x3 read-restore gate a memory addressed by its two inputs?

Exhaustive over every program and every ordered choice of storage sites.
Run from the repository root: python3 -B -S experiments/combined/read.py
"""
import json
import sys
from itertools import permutations
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import gate  # noqa: E402

# Truth table of every field: bit a + 2b is the answer to inputs (a, b).
TT = [sum(gate(a, b, late_b=5).query(f) << (a + 2*b) for a in (0, 1) for b in (0, 1)) for f in range(512)]


def place(sites, prog):
    others = [s for s in range(9) if s not in sites]
    return sum(((prog >> i) & 1) << s for i, s in enumerate(others))


def store(sites, v):
    return sum(((v >> w) & 1) << s for w, s in enumerate(sites))


# Four words: the site for inputs (a, b) is sites[a + 2b].
four = [(place(s, p), s) for s in permutations(range(9), 4) for p in range(32)
        if all(TT[place(s, p) | store(s, v)] == v for v in range(16))]

# Two words with B fixed: the site for input a is sites[a].
two = {}
for b in (0, 1):
    two[b] = [(place(s, p), s) for s in permutations(range(9), 2) for p in range(128)
              if all((TT[place(s, p) | store(s, v)] >> (a + 2*b)) & 1 == (v >> a) & 1
                     for v in range(4) for a in (0, 1))]

print(json.dumps({
    "functions": len(set(TT)),
    "four_word_layouts": len(four),
    "four_word_examples": [{"program": hex(base), "sites": s} for base, s in four[:12]],
    "four_word_site_sets": sorted({tuple(sorted(s)) for _, s in four}),
    "two_word_layouts_b0": len(two[0]),
    "two_word_layouts_b1": len(two[1]),
}, indent=1))

# The layouts the write search starts from: program, site for key 0, site for key 1.
with open(sys.argv[1], "w") if len(sys.argv) > 1 else open("/dev/null", "w") as out:
    for base, s in two[1]:
        out.write(f"{base} {s[0]} {s[1]}\n")
