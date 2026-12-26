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
