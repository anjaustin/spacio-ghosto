"""For journal/native_awake.md: the circuits of gates.py with the clock stopped where there is no pulse.

awake.py YOSYS LIBERTY DIR      a line for each design, size and way of gating
"""
import json
import random
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import gates
from gates import HEAD, SIZES, Netlist, grid, liberty, marks, pipe, reverse

RATES = [(1, 512, 2048), (16, 1024, 4096), (256, 512, 8192)]  # clocks between pulses, clocks to warm up, clocks measured


def gate(name, enable):
    return f"wire {name}; sky130_fd_sc_hd__dlclkp_1 gate_{name} (.CLK(clk), .GATE({enable}), .GCLK({name}));\n"


def put(clock, reg, value):
    return f"always @(posedge {clock}) {reg} <= {value};\n"


def moves(w, h, bit):
    """What each site and each exit takes, given the name of the bit that turns the pulse at a site."""
    site, out = {}, {}
    for y in range(h):
        for x in range(w):
            v = y * w + x
            come = (["in"] if v == 0 else []) + ([f"act[{v - 1}] & {bit(x - 1, y)}"] if x else []) + ([f"act[{v - w}] & ~{bit(x, y - 1)}"] if y else [])
            site[v] = " | ".join(come)
    for y in range(h):
        out[y] = f"act[{y * w + w - 1}] & {bit(w - 1, y)}", w - 1 + y
    for x in range(w):
        out[h + x] = f"act[{(h - 1) * w + x}] & ~{bit(x, h - 1)}", x + h - 1
    return site, out


