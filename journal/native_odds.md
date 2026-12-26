# Working out odds by counting

**Design, predictions and decision rules, written 26 December 2026 before the tool was written or anything in the test was run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

A switch sends its pulses north and east in turn, so a stream splits as evenly as fair coins do on average. A count of the pulses at a site is then an answer to a question about chance: how many of N walkers, each turning at random, would be expected here. That this works for rotor-routers in general is known, and it is the subject of [Propp's paper](https://arxiv.org/abs/1007.2389). What is not known is how well this machine does it: at its full size, with wires, with odds that are not one in two, and with many pulses inside at once.

## Exploration, declared

It earns no credit as a result.

* A throwaway Python simulation, one pulse at a time from site 0 of an 8 by 8 grid with every switch at 0, bare and with a wire (63 to 0, 27 to 9), 100 to 100,000 pulses. The worst count was 0.84 to 1.34 from the exact one; with coins, 11 to 434.
* Three small nets in the `net` tool. One was turned away for inputs 8 ticks apart. A chain that tries again with chance 6 in 16 took 100 pulses and gave 160 and 30, which are the exact numbers. A net of 1 in 2, 1 in 3 and 2 in 5 was laid out and ran.

## Definitions

**The exact count.** Every visit to a site is followed by half a visit north and half a visit east, and by a whole visit at the far end of every wire from it. With N pulses put in at a port, the numbers that satisfy this are N times G(port, v). G(u, v) is the expected number of visits to v that follow a pulse put in at u, the first included.

**The error** at a site is the pulses seen there less the exact count. The error of a run is the largest over all sites, either way.

**The bound.** A switch is never more than half a pulse from an even split. So the error at v is at most half the sum, over every site u, of |G(north of u, v) - G(east of u, v)|, with 0 for a neighbour off the grid. It does not depend on N. The bound of a grid is the largest over v.

## What is run

**A. Size.** Pulses one at a time, from drawn switches. Shapes 4x4, 8x8, 16x16, 19x20, 6x64, 64x6, 24x16 and 1x384. Each bare, with one drawn wire and with two: 10 drawn cases of each kind for each shape. A drawn wire is kept only if every G is finite and no more than 1,000 visits are expected in all from one pulse at site 0. A million pulses into site 0. The error is taken after every one of the first 2,000 pulses and then at 5,000, 10,000, 20,000, 50,000 and so on to 1,000,000. The same with coins in place of switches, once for each case.

**B. Uneven odds.** 300 nets drawn from a fixed seed, for the `net` tool. 2 to 5 shares, each p in q with q from 2 to 16 and drawn from the q the share rule makes. The first takes the input. Each later one takes the output of one or two earlier ones. A share with p/q at most 1/2 is, one time in three, also wired to itself: try again. Inputs 100 ticks apart; 50, 200 and 600 pulses. The error is that of the outputs' counts.

**C. Many at once**, on the runtime, NEON and scalar, in programs of 640 ticks that go on from each other's switches.

1. A bare grid, 6 by 6, 6 by 20 and 6 by 64: a pulse into site 0 on every tick that leaves time to come to rest, 6,000 pulses in all.
2. The same grids with two ports, sites 1 and 6, 3,000 pulses each: once with both on the same ticks, every second tick; once on alternate ticks.
3. One wire: 40 drawn cases in 6 by 6 and 6 by 20, delay drawn from 1 to 12, into a port that is not site 0. Pulses into site 0 every g ticks, g = 1, 2, 4, 8, 16, 32 and 64, for the first 320 ticks of each program, 20 programs.

A pulse is **lost** when two arrive together and become one: pulses put in, by hand and by wire, less pulses that left.

**D. The plain way.** For the bare 6 by 64 grid, the time to work out every exact count directly in C, against the time the runtime takes on NEON to run one program of 640 ticks.

**Witness.** A Python program with exact fractions, sharing no code with the tool, repeats every 4 by 4 case of part A to 2,000 pulses: the count of every site at the end, and the error and the bound to nine places.

## Predictions

1. No error in part A is over its bound. *Firm.*
2. The error does not grow with N: in every case of part A the largest from 20,000 pulses on is no more than the largest before. *Weak.*
3. In bare grids the error is under 3 at every size. With wires it is under 10. *Weak.*
4. At a million pulses coins are at least 50 times worse than switches in every case of part A. *Weak.*
5. At least 60 in 100 of the runs of part B are laid out, and in none of those is anything refused. *Weak.*
6. In part B every output's count is within 5 of the exact count, at 50, 200 and 600 pulses. *Weak.*
7. C1: a pulse on every tick gives, at every site, the count that one at a time gives. None lost. *Firm.*
8. C2: on the same ticks pulses are lost and the error is over the bound; on alternate ticks none is lost and the error is within it. *Firm.*
9. C3: every run with nothing refused, nothing lost and rest at each program's end is within the bound. *Firm.* At g = 1 no run is like that. *Weak.*
10. D: the direct way is faster, and exact. *Firm.*

## Decision rules

* If 1 fails, the tool or the argument is wrong, and nothing else is reported until it is known which.
* "The error does not grow" may be said only as far as 1 allows: it is bounded. That it stays near one count may be said only of the cases run.
* If 8 or 9 holds, "many at once" is claimed only for timetables in which no two pulses meet.
* If 10 holds, no claim of speed is made for the simulation of this machine, and none for hardware, which is not measured.

## Results

*Run 26 December 2026 on an Apple M4. The text above is as committed in `e6576e9`: SHA-256 `aee1f9307c801ce5bb59a0d1b62b4292a08cc2ece3c916d2714e80618dfc6b34` over its first 5,817 bytes.*

**The machine works out odds by counting, and the error does not build up: at most 3.98 counts after a million pulses, in every case run, up to the full 384 sites.** Coins on the same grids were 232 to 3,521 counts out. Uneven odds and "try again" work. Many pulses at once work exactly as one at a time does, so long as no two meet.

| | Prediction | Result |
|---|---|---|
| 1 | No error over its bound | **Held.** 0 of 240 cases. The bounds run from 1.0 to 15.2. |
| 2 | The largest error from 20,000 pulses on is no more than the largest before | **Failed.** In 10 of 240 it is more, by up to 11%: 0.812 before and 0.905 after is the largest rise. Nine of the ten are the row of 384. All are within their bounds. |
| 3 | Under 3 in bare grids, under 10 with wires | **Held.** 2.93 and 3.98. |
| 4 | Coins at least 50 times worse at a million pulses | **Held.** 247 times at the least, against the larger error of the switches from 20,000 pulses on. |
| 5 | At least 60 in 100 nets laid out, none refused | **Held.** 900 of 900 runs, 483 of them with a part that tries again. Scalar and NEON agree on all. |
| 6 | Every output within 5 | **Held.** 2.43, 2.71 and 2.14 at the worst for 50, 200 and 600 pulses. |
| 7 | A pulse on every tick is as one at a time | **Held.** 3 of 3 grids, every site, none lost. |
| 8 | Same ticks: lost and over the bound. Alternate ticks: neither | **Held.** 867 to 2,052 of 6,000 pulses lost, and errors of 562 to 1,500. On alternate ticks none lost and at most 1.5. |
| 9 | A clean run with a wire is within its bound; none is clean at g = 1 | **First half held, second failed.** 399 clean runs, 0 over the bound, and every count as one at a time. At g = 1, 13 of 80 were clean: in 9 the wire does not close a loop, and in 4 it does. |
| 10 | The plain way is faster | **Held.** 0.94 microseconds for every exact count, against 7.2 for one program of 570 pulses, in the run kept; 7.0 to 7.2 in five runs. |

By gap, clean runs of 80: 13, 26, 53, 71, 78, 79 and 79 for g = 1, 2, 4, 8, 16, 32 and 64.

The frozen text says "40 drawn cases in 6 by 6 and 6 by 20". 40 in each were run, 80 in all. The witness repeats 30 of 30 cases. NEON and scalar give the same lines in all of part C.

Outputs: [sizes](../experiments/native/out-odds-size.txt), [nets](../experiments/native/out-odds-nets.txt), [many at once](../experiments/native/out-odds-many.txt), [time and witness](../experiments/native/out-odds-time.txt). Tools: [odds.c](../experiments/native/odds.c), [odds.py](../experiments/native/odds.py).

## What it says

* **More pulses buy precision at the full rate.** The error in a share is a few counts over N. With coins it falls only as the square root of N.
* **It solves linear equations.** The counts settle to the solution of "what goes in is what comes out", loops and all, for a grid with wires and for a net of shares.
* **Meeting is the one thing that spoils it**, and it does so without a sign: nothing is refused when two pulses become one inside a grid. The `net` tool chooses delays so that none do.
* **A gap does not always help.** One wire of the 80 still lost pulses at a gap of 64.

## Limits

* The bound is an argument in this entry, checked against runs. It is not proved in Lean.
* **As software this is not a fast way to get the numbers.** The direct sum is exact and takes less time than one program. What could favour the machine is hardware, or a stream that is there anyway and has to be split. Neither is measured.
* The nets have at most 5 parts and odds in sixteenths or coarser, with inputs 100 ticks apart.
* The expected value is what is counted. Nothing is said about spread, or about questions where one pulse's fate depends on another's.
* That rotor-routers do this is known. What is measured is this machine.

## Added after: the same counts without the pulses

*26 December 2026. Asked whether the 570 pulses of a program could go in parallel. Nothing here was predicted beforehand.*

Up to 19 of them already are inside at once. But a site that takes n pulses sends half each way, whatever their order, so it can be passed once for all of them. [`sg_count`](../src/count.c) does that: every site's count and the switches after, for any number of pulses, with standing wires.

| 6 by 64 grid, Apple M4 | Time |
|---|---|
| One program, 570 pulses, NEON | 7.0 to 8.6 microseconds |
| `sg_count`, 570, a million or a thousand million pulses, bare or with one wire | 0.88 microseconds |
| 128 runs at once with `sg_execute_lanes`, 72,960 pulses | 115 microseconds |
| The exact expected counts, bare grid, plain C written with care | 0.09 microseconds |

The last line is new too. The 0.94 microseconds of part D were for C that nobody had tuned. For the expected counts alone plain C is some 9 times faster than `sg_count`, and exact. What `sg_count` adds is the machine's own whole counts and switches, wires, and its checks.

The 128 runs make one long stream: `sg_count` gives the switches each has to start from, and in the one trial made each ended where the next started. [The test](../tests/count.c) finds `sg_count` the same as one pulse at a time in 4,000 drawn circuits, and as the runtime in 365 with a wire.

This is arithmetic that gives the machine's answer, not the machine going faster. It says nothing of which pulse went where, and it holds only where no two pulses meet.
