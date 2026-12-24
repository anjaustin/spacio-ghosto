"""For journal/native_count.md: nets where a counter or a share feeds a part that needs to know how often it can give a pulse.

count.py nets DIR SEED   write 3,600 drawn nets into DIR, and DIR/list with a line for each: its form and its file
count.py tally FILE...   count what count.sh said of them
count.py earlier RUN     compare the earlier outputs kept beside this file with a new run of them in RUN, made as again.sh says
"""
import random
from collections import Counter
import re
import sys
from pathlib import Path

SIZES = [(1, 10), (2, 14), (3, 20), (4, 20), (5, 24)]
WRONG = ("refused", "meeting", "runtime-differs", "not-as-interface", "unlinked")


def nets(out, seed):
    rng = random.Random(seed)
    out.mkdir(parents=True, exist_ok=True)
    rows = []

    def counter(name, most):
        n = rng.randint(2, most)
        return n, f"counter {name} {n}" + (f" from {rng.randrange(n)}" if rng.random() < 0.5 else "") + "\n"

    def governor():
        h, period = rng.choice(SIZES)
        return f"governor g {h} {period}\n"

    def stream(place, t0, k, sure=False):
        return f"{'input' if sure else 'maybe'} {place} at {t0} every {rng.choice((4, 6, 8, 10, 12, 16))} times {k}\n"

    for form in "ABCDEF":
        for _ in range(600):
            t0 = rng.randint(0, 5)
            if form == "A":  # a counter into a governor
                _, c = counter("c", 6)
                text = c + governor() + f"column b 3 start {rng.getrandbits(3):x}\nwire c.carry -> g.in\nwire g.out -> b.0\n" + stream("c.in", t0, rng.randint(2, 14))
            elif form == "B":  # a share into a governor
                q = rng.randint(2, 8)
                text = f"share s {rng.randint(1, q - 1)} {q}\n" + governor() + f"counter c {rng.randint(2, 5)}\nwire s.out -> g.in\nwire g.out -> c.in\n"
                text += f"maybe s.in at {t0} every {rng.choice((18, 20, 24, 30))} times {rng.randint(2, 14)}\n"
            elif form == "C":  # a counter into a counter into a governor
                _, a = counter("a", 3)
                _, b = counter("b", 3)
                text = a + b + governor() + "wire a.carry -> b.in\nwire b.carry -> g.in\n" + stream("a.in", t0, rng.randint(4, 14))
            elif form == "D":  # a counter into a share into a counter, and no governor
                _, c = counter("c", 4)
                q = rng.randint(2, 6)
                text = c + f"share s {rng.randint(1, q - 1)} {q}\ncounter e {rng.randint(2, 4)}\nwire c.carry -> s.in\nwire s.out -> e.in\n" + stream("c.in", t0, rng.randint(4, 14))
            elif form == "E":  # a counter into a governor, some of its pulses sure to come
                _, c = counter("c", 6)
                sure, maybe = rng.randint(1, 8), rng.randint(1, 10)
                text = c + governor() + f"column b 3 start {rng.getrandbits(3):x}\nwire c.carry -> g.in\nwire g.out -> b.0\n"
                first, then = (("input", sure), ("maybe", maybe)) if rng.random() < 0.5 else (("maybe", maybe), ("input", sure))
                s = rng.choice((4, 6, 8, 10, 12, 16))
                text += f"{first[0]} c.in at {t0} every {s} times {first[1]}\n{then[0]} c.in at {t0 + s * first[1] + rng.choice((0, 0, 1, 7, 40))} every {rng.choice((4, 6, 8, 10, 12, 16))} times {then[1]}\n"
            else:  # two counters and a governor, the second counter with pulses of its own that come after the first one's or among them, written before or after
                _, a = counter("a", 3)
                _, b = counter("b", 4)
                early, late = rng.randint(2, 8), rng.randint(1, 6)
                text = a + b + governor() + f"column d 3 start {rng.getrandbits(3):x}\nwire a.carry -> b.in\nwire b.carry -> g.in\nwire g.out -> d.0\n"
                first, second = stream("a.in", t0, early), stream("b.in", rng.choice((40, 80, 120, 160, 200)) + rng.randint(0, 3), late)
                text += first + second if rng.random() < 0.5 else second + first
            name = f"{form}.{len(rows)}.net"
            (out / name).write_text(text)
            rows.append(f"{form} {name}")
    (out / "list").write_text("\n".join(rows) + "\n")


