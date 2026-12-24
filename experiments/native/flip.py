"""For journal/native_flip.md: nets with a flip, where the question is whether anything could be on its way when it is done.

flip.py nets DIR SEED   write 3,500 drawn nets into DIR, and DIR/list with a line for each: its form and its file
flip.py tally FILE...   count what flip.sh said of them
"""
import random
import re
import sys
from pathlib import Path

SHAPES = ((1, 3), (1, 5), (1, 8), (2, 2), (2, 3), (3, 3))
WRONG = ("refused", "meeting", "runtime-differs", "not-as-interface", "unlinked", "cannot-cut", "flip-not-at-rest")


def nets(out, seed):
    rng = random.Random(seed)
    out.mkdir(parents=True, exist_ok=True)
    rows = []

    def grid():
        w, h = rng.choice(SHAPES)
        ports = sorted(set(range(w)) | set(range(0, w * h, w)))
        return f"grid g {w} {h} start {rng.getrandbits(w * h):x}\n", ports

    def stream(word, place, t0):
        s, k = rng.choice((2, 3, 4, 6, 8, 16)), rng.randint(1, 8)
        return f"{word} {place} at {t0} every {s} times {k}\n", t0 + s * (k - 1)

    def flip(name, t0, last):  # among the pulses, just after them, or well after
        t = rng.choice((rng.randint(t0 + 1, last + 1), last + rng.randint(1, 12), last + rng.randint(13, 80)))
        return f"flip {name} at {max(2, t)}\n"

    for form in "ABCDEFG":
        for _ in range(500):
            t0 = rng.randint(0, 6)
            g, ports = grid()
            if form == "A":  # a bare grid
                pulses, last = stream("maybe", f"g.{rng.choice(ports)}", t0)
                text = g + pulses + flip("g", t0, last)
                if rng.random() < 0.5:
                    text += stream("maybe", "g.0", last + 100 + rng.randint(0, 3))[0]
            elif form == "B":  # a grid into a column
                pulses, last = stream("maybe", f"g.{rng.choice(ports)}", t0)
                text = g + f"column b 4 start {rng.getrandbits(4):x}\nwire g.top -> b.0\n" + pulses + flip(rng.choice("gb"), t0, last)
            elif form == "C":  # a grid into a counter
                pulses, last = stream("maybe", f"g.{rng.choice(ports)}", t0)
                text = g + f"counter c {rng.randint(2, 5)}\nwire g.top -> c.in\n" + pulses + flip("g", t0, last)
            elif form == "D":  # a counter that is flipped, into a column
                pulses, last = stream("maybe", "c.in", t0)
                text = f"counter c {rng.randint(2, 6)}\ncolumn b 3 start {rng.getrandbits(3):x}\nwire c.carry -> b.0\n" + pulses + flip("c", t0, last)
                if rng.random() < 0.5:
                    text += stream("maybe", "c.in", last + 100 + rng.randint(0, 3))[0]
            elif form == "E":  # pulses, a flip, the same pulses in the opposite order, a flip: the undo of journal/native_work.md, each pulse a maybe
                k, gap = rng.randint(1, 6), rng.choice((4, 8, 16))
                where = [rng.choice(ports) for _ in range(k)]
                text = g + "".join(f"maybe g.{p} at {gap * i} every 1 times 1\n" for i, p in enumerate(where)) + f"flip g at {gap * k}\n"
                text += "".join(f"maybe g.{p} at {gap * (k + 1 + i)} every 1 times 1\n" for i, p in enumerate(reversed(where))) + f"flip g at {gap * (2 * k + 1)}\n"
            elif form == "F":  # a grid into a governor into a column
                h, period = rng.choice(((1, 10), (2, 14), (3, 20)))
                pulses, last = stream("maybe", f"g.{rng.choice(ports)}", t0)
                text = g + f"governor v {h} {period}\ncolumn b 3 start {rng.getrandbits(3):x}\nwire g.top -> v.in\nwire v.out -> b.0\n" + pulses + flip(rng.choice("gb"), t0, last + rng.choice((0, 0, 100)))
            else:  # pulses that are sure to come, so only the switches are drawn
                pulses, last = stream("input", f"g.{rng.choice(ports)}", t0)
                text = g + f"column b 4 start {rng.getrandbits(4):x}\nwire g.top -> b.0\n" + pulses + flip(rng.choice("gb"), t0, last)
            name = f"{form}.{len(rows)}.net"
            (out / name).write_text(text)
            rows.append(f"{form} {name}")
    (out / "list").write_text("\n".join(rows) + "\n")


def tally(files):
    t = {}

    def count(form, key, by=1):
        t.setdefault(form, {}).setdefault(key, 0)
        t[form][key] += by

    def bad(*runs):
        return any(re.search(rf"(?:^| ){key} [1-9]", run) for run in runs for key in WRONG)

    def there(every, shaken):
        return bool(re.search(r"every-choice \d", every)) and bool(re.search(r"shaken 20 ", shaken))

    for name in files:
        for raw in Path(name).read_text().splitlines():
            what, before, b_every, b_shaken, after, a_every, a_shaken = (x.strip() for x in raw.split(" | "))
            form = what.split()[0]
            was, now = "safe always" in before, "safe always" in after
            was_bad, now_bad = was and bad(b_every, b_shaken), now and bad(a_every, a_shaken)
            count(form, "nets")
            count(form, "laid-out-before", before.startswith("net ok"))
            count(form, "laid-out-now", after.startswith("net ok"))
            count(form, "first-way-before", was)
            count(form, "first-way-before-and-some-run-wrong", was_bad)
            count(form, "first-way-now", now)
            count(form, "first-way-now-and-some-run-wrong", now_bad)
            count(form, "first-way-now-and-not-as-one-at-a-time", now and "as-one-at-a-time no" in after)
            count(form, "first-way-now-and-not-before", now and not was)
            count(form, "closed", was and not now)
            count(form, "closed-and-some-run-was-wrong", was and not now and was_bad)
            count(form, "closed-and-no-run-was-wrong", was and not now and not was_bad)
            count(form, "kept-though-some-run-was-wrong", was and now and was_bad)
            count(form, "runs-not-there", (was and not there(b_every, b_shaken)) or (now and not there(a_every, a_shaken)))
            if now:
                count(form, "runs-now", sum(int(m) for m in re.findall(r"(?:every-choice|shaken) (\d+)", a_every + " " + a_shaken)))
            else:
                count(form, "runs-now", 0)
    for form in sorted(t):
        print(form, " ".join(f"{k} {v}" for k, v in t[form].items()))
    if t:
        print("all", " ".join(f"{k} {sum(t[f][k] for f in t)}" for k in next(iter(t.values()))))


if sys.argv[1] == "nets":
    nets(Path(sys.argv[2]), int(sys.argv[3]))
else:
    tally(sys.argv[2:])
