"""For the red team of journal/native_search.md: the search for delays as it was rebuilt.

search2.py nets DIR SEED          write 2,600 drawn nets into DIR, and DIR/list with a line for each: its form and its file
search2.py truth TOOL DIR FILE... for each net search2.sh says is not laid out, or laid out less than well, that has 1 or 2 wires to
                                  choose a delay for and no more than 2,400 ticks: every choice of delays written onto the wires
                                  and run with TOOL, which then makes one run and does not search. A line for each net.
search2.py tally DIR FILE...      count what search2.sh said of the nets of DIR
search2.py truths FILE...         count what search2.py truth said
"""
import itertools
import random
import re
import subprocess
import sys
from pathlib import Path

BLOCK = "grid zg 2 2\ncolumn zb 3\nwire zg.1 -> zb.0 delay 2\nwire zg.2 -> zb.0 delay 2\ninput zg.0 at 0\n"  # keeps the first way out


def nets(out, seed):
    rng = random.Random(seed)
    out.mkdir(parents=True, exist_ok=True)
    rows = []

    def column(name):
        h = rng.randint(2, 8)
        return f"column {name} {h} start {rng.getrandbits(h):x}\n"

    def chain(names):  # one-site columns, each into the next, the last into b, which has a pulse of its own; then a flip
        t0, soon, n = rng.randint(0, 6), rng.randint(3, 24), len(names)
        text = "".join(f"column {x} 1\n" for x in names) + column("b")
        text += "".join(f"wire {x}.0 -> {y}.0\n" for x, y in zip(names, names[1:] + ["b"]))
        return text + f"input {names[0]}.0 at {t0}\ninput b.0 at {t0 + n}\nflip {rng.choice(names + ['b'])} at {t0 + n + soon}\n"

    def train(names, k):  # a chain into a site that has k pulses of its own, one a tick, from the first tick the chain's could come
        n = len(names)
        text = "".join(f"column {x} 1\n" for x in names) + "column b 1\n"
        text += "".join(f"wire {x}.0 -> {y}.0\n" for x, y in zip(names, names[1:] + ["b"]))
        return text + f"input {names[0]}.0 at 0\ninput b.0 at {n} every 1 times {k}\n"

    for form, count in (("P", 400), ("S", 400), ("E", 400), ("L", 400), ("T", 400), ("M", 400), ("W", 200)):
        for _ in range(count):
            t0, soon = rng.randint(0, 6), rng.randint(3, 24)
            if form == "P":  # a site into a column that has a pulse of its own on the tick the wire's would come, and a flip
                text = "column a 1\n" + column("b") + f"wire a.0 -> b.0\ninput a.0 at {t0}\ninput b.0 at {t0 + 1}\nflip {rng.choice('ab')} at {t0 + 1 + soon}\n"
            elif form == "S":  # a chain of three, 2 wires, and a flip
                text = chain(["a", "m"])
            elif form == "E":  # a short run: a pulse a wire brings late may be inside a column when the run ends
                t = rng.randint(16, 48)
                late = t - rng.randint(1, 6)
                text = f"ticks {t}\ncolumn x 1\n" + column("y") + f"wire x.0 -> y.0\ninput x.0 at 0\ninput y.0 at 1\nflip x at {late - 1}\ninput x.0 at {late}\n" + BLOCK
            elif form == "L":  # a long run with a loop, its wire the tool's to time: some delays leave no place to cut
                h, t = rng.randint(2, 4), rng.randint(700, 2400)
                text = f"ticks {t}\ngrid g 2 1 start {rng.getrandbits(2):x}\ncolumn c {h} start {rng.getrandbits(h):x}\ncolumn e {h} start {rng.getrandbits(h):x}\n"
                text += f"wire g.1 -> c.0 delay 1\nwire c.0 -> c.0\nwire c.0 -> e.0{rng.choice(['', ' delay 1'])}\ninput g.0 at {rng.randint(0, 60)}\n" + BLOCK
            elif form == "T":  # a chain of 2 or 3 wires into a busy site: 126 pulses is the most 2 wires can pass, 189 the most 3 can
                n = rng.choice([2, 3])
                text = train(["a", "m", "n"][:n], rng.randint(120, 132) if n == 2 else rng.randint(183, 195)) + BLOCK
            elif form == "M":  # a chain of five or six, 4 or 5 wires, and a flip: more choices of delays than are all run
                text = chain(["a", "m", "n", "o", "p"][: rng.choice([4, 5])])
            else:  # W: 2 wires into a busy site in a very long run
                text = f"ticks {rng.randint(20000, 65536)}\n" + train(["a", "m"], rng.randint(120, 132)) + BLOCK
            name = f"{form}.{len(rows)}.net"
            (out / name).write_text(text)
            rows.append(f"{form} {name}")
    (out / "list").write_text("\n".join(rows) + "\n")


def rows(files):
    for name in files:
        for raw in Path(name).read_text().splitlines():
            yield [x.strip() for x in raw.split(" || ")]


def free_wires(text):
    return [i for i, l in enumerate(text.splitlines()) if l.startswith("wire ") and " delay " not in l]


def well(line):  # laid out, and the run ends at rest or with a wire's pulse past the end
    return line.startswith("net ok") and bool(re.search(r" end (rest|cut) ", line))


