"""For journal/native_cut.md: long runs, and whether every start of one can be cut into programs.

cut.py nets DIR SEED    write 3,200 drawn nets into DIR, and DIR/list with a line for each: its form and its file
cut.py tally FILE...    count what cut.sh said of them
"""
import random
import re
import sys
from pathlib import Path


def nets(out, seed):
    rng = random.Random(seed)
    out.mkdir(parents=True, exist_ok=True)
    rows = []

    def column(name, most=6):
        h = rng.randint(1, most)
        return h, f"column {name} {h} start {rng.getrandbits(h):x}\n"

    def grid(name):
        w, h = rng.choice([(2, 1), (2, 2), (3, 1), (3, 2), (2, 3)])
        return w, h, f"grid {name} {w} {h} start {rng.getrandbits(w * h):x}\n"

    for form in "ABCDEFGH":
        for _ in range(400):
            ticks = rng.randint(700, 2400)
            text = f"ticks {ticks}\n"
            if form == "A":  # a grid into a column, pulses all the way along the run
                w, h, g = grid("g")
                _, b = column("b")
                text += g + b + f"wire g.{rng.randrange(w * h)} -> b.0\ninput g.0 at {rng.randint(0, 9)} every {rng.randint(7, 60)} times {rng.randint(8, 60)}\n"
            elif form == "B":  # a clock, started by an input, into a column
                _, b = column("b")
                text += f"clock k {rng.randint(6, 40)}\n" + b + f"wire k.in -> b.0\ninput k.in at {rng.randint(0, 9)}\n"
            elif form == "C":  # a clock into a counter, its carry into a column
                _, b = column("b")
                text += f"clock k {rng.randint(8, 40)}\ncounter c {rng.randint(2, 9)}\n" + b + f"wire k.in -> c.in\nwire c.carry -> b.0\ninput k.in at {rng.randint(0, 9)}\n"
            elif form in "DH":  # a switch says whether a loop starts; the loop feeds a second column, a tick or more behind. H: too many switches to run every start
                hc, c = column("c", 4) if form == "D" else (8, f"column c 8 start {rng.getrandbits(8):x}\n")
                _, e = column("e", 4) if form == "D" else (8, f"column e 8 start {rng.getrandbits(8):x}\n")
                loop = rng.randint(1, 3)
                text += f"grid g 2 1 start {rng.getrandbits(2):x}\n" + c + e + f"wire g.1 -> c.0\nwire c.0 -> c.0 delay {loop}\nwire c.0 -> e.0" + rng.choice(["", " delay 1", " delay 2"]) + f"\ninput g.0 at {rng.randint(0, 5)}\n"
            elif form == "E":  # a loop through two columns, taken only when the first one's pulse leaves by the top
                hc, c = column("c", 3)
                hd, d = column("d", 3)
                text += c + d + f"wire c.{hc - 1} -> d.0\nwire d.{hd - 1} -> c.0\ninput c.0 at {rng.randint(0, 5)}" + rng.choice(["", f" every {rng.randint(9, 40)} times {rng.randint(2, 6)}"]) + "\n"
            elif form == "F":  # a long run with a flip in it
                w, h, g = grid("g")
                _, b = column("b")
                at = rng.randint(300, ticks - 300)
                text += g + b + f"wire g.{rng.randrange(w * h)} -> b.0\ninput g.0 at {rng.randint(0, 9)} every {rng.randint(11, 60)} times {rng.randint(3, 20)}\nflip {rng.choice('gb')} at {at}\n"
            else:  # as A, the pulses maybes, and a clock beside
                w, h, g = grid("g")
                _, b = column("b", 3)
                text += g + b + f"clock k {rng.randint(10, 40)}\nwire g.{rng.randrange(w * h)} -> b.0\nwire k.in -> g.0\nmaybe g.0 at {rng.randint(0, 9)} every {rng.randint(40, 200)} times {rng.randint(1, 4)}\ninput k.in at {rng.randint(0, 9)}\n"
            name = f"{form}.{len(rows)}.net"
            (out / name).write_text(text)
            rows.append(f"{form} {name}")
    (out / "list").write_text("\n".join(rows) + "\n")


