#!/usr/bin/env python3
"""witness.py - an independent witness simulator for a small net language.

It is written from the specification below alone and shares no code with the
tool it is a witness against (it was written without reading that tool).

THE RULE.  A grid is W sites wide and H high; site k is column x = k % W,
row y = k // W (site 0 is the south-west corner).  Each site holds one bit.
A pulse on a site at tick t reads the bit: on 1 it moves east (x+1), on 0 it
moves north (y+1); moving off the edge of the grid it is gone; then the bit
of the site it was on flips.  A pulse that moves is on its new site at tick
t+1.  A site with a pulse on it at tick t is active at t.

THE NET FILE ('#' starts a comment; anything else: exit 2, 'unsupported').
  ticks T                        length of the run.  If absent: 640, or 640
                                 past the last input/maybe pulse or flip when
                                 that tick is later than 576 (at most 65536).
  grid NAME W H [start HEX]      a grid; bit k of HEX is site k; default 0
  column NAME H [start HEX]      a grid 1 wide
  wire FROM -> TO [delay D]      whenever FROM is active at tick t a pulse is
                                 put on TO at tick t+D; if t+D >= T it falls
                                 past the end of the run (no fault)
  input TO at T0 [[every S] times K]   K pulses on TO at T0, T0+S, ...
                                 (K, S default 1); ticks >= T are left out
  maybe TO at T0 [[every S] times K]   the same; each pulse may come or not
  flip NAME at T                 every bit of that grid is inverted at tick
                                 T, before the pulses of tick T
A place is NAME.K (site K) or NAME.top (the last site).

WHAT CAN GO WRONG IN A RUN.
 (1) collision: two pulses on one site on one tick, however they came there
     (inputs, wires' pulses, pulses moving inside a grid; two pulses moving
     onto one site at the last tick T-1 are counted as colliding too).
 (2) flip not at rest: at a flip at tick F a pulse is inside a grid (it was
     on a site at F-1 and did not leave), or a pulse is in a wire (its source
     was active at s < F and it is delivered at s+D >= F, deliveries past the
     end of the run included).
 (3) ends inside: after the last tick T-1 a pulse is still inside a grid.
 (4) cannot be cut: the run must be cut into consecutive programs covering
     [0,T), each 2..640 ticks long; a program may end at e < T only if no
     pulse is inside a grid after tick e-1; every flip tick starts a program;
     the last program ends at T.  (No limit on wires per program.)

A START sets every bit of every grid and says, for every single maybe pulse,
whether it comes: 2^(sites + maybe pulses) starts.

USE.   witness.py FILE [--delays D1,D2,...] [--cuts C1,C2,...] [--own]
--delays gives one delay per wire line, in file order, overriding written
delays (needed if a wire has none written).  --own runs the file's own start
with every maybe pulse coming; otherwise every start is run (more than 2^16:
exit 2, 'too many starts').  --cuts gives program end ticks (T is ignored).
It prints
  starts N collided A flip-not-at-rest B ends-inside C cannot-be-cut D inside-at-a-given-cut E good G
A start that ever collides is counted in A only (the run is followed past a
flip not at rest to see); one that never collides but has a flip not at rest
in B only.  Among the rest, C, D and E are counted independently, and G counts
those that neither end inside nor cannot be cut.  With --own a second line
'state HEX HEX ...' gives the final bits of each grid, in file order, when
the run neither collided nor had a flip not at rest.

Readings of points the specification leaves open are marked CHOICE below.
"""
import heapq
import sys

MAXT = 65536
PROGRAM_MIN, PROGRAM_MAX = 2, 640


class Unsupported(Exception):
    pass


def number(word, least=0):
    if not (word.isascii() and word.isdigit()):
        raise Unsupported(word)
    n = int(word)
    if n < least:
        raise Unsupported(word)
    return n


