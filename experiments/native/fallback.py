"""For journal/native_fallback.md: nets with a flip where the first delay that avoids a collision is not one that leaves the flip at rest.

fallback.py nets DIR SEED   write 2,500 drawn nets into DIR, and DIR/list with a line for each: its form and its file
fallback.py tally FILE...   count what fallback.sh said of them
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

    for form in "PQRSU":
        for _ in range(500):
            t0, soon = rng.randint(0, 6), rng.randint(3, 24)
            if form == "P":  # a site into a column that also has a pulse of its own, on the tick the wire's would come with a delay of 1
                text = "column a 1\n" + column("b") + f"wire a.0 -> b.0\ninput a.0 at {t0}\ninput b.0 at {t0 + 1}\nflip {rng.choice('ab')} at {t0 + 1 + soon}\n"
            elif form == "Q":  # two sites into one port, their pulses on one tick
                text = "column a 1\ncolumn c 1\n" + column("b") + f"wire a.0 -> b.0\nwire c.0 -> b.0\ninput a.0 at {t0}\ninput c.0 at {t0}\nflip b at {t0 + 1 + soon}\n"
            elif form == "R":  # a site into a counter that also has a pulse of its own on that tick
                text = f"column a 1\ncounter c {rng.randint(2, 5)}\nwire a.0 -> c.in\ninput a.0 at {t0}\ninput c.in at {t0 + 1}\nflip a at {t0 + 1 + soon + 6}\n"
            elif form == "S":  # a chain of three, the last with a pulse of its own on the tick the chain's would come
                text = "column a 1\ncolumn m 1\n" + column("b") + f"wire a.0 -> m.0\nwire m.0 -> b.0\ninput a.0 at {t0}\ninput b.0 at {t0 + 2}\nflip {rng.choice('amb')} at {t0 + 2 + soon}\n"
            else:  # as P, the column's own pulse a maybe
                text = "column a 1\n" + column("b") + f"wire a.0 -> b.0\ninput a.0 at {t0}\nmaybe b.0 at {t0 + 1}\nflip {rng.choice('ab')} at {t0 + 1 + soon}\n"
            name = f"{form}.{len(rows)}.net"
            (out / name).write_text(text)
            rows.append(f"{form} {name}")
    (out / "list").write_text("\n".join(rows) + "\n")


def tally(files):
    t = {}

    def count(form, key, by=1):
        t.setdefault(form, {}).setdefault(key, 0)
        t[form][key] += by

    def sound(line):  # the first run of a net laid out: at rest or cut off by the end, both backends agreeing, and as the pulses one at a time
        return bool(re.search(r" end (rest|cut) ", line)) and " scalar agrees neon agrees" in line and " as-one-at-a-time no" not in line

    for name in files:
        for raw in Path(name).read_text().splitlines():
            what, before, after = (x.strip() for x in raw.split(" || "))
            form = what.split()[0]
            was, now = before.startswith("net ok"), after.startswith("net ok")
            count(form, "nets")
            count(form, "same-line", before == after)
            count(form, "laid-out-before", was)
            count(form, "laid-out-now", now)
            count(form, "laid-out-now-and-first-run-not-sound", now and not sound(after))
            count(form, "opened", now and not was)
            count(form, "opened-after-flip-not-at-rest", now and before.startswith("net flip-not-at-rest"))
            count(form, "lost", was and not now)
            count(form, "both-laid-out-and-lines-differ", was and now and before != after)
            count(form, "neither-laid-out-and-lines-differ", not was and not now and before != after)
            count(form, "neither-laid-out-and-turned-away-for-another-reason", not was and not now and not after.startswith(before))
            count(form, "fated", after.endswith(" fated"))
            count(form, "first-way-before", " safe always " in before)
            count(form, "first-way-now", " safe always " in after)
            count(form, "flip-not-at-rest-before", before.startswith("net flip-not-at-rest"))
            count(form, "flip-not-at-rest-now", after.startswith("net flip-not-at-rest"))
            count(form, "tool-at-odds-with-itself", "FLIP-NOT-AT-REST" in after)
    for form in sorted(t):
        print(form, " ".join(f"{k} {v}" for k, v in t[form].items()))
    if t:
        print("all", " ".join(f"{k} {sum(t[f][k] for f in t)}" for k in next(iter(t.values()))))


if sys.argv[1] == "nets":
    nets(Path(sys.argv[2]), int(sys.argv[3]))
else:
    tally(sys.argv[2:])
