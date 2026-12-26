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

## Results

*Run 26 December 2026 on an Apple M4. The text above is as committed in `e38107d`: SHA-256 `38a8b620390726936c93bdbadce6670d9fe217c1d8d703e4fc6e638a1cabc011` over its first 4,029 bytes.*

**By the frozen rules the switches have a use here, both ways: in speed when a wall moves after every pulse, and in memory in 11 of 12 settings. Against stronger arithmetic, added afterwards, the speed is left only at 64 by 64 with one or two pulses to a change, and most of the lead in memory goes.**

| | Prediction | Result |
|---|---|---|
| 1 | Walk and sweep give one picture | **Held.** 420 of 420 runs. |
| 2 | Mean error under 10 | **Failed**, by a little and once: 10.01 at 256, K = 1. |
| 3 | Random at least 5 times worse | **Held.** 6.7 times at the least. |
| 4 | Parity at most twice the error | **Held.** 1.49 times at the most. |
| 5 | Fixed needs b of 4 or more | **Held.** 5 to 11. |
| 6 | At K = 1, 20 in 100 less memory than Fixed | **Held.** 35 to 42 in 100. |
| 7 | Arithmetic quicker for K of 16 and more | **Held.** 1.22 to 4.05 times. |
| 8 | At K = 1 walking quicker at 256, not at 16 | **Failed.** Quicker than the sweep and the lazy way at every size, 16 too. |

Times in ns a change. "Best frozen" is the quicker of the sweep and the lazy way as designed above. "Best at all" is the quickest arithmetic, late additions too, with a mean error no more than that of the switches. K = 2, 4 and 8 were added after the freeze.

| n | K | Switches | Best frozen | Best at all | Error, switches | Error, best frozen | Bits, switches | Bits, Fixed |
|---|---|---|---|---|---|---|---|---|
| 16 | 1 | 152 walk | 507 lazy | 95 whole sweep | 7.05 | 0.001 | 14 | 21.6 (b = 8) |
| 16 | 2 | 304 walk | 510 sweep | 126 whole sweep | 7.17 | 0.006 | 15 | 22.6 (b = 8) |
| 16 | 4 | 596 walk | 511 sweep | 95 whole sweep | 7.17 | 0.013 | 16 | 23.7 (b = 8) |
| 16 | 8 | 759 sweep | 514 lazy | 95 whole sweep | 7.26 | 0.009 | 17 | 24.8 (b = 8) |
| 16 | 16 | 868 sweep | 513 sweep | 97 whole sweep | 7.14 | 0.048 | 18 | 24.8 (b = 7) |
| 16 | 256 | 627 sweep | 516 lazy | 96 whole sweep | 6.98 | 0.276 | 22 | 27.9 (b = 6) |
| 16 | 4096 | 628 sweep | 515 sweep | 593 lazy, cut 1e-5 | 6.39 | 13.189 | 26 | 31.1 (b = 5) |
| 64 | 1 | 673 walk | 2,561 lazy | 1,320 lazy, cut 1e-3 | 4.73 | 0.004 | 14 | 24.2 (b = 11) |
| 64 | 2 | 1,286 walk | 3,490 sweep | 1,883 lazy, cut 3e-4 | 4.43 | 0.031 | 15 | 25.2 (b = 11) |
| 64 | 4 | 2,676 walk | 3,355 lazy | 2,049 lazy, cut 1e-4 | 4.34 | 0.019 | 16 | 26.2 (b = 11) |
| 64 | 8 | 5,080 walk | 3,387 lazy | 2,543 lazy, cut 1e-5 | 4.60 | 0.036 | 17 | 26.2 (b = 10) |
| 64 | 16 | 5,350 sweep | 3,759 sweep | 2,918 sweep, cut 1e-5 | 4.44 | 0.218 | 18 | 27.2 (b = 10) |
| 64 | 256 | 5,757 sweep | 3,785 sweep | 3,473 whole sweep | 4.07 | 3.721 | 22 | 31.3 (b = 10) |
| 64 | 4096 | 6,346 sweep | 3,634 lazy | none as accurate | 3.86 | 17.744 | 26 | 35.4 (b = 10) |
| 256 | 1 | 3,516 walk | 10,358 lazy | 1,138 lazy, cut 3e-4 | 10.01 | 0.018 | 14 | 24 (b = 11) |
| 256 | 2 | 9,205 walk | 11,050 lazy | 2,873 lazy, cut 1e-4 | 9.75 | 0.041 | 15 | 25.1 (b = 11) |
| 256 | 4 | 14,617 walk | 12,027 lazy | 4,226 lazy, cut 1e-4 | 9.47 | 0.082 | 16 | 26.1 (b = 11) |
| 256 | 8 | 25,930 sweep | 10,562 lazy | 7,353 lazy, cut 1e-5 | 9.09 | 0.137 | 17 | 27.1 (b = 11) |
| 256 | 16 | 31,224 sweep | 10,208 lazy | 6,857 lazy, cut 1e-5 | 8.68 | 0.313 | 18 | 28.1 (b = 11) |
| 256 | 256 | 40,077 sweep | 10,818 lazy | 10,818 lazy, cut 1e-6 | 7.61 | 4.421 | 22 | 32.1 (b = 11) |
| 256 | 4096 | 45,888 sweep | 11,341 lazy | none as accurate | 7.03 | 75.393 | 26 | 36.1 (b = 11) |