def stages(w, h, hot, group):
    n = w + h - 1
    s = [HEAD.format(e=w + h - 1, sites=f", output [{w * h - 1}:0] seen")]
    s.append(f"reg [{w * h - 1}:0] act; reg [{w + h - 1}:0] o; assign out = o; assign seen = act; reg [{n}:0] may;\n")
    s.append(put("clk", "may", f"{{may[{n - 1}:0], in}}"))
    for g in range(0, n + 1, group):
        last = min(n, g + group - 1)
        s.append(gate(f"k{g // group}", " | ".join((["in"] if g == 0 else [f"may[{g - 1}]"]) + [f"may[{k}]" for k in range(g, last + 1)])))
    clock = lambda k: f"k{k // group}"
    if hot:
        s.append(f"reg [{n - 1}:0] t, carry;\n")
        for k in range(n):
            s.append(put(clock(k), f"t[{k}]", f"t[{k}] ^ carry[{k}]"))
            s.append(put(clock(k), f"carry[{k}]", f"carry[{k - 1}] & t[{k - 1}]" if k else "in"))
        site, out = moves(w, h, lambda x, y: f"t[{x + y}]")
    else:
        s.append(f"reg [{w * h - 1}:0] bit_;\n")
        site, out = moves(w, h, lambda x, y: f"bit_[{y * w + x}]")
        s += [put(clock(v % w + v // w), f"bit_[{v}]", f"bit_[{v}] ^ act[{v}]") for v in site]
    s += [put(clock(v % w + v // w), f"act[{v}]", come) for v, come in site.items()]
    s += [put(clock(k + 1), f"o[{e}]", go) for e, (go, k) in out.items()]
    return "".join(s) + "endmodule\n"


def tiles(w, h, side):
    s = [HEAD.format(e=w + h - 1, sites=f", output [{w * h - 1}:0] seen")]
    s.append(f"reg [{w * h - 1}:0] act, bit_; reg [{w + h - 1}:0] o; assign out = o; assign seen = act; wire [{w * h - 1}:0] come;\n")
    site, out = moves(w, h, lambda x, y: f"bit_[{y * w + x}]")
    s += [f"assign come[{v}] = {c};\n" for v, c in site.items()]
    for y in range(0, h, side):
        for x in range(0, w, side):
            inside = [b * w + a for b in range(y, min(h, y + side)) for a in range(x, min(w, x + side))]
            border = [v for v in inside if v // w == y or v % w == x]  # a pulse comes in here or is inside already
            s.append(gate(f"t{x}_{y}", " | ".join([f"act[{v}]" for v in inside] + [f"come[{v}]" for v in border])))
            s += [put(f"t{x}_{y}", f"act[{v}]", f"come[{v}]") + put(f"t{x}_{y}", f"bit_[{v}]", f"bit_[{v}] ^ act[{v}]") for v in inside]
    s += [put("clk", f"o[{e}]", go) for e, (go, _) in out.items()]
    return "".join(s) + "endmodule\n"


def reversed_awake(w, h, sites):
    text = reverse(w, h, sites)
    text = text.replace("always @(posedge clk) begin c <= c + in;\n",
                        "reg was; always @(posedge clk) was <= in;\n" + gate("kc", "in") + gate("ko", "in | was") +
                        "always @(posedge kc) c <= c + 1'b1;\nalways @(posedge ko) begin\n")
    assert "kc" in text
    return text


class Awake(Netlist):
    """As Netlist, but a register behind a gate takes its next state, and its clock pin costs, only when the gate is open."""
    def __init__(self, path, cells):
        super().__init__(path, cells)
        m = json.loads(Path(path).read_text())["modules"]["top"]
        opens, behind = {}, {}
        for c in m["cells"].values():
            at = {p: b[0] for p, b in c["connections"].items() if b}
            if "GCLK" in at:
                opens[at["GCLK"]] = at["GATE"]
        for c in m["cells"].values():
            at = {p: b[0] for p, b in c["connections"].items() if b}
            if cells[c["type"]][2] and at["CLK"] in opens:
                behind[at["Q"]] = opens[at["CLK"]]
                self.clock -= cells[c["type"]][0]["CLK"]
        self.gated = len(opens)
        self.kept = [(q, d, None if q not in behind else behind[q], c) for q, d, c in self.flops]

    def step(self, pulse):
        """Returns the fF that changed on data nets, and the fF of clock pins behind gates that were open."""
        old = self.v[:]
        v = self.v
        v[self.pin] = pulse
        exec(self.settle, {"v": v})
        level = lambda b: v[b] if isinstance(b, int) else int(b == "1")
        clock, new = 0.0, []
        for q, d, g, c in self.kept:
            if g is None:
                new.append((q, level(d)))
            elif level(g):
                clock += c
                new.append((q, level(d)))
        for q, x in new:
            v[q] = x
        return sum(self.load.get(b, 0) for b in range(self.size) if v[b] != old[b]), clock


def spent(net):
    out = []
    for gap, warm, clocks in RATES:
        for t in range(warm):
            net.step(int(t % gap == 0))
        fF = 0.0
        for t in range(clocks):
            a, b = net.step(int(t % gap == 0))
            fF += a + 2 * b + 2 * net.clock
        out.append(.5 * 1.8 ** 2 * fF / (clocks / gap))
    return out


def same(plain, other):
    rng = random.Random(5)
    for t in range(4000):
        pulse = int(rng.random() < (.7 if t < 2000 else .05))
        plain.step(pulse), other.step(pulse)
        for a, b in ((plain.out, other.out), (plain.seen or [], other.seen or [])):
            if [plain.v[x] for x in a] != [other.v[x] for x in b]:
                return False
    return True


def make(yosys, lib, base, text):
    base.with_suffix(".v").write_text(text)
    recipe = base.with_suffix(".abc")
    recipe.write_text("strash\nifraig\nscorr\ndc2\ndch -f\nmap -B 0.9 -D 500\ntopo\nbuffer -c\nupsize -D 500\ndnsize -D 500\nstime -p\n")
    script = (f"read_liberty -lib {lib}; read_verilog {base}.v; synth -flatten -top top; dfflibmap -liberty {lib}; "
              f"abc -liberty {lib} -script {recipe} -dont_use sky130_fd_sc_hd__lpflow*; opt_clean; stat -liberty {lib}; write_json -selected {base}.json")
    script = script.replace("write_json -selected", "select top; write_json -selected")
    log = subprocess.run([yosys, "-p", script], capture_output=True, text=True)
    if log.returncode:
        raise SystemExit(log.stdout[-1500:] + log.stderr[-1500:])
    return (float(re.findall(r"Chip area for (?:top )?module '\\top': ([\d.]+)", log.stdout)[-1]),
            float(re.findall(r"Delay\s*=\s*([\d.]+)\s*ps", log.stdout)[-1]))


def one(job):
    yosys, lib, folder, kind, way, w, h = job
    cells = liberty(lib)
    plain = {"G": lambda: grid(w, h), "H": lambda: pipe(w, h, True), "V": lambda: reverse(w, h, False), "W": lambda: reverse(w, h, True)}[kind]()
    text = (plain if way == "plain" else reversed_awake(w, h, kind == "W") if way == "pulse" else
            stages(w, h, kind == "H", int(way[5:])) if way.startswith("stage") else tiles(w, h, 4 if way == "tile" else 1))
    base = Path(folder) / f"{kind}{w}{way}"
    area, delay = make(yosys, lib, base, text)
    good = "-"
    if way != "plain":
        make(yosys, lib, Path(folder) / f"{kind}{w}{way}-plain", plain)
        good = "yes" if same(Awake(f"{folder}/{kind}{w}{way}-plain.json", cells), Awake(f"{base}.json", cells)) else "NO"
    net = Awake(f"{base}.json", cells)
    return (f"{kind} {w} {way} area {area:.0f} registers {net.registers} clock-gates {net.gated} delay {delay:.0f} same {good} "
            f"every-clock {{:.1f}} one-in-16 {{:.1f}} one-in-256 {{:.1f}}".format(*spent(net)))


if __name__ == "__main__":
    tool, library, where = sys.argv[1:]
    Path(where).mkdir(exist_ok=True)
    ways = {"G": ["plain", "stage1", "stage2", "stage4", "tile", "cell"], "H": ["plain", "stage1", "stage2", "stage4"],
            "V": ["plain", "pulse"], "W": ["plain", "pulse"]}
    with ProcessPoolExecutor(8) as pool:
        for line in pool.map(one, [(tool, library, where, k, way, w, h) for w, h in SIZES for k in ways for way in ways[k]]):
            print(line, flush=True)
