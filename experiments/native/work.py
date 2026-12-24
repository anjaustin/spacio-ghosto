"""For journal/native_work.md. Writes the nets of parts A, D, E, F and G, and tallies what net.c said of every part.

Usage: python3 -B -S experiments/native/work.py nets DIR      one file a net, and DIR/list and DIR/list-shake with a line for each: part, what it is, file
       python3 -B -S experiments/native/work.py tally FILE... the lines work.sh wrote
"""
import random
import re
import sys
from pathlib import Path

SHAPES = [(1, h) for h in range(1, 10)] + [(2, 1), (2, 2), (2, 3), (2, 4), (3, 1), (3, 2), (3, 3), (6, 1)]


def nets(out):
    out.mkdir(parents=True, exist_ok=True)
    rng = random.Random(20261223)
    rows = []

    def add(part, what, text):
        name = f"{part}.{len(rows)}.net"
        (out / name).write_text(text)
        rows.append(f"{part} {what} {name}")

    for n in range(2, 257):
        add("A", f"{n} {2 * n + 3}", f"counter c {n}\ninput c.in at 0 times {2 * n + 3}\n")
    for n in (500, 1000, 2000):
        add("A", f"{n} {2 * n + 3}", f"ticks 65536\ncounter c {n}\ninput c.in at 0 times {2 * n + 3}\n")
    for q in range(2, 65):
        for p in range(1, q):
            add("D", f"{p} {q} 0", f"share s {p} {q}\ninput s.in at 0 times {2 * q}\n")
    for q in range(2, 13):
        for p in range(1, q):
            add("D", f"{p} {q} 3", f"share s {p} {q}\ncounter c 3\nwire s.out -> c.in\ninput s.in at 0 times {2 * q}\n")
    for h in range(1, 6):
        for period in (3 * h + 6 + h % 2, 3 * h + 10 + h % 2):
            for spacing in (2, 4, 6, 8):
                k = min(2 ** h - 1, 10)
                add("E", f"{h} {period} {spacing} {k}", f"governor g {h} {period}\ninput g.in at 0 every {spacing} times {k}\n")
    for n in list(range(2, 36)) + [-2, -3, -6]:
        for _ in range(20):
            start = rng.getrandbits(abs(n))
            shape = f"column c {n}" if n > 0 else f"grid c {-n} 1"
            add("F", f"{n} {start:x}", f"{shape} start {start:x}\nreset c at 0\n")
    for _ in range(2000):
        w, h = rng.choice(SHAPES)
        start = rng.getrandbits(w * h)
        ports = [s for s in range(w * h) if s % w == 0 or s // w == 0]
        pulses = [rng.choice(ports) for _ in range(rng.randint(1, 6))]
        k = len(pulses)
        text = f"grid g {w} {h} start {start:x}\n"
        text += "".join(f"input g.{s} at {16 * i}\n" for i, s in enumerate(pulses))
        text += f"flip g at {16 * k}\n"
        text += "".join(f"input g.{s} at {16 * (k + i)}\n" for i, s in enumerate(reversed(pulses)))
        text += f"flip g at {32 * k}\n"
        add("G", f"{w} {h} {start:x} {k}", text)
    (out / "list").write_text("\n".join(rows) + "\n")
    # For journal/native_contract.md: nets to be shaken. The last number before the file is how many times.
    rows.clear()
    for q in range(2, 33):
        for p in range(1, q):
            add("S", f"{p} {q} 5", f"share s {p} {q}\ncounter c 3\nwire s.out -> c.in\nmaybe s.in at 0 times {2 * q}\n")
    for h in range(1, 6):
        for period in (3 * h + 6 + h % 2, 3 * h + 10 + h % 2):
            add("V", f"{h} {period} 20", f"governor g {h} {period}\nmaybe g.in at 0 every 2 times {min(2 ** h - 1, 10)}\n")
    (out / "list-shake").write_text("\n".join(rows) + "\n")
    interface_nets(out)

# For journal/native_interface.md: a governor's interface as its contract.
HELD = [(1, 12), (2, 18), (3, 18), (4, 24), (5, 28), (6, 26), (7, 28), (8, 30)]


def outputs(h, period, ticks):
    """What the interface gives for pulses in at these ticks, and the first pulse that would reach the gate as a lap comes home."""
    out = []
    for k, a in enumerate(ticks):
        own = a + h + 1
        if out and out[-1] + period == own:
            return out, k
        out.append(max(out[-1] + period, own) if out else own)
    return out, None


def breaks(h, period, pulses):
    """Every choice of the pulses that are not sure to come, one at a time. pulses is a sorted list of (tick, sure).
    Returns safe; or odd; or gate with the pulses of a choice that ends at the gate; or over."""
    if len({t & 1 for t, _ in pulses}) > 1:
        return "odd", None
    hold = min(2 ** h, 1024) - 1
    may = [i for i, (_, sure) in enumerate(pulses) if not sure]
    over = False
    for m in range(2 ** len(may)):
        left_out = {may[j] for j in range(len(may)) if not m >> j & 1}
        ticks = [t for i, (t, _) in enumerate(pulses) if i not in left_out]
        out, gate = outputs(h, period, ticks)
        gone, full = 0, False
        for k in range(len(ticks) if gate is None else gate + 1):
            while gone < k and out[gone] <= ticks[k]:
                gone += 1
            full = full or k - gone > hold
        if full:
            over = True
        elif gate is not None:
            return "gate", ticks[:gate + 1]
    return ("over" if over else "safe"), None


def interface_nets(out):
    rng = random.Random(20261224)
    rows = []

    def add(part, what, text):
        name = f"{part}.{len(rows)}.net"
        (out / name).write_text(text)
        rows.append(f"{part} {what} {name}")

    # H: drawn streams into a governor alone, each pulse sure or not, with what trying every choice says. W: the choice that ends at the gate.
    for _ in range(4000):
        h, period = rng.choice(HELD[:5])
        ticks, t, fast, odd = set(), 2 * rng.randrange(6), rng.random() < 0.5, rng.random() < 0.1
        for _ in range(rng.randint(1, 12)):
            ticks.add(t + (1 if odd and rng.random() < 0.1 else 0))
            t += 2 * rng.randint(1, 3 if fast else period)
        pulses = [(t, rng.random() < 0.5) for t in sorted(ticks)]
        verdict, witness = breaks(h, period, pulses)
        add("H", f"{h} {period} {verdict} 20", f"governor g {h} {period}\n" + "".join(f"{'input' if sure else 'maybe'} g.in at {t}\n" for t, sure in pulses))
        if witness:
            add("W", f"{h} {period} 0", f"governor g {h} {period}\n" + "".join(f"input g.in at {t}\n" for t in witness))
    # K: filling with pulses that are sure to come.
    for h, period in HELD:
        full = 2 ** h
        for spacing in (2, 4, 6, 8):
            for n in sorted(set(list(range(1, min(full, 16) + 1)) + [full // 2, full - 1] + list(range(full, full + 5)))):
                if n < 1:
                    continue
                verdict, _ = breaks(h, period, [(spacing * k, True) for k in range(n)])
                ticks = min(65536, spacing * n + (n + 2) * period + 64)
                add("K", f"{h} {period} {spacing} {n} {verdict} 0", f"ticks {ticks}\ngovernor g {h} {period}\ninput g.in at 0 every {spacing} times {n}\n")
    # N: a governor among other parts, every input a maybe.
    for _ in range(2000):
        h, period = rng.choice(HELD[:5])
        form = rng.choice("abcd")
        t0 = rng.randint(0, 5)
        if form == "a":
            k, s, tall = rng.randint(1, 8), 2 * rng.randint(1, 8), rng.randint(1, 4)
            text = f"column a {tall} start {rng.getrandbits(tall):x}\n" if rng.random() < 0.5 else f"grid a 2 2 start {rng.getrandbits(4):x}\n"
            text += f"governor g {h} {period}\ncounter c {rng.randint(2, 5)}\nwire a.top -> g.in\nwire g.out -> c.in\nmaybe a.0 at {t0} every {s} times {k}\n"
        elif form == "b":
            q = rng.randint(2, 6)
            p = rng.randint(1, q - 1)
            text = f"share s {p} {q}\ngovernor g {h} {period}\ncounter c {rng.randint(2, 5)}\nwire s.out -> g.in\nwire g.out -> c.in\nmaybe s.in at {t0} times {rng.randint(1, 2 * q)}\n"
        elif form == "c":
            h2, period2 = rng.choice(HELD[:5])
            text = f"governor g {h} {period}\ngovernor k {h2} {period2}\nwire g.out -> k.in\nmaybe g.in at {t0} every {2 * rng.randint(1, 4)} times {rng.randint(1, min(8, 2 ** h))}\n"
        else:
            n = rng.randint(2, 4)
            text = f"counter c {n}\ngovernor g {h} {period}\ncolumn b 3 start {rng.getrandbits(3):x}\nwire c.carry -> g.in\nwire g.out -> b.0\nmaybe c.in at {t0} times {rng.randint(1, 4 * n)}\n"
        add("N", f"{form} {h} {period} 10", text)
    # T: a wire from a governor's intake as well as from its output. Added by the red team; drawn after N, so that N is as it was.
    for _ in range(300):
        h, period = rng.choice(HELD[:5])
        text = f"governor g {h} {period}\ncolumn b 3 start {rng.getrandbits(3):x}\ncounter c {rng.randint(2, 5)}\nwire g.in -> b.0\nwire g.out -> c.in\n"
        text += f"maybe g.in at {rng.randint(0, 5)} every {2 * rng.randint(1, 4)} times {rng.randint(1, min(8, 2 ** h))}\n"
        add("T", f"{h} {period} 10", text)
    (out / "list-interface").write_text("\n".join(rows) + "\n")


def field(line, key):
    m = re.search(rf"(?:^| ){key} (\S+)", line)
    return m.group(1) if m else None


def tally(files):
    t = {}

    def count(part, key, by=1):
        t.setdefault(part, {})
        t[part][key] = t[part].get(key, 0) + by

    for name in files:
        for raw in Path(name).read_text().splitlines():
            what, _, line = raw.partition(" :: ")
            w = what.split()
            part = w[0]
            count(part, "nets")
            if not line.startswith("net ok"):
                count(part, "not-laid-out:" + line.split()[1])
                if " contract " in line:
                    count(part, "turned-away-for-" + field(line, "contract"))
                if part in "HK":
                    count(part, "tool-not-always-and-every-choice-safe", w[-2] == "safe")
                    count(part, "tool-not-always-and-some-choice-breaks", w[-2] != "safe")
                if part == "W":
                    count(part, "refused-as-written", " as-written refused-on-tick " in line)
                    count(part, "runtime-refuses-too", line.endswith("scalar agrees neon agrees") and " as-written " in line)
                continue
            count(part, "laid-out")
            count(part, "safe-" + field(line, "safe"))
            end = field(line, "end")
            count(part, "end-" + end)
            count(part, "refused-or-meeting", end in ("refused", "meeting"))
            count(part, "as-one-at-a-time-" + field(line, "as-one-at-a-time"))
            count(part, "runtime-agrees", field(line, "scalar") == "agrees" and field(line, "neon") == "agrees")
            programs = int(field(line, "programs") or 1)
            count(part, "programs", programs)
            count(part, "more-than-one-program", programs > 1)
            count(part, "links", int(field(line, "links")))
            shares = re.findall(r"share \d+ of \d+ contract (\S+)", line)
            governors = re.findall(r"governor \d+ period \d+ contract (\S+) .*? as-interface (\S+)", line)
            if shares:
                count(part, "share-under-contract", all(s == "yes" for s in shares))
            if governors:
                count(part, "governor-under-contract", all(c == "yes" for c, _ in governors))
                count(part, "governor-out-as-interface", all(a == "yes" for _, a in governors))
            if " unlinked " in line:
                count(part, "unlinked")
            if part == "A":
                n = int(w[1])
                m = re.search(r"in (\d+) carries (\d+)", line)
                got, carries = int(m.group(1)), int(m.group(2))
                count(part, "every-pulse-went-in", got == int(w[2]))
                count(part, "carries-right", carries == got // n)
                count(part, "carried-at-least-twice", carries >= 2)
            elif part == "B":
                a, b = int(w[1]), int(w[2])
                m = re.findall(r"in (\d+) carries (\d+)", line)
                (ia, ca), (ib, cb) = ((int(x), int(y)) for x, y in m)
                count(part, "every-pulse-went-in", ia == int(w[3]))
                count(part, "first-right", ca == ia // a and ib == ca)
                count(part, "carries-right", cb == ia // (a * b))
                count(part, "carried-twice", cb == 2)
            elif part in ("C", "S", "V", "H", "K", "N", "T"):
                if part in "HK":
                    count(part, "tool-always-and-every-choice-safe", field(line, "safe") == "always" and w[-2] == "safe")
                    count(part, "tool-always-and-some-choice-breaks", field(line, "safe") == "always" and w[-2] != "safe")
                    count(part, "tool-not-always-and-every-choice-safe", field(line, "safe") != "always" and w[-2] == "safe")
                    count(part, "tool-not-always-and-some-choice-breaks", field(line, "safe") != "always" and w[-2] != "safe")
                if part == "K" and field(line, "safe") != "always":
                    count(part, "turned-away-yet-out-as-interface", " as-interface yes" in line)
                if part == "N":
                    count(part, "form-" + w[1] + "-" + field(line, "safe"))
                how = "every-choice" if " every-choice " in line else "shaken"
                if " not-as-interface " in line and field(line, "safe") == "always":
                    count(part, how + "-not-as-interface", int(field(line, "not-as-interface")))
                if field(line, "safe") == "always":
                    count(part, how + "-runs", int(field(line, how)))
                    count(part, how + "-pulses", int(field(line, "pulses")))
                    for key in ("refused", "meeting", "cannot-cut", "runtime-differs"):
                        count(part, how + "-" + key, int(re.search(rf"{how} .* {key} (\d+)", line).group(1)))
                else:
                    m = re.search(rf"{how} (\d+) pulses \d+ refused (\d+) meeting (\d+)", line)
                    count(part, f"from-this-start-{how}-runs", int(m.group(1)))
                    count(part, f"from-this-start-{how}-refused", int(m.group(2)))
                    count(part, f"from-this-start-{how}-meeting", int(m.group(3)))
            elif part == "D":
                p, q, to = int(w[1]), int(w[2]), int(w[3])
                m = re.search(r"share \d+ of \d+(?: contract \S+)? in (\d+) out (\d+)", line)
                got, out = int(m.group(1)), int(m.group(2))
                key = "alone" if not to else "into-a-counter"
                count(part, key)
                count(part, key + "-out-right", got == 2 * q and out == 2 * p)
                if to:
                    c = re.search(r"in (\d+) carries (\d+)", line)
                    count(part, "counter-right", int(c.group(1)) == out and int(c.group(2)) == out // to)
            elif part == "E":
                period, spacing, k = int(w[2]), int(w[3]), int(w[4])
                m = re.search(r"in (\d+) out (\d+) first-out (\d+) least-between (\d+)", line)
                got, out, least = int(m.group(1)), int(m.group(2)), int(m.group(4))
                count(part, f"spacing-{spacing}-laid-out")
                count(part, f"spacing-{spacing}-one-out-for-each-in", got == k and out == k)
                if spacing < period and k > 1:
                    count(part, "faster-than-the-period")
                    count(part, "faster-and-out-a-period-apart", out == k and least == period)
            elif part == "F":
                n = int(w[1])
                state = int(re.search(r"\| c state (\S+)", line).group(1), 16)
                low = (1 << (abs(n) - 1)) - 1
                count(part, "reset-right", state & low == (0 if n > 0 else low))
            elif part == "G":
                state = re.search(r"\| g state (\S+)", line).group(1)
                count(part, "back-at-the-start", int(state, 16) == int(w[3], 16))
    for part in sorted(t):
        print(part, " ".join(f"{k} {v}" for k, v in sorted(t[part].items())))


if sys.argv[1] == "nets":
    nets(Path(sys.argv[2]))
else:
    tally(sys.argv[2:])
