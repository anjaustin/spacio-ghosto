# Doing business: a net written in a few lines, laid out and run with nothing refused

**Design, predictions and decision rules, written 23 December 2026 before the tool was written or anything run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The layout tool](native_layout.md) showed that a check made without running anything is safe: in 54,450 programs that passed it the runtime refused nothing. It also showed that without such a tool most nets cannot be written at all, and it was a test harness, not something to use. This is the thing to use.

## What is built

One program, `net`. It reads a few lines of text:

    counter a 10
    counter b 3
    wire a.carry -> b.in
    input a.in at 0 every 4 times 60

and it finds the timetable, writes the program, runs it on the runtime and says in plain words what happened: nothing refused, what each part holds, how many pulses went in and how many carries came out. Where it cannot, it says which two lines are in each other's way.

The lines: `grid NAME W H`, `column NAME H`, `counter NAME N`, `clock NAME P`, `wire FROM -> TO` with an optional fixed `delay D`, `input TO at T every S times K`, and `ticks T`. A place is `NAME.K` for site K, or `NAME.in`, `NAME.top`, `NAME.carry`.

Three things in it are new and untested:

* **The counter's carry as a site.** The counter is the any-wire design of [the counter to any number](native_modulus.md), a column, with **one more site on top**. A pulse that leaves the old top northward lands on it; one that leaves eastward does not. So that site should be active once a turn, and a wire can take it as its source. In that journal the carry was an exit, which no wire can use, and chains had to be built for twice the number.
* **The counter starts one pulse on.** That journal found the carry comes on the first pulse of each turn. The tool starts each counter in the state one pulse leaves it in, so that the carry should come on pulse N, 2N, 3N and so on.
* **A longer search.** Two million tries and delays up to 64, each wire trying the delay its design names first.

## What is measured

**1. Counters.** For every N from 2 to 256: a net of one counter and 2N + 3 pulses into it, as many programs of 640 ticks as that needs being out of scope: only as many pulses as one program of 640 ticks holds at a spacing of 2 ticks, at most 2N + 3. The count reported, and the number of carries, against pulses mod N and pulses divided by N.

**2. Chains.** For every ordered pair A, B from 2 to 12: counter A's carry wired into counter B, 2AB + 1 pulses or as many as fit. B's carries against pulses divided by A times B, and B's count.

**3. The 20,000 nets of the layout tool**, written out as text and read back by `net`, at 256 ticks: how many get a timetable, and for those, refusals, meetings, and whether they end as one-at-a-time does.

**4. Saying why.** On the nets whose inputs clash: that `net` says so and names two lines.

**Witnesses.** Every program on scalar and NEON, compared with the tool's own run. The first 300 of the 20,000 and every tenth counter through the Python simulator.

## Predictions

1. **Every net `net` lays out runs with nothing refused and no two pulses meeting**, in all four parts. *Firm.*
2. **Every counter from 2 to 256 is laid out**, and reports count = pulses mod N. *Firm for the count, tentative that all are laid out.*
3. **The carry site is active exactly pulses divided by N times, rounded down**, for every N. *Tentative:* both the extra site and the start one pulse on are untried.
4. **Every chain that is laid out counts to the product**: B's carries are pulses divided by A times B, rounded down. *Tentative.*
5. **Of the layout tool's nets whose inputs do not clash, `net` finds a timetable for more than nine in ten**, against 79.3% there. *Tentative.*
6. **Every one of those that rests ends as one-at-a-time does.** *Firm.*
7. **Every net whose inputs clash is refused by `net` with a message naming two input lines**: all 2,763. *Firm.*
8. **The runtime agrees with the tool's run on every program**, scalar and NEON; Python on every one it runs. *Firm.*

## What would change the conclusion

* If prediction 1 fails, the tool is not safe to hand to anyone.
* If prediction 3 fails, a counter's carry still cannot be wired onward simply, and the tool must fall back to the twice-the-number chain.
* If prediction 5 fails, the shortfall of the layout tool was not the search giving up, and a finer check is needed before this is easy to use.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `380d6f6067b6ea3bd11cd0b4fd5f77d9c5eb1b64b850332dacad03d4a6bc4011`. The tool that was run is not quite the tool described above: see the departures, which matter here.*

| | Prediction | Result |
|---|---|---|
| 1 | Every net `net` lays out runs with nothing refused and no two pulses meeting | **Held.** 17,836 nets laid out (255 counters, 121 chains, 255 counters started near the top, 17,205 of the 20,000): refused 0, meeting 0. |
| 2 | Every counter from 2 to 256 is laid out and reports pulses mod N | **Held.** 255 of 255, each safe whatever the switches hold. |
| 3 | The carry site is active exactly pulses / N times, rounded down | **Held, but the run as designed barely tested it.** 255 of 255. One program of 640 ticks holds too few pulses: 221 counters got fewer than 2N + 3, and only 66, none above N = 72, were seen to carry at all. The added run below starts each counter two short of N: 255 of 255 carry on the second pulse and at no other. |
| 4 | Every chain that is laid out counts to the product | **Held.** 121 of 121 laid out, and B's carries are pulses / (A x B) rounded down in all 121. 107 were seen to carry; 45 got fewer than 2AB + 1 pulses. |
| 5 | A timetable for more than nine in ten of the layout tool's nets whose inputs do not clash | **Failed.** By the check that does not run anything, 14,208 of 17,237: 82.4%, against 79.3% before. A hundred times the tries and twice the delays bought three points. With the second way added (below), 16,066 of 17,237: 93.2%. That way was not in the design, so it earns no credit here. |
| 6 | Every one of those that rests ends as one-at-a-time does | **Held.** 14,529 of 14,529. |
| 7 | Every net whose inputs clash is refused with a message naming two input lines: all 2,763 | **Not as written.** The check finds the same 2,763. The tool as built refuses 1,624 of them, each naming two lines, and lays out the other 1,139 by the second way. |
| 8 | The runtime agrees on every program; Python on every one it runs | **Held.** 17,836 of 17,836 on scalar and on NEON. Python: 320 of 320. |

