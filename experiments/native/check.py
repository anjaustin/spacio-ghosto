#!/usr/bin/env python3
"""check.py: the net tool against a witness that shares no code with it.

check.py TOOL [NET...]

Every NET, or with none: the nets of nets/ and two drawn sets, every 16th net of `cut.py nets DIR 1` and every 13th of
`search2.py nets DIR 1`. A net witness.py cannot read (it knows bare grids and columns, wires, inputs, maybes and flips) is passed
over, and so is one the tool does not lay out. For the rest the tool is asked for its delays and the ticks its programs end on, and
witness.py runs every start with them, or the net's own start alone above 65,536 starts or 65,536 × 640 start-ticks. What is compared:

  shape    every word of the line report is one the tool's format has, in its order; a grid named like a word of the format
           is still a grid. The numbers of the layout report are those
           of the line report, each grid is named once with the size, final switches and exit counts the witness knows, and the two
           reports agree on how the net's own run ended and on what came of laying it out
  own      the net's own run: nothing collides, every flip at rest, the switches at the end, and whether a pulse is inside at
           the end or fell past it; each program is 2 to 640 ticks, every flip starts one, and no pulse is inside where one
           ends before the end of the run
  starts   how many starts there are
  always   `safe always`: no start collides or has a flip not at rest
  proved   `safe always` with no `cut` words: every start is at rest at every tick a program ends on, the last too
  cut      `cut every-start`: every start is good; `cut-good G`: G starts are good
  good     `starts N good G`, and the `good` of --starts: G starts are good; `safe every-start`: every start is
  counts   inputs are the input and maybe lines; each fixed pulse occurs in every start, each maybe in half. Refused,
           cannot-cut and good starts are disjoint. Meetings and unsettled flips can overlap other failures.
  exit     only explicit layout refusals and the --starts size limit are expected failures
  laid-out a net with the line `# check: laid out` is laid out

A start is good if nothing collides, every flip comes at rest, the run can be cut into programs and no pulse is inside a grid at the
end. witness.py knows no limit of links to a program, so where the tool's run has more links than one program holds, or says it has
no room for them, its counts of good starts are only required to be no more than the witness's. It prints a line of counts and a line
for each net that fails, and exits 1 if any does.
"""
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from witness import Net, Unsupported, can_cut, run as witness_run, starts

HERE = Path(__file__).resolve().parent
WITNESS = [sys.executable, str(HERE / "witness.py")]
PROGRAM_LINKS = 2048
OWN_END = {"rest": "nothing refused; at rest.",
           "cut": "nothing refused; a wire's pulse fell past the end of the {}.",
           "running": "no collision, but a pulse was still inside a grid when the run ended, "
                      "and the runtime keeps nothing of a program that ends so."}
FIT = {"no-one-layout": "no one layout serves them all", "no-room": "with the links of them all some cannot be cut into programs"}