class Net:
    """A parsed net file.  Sites of all grids are numbered in one row."""

    def __init__(self, text):
        self.grids = []      # (name, first site, number of sites)
        self.bits = []       # the file's own start, one bit per site
        self.east = []       # site -> site to the east, or -1 (leaves)
        self.north = []      # site -> site to the north, or -1 (leaves)
        self.wires = []      # (from site, to site, written delay or None)
        pulses = []          # (tick, site, is_maybe), before T is known
        flips = []           # (tick, first site, number of sites)
        ticks = None
        names = {}

        def place(word):
            name, dot, k = word.partition('.')
            if not dot or name not in names:
                raise Unsupported(word)
            first, count = names[name]
            k = count - 1 if k == 'top' else number(k)
            if k >= count:
                raise Unsupported(word)
            return first + k

        def train(w):        # at T0 [[every S] times K]  ->  list of ticks
            if len(w) < 2 or w[0] != 'at':
                raise Unsupported(' '.join(w))
            t0, step, times, rest = number(w[1]), 1, 1, w[2:]
            if len(rest) == 4 and rest[0] == 'every' and rest[2] == 'times':
                step, times = number(rest[1], 1), number(rest[3], 1)
            elif len(rest) == 2 and rest[0] == 'times':
                times = number(rest[1], 1)
            elif rest:
                raise Unsupported(' '.join(w))
            return [t0 + i * step for i in range(times)]

        for line in text.splitlines():
            w = line.split('#', 1)[0].split()
            if not w:
                continue
            key = w[0]
            if key == 'ticks' and len(w) == 2 and ticks is None:
                ticks = number(w[1], 1)
                if ticks > MAXT:
                    raise Unsupported(line)
            elif key in ('grid', 'column'):
                if key == 'column':
                    w = w[:2] + ['1'] + w[2:]
                if len(w) not in (4, 6) or w[1] in names or '.' in w[1]:
                    raise Unsupported(line)
                width, height = number(w[2], 1), number(w[3], 1)
                count, first, start = width * height, len(self.bits), 0
                if len(w) == 6:
                    if w[4] != 'start':
                        raise Unsupported(line)
                    try:
                        start = int(w[5], 16)
                    except ValueError:
                        raise Unsupported(line)
                    if start < 0 or start >> count:
                        raise Unsupported(line)
                names[w[1]] = (first, count)
                self.grids.append((w[1], first, count))
                for k in range(count):
                    x, y = k % width, k // width
                    self.bits.append(start >> k & 1)
                    self.east.append(first + k + 1 if x + 1 < width else -1)
                    self.north.append(first + k + width if y + 1 < height else -1)
            elif key == 'wire' and len(w) in (4, 6) and w[2] == '->':
                delay = None
                if len(w) == 6:
                    if w[4] != 'delay':
                        raise Unsupported(line)
                    delay = number(w[5], 1)   # CHOICE: a delay is at least 1
                self.wires.append((place(w[1]), place(w[3]), delay))
            elif key in ('input', 'maybe') and len(w) >= 2:
                site = place(w[1])
                pulses += [(t, site, key == 'maybe') for t in train(w[2:])]
            elif key == 'flip' and len(w) == 4 and w[2] == 'at' and w[1] in names:
                flips.append((number(w[3]),) + names[w[1]])
            else:
                raise Unsupported(line)

        if ticks is None:
            last = max([p[0] for p in pulses] + [f[0] for f in flips] + [0])
            # CHOICE: 'at most 65536' is read as a ceiling on the default.
            ticks = min(640 if last <= 576 else last + 640, MAXT)
        self.ticks = ticks
        self.inputs = [(t, s) for t, s, m in pulses if not m and t < ticks]
        self.maybes = [(t, s) for t, s, m in pulses if m and t < ticks]
        # CHOICE: a flip at a tick >= T is never done and binds no cut.
        self.flips = [f for f in flips if f[0] < ticks]
        self.flip_ticks = sorted({f[0] for f in self.flips})


def run(net, delays, bits, coming, report=None):
    """One run.  bits: a list, one bit per site (it is changed in place).
    coming: one truth value per maybe pulse.  Returns
    (collided, flip_not_at_rest, busy) where busy is the set of ticks e,
    0 < e <= T, such that a pulse is inside a grid after tick e-1.
    With a dictionary as `report`, also record exits by direction and site,
    the last active tick (zero for an idle net), deliveries before T, any
    wire pulse due at T or later and whether two moving pulses met.
    Only ticks on which something happens are visited."""
    T, east, north = net.ticks, net.east, net.north
    due = {}                         # tick -> sites that get a pulse put on
    for t, s in net.inputs:
        due.setdefault(t, []).append(s)
    for (t, s), comes in zip(net.maybes, coming):
        if comes:
            due.setdefault(t, []).append(s)
    flips = {}
    for t, first, count in net.flips:
        flips.setdefault(t, []).append((first, count))
    out = {}                         # site -> [(to site, delay)]
    for (a, b, _), d in zip(net.wires, delays):
        out.setdefault(a, []).append((b, d))
    todo = sorted(set(due) | set(flips))
    heapq.heapify(todo)
    busy, bad_flip = set(), False
    if report is not None:
        report.update(last=0, past=False, deliveries=0, meeting=False,
                      exits=([0] * len(bits), [0] * len(bits)))
    in_wire_until = -1               # the latest delivery tick of any wire's pulse
    inside, t = [], -1               # pulses that moved onto a site for tick t+1
    while True:
        if inside:
            t += 1
            busy.add(t)
            if report is not None:
                report["meeting"] = len(set(inside)) != len(inside)
            if t >= T:
                # CHOICE: two pulses moving at tick T-1 onto one site collide,
                # though tick T is past the run ((1) names no tick for it).
                if len(set(inside)) != len(inside):
                    return True, bad_flip, busy
                break
        else:
            while todo and todo[0] <= t:
                heapq.heappop(todo)
            if not todo:
                break
            t = heapq.heappop(todo)
        if t in flips:
            if inside or in_wire_until >= t:
                bad_flip = True
            for first, count in flips[t]:
                for k in range(first, first + count):
                    bits[k] ^= 1
        here = inside + due.pop(t, [])
        if len(set(here)) != len(here):
            return True, bad_flip, busy
        if here and report is not None:
            report["last"] = t
        inside = []
        for s in here:
            for to, d in out.get(s, ()):
                u = t + d
                if u > in_wire_until:
                    in_wire_until = u
                if u < T:
                    if report is not None:
                        report["deliveries"] += 1
                    if u not in due:
                        due[u] = []
                        heapq.heappush(todo, u)
                    due[u].append(to)
                elif report is not None:
                    report["past"] = True
            b = bits[s]
            bits[s] = b ^ 1
            to = east[s] if b else north[s]
            if to >= 0:
                inside.append(to)
            elif report is not None:
                report["exits"][b][s] += 1
    return False, bad_flip, busy


