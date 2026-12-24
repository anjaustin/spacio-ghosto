"""For journal/native_search.md: what the search for delays finds, and how much room it leaves before a flip.

search.py nets DIR SEED    write 3,500 drawn nets into DIR, and DIR/list with a line for each: its form and its file
search.py unlaid FILE...   the nets search.sh says the second build does not lay out, a line for each as in DIR/list
search.py tally FILE...    count what search.sh said of them
search.py truth FILE...    count what search.sh truth said of them
"""
import random
import re
import sys
from pathlib import Path


def nets(out, seed):
    rng = random.Random(seed)
    out.mkdir(parents=True, exist_ok=True)
    rows = []

    def column(name):
        h = rng.randint(2, 8)
        return f"column {name} {h} start {rng.getrandbits(h):x}\n"

    def chain(names):  # one-site columns, each into the next, the last into b; b has a pulse of its own on the tick the chain's would come
        t0, soon, n = rng.randint(0, 6), rng.randint(3, 24), len(names)
        text = "".join(f"column {x} 1\n" for x in names) + column("b")
        text += "".join(f"wire {x}.0 -> {y}.0\n" for x, y in zip(names, names[1:] + ["b"]))
        return text + f"input {names[0]}.0 at {t0}\ninput b.0 at {t0 + n}\nflip {rng.choice(names + ['b'])} at {t0 + n + soon}\n"

    for form in "PQRSUVY":
        for _ in range(500):
            t0, soon = rng.randint(0, 6), rng.randint(3, 24)
            if form == "P":  # a site into a column that also has a pulse of its own, on the tick the wire's would come with a delay of 1
                text = "column a 1\n" + column("b") + f"wire a.0 -> b.0\ninput a.0 at {t0}\ninput b.0 at {t0 + 1}\nflip {rng.choice('ab')} at {t0 + 1 + soon}\n"
            elif form == "Q":  # two sites into one port, their pulses on one tick
                text = "column a 1\ncolumn c 1\n" + column("b") + f"wire a.0 -> b.0\nwire c.0 -> b.0\ninput a.0 at {t0}\ninput c.0 at {t0}\nflip b at {t0 + 1 + soon}\n"
            elif form == "R":  # a site into a counter that also has a pulse of its own on that tick
                text = f"column a 1\ncounter c {rng.randint(2, 5)}\nwire a.0 -> c.in\ninput a.0 at {t0}\ninput c.in at {t0 + 1}\nflip a at {t0 + 1 + soon + 6}\n"
            elif form == "S":  # a chain of three, 2 wires
                text = chain(["a", "m"])
            elif form == "U":  # as P, the column's own pulse a maybe
                text = "column a 1\n" + column("b") + f"wire a.0 -> b.0\ninput a.0 at {t0}\nmaybe b.0 at {t0 + 1}\nflip {rng.choice('ab')} at {t0 + 1 + soon}\n"
            elif form == "V":  # a chain of four, 3 wires: more choices of delays than are all run
                text = chain(["a", "m", "n"])
            else:  # a chain of five, 4 wires
                text = chain(["a", "m", "n", "o"])
            name = f"{form}.{len(rows)}.net"
            (out / name).write_text(text)
            rows.append(f"{form} {name}")
    (out / "list").write_text("\n".join(rows) + "\n")


def rows(files):
    for name in files:
        for raw in Path(name).read_text().splitlines():
            yield [x.strip() for x in raw.split(" || ")]


def show(t):
    for form in sorted(t):
        print(form, " ".join(f"{k} {v}" for k, v in t[form].items()))
    if t:
        print("all", " ".join(f"{k} {sum(t[f][k] for f in t)}" for k in next(iter(t.values()))))


def tally(files):
    t = {}

    def count(form, key, by=1):
        t.setdefault(form, {}).setdefault(key, 0)
        t[form][key] += by

    def sound(line):  # the first run of a net laid out: at rest or cut off by the end, both backends agreeing, and as the pulses one at a time
        return bool(re.search(r" end (rest|cut) ", line)) and " scalar agrees neon agrees" in line and " as-one-at-a-time no" not in line

    def shaken(text):  # runs, and those with a flip not at rest, and those wrong any other way
        if text == "-":
            return 0, 0, 0
        n = {k: int(v) for k, v in re.findall(r"([a-z-]+) (\d+)", text)}
        return n["shaken"], n.get("flip-not-at-rest", 0), n["refused"] + n["meeting"] + n["runtime-differs"]  # no flip count for a net with no flip

    for what, before, after, shook_before, shook_after in rows(files):
        form = what.split()[0]
        was, now = before.startswith("net ok"), after.startswith("net ok")
        count(form, "nets")
        count(form, "same-line", before == after)
        count(form, "laid-out-before", was)
        count(form, "laid-out-now", now)
        count(form, "laid-out-now-and-first-run-not-sound", now and not sound(after))
        count(form, "opened", now and not was)
        count(form, "lost", was and not now)
        count(form, "not-laid-out-now", not now)
        count(form, "not-laid-out-now-every-choice-run", not now and after.endswith(" delays-up-to 64"))
        count(form, "not-laid-out-now-fated", not now and after.endswith(" fated"))
        count(form, "tool-at-odds-with-itself", "FLIP-NOT-AT-REST" in after)
        both = was and now and shook_before != "-" and shook_after != "-"
        b, a = shaken(shook_before), shaken(shook_after)
        count(form, "both-the-second-way", both)
        count(form, "of-those-with-other-delays-now", both and before != after)
        count(form, "their-shaken-runs", b[0] if both else 0)
        count(form, "flip-not-at-rest-in-them-before", b[1] if both else 0)
        count(form, "flip-not-at-rest-in-them-now", a[1] if both else 0)
        count(form, "wrong-another-way-before", b[2] if both else 0)
        count(form, "wrong-another-way-now", a[2] if both else 0)
        count(form, "nets-worse-shaken-now", both and a[1] > b[1])
    show(t)


def truth(files):
    t = {}
    for name in files:
        for raw in Path(name).read_text().splitlines():
            form, _, _, works, _, tried, how = raw.split()
            d = t.setdefault(form, {"nets-not-laid-out": 0, "every-choice-run-here": 0, "with-a-choice-that-works": 0})
            d["nets-not-laid-out"] += 1
            d["every-choice-run-here"] += how == "every"
            d["with-a-choice-that-works"] += int(works) > 0
    show(t)


if sys.argv[1] == "nets":
    nets(Path(sys.argv[2]), int(sys.argv[3]))
elif sys.argv[1] == "unlaid":
    for what, _, after, _, _ in rows(sys.argv[2:]):
        if not after.startswith("net ok"):
            print(what)
elif sys.argv[1] == "truth":
    truth(sys.argv[2:])
else:
    tally(sys.argv[2:])
