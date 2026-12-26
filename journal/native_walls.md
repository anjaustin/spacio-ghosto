# Spreading through walls that change: switches against arithmetic

**Design, predictions and decision rules, written 26 December 2026 before the tool was written or anything in the test was run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

Counters beat the grid at numbers: [traffic](native_split.md), [circuits](native_gates.md), [energy](native_awake.md). They were made for one rectangle. Here the space has walls, the walls move while it runs, and what is wanted is the picture: how often each cell was visited. This is a simulation of the rule. The library has no walls.

Declared, from a throwaway program: on 200 fixed 16x16 layouts with a fifth of the cells walls, 100,000 pulses left the worst cell 2.41 off on average, against 331 with random turns. Nothing with moving walls was run.

## The job

A square of n cells a side, 1 in 20 of them walls, never the start. Pulses come in at the southwest corner and go north or east. Where both ways are open half go each way; where one is, all take it; where none is, they stop. The edge is open and pulses leave there. After every K pulses one cell, drawn at random, turns from wall to open or back, so that 1 in 20 stay walls on average. No pulse is under way then. The truth is the expected number of visits, in double precision. The error of a run is that of its worst cell after the last change.

Sizes 16, 64, 256; K = 1, 16, 256, 4096; 4,096 changes; 20 layouts for each.

## The methods

| | |
|---|---|
| **Switches** | A bit a cell, flipped when both ways are open. By walking each pulse, or by one sweep for all K |
| **Parity** | The same with no bit of its own: the lowest bit of the cell's count is the switch |
| **Random** | A coin at each turn |
| **Sweep** | Arithmetic, 32-bit floats: the flow worked out afresh after each change, times K, added to the picture |
| **Lazy** | Arithmetic, 32-bit floats: the flow is kept, and only the part downstream of a change is worked out again |
| **Fixed** | As the sweep, in whole units of 2^-b pulses, halves rounded up and down in turn. The least b with a mean error no more than that of the switches |

All sweeps go diagonal by diagonal, so that the compiler can use vectors, and leave out the ends where there is no flow, or for floats less than 10^-7. The lazy one stops where the flow changes by less than 10^-6.

## What is measured

Error, mean and most over the 20 layouts. Time a change on one core of an Apple M4, median of nine. Memory in bits a cell: the picture, large enough for all pulses, and what the method keeps besides, with the diagonal a sweep needs. Walls are the same for all and left out.

Known without a test: for the exits alone, with no picture, a sweep needs one diagonal of numbers and the switches a bit for every cell. Arithmetic takes less memory there.

## Predictions

1. Walking and sweeping the switches give the same picture. *Firm.*
2. The mean error of the switches is under 10 pulses in every setting. *Weak.*
3. Random has at least 5 times the error of the switches in every setting. *Weak.*
4. Parity has at most twice the error of the switches in every setting. *Weak.*
5. Fixed needs b of at least 4 in every setting. *Weak.*
6. At K = 1 the switches take at least 20 in 100 less memory than Fixed at every size. *Weak.*
7. Arithmetic, the quicker of sweep and lazy, is quicker than the switches, the quicker of walk and sweep, for K of 16 and more at every size. *Weak.*
8. At K = 1 walking is quicker than all arithmetic at 256, and not at 16. *Weak.*

## Decision rules

* **Speed**: the switches have a use here if in any setting their quicker form takes at least 20 in 100 less time than the quicker arithmetic.
* **Memory**: they have one if in any setting switches or parity take at least 20 in 100 less memory than Fixed at the same error.
* Each is reported apart, with the settings where it holds. If neither holds, the first line of the results says that arithmetic does the job as well or better.
