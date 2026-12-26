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
