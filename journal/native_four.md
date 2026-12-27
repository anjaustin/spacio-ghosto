# Four ways and walls that change: switches against arithmetic

**Design, predictions and decision rules, written 26 December 2026 before the tool was written or anything in the test was run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

With pulses that go north or east only, [the switches won](native_walls.md) where a wall moves after every pulse or two, by a little and at one size against the strongest arithmetic. Most spaces let things go every way. Then pulses come back to where they were, and arithmetic cannot be done in one pass. This is no longer the machine's own cell, which has two ways and one bit: a cell here has four ways and two bits. It is a simulation, and the library has none of it.

Declared, from a throwaway program: with four ways and no walls, pulses that settle where they first find room fill a disc whose edge varies by 1.6 cells. Nothing with walls and four ways was run.

## The job

A square of n cells a side, about 1 in 5 of them walls. Pulses start in the middle and go to a neighbour that is not a wall, each way alike, until they step over the edge. After every K pulses one cell turns from wall to open or back. Changes that would cut an open cell off from the edge are not made, and the middle is never a wall. The picture is how often each cell was visited. The truth is the expected number, from a solution in double precision after every change. The error of a run is that of its worst cell at the end.

n = 16 and 64 with 4,096 changes and 20 layouts; 256 with 1,024 changes and 8 layouts. K = 1, 4, 16, 64.

## The methods

| | |
|---|---|
| **Switches** | Each cell points one way, two bits, and moves on to its next open way with each pulse. Pulse by pulse, or all K at once from a queue |
| **Random** | A way drawn at each step |
| **Sand** | Pulses wait in a cell until there is one for each open way, then one goes each way. Also in units of a half, a quarter and an eighth of a pulse. Two bits a cell, and the picture finer by 0 to 3 bits |
| **Push** | The same with real numbers: a cell sends on all it has, in equal parts, once that is over a cut of 0.1 to 30 pulses |
| **Relax** | The flow of one pulse is kept, and mended after a change only where it is off by more than a cut, 0.01 to 0.00001. The picture is brought up to date only where the flow changes |
| **Solve** | The flow is kept, and mended everywhere by conjugate gradients in 32-bit floats, to a residual of 0.01 to 0.00001 |

What still waits in sand and push at the end is worked through under the last walls and added, outside the time. Relax and solve start from the right flow, outside the time.

## What is measured

Error, mean over the layouts. Time a change on one core of an Apple M4, on one layout, median of nine, or of three at 256. The best rival is the quickest of sand, push, relax and solve, at any cut, with a mean error no more than that of the switches. Bits a cell: worked out, not run.

## Predictions

1. Pulse by pulse and all at once give the same picture. *Firm.*
2. The mean error of the switches is under 20 pulses in every setting. *Weak.*
3. Random has at least 5 times the error of the switches in every setting. *Weak.*
4. At K = 1 the switches take at most a tenth of the time of solve at every size. *Weak.*
5. At K = 1 the switches take at least 20 in 100 less time than the best rival at 64. *Weak.*
6. At K = 64 the best rival is quicker than the switches at every size. *Weak.*
7. Sand in whole pulses has a larger error than the switches at K = 1 at every size. *Weak.*
8. Sand in whole pulses takes less time than the switches in every setting. *Weak.*

## Decision rules

* **Speed**: the switches have a use here where they take at least 20 in 100 less time than the best rival.
* **Memory**: they have one where no sand is as accurate, or the coarsest that is takes at least 20 in 100 more bits a cell, picture and waiting together.
* Reported apart, with the settings where each holds. If neither holds anywhere, the first line of the results says that ordinary methods do the job as well or better.

## Results

*Run 26 December 2026 on an Apple M4. The text above is as committed in `731a50c`: SHA-256 `e460ef22aaaba24372880170ba24bd3ce99d79863927b1fee8b745c7466798f2` over its first 4,125 bytes.*

**The switches have a use here when a wall moves after every pulse, at 16 and 64 cells a side: they take 0.41 and 0.50 of the time of the best rival, late additions included. With 4 pulses to a change or more, and at 256 at any rate tried, ordinary methods do as well or better. In memory they have one at 64 and 256, where no sand is as accurate, and not at 16.**

Times in µs a change. "Best frozen" is the quickest rival of the design above that is as accurate as the switches, "best at all" the same with those added afterwards. The number after a rival is its cut, or for sand its unit.

