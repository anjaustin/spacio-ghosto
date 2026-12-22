"""Check frames from the link search in learn.simulate, the repository's
link simulator, and write the memory the native harness runs.

Usage: python3 -B -S experiments/links/verify.py MEMORY_OUT FRAMES...

Every frame is run from all four stored states of its layout. The memory
uses layout 2 (program 240, sites 3 and 1): the gate frame reads a key's bit,
a lesson for key 0 clears its bit and a lesson for key 1 sets its bit, each
with the first dispatcher frame for that layout in the files.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "research" / "ca_routing"))
from fabric import Grid, gate  # noqa: E402
from learn import Program, Wire, simulate  # noqa: E402

TICKS = 12
CONTRACT = {"set0": (1, 3), "set1": (2, 3), "clear0": (0, 2), "clear1": (0, 1)}  # (or, and) on the stored value


def store(sites, v):
    return (v & 1) << sites[0] | (v >> 1 & 1) << sites[1]


def parse(line):
    w = line.split()
    kind, li, base, s0, s1, key, k0, k1, n = w[0], *map(int, w[1:9])
    nums = list(map(int, w[9:]))
    pulses = [(nums[2 * i], nums[2 * i + 1]) for i in range(n)]
    m = nums[2 * n]
    links = [tuple(nums[2 * n + 1 + 4 * i: 2 * n + 5 + 4 * i]) for i in range(m)]
    return dict(kind=kind, layout=li, base=base, sites=(s0, s1), key=key, k=(k0, k1), pulses=pulses, links=links)


def run(pulses, links, start):
    base = [0] * TICKS
    for t, s in pulses:
        base[t] |= 1 << s
    program = Program((Grid(3, 3),), tuple(base), tuple(Wire(*l) for l in links)).check()
    try:
        return simulate(program, start)
    except ValueError:
        return None


def contract_ok(f, pulses, name):
    o, a = CONTRACT[name]
    for v in range(4):
        tr = run(pulses, f["links"], f["base"] | store(f["sites"], v))
        if tr is None or tr[-1].bits != f["base"] | store(f["sites"], (v | o) & a):
            return False
    return True


def gate_reads(base, sites):
    """The gate's pulses for each key, if it reads that key's bit from every stored state."""
    frames = {}
    for k in (0, 1):
        g = gate(k, 1, late_b=5)
        assert g.probes == ((6, 8),) and len(g.inputs) == TICKS
        pulses = [(t, s) for t, m in enumerate(g.inputs) for s in range(9) if m >> s & 1]
        for v in range(4):
            tr = run(pulses, [], base | store(sites, v))
            if tr is None or tr[-1].bits != base | store(sites, v) or (tr[6].active >> 8 & 1) != (v >> k & 1):
                return None
        frames[k] = pulses
    return frames

frames = [parse(line) for path in sys.argv[2:] for line in open(path) if line.strip()]
results = []
for f in frames:
    if f["kind"].startswith("dispatch-"):
        ok = contract_ok(f, f["pulses"], f["kind"][9:])
    else:
        c0, c1 = {"keyed-set": ("set0", "set1"), "keyed-clear": ("clear0", "clear1"),
                  "keyed-clear0-set1": ("clear0", "set1"), "keyed-set0-clear1": ("set0", "clear1")}[f["kind"]]
        ok = all(contract_ok(f, f["pulses"] + [(f["k"][a], f["key"])], c) for a, c in ((0, c0), (1, c1)))
    results.append((f["kind"], f["base"], f["sites"], ok))
    print(f"{f['kind']:18} layout ({f['base']}, {f['sites'][0]}, {f['sites'][1]}): "
          f"{len(f['pulses'])} pulses, {len(f['links'])} link(s), all four stored states {'match' if ok else 'FAIL'}")

base, sites = 240, (3, 1)
reads = gate_reads(base, sites)
ok = reads is not None
print(f"gate read in layout ({base}, {sites[0]}, {sites[1]}): {'match' if ok else 'FAIL'} for both keys and all four stored states")
pick = {}
for f in frames:
    if f["base"] == base and f["sites"] == sites and f["kind"] in ("dispatch-clear0", "dispatch-set1"):
        pick.setdefault(f["kind"], f)
if not ok or len(pick) != 2 or not all(r[3] for r in results):
    sys.exit("memory not written")
with open(sys.argv[1], "w") as out:
    out.write(f"layout {base} {sites[0]} {sites[1]}\n")
    for k in (0, 1):
        out.write(f"read {k} {len(reads[k])} " + " ".join(f"{t} {s}" for t, s in reads[k]) + "\n")
    for k, kind, record in ((0, "dispatch-clear0", 0), (1, "dispatch-set1", 1)):
        f = pick[kind]
        out.write(f"lesson {k} {record} {len(f['pulses'])} " + " ".join(f"{t} {s}" for t, s in f["pulses"])
                  + f" {len(f['links'])} " + " ".join(" ".join(map(str, l)) for l in f["links"]) + "\n")
print(f"memory written to {sys.argv[1]}")