def tally(files):
    t = {}

    def count(form, key, by=1):
        t.setdefault(form, {}).setdefault(key, 0)
        t[form][key] += by

    def fields(text):
        return {k: int(v) for k, v in re.findall(r"([a-z-]+) (\d+)", text)}

    def bare(line):  # the line without what this entry adds to it
        return re.sub(r" cut (every-start cut-starts \d+|this-start cut-starts \d+ cut-good \d+|this-start)|(?<!this-start) cut-starts \d+ cut-good \d+$", "", line)

    for name in files:
        for raw in Path(name).read_text().splitlines():
            what, before, after, shook, each = (x.strip() for x in raw.split(" || "))
            form = what.split()[0]
            first, long = " safe always " in after, bool(re.search(r" programs \d+", after))
            ran = re.search(r" cut-starts (\d+)", after)
            good = re.search(r" cut-good (\d+)", after)
            tag = re.search(r" cut (every-start|this-start)", after)
            proven = first and not tag
            count(form, "nets")
            count(form, "laid-out-before", before.startswith("net ok"))
            count(form, "laid-out-now", after.startswith("net ok"))
            count(form, "line-moved-otherwise", bare(after) != before)
            count(form, "first-way", first)
            count(form, "first-way-more-than-one-program", first and long)
            count(form, "cut-proven", proven and long)
            count(form, "cut-every-start-by-running", " cut every-start" in after)
            count(form, "cut-this-start-some-starts-cannot", bool(good) and first)
            count(form, "own-start-cannot-be-cut-with-a-count-of-those-that-can", bool(good) and not first)
            count(form, "cut-this-start-not-run", first and bool(tag) and not ran)
            s, e = fields(shook), fields(each)
            wrong = lambda n: n.get("refused", 0) + n.get("meeting", 0) + n.get("runtime-differs", 0) + n.get("unlinked", 0) + n.get("flip-not-at-rest", 0)
            count(form, "shaken-runs", s.get("shaken", 0) if first else 0)
            count(form, "first-way-with-a-shaken-run-wrong", first and wrong(s) > 0)
            count(form, "cut-proven-with-a-shaken-run-that-cannot-be-cut", proven and s.get("cannot-cut", 0) > 0)
            count(form, "every-start-run-by-the-witness", first and "every-start" in e)
            count(form, "witness-starts", e.get("every-start", 0) if first else 0)
            count(form, "first-way-with-a-witness-run-wrong", first and wrong(e) > 0)
            count(form, "cut-proven-with-a-start-that-cannot-be-cut", proven and e.get("cannot-cut", 0) > 0)
            count(form, "cut-every-start-with-a-start-that-cannot-be-cut", " cut every-start" in after and e.get("cannot-cut", 0) > 0)
            count(form, "cut-good-differs-from-the-witness", bool(good) and first and int(ran.group(1)) - int(good.group(1)) != e.get("cannot-cut", -1))
            count(form, "first-way-with-a-start-that-cannot-be-cut", first and (s.get("cannot-cut", 0) > 0 or e.get("cannot-cut", 0) > 0))
            count(form, "of-those-not-said-on-the-line", first and (s.get("cannot-cut", 0) > 0 or e.get("cannot-cut", 0) > 0) and not tag)
            count(form, "exit-3", " exit 3" in raw)
    for form in sorted(t):
        print(form, " ".join(f"{k} {v}" for k, v in t[form].items()))
    if t:
        print("all", " ".join(f"{k} {sum(t[f][k] for f in t)}" for k in next(iter(t.values()))))


if sys.argv[1] == "nets":
    nets(Path(sys.argv[2]), int(sys.argv[3]))
else:
    tally(sys.argv[2:])
