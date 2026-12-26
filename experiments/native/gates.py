"""For journal/native_gates.md: the grid as a circuit against counters that do its job.

S is another way to write C. V and W were added after the freeze.

gates.py YOSYS LIBERTY DIR      write the Verilog, synthesize, check and measure; a line for each design and size
"""
import random
import re
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from math import comb
from pathlib import Path

SIZES = [(4, 4), (6, 6), (8, 8), (12, 12), (16, 16)]
HEAD = "module top(input clk, input in, output [{e}:0] out{sites});\n"


# --- the designs. Exits 0 to h-1 are the east ends of the rows, h to h+w-1 the north ends of the columns.

def grid(w, h):
    s = [HEAD.format(e=w + h - 1, sites=f", output [{w * h - 1}:0] seen")]
    s.append(f"reg [{w * h - 1}:0] act, bit_; reg [{w + h - 1}:0] o; assign out = o; assign seen = act;\n")
    s.append("always @(posedge clk) begin bit_ <= bit_ ^ act;\n")
    for y in range(h):
        for x in range(w):
            come = (["in"] if x == y == 0 else []) + ([f"act[{y * w + x - 1}] & bit_[{y * w + x - 1}]"] if x else []) + (
                [f"act[{y * w - w + x}] & ~bit_[{y * w - w + x}]"] if y else [])
            s.append(f"act[{y * w + x}] <= {' | '.join(come)};\n")
    s += [f"o[{y}] <= act[{y * w + w - 1}] & bit_[{y * w + w - 1}];\n" for y in range(h)]
    s += [f"o[{h + x}] <= act[{(h - 1) * w + x}] & ~bit_[{(h - 1) * w + x}];\n" for x in range(w)]
    return "".join(s) + "end endmodule\n"


def counter(w, h):
    n = w + h - 1
    s = [HEAD.format(e=w + h - 1, sites=""), f"reg [{n - 1}:0] c; reg [{w + h - 1}:0] o, d; assign out = o; integer x, y, k; reg on;\n"]
    s.append(f"""always @* begin d = 0; x = 0; y = 0; on = 1;
for (k = 0; k < {n}; k = k + 1) if (on) begin
  if (c[k]) begin if (x == {w - 1}) begin d[y] = 1; on = 0; end else x = x + 1; end
  else begin if (y == {h - 1}) begin d[{h} + x] = 1; on = 0; end else y = y + 1; end end end
always @(posedge clk) begin o <= in ? d : 0; c <= c + in; end endmodule\n""")
    return "".join(s)


def spread(w, h):
    """The same walk by one-hot places, all in logic: the sum of paths, another way to write C. The smaller is kept."""
    n = w + h - 1
    s = [HEAD.format(e=w + h - 1, sites=""), f"reg [{n - 1}:0] c; reg [{w + h - 1}:0] o; assign out = o;\n"]
    for y in range(h):
        for x in range(w):
            come = ["in"] if x == y == 0 else []
            k = x + y - 1
            come += ([f"a{x - 1}_{y} & c[{k}]"] if x else []) + ([f"a{x}_{y - 1} & ~c[{k}]"] if y else [])
            s.append(f"wire a{x}_{y} = {' | '.join(come)};\n")
    s.append("always @(posedge clk) begin c <= c + in;\n")
    s += [f"o[{y}] <= a{w - 1}_{y} & c[{w - 1 + y}];\n" for y in range(h)]
    s += [f"o[{h + x}] <= a{x}_{h - 1} & ~c[{h - 1 + x}];\n" for x in range(w)]
    return "".join(s) + "end endmodule\n"


