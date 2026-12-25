"""For journal/native_starts.md: count what starts.sh said of the nets.

starts.py tally FILE...
"""
import re
import sys
from pathlib import Path


def tally(files):
    t = {}

    def count(form, key, by=1):
        t.setdefault(form, {}).setdefault(key, 0)
        t[form][key] += by

    def way(line):
        m = re.match(r"net ok safe ([a-z-]+)", line)
        return m.group(1) if m else None

    def fields(text):
        return {k: int(v) for k, v in re.findall(r"([a-z-]+) (\d+)", text)}

    for name in files:
        for raw in Path(name).read_text().splitlines():
            what, before, after, each = (x.strip() for x in raw.split(" || "))
            form = what.split()[0]
            was, now = way(before), way(after)
            tried = re.search(r" starts (\d+) good (\d+)", after)
            runs, good = (int(tried.group(1)), int(tried.group(2))) if tried else (0, 0)
            bare = re.sub(r" starts \d+ good \d+( no-one-layout| no-room)?", "", after)
            count(form, "nets")
            count(form, "laid-out-before", was is not None)
            count(form, "laid-out-now", now is not None)
            count(form, "lost", was is not None and now is None)
            count(form, "first-way-before", was == "always")
            count(form, "first-way-now", now == "always")
            count(form, "second-way-before", was == "from-this-start")
            count(form, "every-start-run", bool(tried))
            count(form, "safe-every-start", now == "every-start")
            count(form, "still-from-this-start", now == "from-this-start")
            count(form, "every-start-good-and-no-one-layout", " no-one-layout" in after)
            count(form, "every-start-good-and-no-room", " no-room" in after)
            count(form, "of-those-every-start-run", now == "from-this-start" and bool(tried))
            count(form, "their-starts", runs if now == "from-this-start" else 0)
            count(form, "their-good-starts", good if now == "from-this-start" else 0)
            # nothing else moves: but for the count of starts, and the links where every start was run, the line is the one it was
            links = lambda s: re.sub(r" links \d+", "", s)
            count(form, "line-moved-otherwise", (links(bare) if tried else bare) != (links(before) if tried else before) and now != "every-start")
            count(form, "every-start-line-moved-otherwise", now == "every-start" and links(bare).replace("safe every-start", "safe from-this-start") != links(before))
            count(form, "every-start-and-was-not-second-way", now == "every-start" and was != "from-this-start")
            if tried:
                e = fields(each)
                wrong = e["refused"] + e["meeting"] + e["runtime-differs"] + e.get("unlinked", 0) + e.get("flip-not-at-rest", 0)
                count(form, "starts-by-the-clock-differ", e.get("every-start") != runs or e.get("good") != good)
                count(form, "safe-every-start-with-a-wrong-run", now == "every-start" and (wrong > 0 or ("flip-not-at-rest" in e and e["cannot-cut"] > 0)))
                count(form, "safe-every-start-runs", runs if now == "every-start" else 0)
                count(form, "safe-every-start-with-a-governor-off-its-interface", now == "every-start" and e.get("not-as-interface", 0) > 0)
            else:
                for k in ("starts-by-the-clock-differ", "safe-every-start-with-a-wrong-run", "safe-every-start-runs", "safe-every-start-with-a-governor-off-its-interface"):
                    count(form, k, 0)
    for form in sorted(t):
        print(form, " ".join(f"{k} {v}" for k, v in t[form].items()))
    if t:
        print("all", " ".join(f"{k} {sum(t[f][k] for f in t)}" for k in next(iter(t.values()))))


tally(sys.argv[2:])
