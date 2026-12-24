# A layout tool: addresses, a timetable, and counted refusals

**Design, predictions and decision rules, written 23 December 2026 before the tool was written or anything run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

The parts built so far were each wired by hand or by search, and what stops a wiring from working is the runtime refusing it: a pulse put on a site that another is arriving at, or two deliveries to one port on one tick. The question put was whether a layer above the grids, in which each grid has an address, makes routing between parts whose connections are known nearly free.

Two things already measured and proved say it should. **Delay never changes the outcome** where pulses do not meet ([one wire](native_loop.md), [the proofs](native_proof.md)), so a tool may choose any delay for a wire. And a pulse moves one step north or east every tick, so **when** a pulse can be at a site does not depend on any switch: only **where** it goes does.

That gives the tool its one idea. Call the **phase** of a pulse its tick less the sum of its column and row. A pulse keeps its phase for as long as it is in a grid. Two pulses in one grid can be on one site on one tick only if they have the same phase. So if every pulse put into a grid, driven or delivered by a wire, has a different phase from every other, nothing in that grid can be refused and no two pulses can meet. The tool works out, from the inputs' ticks alone and without running anything, every tick on which each wire could deliver; and it chooses delays so that no two possible deliveries into one grid share a phase. It writes a link only for the ticks on which the wire's source could be active.

## What is measured

**Nets.** 20,000 drawn at random, with a fixed seed: 2 to 6 grids, each of at most 9 sites; 1 to 8 wires, each from any site of any grid to any port of any grid, its own grid included; 1 to 4 input streams, each a port, a first tick, 1 to 6 pulses and a spacing of 1 to 12 ticks. Programs of 256 ticks. Delays from 1 to 32. Each grid is also given a point with three whole-number coordinates from 0 to 7.

**Five ways of choosing delays**, each written with links only on the ticks its source could be active:

* **one**: every delay 1.
* **drawn**: every delay drawn at random.
* **points**: the delay of a wire is the distance between its two grids' points, counted along the axes, plus 1. The points are drawn at random.
* **placed**: the same rule, but the tool searches for points under which its check passes.
* **timed**: the tool searches the delays themselves until its check passes.

Each search stops after 20,000 tries.

**For every net and way**: whether the tool's check passes; whether the runtime builds the program; whether it refuses it when run; whether two pulses arrive at one site on one tick; whether it comes to rest in 256 ticks; and if it does, whether every switch and every exit count is the same as putting the same pulses in one at a time, each wire's pulse put in after the pulse that set it off, with no clock at all.

**Also**: the same nets written the plain way, a link on every tick, and how many of them the runtime can build at all; and the number of links each way.

**Witnesses.** The tool's own clocked run against the runtime, scalar and NEON, on every program of every net, the whole trace. A drawn 300 nets through the Python simulator.

## Predictions

1. **Whenever the tool's check passes, nothing is refused and no two pulses meet**: at build, at run, on scalar and NEON, for every net and every way. *Firm.*
2. **Whenever the check passes and the program comes to rest, it ends as one-at-a-time does**: every switch, every exit count. *Firm.*
3. **Delay 1 everywhere fails often**: the check fails for more than half the nets, and more than a quarter are refused or have a meeting. *Tentative.*
4. **The timed search finds a timetable for more than four in five nets**, leaving out nets whose inputs already clash with each other before any wire. *Tentative.*
5. **Points drawn at random do better than delay 1 and worse than the timed search.** *Tentative.*
6. **Placing the points finds a layout for more than half of the nets the timed search solves, and not all of them**: one number for each pair of grids is less freedom than one for each wire. *Tentative.*
7. **Written on every tick, most nets cannot be built**: any port with two sources is refused. And the links written only where needed are fewer than a tenth of a link on every tick. *The first firm, the second tentative.*
8. **The check is cautious**: some programs whose check fails run with nothing refused and nothing meeting. *Firm.*
9. **The runtime agrees with the tool's run** on every program, scalar and NEON. *Firm.*
10. **Python agrees** on every program it runs. *Firm.*

## What would change the conclusion

* If prediction 1 fails, the phase argument is wrong or the tool's account of when a pulse can be where is wrong, and no layout by address is safe.
* If prediction 2 fails, an outcome depends on timing even with nothing meeting, across grids joined by wires, which the proofs so far cover only inside one grid.
* If prediction 4 fails, known addresses are not enough: most nets have no clean timetable within these delays.
* If prediction 6 fails upward, a point for each grid is all the routing a net needs.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `4b661ab30ade3593407fcbcc7bff17fc75078fd4ad75047a07fc8ff00b11f822`.*

Seven predictions held, two held in part and one failed.