def pipe(w, h, hot):
    """Stage k holds the pulse on its turn k, and the toggle that is bit k of the counter."""
    n = w + h - 1
    s = [HEAD.format(e=w + h - 1, sites=f", output [{w * h - 1}:0] seen" if hot else "")]
    s.append(f"reg [{n - 1}:0] t, carry; reg [{w + h - 1}:0] o; assign out = o;\n")
    width = max(1, (w - 1).bit_length())
    if hot:
        s.append(f"reg [{w * h - 1}:0] act; assign seen = act;\n")
    else:
        s.append(f"reg [{n - 1}:0] on;\n" + "".join(f"reg [{width - 1}:0] x{k};\n" for k in range(1, n)))
    s.append("always @(posedge clk) begin\n")
    s.append(f"t <= t ^ carry; carry <= {{carry[{n - 2}:0] & t[{n - 2}:0], in}};\n")
    if hot:
        for y in range(h):
            for x in range(w):
                k = x + y - 1
                come = (["in"] if x == y == 0 else []) + ([f"act[{y * w + x - 1}] & t[{k}]"] if x else []) + (
                    [f"act[{y * w - w + x}] & ~t[{k}]"] if y else [])
                s.append(f"act[{y * w + x}] <= {' | '.join(come)};\n")
        s += [f"o[{y}] <= act[{y * w + w - 1}] & t[{w - 1 + y}];\n" for y in range(h)]
        s += [f"o[{h + x}] <= act[{(h - 1) * w + x}] & ~t[{h - 1 + x}];\n" for x in range(w)]
    else:
        s.append("on[0] <= in;\n")
        for k in range(n):
            at = f"x{k}" if k else "0"
            east = f"(on[{k}] & t[{k}] & {at} == {w - 1})" if 0 <= k - (w - 1) < h else "1'b0"
            north = f"(on[{k}] & ~t[{k}] & {at} == {k - h + 1})" if 0 <= k - (h - 1) < w else "1'b0"
            if 0 <= k - (w - 1) < h:
                s.append(f"o[{k - w + 1}] <= {east};\n")
            if 0 <= k - (h - 1) < w:
                s.append(f"o[{h + k - h + 1}] <= {north};\n")
            if k + 1 < n:
                s.append(f"on[{k + 1}] <= on[{k}] & ~{east} & ~{north}; x{k + 1} <= {at} + t[{k}];\n")
    return "".join(s) + "end endmodule\n"


def marks(w, h, sites):
    """Added after the freeze. For each line the stretches of 0 to 2^n that belong to it: exits end to end, sites rank by rank."""
    n = w + h - 1
    # Exits along the edge, from the end of the bottom row round the corner to the end of the first column.
    around = [y for y in range(h)] + [h + x for x in reversed(range(w))]
    size, at, out, seen = shares(w, h), 0, {}, {}
    for e in around:
        out[e] = (at, at + size[e])
        at += size[e]
    if sites:
        for k in range(n):
            at = 0
            for y in range(k + 1):
                part = comb(k, y) << (n - k)
                if y < h and k - y < w:
                    seen[y * w + k - y] = (at, at + part)
                at += part
    return out, seen


def reverse(w, h, sites):
    """Added after the freeze. The counter read backwards is a number spread evenly over 0 to 2^n; the line is the stretch it falls in."""
    n = w + h - 1
    out, seen = marks(w, h, sites)
    s = [HEAD.format(e=w + h - 1, sites=f", output [{w * h - 1}:0] seen" if sites else "")]
    s.append(f"reg [{n - 1}:0] c; wire [{n - 1}:0] r; genvar i; generate for (i = 0; i < {n}; i = i + 1) begin: turn assign r[i] = c[{n - 1} - i]; end endgenerate\n")
    s.append(f"reg [{w + h - 1}:0] o; assign out = o;\n" + (f"reg [{w * h - 1}:0] a; assign seen = a;\n" if sites else ""))
    edges = sorted({e for pair in [*out.values(), *seen.values()] for e in pair} - {0, 1 << n})
    s += [f"wire u{e} = r < {n}'d{e};\n" for e in edges]
    under = lambda e: "1'b0" if e == 0 else "1'b1" if e == 1 << n else f"u{e}"
    s.append("always @(posedge clk) begin c <= c + in;\n")
    s += [f"o[{e}] <= in & {under(b)} & ~{under(a)};\n" for e, (a, b) in out.items()]
    s += [f"a[{v}] <= in & {under(b)} & ~{under(a)};\n" for v, (a, b) in seen.items()]
    return "".join(s) + "end endmodule\n"


# --- the same designs in a few lines: the exit of each pulse in turn, and the clocks from its coming in to its exit showing

def turns_grid(w, h):
    bit = [0] * (w * h)
    while True:
        x = y = 0
        while x < w and y < h:
            v = y * w + x
            bit[v] ^= 1
            if bit[v]:
                y += 1
            else:
                x += 1
        yield (y if x == w else h + x), x + y


def turns_count(w, h):
    c = 0
    while True:
        x = y = k = 0
        while x < w and y < h:
            if c >> k & 1:
                x += 1
            else:
                y += 1
            k += 1
        c += 1
        yield (y if x == w else h + x), x + y


def turns_reverse(w, h):
    n, c = w + h - 1, 0
    out = marks(w, h, False)[0]
    while True:
        r = int(f"{c:0{n}b}"[::-1], 2)
        yield next(e for e, (a, b) in out.items() if a <= r < b), 0
        c = (c + 1) % (1 << n)


def places(kind, w, h):
    """The sites each pulse shows at, in turn."""
    n, c, bit, seen = w + h - 1, 0, [0] * (w * h), marks(w, h, True)[1]
    while True:
        if kind == "W":
            r = int(f"{c:0{n}b}"[::-1], 2)
            yield [v for v, (a, b) in seen.items() if a <= r < b]
        else:
            x, y, k, path = 0, 0, 0, []
            while x < w and y < h:
                v = y * w + x
                path.append(v)
                turn = bit[v] if kind == "G" else c >> k & 1
                bit[v] ^= 1
                x, y, k = x + turn, y + 1 - turn, k + 1
            yield path
        c = (c + 1) % (1 << n)