def said(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def output(result):
    if result.returncode:
        raise ValueError(f"{Path(result.args[0]).name} exit {result.returncode}: {result.stderr.strip()}")
    if not result.stdout.strip():
        raise ValueError(f"{Path(result.args[0]).name} gave no result")
    return result.stdout


class Reader:
    """One report, a word at a time. Anything but the format's next word is an error."""

    def __init__(self, text):
        self.words = text.split()
        self.at = 0

    def take(self):
        if self.at == len(self.words):
            raise ValueError("report ends early")
        self.at += 1
        return self.words[self.at-1]

    def word(self, *choices):
        word = self.take()
        if word not in choices:
            raise ValueError(f"expected {' or '.join(choices)}, got {word}")
        return word

    def number(self):
        word = self.take()
        if not re.fullmatch(r"[0-9]+", word):
            raise ValueError(f"expected a number, got {word}")
        return int(word)

    def hex(self):
        word = self.take()
        if not re.fullmatch(r"[0-9a-f]{1,16}", word):
            raise ValueError(f"expected a hexadecimal state, got {word}")
        return int(word, 16)

    def through(self, *words):
        for word in words:
            self.word(word)

    def next(self, *words):
        return self.words[self.at:self.at+len(words)] == list(words)

    def peek(self, *choices):
        return self.at < len(self.words) and self.words[self.at] in choices

    def done(self):
        if self.at != len(self.words):
            raise ValueError(f"unexpected {' '.join(self.words[self.at:])}")


def line_report(line, tail):
    """The one line `net --line` or `net --starts` prints: its fields, and its parts."""
    r = Reader(line)
    r.through("net", "ok", "safe")
    report = {"phase": r.word("always", "every-start", "from-this-start")}
    for key in ("parts", "wires", "inputs", "ticks", "links", "tries", "runs"):
        r.word(key)
        report[key] = r.number()
    r.word("end")
    report["end"] = r.word("rest", "running", "cut")
    r.word("last-tick")
    report["last-tick"] = r.number()
    r.word("as-one-at-a-time")
    report["as-one"] = r.word("yes", "no", "na")
    r.word("scalar")
    report["scalar"] = r.word("agrees", "DIFFERS")
    r.word("neon")
    report["neon"] = r.word("agrees", "DIFFERS")
    if r.next("programs"):
        r.take()
        report["programs"] = r.number()
    if r.next("cut"):
        r.take()
        report["cut"] = r.word("every-start", "this-start")
        if report["cut"] == "every-start" or r.next("cut-starts"):
            r.word("cut-starts")
            report["cut-starts"] = r.number()
            if report["cut"] == "this-start":
                r.word("cut-good")
                report["cut-good"] = r.number()
    if r.next("starts"):
        r.take()
        report["starts"] = r.number()
        r.word("good")
        report["layout-good"] = r.number()
        if r.peek("no-one-layout", "no-room"):
            report["fit"] = r.take()
    # The witness accepts only bare grids and columns. Read exactly that many
    # parts before interpreting "every-start" as a keyword instead of a name.
    states = {}
    for _ in range(report["parts"]):
        r.word("|")
        name = r.take()
        if name in states:
            raise ValueError(f"duplicate grid {name}")
        r.word("state")
        states[name] = r.hex()
    if tail:
        r.word("|")
        for key in ("every-start", "pulses", "refused", "meeting", "cannot-cut", "runtime-differs"):
            r.word(key)
            report[key] = r.number()
        for key in ("unlinked", "flip-not-at-rest"):
            if r.next(key):
                r.take()
                report[key] = r.number()
        r.word("good")
        report["good"] = r.number()
    r.done()
    return report, states


def layout_report(text, report, maybes):
    """Match the human-readable layout to the line report; return its grids, wires and cuts."""
    lines = text.splitlines()
    programs = report.get("programs", 1)
    multi = programs > 1
    ticks = f" in {programs} programs" if multi else ""
    limit = "" if multi else f" of the runtime's {PROGRAM_LINKS}"
    head = ("Laid out: {parts} parts, {wires} wires, {inputs} inputs, {ticks} ticks" + ticks +
            ", {links} links" + limit + ".").format(**report)
    if not lines or lines[0] != head or ("programs" in report) != multi:
        raise ValueError("inconsistent layout header")

    def select(prefix):
        return [line for line in lines if line.startswith(prefix)]

    def require(prefix, expected):
        if select(prefix) != ([] if expected is None else [prefix + expected]):
            raise ValueError(f"inconsistent layout: {prefix.strip()}")

    end = report["end"]
    require("Ran on the runtime: ", OWN_END[end].format("run" if multi else "program"))
    if (end == "rest") == (report["as-one"] == "na"):
        raise ValueError("missing or unexpected single-pulse comparison")
    last = "{last-tick}; ends as the same pulses one at a time would: ".format(**report)
    require("  last pulse on tick ", last + ("yes" if report["as-one"] == "yes" else "NO") if end == "rest" else None)

    phase = report["phase"]
    maybe = " and whichever of the maybe pulses come" if maybes else ""
    if phase == "always":
        timetable = f"without running it, in {report['tries']} tries: safe whatever the switches hold{maybe}."
        if report["runs"] or "starts" in report:
            raise ValueError("unexpected timetable runs")
    else:
        chosen = re.match(r"Timetable found by running it, on run (\d+) of ", lines[1])
        if not chosen or not 1 <= int(chosen[1]) <= report["runs"] or "cut" in report:
            raise ValueError("missing timetable run")
        timetable = f"by running it, on run {chosen[1]} of {report['runs']}"
        if phase == "every-start":
            timetable += f", and then run from every start there is, {report['starts']} of them: "
            timetable += f"safe whatever the switches of the bare grids hold{maybe}."
        else:
            timetable += ": safe from this start and with these inputs"
            timetable += ", every maybe pulse coming." if maybes else "."
    require("Timetable found ", timetable)
    choices = ", counting each choice of the maybe pulses" if maybes else ""
    proved = phase == "always" and "cut" not in report
    promise = (" where the run is cut or where it ends, whatever the switches hold: "
               "every start is cut in the same places and ends at rest." if multi else
               " when the run ends, whatever the switches hold: every start ends at rest.")
    require("  No pulse can be inside a grid", promise if proved else None)
    # The prose reports the outcome of this start and repeats the counts.
    claims = [l for l in lines if l.startswith(("  NOTE: cut", "  NOTE: ended", "  NOTE: this run ended",
                                               "  Cut, ", "  Ended where "))]
    if len(claims) != int("cut" in report):
        raise ValueError("unexpected or missing cut claim")
    if claims:
        inside = end == "running"
        if multi:
            where = ("cut where this run has no pulse inside a grid, and ended with one inside" if inside else
                     "cut, and ended, where this run has no pulse inside a grid")
        else:
            where = "this run ended with a pulse inside a grid" if inside else "ended where this run has no pulse inside a grid"
        if report["cut"] == "every-start":
            claim = f"  {where.capitalize()}. Every start there is{choices}, {report['cut-starts']} of them, was run: "
            claim += "each can be cut into programs, in places of its own, and ends at rest."
        elif "cut-good" in report:
            claim = f"  NOTE: {where}. Of the {report['cut-starts']} starts there are{choices}, {report['cut-good']} "
            claim += "can be cut into programs and end at rest"
            if inside:
                claim += ", and this start is not one of them"
            claim += ". The others cannot be run: they have no such place where a program must end."
        else:
            claim = f"  NOTE: {where}. With other switches there may be no place with none inside where a program must end"
            claim += ", and that start cannot be run" + ("; nor can this one." if inside else ".")
        if claim != claims[0]:
            raise ValueError("inconsistent cut claim")

    fit = None
    if "fit" in report:
        fit = f" every start there is{choices} runs as safely, {report['starts']} of them, but "
        fit += FIT[report["fit"]] + ": each needs links of its own."
    elif "starts" in report and report["layout-good"] < report["starts"]:
        fit = f", of the {report['starts']} starts there are{choices}, {report['layout-good']} run as safely: "
        fit += "nothing collides, every flip comes at rest, and the run can be cut into programs and ends at rest"
        fit += ". This start is not one of them." if end == "running" else "."
    require("  With these delays", fit)

    cuts, grids, wires = [], [], []
    for line in lines[2:]:
        grid = re.fullmatch(r"  (\S+): (\d+) by (\d+)\. Switches ([0-9a-f]+)\. "
                            r"Pulses left north((?: \d+)+), east((?: \d+)+)\.", line)
        wire = re.fullmatch(r"  wire on line (\d+): delay (\d+)( \(given\))?", line)
        ends = re.fullmatch(r"  The programs end on ticks((?: \d+)+)\.", line)
        if grid:
            grids.append((grid[1], int(grid[2]), int(grid[3]), int(grid[4], 16),
                          list(map(int, grid[5].split())), list(map(int, grid[6].split()))))
        elif wire:
            wires.append((int(wire[1]), int(wire[2]), bool(wire[3])))
        elif ends and not cuts:
            cuts = list(map(int, ends[1].split()))
        elif not line.startswith(("  NOTE: ", "  No pulse can be inside", "  The programs of two starts ",
                                  "  A flip kept it ", "  With these delays", "Ran on the runtime: ",
                                  "  last pulse on tick ", "  Cut, ", "  Ended where ")):
            raise ValueError(f"unexpected layout line: {line}")
    if len(cuts) != (programs if multi else 0):
        raise ValueError("incorrect number of program ends")
    return grids, wires, cuts


def counts(line):
    """The witness's line of counts, which has one form."""
    r = Reader(line)
    values = {}
    for key in ("starts", "collided", "flip-not-at-rest", "ends-inside", "cannot-be-cut", "inside-at-a-given-cut", "good"):
        r.word(key)
        values[key] = r.number()
    r.done()
    return values


def overlaps(net, delays, w):
    """Separate internal meetings from other collisions. Count failed cuts
    on runs the witness classified under flips instead of testing for cuts."""
    meetings = bad_cuts = 0
    if w["collided"] or w["flip-not-at-rest"]:
        for bits, coming in starts(net):
            report = {}
            collision, flip, busy = witness_run(net, delays, bits, coming, report)
            if collision:
                meetings += report["meeting"]
            elif flip:
                bad_cuts += net.ticks in busy or not can_cut(net.ticks, net.flip_ticks, busy)
    return meetings, bad_cuts


def check(tool, net):
    """What was compared for one net, and what failed: (kind, [failures])."""
    try:
        return compare(tool, net)
    except (OSError, ValueError, IndexError, KeyError) as error:
        return "went-wrong", [f"invalid result: {error}"]


def compare(tool, net):
    text = net.read_text()
    words = [l.split("#")[0].split() for l in text.splitlines()]
    required = "# check: laid out" in text
    try:
        parsed = Net(text)
    except Unsupported:
        return "passed-over", ["unsupported required net"] if required else []
    wires = [i + 1 for i, l in enumerate(words) if l[:1] == ["wire"]]
    inputs = sum(l[:1] in (["input"], ["maybe"]) for l in words)
    sizes = {l[1]: (int(l[2]), int(l[3])) if l[0] == "grid" else (1, int(l[2]))
             for l in words if l[:1] in (["grid"], ["column"])}
    layout = said([tool, str(net)])
    if layout.returncode == 1 and layout.stdout.startswith(("Cannot be run:", "Cannot be run in pieces:",
                                                           "Cannot be laid out:")):
        return "not-laid-out", ["laid-out"] if required else []
    verbose = output(layout)
    report = said([tool, "--starts", str(net)])
    every = not (report.returncode == 2 and report.stderr.rstrip().endswith("too many starts to run each one"))
    bits = len(parsed.bits) + len(parsed.maybes)
    if not every:
        report = said([tool, "--line", str(net)])
    line = output(report)
    if len(line.splitlines()) != 1:
        raise ValueError("the line report is not one line")
    said_, states = line_report(line, every)
    grids, listed, cuts = layout_report(verbose, said_, parsed.maybes)
    fails = []

    def must(what, ok):
        if not ok:
            fails.append(what)

    must("size-limit", every == (bits <= 16 and (1 << bits) * parsed.ticks <= 65536 * 640))
    must("layout", said_["ticks"] == parsed.ticks and said_["inputs"] == inputs and said_["wires"] == len(wires))
    must("runtime", said_["scalar"] == said_["neon"] == "agrees")
    must("grids", list(states) == list(sizes))
    if [l for l, _, _ in listed] != wires:
        raise ValueError("wrong wires in layout")
    for (_, d, given), (_, _, fixed) in zip(listed, parsed.wires):
        if not 1 <= d <= 64 or given != (fixed is not None) or given and d != fixed:
            raise ValueError("bad wire delay")
    delays = [d for _, d, _ in listed]
    own = output(said(WITNESS + [str(net), "--own", "--delays", ",".join(map(str, delays))] +
                      (["--cuts", ",".join(map(str, cuts))] if cuts else []))).splitlines()
    o = counts(own[0])
    must("own", o["starts"] == 1 and o["collided"] == 0 and o["flip-not-at-rest"] == 0 and len(own) == 2)
    must("own", o["inside-at-a-given-cut"] == 0)
    # How the tool says its run ended is how the witness's ended: inside a grid, or with a
    # wire's pulse still on its way past the end, or at rest.
    own_run = {}
    witness_run(parsed, delays, list(parsed.bits), [1] * len(parsed.maybes), own_run)
    # A wire can deliver at most once per tick after its delay. The layout
    # for this start alone writes exactly the links it uses. Links across a
    # cut become inputs and do not use a program's link allowance.
    possible = sum(max(0, parsed.ticks - d) for d in delays)
    must("links", own_run["deliveries"] <= said_["links"] <= possible)
    if not cuts:
        must("links", said_["links"] <= PROGRAM_LINKS)
    if said_["phase"] == "from-this-start":
        must("links", said_["links"] == own_run["deliveries"])
    # Boundary sites in row order give the top edge left to right and
    # the right edge bottom to top, including exits with count zero.
    expected = []
    for name, first, count in parsed.grids:
        sites = range(first, first + count)
        exits = [[hits[s] for s in sites if edge[s] < 0]
                 for hits, edge in zip(own_run["exits"], (parsed.north, parsed.east))]
        expected.append((name, *sizes[name], states[name], *exits))
    must("grids", grids == expected)
    must("last-tick", said_["last-tick"] == own_run["last"])
    must("own", (said_["end"] == "running") == (o["ends-inside"] == 1))
    if o["ends-inside"] == 0:
        must("own", (said_["end"] == "cut") == own_run["past"])
    if len(own) == 2:
        marks = [0] + cuts if cuts else [0, parsed.ticks]
        must("own", marks[-1] == parsed.ticks and
             all(b - a <= 640 and (b - a >= 2 or parsed.ticks < 2) for a, b in zip(marks, marks[1:])) and
             all(f in marks for f in parsed.flip_ticks))
        must("own", own[1].split() == ["state", *(format(v, "x") for v in states.values())])
    if not every:
        must("starts", "starts" not in said_ and "cut-starts" not in said_)
        return "own-start-only", fails

    w = counts(output(said(WITNESS + [str(net), "--delays", ",".join(map(str, delays))] +
                          (["--cuts", ",".join(map(str, cuts))] if cuts else []))))
    n, good = w["starts"], w["good"]
    must("pulses", 2 * said_["pulses"] == n * (2 * len(parsed.inputs) + len(parsed.maybes)))
    refused, meeting, uncut = said_["refused"], said_["meeting"], said_["cannot-cut"]
    unrest = said_.get("flip-not-at-rest", 0)
    must("flips", ("flip-not-at-rest" in said_) == any(l[:1] == ["flip"] for l in words))
    must("runtime", said_["runtime-differs"] == 0)
    # Above what one program holds, or where the tool says the links of all starts
    # leave no room, its good starts need only be no more than the witness's.
    roomy = said_["links"] <= PROGRAM_LINKS and said_.get("fit") != "no-room"
    # A collision without a meeting is a refusal. After two moving pulses
    # meet the witness stops; the tool merges them and can still refuse the
    # run later. Only non-refused meetings can contribute additional failed
    # cuts, unsettled flips or missing links beyond the witness's counts.
    met, flip_and_cut = overlaps(parsed, delays, w)
    continued = w["collided"] - refused
    must("counts", meeting == met and 0 <= continued <= met <= n - said_["good"])
    must("flips", w["flip-not-at-rest"] <= unrest <= w["flip-not-at-rest"] + continued)
    failed = n - w["collided"] - w["flip-not-at-rest"] - said_["good"] + flip_and_cut
    must("counts", failed <= uncut <= n - refused - said_["good"])
    if roomy:
        must("counts", uncut <= failed + continued)
    if "unlinked" in said_:
        must("counts", 0 < said_["unlinked"] <= continued * possible and said_["phase"] == "from-this-start")
    always, tagged = said_["phase"] == "always", "cut" in said_
    must("starts", said_["every-start"] == n == 1 << bits)
    must("layout", ("starts" in said_) == (not always and bits > 0))
    if always:
        must("always", w["collided"] == 0 and w["flip-not-at-rest"] == unrest == 0)
    if always and not tagged:
        must("proved", w["inside-at-a-given-cut"] == 0 and w["ends-inside"] == 0 and good == n)
    if said_.get("cut") == "every-start":
        must("cut", good == n and said_["cannot-cut"] == 0)

    if tagged:
        must("cut", said_.get("cut-starts") == n)
    if "cut-good" in said_:
        must("cut", said_["cut-good"] == said_["good"] < n)
    if "starts" in said_:
        must("good", said_["starts"] == n and said_["layout-good"] == said_["good"])
        must("fit", (said_["layout-good"] == n) == ("fit" in said_ or said_["phase"] == "every-start"))
    if said_["phase"] == "every-start":
        must("good", good == n)
    must("good", said_["good"] == good if roomy else said_["good"] <= good)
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


if __name__ == "__main__":
    main()