## Added after the freeze

The first run showed the switches 3 times as quick at K = 1. So the arithmetic was made stronger:

* **Whole sweep.** No looking for the ends of the flow, at a width the compiler knows. At 16 by 16 it is quicker than walking even one pulse.
* **Larger cuts.** The lazy way may leave out larger changes, up to the error of the switches. At 256 by 256 it is then 3 times as quick as walking.
* **Marked.** Flow in floats along one diagonal, and whole counts in the picture, rounded by a mark that moves on with each change. No bits of its own in a cell. At K = 1 it is as good as the switches with no more bits at 256, and with two more at 16 and 64. With its diagonal, the switches take 18, 10 and -7 in 100 less memory at 16, 64 and 256. It takes 3 to 11 times as long as walking. For larger K two more bits were often not enough, and more were not tried.

## What it says

* **The switches win where changes come as fast as pulses.** A pulse touches only its own path, and arithmetic has to do with everything downstream of the wall. With 16 pulses to a change that is gone.
* **The bit is a carried remainder.** That is why it holds its error through 4,096 changes with one bit, or none beside the count, where rounding without memory needs 5 to 11.
* **It is a trade.** At K = 1 every arithmetic that is as accurate and quicker than walking keeps floats of 32 bits a cell or more. The marked way keeps few bits and is slow.

## Departures and limits

* The first run was stopped before its last two settings: it was slow, and other work ran beside it. The errors were then worked out in parallel and all times taken alone. Walks for K of 256 and more were timed on the first 256 changes. [What the first run gave](../experiments/native/out-walls-first.txt) is kept; its errors are the same.
* **Memory is worked out, not run.** The program keeps every count, switch and number in 32 bits or more. Packed switches were not timed.
* At K = 4096 32-bit floats are less accurate than the switches at 64 and 256. Doubles were not timed.
* Times are of one layout for each setting, on one machine. Sizes between 16, 64 and 256 were not tried, nor other shares of walls.
* Exits alone need no picture, and there arithmetic takes less memory, as said above.
* This is the rule in a program of its own. The library has no walls.

Tools: [walls.c](../experiments/native/walls.c); [walls.py](../experiments/native/walls.py), whose `check` works 40 runs out again pulse by pulse, with the truth in fractions: 40 the same. Output: [out-walls.txt](../experiments/native/out-walls.txt).