def can_cut(T, flip_ticks, busy):
    """Can [0,T) be cut into programs of 2..640 ticks, every flip tick the
    start of one, none ending at an e < T that is in busy?"""
    marks = sorted({0, T} | {f for f in flip_ticks if 0 < f < T})
    if any(m in busy for m in marks[1:-1]):
        return False
    for a, b in zip(marks, marks[1:]):
        n = b - a
        if n < PROGRAM_MIN:
            return False
        if n <= PROGRAM_MAX:
            continue
        # reach[e]: a program may end at tick a+e.  A program ending at e
        # started at some reachable s with e-640 <= s <= e-2.
        reach, window = [True] + [False] * n, 0
        for e in range(PROGRAM_MIN, n + 1):
            window += reach[e - PROGRAM_MIN]
            if e - PROGRAM_MAX - 1 >= 0:
                window -= reach[e - PROGRAM_MAX - 1]
            reach[e] = window > 0 and (e == n or a + e not in busy)
        if not reach[n]:
            return False
    return True


def starts(net):
    """Every start: (bits, coming) for each setting of the sites' bits and
    each choice of the maybe pulses."""
    n, m = len(net.bits), len(net.maybes)
    for i in range(1 << (n + m)):
        yield ([i >> k & 1 for k in range(n)],
               [i >> (n + k) & 1 for k in range(m)])


def witness(net, delays, cuts=(), own=False):
    """Returns (counts, final bits of the last start run or None)."""
    T = net.ticks
    cuts = [c for c in cuts if c < T]
    c = dict(starts=0, collided=0, flip=0, ends=0, nocut=0, atcut=0, good=0)
    memo, final = {}, None
    todo = [(list(net.bits), [1] * len(net.maybes))] if own else starts(net)
    for bits, coming in todo:
        c['starts'] += 1
        collided, bad_flip, busy = run(net, delays, bits, coming)
        final = None
        if collided:
            c['collided'] += 1
        elif bad_flip:
            c['flip'] += 1
        else:
            final = bits
            key = frozenset(busy)
            if key not in memo:
                memo[key] = can_cut(T, net.flip_ticks, busy)
            ends, cut = T in busy, memo[key]
            c['ends'] += ends
            c['nocut'] += not cut
            c['atcut'] += any(x in busy for x in cuts)
            c['good'] += cut and not ends
    return c, final


def state(net, bits):
    return ' '.join('%x' % sum(bits[first + k] << k for k in range(count))
                    for _, first, count in net.grids)


def main(argv):
    def fail(message):
        print(message, file=sys.stderr)
        return 2

    def numbers(text):
        return [number(x) for x in text.split(',') if x]

    path, delays, cuts, own = None, None, [], False
    try:
        args = list(argv)
        while args:
            a = args.pop(0)
            if a == '--own':
                own = True
            elif a == '--delays' and args:
                delays = numbers(args.pop(0))
            elif a == '--cuts' and args:
                cuts = numbers(args.pop(0))
            elif path is None and not a.startswith('--'):
                path = a
            else:
                raise Unsupported(a)
    except Unsupported:
        path = None
    if path is None:
        return fail('usage: witness.py FILE [--delays D1,D2,...] [--cuts C1,C2,...] [--own]')
    try:
        with open(path) as f:
            net = Net(f.read())
    except (Unsupported, UnicodeDecodeError):
        return fail('unsupported')
    if delays is None:
        delays = [d for _, _, d in net.wires]
        if None in delays:
            return fail('--delays is needed: a wire has no written delay')
    if len(delays) != len(net.wires) or any(d < 1 for d in delays):
        return fail('--delays must give one delay, at least 1, for each of the %d wires' % len(net.wires))
    if any(x > net.ticks for x in cuts):
        return fail('a cut is past the end of the run')
    if not own and len(net.bits) + len(net.maybes) > 16:
        return fail('too many starts')
    c, final = witness(net, delays, cuts, own)
    print('starts %d collided %d flip-not-at-rest %d ends-inside %d cannot-be-cut %d '
          'inside-at-a-given-cut %d good %d' % (c['starts'], c['collided'], c['flip'],
                                                c['ends'], c['nocut'], c['atcut'], c['good']))
    if own and final is not None:
        print('state ' + state(net, final))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