def tally(files):
    t = {}

    def count(form, key, by=1):
        t.setdefault(form, {}).setdefault(key, 0)
        t[form][key] += by

    def number(text, key):
        m = re.search(rf"(?:^| ){key} (\d+)", text)
        return int(m.group(1)) if m else 0

    for name in files:
        for raw in Path(name).read_text().splitlines():
            what, before, after, every, shaken = (x.strip() for x in raw.split(" | "))
            form = what.split()[0]
            was, now = "safe always" in before, "safe always" in after
            count(form, "nets")
            count(form, "first-way-before", was)
            count(form, "first-way-now", now)
            count(form, "gained", now and not was)
            count(form, "lost", was and not now)
            count(form, "laid-out-before", before.startswith("net ok"))
            count(form, "laid-out-now", after.startswith("net ok"))
            if now:
                wrong = any(number(run, key) for run in (every, shaken) for key in WRONG)
                count(form, "first-way-now-and-some-run-wrong", wrong)
                count(form, "gained-and-some-run-wrong", wrong and not was)
                count(form, "runs-every-choice", number(every, "every-choice"))
                count(form, "runs-shaken", number(shaken, "shaken"))
                count(form, "runs-the-runtime-was-not-asked", number(every, "cannot-cut") + number(shaken, "cannot-cut"))
                count(form, "first-way-now-and-its-runs-not-there", not number(every, "every-choice") or number(shaken, "shaken") != 20)
                count(form, "most-choices-a-net", 0)
                t[form]["most-choices-a-net"] = max(t[form]["most-choices-a-net"], number(every, "every-choice"))
    for form in sorted(t):
        print(form, " ".join(f"{k} {v}" for k, v in t[form].items()))
    keys = [k for k in next(iter(t.values())) if k != "most-choices-a-net"] if t else []
    print("all", " ".join(f"{k} {sum(t[f].get(k, 0) for f in t)}" for k in keys))


def earlier(run):
    here = Path(__file__).parent
    pairs = [("net-counters", "counters", "", "out-net-counters.txt"), ("net-chains", "chains", "", "out-net-chains.txt"), ("net-from", "from", "", "out-net-from.txt"),
             ("net-nets", "nets", "", "out-net-nets.txt"), ("work-chains", "work-chains", "", "out-work-chains.txt"), ("work-shaken", "shaken", "", "out-work-shaken.txt"),
             ("work-listed-A-F-G", "listed", "AFG", "out-work-listed.txt"), ("contract-shares", "listed", "D", "out-contract-shares.txt"),
             ("contract-shook-S", "shook", "S", "out-contract-shook.txt"), ("interface-nets", "iface", "HKNW", "out-interface-nets.txt"),
             ("interface-taps", "iface", "T", "out-interface-taps.txt"), ("interface-every", "every", "", "out-interface-every.txt")]
    links = re.compile(r" links \d+")
    total = {}
    for name, shards, parts, kept in pairs:
        keep = lambda line: not parts or line[:1] in parts
        new = [x for f in sorted(run.glob(shards + ".[0-9]*.txt")) for x in f.read_text().splitlines() if keep(x)]
        old = [x for x in (here / kept).read_text().splitlines() if keep(x)]
        bag = {}
        for x in old:
            bag[links.sub("", x)] = bag.get(links.sub("", x), 0) + 1
        only_new = []
        for x in new:
            key = links.sub("", x)
            if bag.get(key):
                bag[key] -= 1
            else:
                only_new.append(x)
        only_old = [k for k, v in bag.items() for _ in range(v)]
        row = {"lines-before": len(old), "lines-now": len(new), "the-same": sum((Counter(old) & Counter(new)).values()),
               "left-before": len(only_old), "left-before-and-found-by-running": sum(" safe from-this-start " in x for x in only_old),
               "left-now": len(only_new), "left-now-and-first-way": sum(" safe always " in x for x in only_new),
               "first-way-now": sum(" safe always " in x for x in new),
               "first-way-now-and-some-run-wrong": sum(" safe always " in x and any(re.search(rf" {k} [1-9]", x) for k in WRONG) for x in new)}
        row["links-only"] = row["lines-now"] - row["the-same"] - row["left-now"]
        print(name, " ".join(f"{k} {v}" for k, v in row.items()))
        for k, v in row.items():
            total[k] = total.get(k, 0) + v
    print("all", " ".join(f"{k} {v}" for k, v in total.items()))


if sys.argv[1] == "nets":
    nets(Path(sys.argv[2]), int(sys.argv[3]))
elif sys.argv[1] == "earlier":
    earlier(Path(sys.argv[2]))
else:
    tally(sys.argv[2:])
