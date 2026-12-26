#!/usr/bin/env python3
"""check.py: the net tool against a witness that shares no code with it.

check.py TOOL [NET...]

Every NET, or with none: the nets of nets/ and two drawn sets, every 16th net of `cut.py nets DIR 1` and every 13th of
`search2.py nets DIR 1`. A net witness.py cannot read (it knows bare grids and columns, wires, inputs, maybes and flips) is passed
over, and so is one the tool does not lay out. For the rest the tool is asked for its delays and the ticks its programs end on, and
witness.py runs every start with them, or the net's own start alone where the starts are more than 65,536. What is compared:

  own      the net's own run: nothing collides, every flip at rest, the switches at the end, and whether a pulse is inside at the end;
           each program is 2 to 640 ticks, every flip starts one, and no pulse is inside where one ends before the end of the run
  starts   how many starts there are
  always   `safe always`: no start collides or has a flip not at rest
  proved   `safe always` with no `cut` words: every start is at rest at every tick a program ends on, the last too
  cut      `cut every-start`: every start is good; `cut-good G`: G starts are good
  good     `starts N good G`, and the `good` of --starts: G starts are good; `safe every-start`: every start is
  exit     the tool's exit code is never 3, and with --starts it is 0
  laid-out a net with the line `# check: laid out` is laid out

A start is good if nothing collides, every flip comes at rest, the run can be cut into programs and no pulse is inside a grid at the
end. witness.py knows no limit of links to a program, so where the tool's run has more links than one program holds its counts of
good starts are only required to be no more than the witness's. It prints a line of counts and a line for each net that fails, and exits 1 if any does.
"""
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
WITNESS = [sys.executable, str(HERE / "witness.py")]


def said(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    return r.returncode, r.stdout


def counts(text):
    return {k: int(v) for k, v in re.findall(r"([a-z-]+) (\d+)", text)}


def check(tool, net):
    """What was compared for one net, and what failed: (kind, [failures])."""
    text = net.read_text()
    wires = [i + 1 for i, l in enumerate(text.splitlines()) if l.split("#")[0].split()[:1] == ["wire"]]
    if said(WITNESS + [str(net), "--own", "--delays", ",".join("1" for _ in wires)])[0] == 2:
        return "passed-over", []
    code, long = said([tool, str(net)])
    if code == 3:
        return "went-wrong", ["exit"]
    if code != 0:
        return "not-laid-out", ["laid-out"] if "# check: laid out" in text else []
    given = dict(re.findall(r"wire on line (\d+): delay (\d+)", long))
    if any(str(i) not in given for i in wires):
        return "passed-over", []
    delays = ["--delays", ",".join(given[str(i)] for i in wires)] if wires else []
    ends = re.search(r"The programs end on ticks ([\d ]+)\.", long)
    cuts = ["--cuts", ",".join(ends.group(1).split())] if ends else []
    fails = []

    def must(what, ok):
        if not ok:
            fails.append(what)

    code, line = said([tool, "--starts", str(net)])
    every = code != 2  # 2: too many starts to run each one
    if not every:
        code, line = said([tool, "--line", str(net)])
    head, _, tail = line.partition(" | every-start ")
    own = said(WITNESS + [str(net), "--own"] + delays + cuts)[1].splitlines()
    o = counts(own[0])
    must("own", o["collided"] == 0 and o["flip-not-at-rest"] == 0 and len(own) == 2)
    must("own", o["inside-at-a-given-cut"] == 0)
    ticks = counts(head)["ticks"]
    marks = [0] + [int(x) for x in ends.group(1).split()] if ends else [0, ticks]
    flips = [int(x) for x in re.findall(r"^\s*flip \S+ at (\d+)", text, re.M)]
    must("own", marks[-1] == ticks and all(b - a <= 640 and (b - a >= 2 or ticks < 2) for a, b in zip(marks, marks[1:])) and all(f in marks for f in flips if f < ticks))
    must("own", (" end running " in head) == (o["ends-inside"] == 1))
    if len(own) == 2:
        must("own", [int(x, 16) for x in own[1].split()[1:]] == [int(x, 16) for x in re.findall(r" \| \S+ state ([0-9a-f]+)", head)])
    if not every:
        return "own-start-only", fails
    must("exit", code == 0)
    w = counts(said(WITNESS + [str(net)] + delays + cuts)[1])
    t = counts("every-start " + tail)
    n, good = w["starts"], w["good"]
    roomy = counts(head)["links"] <= 2048
    always, tagged = " safe always " in head, re.search(r" cut (every-start|this-start)", head)
    must("starts", t["every-start"] == n)
    if always:
        must("always", w["collided"] == 0 and w["flip-not-at-rest"] == 0)
    if always and not tagged:
        must("proved", w["inside-at-a-given-cut"] == 0 and w["ends-inside"] == 0 and good == n)
    if " cut every-start " in head:
        must("cut", good == n)
    def agrees(g):
        return g == good if roomy else g <= good

    if m := re.search(r" cut-starts (\d+) cut-good (\d+)", head):
        must("cut", int(m.group(1)) == n and agrees(int(m.group(2))))
    if m := re.search(r" starts (\d+) good (\d+)", head):
        must("good", int(m.group(1)) == n and agrees(int(m.group(2))))
    if " safe every-start " in head:
        must("good", good == n)
    must("good", agrees(t["good"]))
    return "every-start", fails


def drawn(work):
    nets = sorted((HERE / "nets").glob("*.net"))
    for script, step in (("cut.py", 16), ("search2.py", 13)):
        d = Path(work) / script
        subprocess.run([sys.executable, str(HERE / script), "nets", str(d), "1"], check=True)
        nets += [d / l.split()[1] for l in (d / "list").read_text().splitlines()][::step]
    return nets


def main():
    tool = sys.argv[1]
    with tempfile.TemporaryDirectory() as work:
        nets = [Path(x) for x in sys.argv[2:]] or drawn(work)
        with ThreadPoolExecutor(8) as pool:
            results = list(pool.map(lambda net: check(tool, net), nets))
    kinds, failed = {}, 0
    for net, (kind, fails) in zip(nets, results):
        kinds[kind] = kinds.get(kind, 0) + 1
        if fails:
            failed += 1
            print(f"FAILS {net.name}: {' '.join(sorted(set(fails)))}")
    print(f"nets {len(nets)} " + " ".join(f"{k} {kinds[k]}" for k in sorted(kinds)) + f" failed {failed}")
    sys.exit(1 if failed else 0)


main()