| n | K | Switches | Best frozen | Best at all | Switches over best at all | Error, switches | Error, best at all |
|---|---|---|---|---|---|---|---|
| 16 | 1 | 0.73 walk | 3.19 solve .01 | 1.77 carry 1 | 0.41 | 55.5 | 35.6 |
| 16 | 4 | 3.09 walk | 3.02 solve .01 | 3.02 solve .01 | 1.02 | 56.2 | 53.9 |
| 16 | 16 | 11.0 batch | 6.73 solve .001 | 3.23 carry .1 | 3.42 | 56.7 | 44.2 |
| 16 | 64 | 44.1 walk | 6.62 solve .001 | 6.62 solve .001 | 6.67 | 53.6 | 31.5 |
| 64 | 1 | 11.0 walk | 80.1 solve .001 | 21.9 grids 3 | 0.50 | 33.2 | 7.6 |
| 64 | 4 | 38.6 batch | 79.5 solve .001 | 27.0 grids 1 | 1.43 | 30.3 | 11.3 |
| 64 | 16 | 155 batch | 334 solve .0001 | 41.1 grids .3 | 3.78 | 29.9 | 21.1 |
| 64 | 64 | 635 batch | 316 solve .0001 | 87.4 grids .01 | 7.27 | 33.2 | 4.3 |
| 256 | 1 | 217 walk | 4.00 relax .0003 | 4.00 relax .0003 | 54.23 | 96.6 | 61.5 |
| 256 | 4 | 1305 walk | 518 relax .00001 | 465 carry 3 | 2.80 | 75.5 | 27.9 |
| 256 | 16 | 2747 batch | 5486 solve .0001 | 746 grids 3 | 3.68 | 63.7 | 23.5 |
| 256 | 64 | 20487 walk | 9116 solve .0001 | 1402 grids 1 | 14.61 | 40.5 | 34.7 |

| | Prediction | Result |
|---|---|---|
| 1 | Pulse by pulse and all at once give one picture | **Held.** 192 of 192. |
| 2 | Mean error of the switches under 20 | **Failed** in every setting: 29.9 to 96.6. |
| 3 | Random at least 5 times worse | **Held.** 6.6 to 177.6 times. |
| 4 | At K = 1 a tenth of the time of solve | **Failed.** 0.23, 0.14 and 0.29 of it at 16, 64 and 256. |
| 5 | At K = 1 and 64, 20 in 100 less than the best rival | **Held.** 86 in 100 less than those frozen, 50 less than all. |
| 6 | At K = 64 the best rival is quicker | **Held** at every size. |
| 7 | Sand in whole pulses less accurate at K = 1 | **Held.** 5 to 106 times the error. |
| 8 | Sand in whole pulses quicker everywhere | **Failed.** Slower at 16 with K = 1 and 4, and at 64 with K = 4. Not timed for K of 16 and more. |

## Added after the freeze

The first tries showed a lead over the frozen rivals of up to 7 times, so two better ones were made:

* **Carry.** Conjugate gradients that stop early and put what is left undone into the next change.
* **Grids.** The same, with several grids, each of half the side of the last, for a first guess.

They cut the lead at 64 from 7 times to 2, and took away those at 64 with K = 4 and 16, and at 256 with K = 16.

## What it says

* **A pulse pays for its walk, and arithmetic for the whole square.** At 64 a walk is 1,770 steps in a square of 4,096 cells, and arithmetic has to go over them more than once.
* **At 256 the walk is too long**: 28,700 steps. There, with 1,024 pulses in all, most changes hardly matter, and mending only those that do is 54 times as quick.
* **Waiting pulses are what costs sand its accuracy.** They are counted under walls that have since moved. The switches let nothing wait.
* The switches here are rotor walks, long known. With four ways and two bits they are not this machine's cell. In [the two-way case](native_walls.md), which is nearer to it, the lead was as narrow.

## Departures and limits

* Python's working out of small runs caught two faults before the main run: K at once left a switch wrong that pointed at a wall, and relax counted a change late, which made it look worse. Both were put right. In the end 30 of 30 runs came out the same.
* Sand and push with over 3 times the error of the switches at K = 4 were left out for larger K, and ways less accurate than the switches were not timed, but for random and sand in whole pulses.
* Two repeats of the times at K = 1 gave the switches 0.34 and 0.35 of the time of the best rival at 16, 0.34 and 0.34 of that of grids 3 at 64. The machine ran slower in them.
* Bits are worked out, not run. At 16, sand in eighths is as accurate with 3 bits more a cell; that is under 20 in 100.
* The rivals could still be better: solvers in fixed point, threads and vectors by hand were not tried, nor sizes in between, K = 2, or another share of walls.

Tools: [four.c](../experiments/native/four.c), [four.py](../experiments/native/four.py). Output: [out-four.txt](../experiments/native/out-four.txt).