## What the tool is

    $ net experiments/native/nets/chain.net
    Laid out: 2 parts, 4 wires, 1 inputs, 640 ticks, 244 links of the runtime's 2048.
    Timetable found without running it, in 4 tries: safe whatever the switches hold.
      wire on line 4: delay 1
    Ran on the runtime: nothing refused; at rest.
      last pulse on tick 605; ends as the same pulses one at a time would: yes
      tens: counter to 10, 6 ticks between pulses. 61 pulses in, count 1, 6 carries.
      threes: counter to 3, 4 ticks between pulses. 6 pulses in, count 0, 2 carries.

from five lines:

    counter tens 10
    counter threes 3
    wire tens.carry -> threes.in
    input tens.in at 0 every 10 times 61

and where it cannot:

    $ net experiments/native/nets/clash.net
    Cannot be laid out: two inputs are in each other's way.
    the input on line 3 and the input on line 4 both put a pulse into one port of g on tick 9.
    Move one of them.

Nobody writes a delay, a link, a tick for a link, a starting state or a site number for a carry. Build it with

    cc -std=c11 -O2 -Iinclude -o build/net experiments/native/net.c build/libsg.a -ldl -lpthread

## Two kinds of safe

The tool gives one of two answers, and says which.

* **Safe whatever the switches hold.** The timetable was found without running anything, by the phase check for grids and by each counter's own contract. 14,208 of the 20,000, all 255 counters and 73 of the 121 chains.
* **Safe from this start and with these inputs.** Where the first way finds nothing, the tool runs the net with one choice of delays after another until nothing is refused and nothing meets, and writes links only on the ticks the wires fired. 2,997 of the 20,000 and 48 chains. Change a starting switch and it has to be laid out again.

The chains show why both are needed. A counter's carry comes on one pulse in N, but the first way does not count: it must allow that a carry *could* follow every pulse, and then pulses reach the second counter faster than it takes them. Run from its start, the same net is plainly fine.

## The 20,000 nets, as text

| | Nets |
|---|---:|
| Laid out, safe whatever the switches hold | 14,208 |
| Laid out, safe from this start | 2,997 |
| Refused: two inputs in each other's way | 1,624 |
| Refused: no timetable found | 1,171 |
| **Laid out** | **17,205 (86.0%)** |
| of which refused by the runtime, or with a meeting | 0 |
| at rest, and ending as one-at-a-time does | 14,529 of 14,529 |
| a wire's pulse past the last tick | 2,016 |
| still running at the last tick | 660 |

Of the 1,624 refused for their inputs, 818 put two pulses into one port on one tick, which nothing can mend, and 806 were refused after 200,000 runs found nothing. Of the 1,171 with no timetable, the first search ran out of tries on 825.

The layout tool's "without the tool, most nets cannot be written" was 13,605 of 20,000 refused at build when written on every tick. Here 2,795 of 20,000 are turned away, each with the two lines to look at.

## Departures and additions

These are more than usual, because the first thing tried showed the design above would not do.

* **A counter is not laid out by the phase check.** On the first three nets tried, a chain of two counters got no timetable: a counter's own wires put pulses back into it with phases that the check must count as clashes. The tool was changed before any of the measurements: a counter's wires keep the delays of its design rule, and the tool measures the counter alone, from all switches at 0, over one starting pulse and twice N more. It refuses to build one whose carry does not come on every Nth pulse and no other, or that does not come back. That gives the fewest ticks between pulses, and the ticks after a pulse on which each of its sites can be active. Pulses go into a counter only at its entry.
* **The second way, by running, was added after the chains were first run** and 111 of 121 had no timetable. It was then applied to everything. Prediction 5 is scored on the first way alone; prediction 7 could not be scored as written.
* **The spacing of pulses.** The design said 2 ticks. A counter needs more: from 2 ticks (N = 2) upward. The runs use each counter's own fewest, and for chains the least spacing that keeps the second counter's too.
* **Started near the top.** `counter NAME N from K` and the run of 255 counters started at N - 2 were added after the first run showed prediction 3 nearly untested.
* The first run of the 20,000 was made before `from` and a note about inputs past the last tick were added. All of it was run again with the tool as committed: every line the same.
* Seen before the measurements: three small nets by hand, the counters and chains once with the first way only, and the time 200 nets took with the output thrown away.
* `layout.c` was given a mode that writes a net as text. Its earlier run was made again and is the same, byte for byte.
* The carry site: the design said "one more site on top". That is what was built, and its starting state is the state one pulse leaves, as designed.

## Limits

* **One program is 640 ticks.** A counter to 200 takes 9 ticks a pulse, so one program cannot carry it through a turn from 0. The tool does not yet carry the switches from one program into the next; `from K` is the hand-written form of that. This is the first thing in the way of real work.
* **Inputs are known beforehand.** Both kinds of safe are about a net whose inputs' ticks are written down. A pulse that arrives when it likes is outside both.
* **The second way is a search by trial**, 200,000 runs, with nothing proved about what it misses. 1,977 nets were turned away that may have a timetable.
* **Counters, clocks and bare grids are the only parts.** The share, the regulator, the reversal and the reset of the earlier journals are not yet words in the language.
* The counter's contract is measured each time the tool reads one, for N to 65,536; it is not proved. The 20,000 nets are random and slight.
* The second way writes a link only where a wire fired, so what the runtime runs is exactly what the tool ran. It was still checked through the runtime every time, and agreed every time.