| | Prediction | Result |
|---|---|---|
| 1 | Whenever the check passes, nothing is refused and no two pulses meet | **Held.** 54,450 programs passed the check over the five ways: refused at build, refused when run or with a meeting, 0. |
| 2 | Whenever the check passes and the program rests, it ends as one-at-a-time does | **Held.** 52,327 of 52,327: every switch and every exit count. |
| 3 | Delay 1 everywhere fails often | **Held.** The check fails for 10,768 of 20,000 (53.8%); 8,370 (41.9%) are refused or have a meeting. |
| 4 | The timed search finds a timetable for more than four in five nets whose inputs do not clash | **Failed, narrowly.** 13,674 of 17,237: 79.3%. |
| 5 | Points at random do better than delay 1 and worse than the timed search | **Held.** The check passes for 9,614, against 9,232 and 13,674. Barely better than delay 1. |
| 6 | Placing the points finds more than half of what the timed search solves, and not all | **Held.** 10,411 of 13,674 (76.1%). It also solved 24 nets the timed search ran out of tries on. |
| 7 | Written on every tick most nets cannot be built; and links only where needed are under a tenth | **Held in part.** On every tick the runtime builds 6,395 of 20,000. With the timed search's delays the links are 922,759 against 13,849,586 on every tick, 6.7%. With delay 1 they are 6,135,279 against 22,891,095, 26.8%: not under a tenth. |
| 8 | The check is cautious | **Held.** With delay 1, 2,398 programs fail the check and yet run with nothing refused and nothing meeting; drawn delays 2,366; points 2,388. |
| 9 | The runtime agrees with the tool's run on every program | **Held in part.** 84,109 of 84,109 on NEON and 84,109 of 84,109 on scalar agree. The whole trace is compared only where the runtime finishes; where it refuses or ends with a pulse inside it gives no trace, and only that verdict is compared. |
| 10 | Python agrees | **Held.** 1,276 of 1,276 programs, from the first 300 nets. |

## The five ways

| Way | Programs | Check passes | Not built | Refused when run | A meeting | Passes and rests | And ends as one-at-a-time | Links |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| one | 20,000 | 9,232 | 6,791 | 1,448 | 181 | 9,163 | 9,163 | 6,135,279 |
| drawn | 20,000 | 11,495 | 4,822 | 1,180 | 182 | 10,833 | 10,833 | 3,520,374 |
| points | 20,000 | 9,614 | 6,331 | 1,534 | 194 | 9,501 | 9,501 | 5,439,811 |
| placed | 10,435 | 10,435 | 0 | 0 | 0 | 10,287 | 10,287 | 230,109 |
| timed | 13,674 | 13,674 | 0 | 0 | 0 | 12,543 | 12,543 | 922,759 |

Of the 20,000 nets, 2,763 have inputs that clash with each other before any wire, and no choice of delay can mend those.

## What this shows

* **The phase check is safe.** In 54,450 programs that passed it, the runtime refused none, at build or when run, and no two pulses met. The tool also never saw a site active on a tick it had said was impossible: 0 in every way. What the tool works out without running is a true outer bound on what happens.
* **And when nothing meets, the whole net is a machine of counts.** Every program that passed and came to rest ended exactly as the same pulses put in one at a time with no clock, across grids joined by wires. The proofs cover this inside one grid; here it is measured across several.
* **Addresses with a timetable make routing free of refusals for about four nets in five**: 79.3% of the nets whose inputs do not clash. Not all.
* **A point for each grid is most of a timetable, but not all of it.** Searching for the points alone, with the delay of every wire fixed by the distance between its grids, solves 76.1% of what a free delay for each wire solves. Points drawn at random are little better than delay 1: the addresses have to be chosen, not merely given.
* **Without the tool, most nets cannot even be written.** A link on every tick is refused at build for 13,605 of 20,000, because two wires into one port claim the same ticks. Writing links only on the ticks a source could be active is what lets ports be shared at all, and with the timed delays it needs 6.7% of the links.

## Why about one net in five has no timetable

*Added after the frozen run, and not predicted.* The tool was given one more line of output.

* Of the 3,563 nets with no timetable, the search **ran out of its 20,000 tries on 3,120** and **tried every delay from 1 to 32 on 443**. So for at most 443 is it shown that no timetable exists within those delays under this check; the rest are the search giving up.
* **The check throws away layouts that work.** 745 of those nets ran with nothing refused and nothing meeting under delay 1, drawn delays or random points. The check counts every tick a pulse *could* be anywhere north or east of where it went in, whatever the switches hold, and counts two pulses of one phase in one grid as a clash even where their paths cannot cross.
* The placing search tried every point on 4,123 nets and ran out of tries on 2,679.

## Departures and additions

* The tool was tried on 10 nets (every 2,000th) and on 6 nets through Python before the whole run, and those results were seen. Nothing was changed between that and the run.
* After the run, the line beginning `added` was put into the tool's output for the section above. All outputs were made again with the tool as committed; every other line is the same, byte for byte.
* Prediction 9 said the whole trace on every program. The runtime gives no trace for a program it refuses or that ends with a pulse inside, so those are compared by verdict only.
* Prediction 7's second half did not say which delays. Both are reported.

## Limits

* Nets drawn at random, of at most 6 grids of at most 9 sites and 8 wires, 256 ticks, delays to 32. Most are slight: the timed way averages 67 links a net. Nets built to do something, such as the counters and dividers, were not laid out here.
* The inputs' ticks are known when the program is written. An input at ticks not known beforehand is exactly what the check cannot cover.
* The check is sound in every case measured and is not proved. The argument is short: a pulse's tick less its column and row never changes inside a grid, so two pulses with different phases are never on one site on one tick.
* The searches are plain and stop at 20,000 tries. A better search or a finer check would raise the share with a timetable; how far is not known.
* A program is 256 ticks: 835 timed programs that passed were cut short by the end and are not compared with one-at-a-time.