def truth(tool, work, files):
    for what, before, after, shook in rows(files):
        form, name = what.split()
        text = (work / "nets" / name).read_text()
        lines, free = text.splitlines(), free_wires(text)
        ticks = int(m.group(1)) if (m := re.search(r"^ticks (\d+)", text, re.M)) else 640
        if well(after) or not 1 <= len(free) <= 2 or ticks > 2400:
            continue
        got = {"well": 0, "running": 0, "cannot-cut": 0, "not": 0}
        first = ""
        tmp = work / f"truth.{name}"
        for ds in itertools.product(range(1, 65), repeat=len(free)):
            out = list(lines)
            for i, d in zip(free, ds):
                out[i] += f" delay {d}"
            tmp.write_text("\n".join(out) + "\n")
            said = subprocess.run([tool, "--line", str(tmp)], capture_output=True, text=True).stdout
            kind = "well" if well(said) else "running" if said.startswith("net ok") else "cannot-cut" if said.startswith("net cannot-cut") else "not"
            got[kind] += 1
            if kind == "well" and not first:
                first = " first-well " + ",".join(map(str, ds))
        tmp.unlink()
        now = "ok-running" if after.startswith("net ok") else "cannot-cut" if after.startswith("net cannot-cut") else "not-laid-out"
        print(f"{form} {name} wires {len(free)} now {now} choices {64 ** len(free)} " + " ".join(f"{k} {v}" for k, v in got.items()) + first, flush=True)


def show(t):
    for form in sorted(t):
        print(form, " ".join(f"{k} {v}" for k, v in t[form].items()))
    if t:
        print("all", " ".join(f"{k} {sum(t[f][k] for f in t)}" for k in next(iter(t.values()))))


def tally(files, work):
    t = {}

    def count(form, key, by=1):
        t.setdefault(form, {}).setdefault(key, 0)
        t[form][key] += by

    def num(line, key):
        m = re.search(rf" {key} (\d+)", line)
        return int(m.group(1)) if m else None

    for what, before, after, shook in rows(files):
        form, name = what.split()
        text = (work / "nets" / name).read_text()
        free = len(free_wires(text))
        ticks = int(m.group(1)) if (m := re.search(r"^ticks (\d+)", text, re.M)) else 640
        pulses = int(m.group(1)) if (m := re.search(r"^input b\.0 at \d+ every 1 times (\d+)", text, re.M)) else 0
        was, now = before.startswith("net ok"), after.startswith("net ok")
        second = " safe from-this-start " in after or " safe every-start " in after
        count(form, "nets")
        count(form, "laid-out-before", was)
        count(form, "laid-out-now", now)
        count(form, "lost", was and not now)
        count(form, "opened", now and not was)
        count(form, "same-line", before == after)
        count(form, "well-before", well(before))
        count(form, "well-now", well(after))
        count(form, "well-now-and-not-before", well(after) and not well(before))
        count(form, "well-before-and-not-now", well(before) and not well(after))
        count(form, "end-running-before", was and " end running " in before)
        count(form, "end-running-now", now and " end running " in after)
        count(form, "cannot-cut-before", before.startswith("net cannot-cut"))
        count(form, "cannot-cut-now", after.startswith("net cannot-cut"))
        count(form, "not-laid-out-now", not now)
        count(form, "not-laid-out-now-every-choice-run", not now and " delays-up-to 64" in after)
        few = 64 ** free <= max(262144 * 640 // max(ticks, 640), 4096)  # every choice can be run within the limit
        count(form, "every-choice-can-be-run", free > 0 and few)
        count(form, "of-those-not-laid-out-and-not-every-choice-run", free > 0 and few and not now and " delays-up-to 64" not in after and " fated" not in after and "inputs-clash" not in after)
        count(form, "of-those-with-more-runs-than-choices", free > 0 and few and (num(after, "runs") or 0) > 64 ** free)
        if form in "TW":
            can = pulses <= (126 if free == 2 else 189)
            count(form, "train-that-can-pass", can)
            count(form, "train-that-can-pass-not-laid-out", can and not now)
            count(form, "train-that-cannot-pass-laid-out", not can and now)
        count(form, "laid-out-now-runtime-differs", now and " scalar agrees neon agrees" not in after)
        count(form, "second-way-now", now and second)
        count(form, "every-start-before", " safe every-start " in before)
        count(form, "every-start-now", " safe every-start " in after)
        n = {k: int(v) for k, v in re.findall(r"([a-z-]+) (\d+)", shook)} if shook != "-" else {}
        count(form, "shaken-runs", n.get("shaken", 0))
        count(form, "shaken-flip-not-at-rest", n.get("flip-not-at-rest", 0))
        count(form, "shaken-refused-or-meeting", n.get("refused", 0) + n.get("meeting", 0))
        count(form, "shaken-runtime-differs", n.get("runtime-differs", 0))
        count(form, "exit-3", " exit 3" in shook)
    show(t)


def truths(files):
    t = {}
    for name in files:
        for raw in Path(name).read_text().splitlines():
            w = raw.split()
            form, n = w[0], dict(zip(w[2::2], w[3::2]))
            d = t.setdefault(form, {k: 0 for k in ("nets", "runs", "not-laid-out", "of-those-with-a-choice-that-is-laid-out", "less-than-well", "of-those-with-a-choice-that-does-well")})
            d["nets"] += 1
            d["runs"] += int(n["choices"])
            if n["now"] == "not-laid-out":
                d["not-laid-out"] += 1
                d["of-those-with-a-choice-that-is-laid-out"] += int(n["well"]) + int(n["running"]) > 0
            else:
                d["less-than-well"] += 1
                d["of-those-with-a-choice-that-does-well"] += int(n["well"]) > 0
    show(t)


if sys.argv[1] == "nets":
    nets(Path(sys.argv[2]), int(sys.argv[3]))
elif sys.argv[1] == "truth":
    truth(sys.argv[2], Path(sys.argv[3]), sys.argv[4:])
elif sys.argv[1] == "tally":
    tally(sys.argv[3:], Path(sys.argv[2]))
else:
    truths(sys.argv[2:])