def drift_sites(kind, w, h):
    n, source, count = w + h - 1, places(kind, w, h), [0] * (w * h)
    part, worst = [comb(v % w + v // w, v % w) / (1 << (v % w + v // w)) for v in range(w * h)], 0.0
    last = min(1 << n, 1 << 14)
    for t in range(1, last + 1):
        for v in next(source):
            count[v] += 1
        worst = max(worst, max(abs(c - t * p) for c, p in zip(count, part)))
    return worst


def shares(w, h):
    """Out of every 2^(w+h-1)."""
    n = w + h - 1
    return [comb(w - 1 + y, y) << (n - w - y) for y in range(h)] + [comb(h - 1 + x, x) << (n - h - x) for x in range(w)]


def drift(turns, w, h):
    n, want = w + h - 1, shares(w, h)
    count, worst, last = [0] * (w + h), 0.0, min(1 << n, 1 << 17)
    part = [s / (1 << n) for s in want]
    for t in range(1, last + 1):
        count[next(turns)[0]] += 1
        worst = max(worst, max(abs(c - t * p) for c, p in zip(count, part)))
    return worst, (count == want if last == 1 << n and n <= 15 else None)


# --- the library and the netlist

def liberty(path):
    """Of each cell: the capacitance of its inputs in fF, the functions of its outputs, and for a flip-flop its next state."""
    cells, text = {}, Path(path).read_text()
    for part in re.split(r'\n\s*cell\s*\(', text)[1:]:
        name = re.match(r'\s*"?([\w]+)"?', part)[1]
        pins, outs = {}, {}
        for pin in re.split(r'\n\s*pin\s*\(', part)[1:]:
            p = re.match(r'\s*"?(\w+)"?', pin)[1]
            c, f = re.search(r'\n\s*capacitance\s*:\s*"?([\d.eE+-]+)', pin), re.search(r'\n\s*function\s*:\s*"([^"]*)"', pin)
            if f:
                outs[p] = f[1]
            elif c:
                pins[p] = float(c[1]) * 1000
        state = re.search(r'next_state\s*:\s*"([^"]*)"', part)
        cells[name] = pins, outs, state[1] if state else None
    return cells


def python(f, wire):
    f = f.replace("!", " 1^").replace("&", " & ").replace("|", " | ")
    f = re.sub(r"1\^\s*(\w+)", r"(1^\1)", f)
    f = re.sub(r"1\^\s*\(", "1^(", f)
    return re.sub(r"\b[A-Za-z_]\w*\b", lambda m: wire(m[0]), f)


class Netlist:
    def __init__(self, path, cells):
        import json
        m = json.loads(Path(path).read_text())["modules"]["top"]
        port = {k: v["bits"] for k, v in m["ports"].items()}
        self.out, self.seen = port["out"], port.get("seen")
        load, driver, flops = defaultdict(float), {}, []
        self.clock = 0.0
        for c in m["cells"].values():
            pins, outs, state = cells[c["type"]]
            at = {p: b[0] for p, b in c["connections"].items() if b}
            for p, cap in pins.items():
                if p == "CLK":
                    self.clock += cap
                elif p in at:
                    load[at[p]] += cap
            if state:
                assert set(outs) == {"Q"} and re.fullmatch(r"\w+", state), c["type"]
                flops.append((at["Q"], at[state], pins["CLK"]))
            else:
                for p, f in outs.items():
                    if p in at:
                        driver[at[p]] = f, at
        # A line of Python for each gate, in order of dependence.
        name = lambda b: f"v[{b}]" if isinstance(b, int) else {"0": "0", "1": "1", "x": "0"}[b]
        lines, done = [], set()
        sys.setrecursionlimit(100000)

        def make(b):
            if b in done or b not in driver:
                return
            done.add(b)
            f, at = driver[b]
            for q in at.values():
                if q != b and isinstance(q, int) and q in driver and not (q not in done and driver[q][1] is at):
                    make(q)
            lines.append(f"v[{b}] = {python(f, lambda p: name(at[p]))}")
        for b in list(driver):
            make(b)
        self.settle = compile("\n".join(lines) or "pass", path, "exec")
        self.flops, self.load, self.gates, self.registers = flops, dict(load), len(driver), len(flops)
        self.size = 1 + max(b for c in m["cells"].values() for x in c["connections"].values() for b in x if isinstance(b, int))
        self.size = max(self.size, 1 + max(b for x in port.values() for b in x if isinstance(b, int)))
        self.pin = port["in"][0]
        self.v = [0] * self.size  # every register at 0: no design has a reset, and none needs one

    def step(self, pulse):
        """One clock: inputs, gates, then every register at once. Returns the fF that changed on data nets, and at the clock pins of registers that changed."""
        old = self.v[:]
        self.v[self.pin] = pulse
        exec(self.settle, {"v": self.v})
        new = [(q, self.v[d] if isinstance(d, int) else int(d == "1"), c) for q, d, c in self.flops]
        for q, d, _ in new:
            self.v[q] = d
        clock = sum(c for q, d, c in new if old[q] != d)
        # Nets behind the registers settle in the next step; compare whole clocks, so each change is counted once.
        return sum(self.load.get(b, 0) for b in range(self.size) if self.v[b] != old[b]), clock


def right(net, turns, rng, latency, lines=None):
    due = defaultdict(list)
    for t in range(2000):
        pulse = rng.random() < .7
        if pulse:
            e, steps = next(turns)
            due[t + latency(steps)].append(e)
        net.step(int(pulse))
        shown = [i for i, b in enumerate(net.out) if net.v[b]] if all(isinstance(b, int) for b in net.out) else None
        if shown != sorted(due[t]):
            return False
        if lines:  # W shows every site of a pulse on one clock
            want = sorted(next(lines)) if pulse else []
            if [v for v, b in enumerate(net.seen) if net.v[b]] != want:
                return False
    return True


def energy(net, gap, pulses):
    """fJ a pulse at 1.8 V: data nets; with the whole clock; with a clock only where a register changes."""
    for t in range(64 * gap if gap > 1 else 512):
        net.step(int(t % gap == 0))
    data = some = 0.0
    for t in range(pulses * gap):
        a, b = net.step(int(t % gap == 0))
        data, some = data + a, some + 2 * b
    half = .5 * 1.8 ** 2
    return [half * x / pulses for x in (data, data + 2 * net.clock * pulses * gap, data + some)]


def one(job):
    yosys, lib, folder, cells, kind, w, h = job
    text = {"G": grid, "C": counter, "S": spread, "P": lambda a, b: pipe(a, b, False), "H": lambda a, b: pipe(a, b, True),
            "V": lambda a, b: reverse(a, b, False), "W": lambda a, b: reverse(a, b, True)}[kind](w, h)
    base = Path(folder) / f"{kind}{w}"
    base.with_suffix(".v").write_text(text)
    recipe = base.with_suffix(".abc")
    recipe.write_text("strash\nifraig\nscorr\ndc2\ndch -f\nmap -B 0.9 -D 500\ntopo\nbuffer -c\nupsize -D 500\ndnsize -D 500\nstime -p\n")
    script = (f"read_verilog {base}.v; synth -flatten -top top; dfflibmap -liberty {lib}; abc -liberty {lib} -script {recipe} -dont_use sky130_fd_sc_hd__lpflow*; opt_clean; "
              f"stat -liberty {lib}; write_json {base}.json")
    log = subprocess.run([yosys, "-p", script], capture_output=True, text=True, check=True).stdout
    area = float(re.findall(r"Chip area for (?:top )?module '\\top': ([\d.]+)", log)[-1])
    delay = float(re.findall(r"Delay\s*=\s*([\d.]+)\s*ps", log)[-1])
    net = Netlist(f"{base}.json", cells)
    turns = turns_grid if kind == "G" else turns_reverse if kind in "VW" else turns_count
    same = right(net, turns(w, h), random.Random(f"{kind}{w}"), (lambda s: 0) if kind in "CSVW" else (lambda s: s),
                 places("W", w, h) if kind == "W" else None)
    off, exact = drift(turns(w, h), w, h)
    full, slow = energy(Netlist(f"{base}.json", cells), 1, 2048), energy(Netlist(f"{base}.json", cells), 16, 256)
    say = lambda e: " ".join(f"{x:.1f}" for x in e)
    return (f"{kind} {w} {h} area {area:.0f} registers {net.registers} gates {net.gates} delay {delay:.0f} right {'yes' if same else 'NO'} "
            f"exact {'-' if exact is None else 'yes' if exact else 'NO'} drift {off:.2f} "
            f"{f'sites-drift {drift_sites(kind, w, h):.2f} ' if kind in 'GHW' else ''}every-clock {say(full)} one-in-16 {say(slow)}")


if __name__ == "__main__":
    tool, library, where = sys.argv[1:]
    Path(where).mkdir(exist_ok=True)
    known = liberty(library)
    with ThreadPoolExecutor(5) as pool:
        for line in pool.map(one, [(tool, library, where, known, k, w, h) for w, h in SIZES for k in "GCSPHVW"]):
            print(line, flush=True)
