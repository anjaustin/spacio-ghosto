# The grid as a circuit, against a counter that does its job

**Design, predictions and decision rules, written 26 December 2026 before the tools were written or any design of the comparison was synthesized.** Results follow in a later section; this section is not edited after the run.

## Where this starts

In software a usual method has matched or beaten this machine at adding, at working out odds and at [splitting traffic](native_split.md). Hardware was left open: a cell is one bit and a little logic, speaks only to its neighbours, and works only when a pulse comes. This asks whether that is worth anything against a circuit made for the same job.

Declared: the tools were tried on one toggle flip-flop, to see that they run. Nothing else.

## The job

At most one pulse a clock comes in. Each has to leave by one of the w + h exits of a bare w by h grid, in the grid's own shares, exact over every 2^n pulses, n = w + h - 1. Which pulse takes which exit is free. A second job: a line for every site as well, up on the clocks when a pulse is there.

## The designs, in Verilog, every output from a register or straight from one

| | | Every site's line |
|---|---|---|
| **G** | The grid: a switch and an active bit for each site | yes |
| **C** | A binary counter of n bits. Its bits, the lowest first, are the turns of the pulse; logic works out the exit in one clock | no |
| **P** | The same with a stage for each turn: one toggle a stage, a carry, and the column in binary | no |
| **H** | As P, with the place at each stage one-hot, a bit for each site | yes |

Sizes 4x4, 6x6, 8x8, 12x12, 16x16. Yosys and ABC, the SkyWater 130 nm high-density library at 25 C and 1.8 V, the same script for all with a target of 500 ps.

## What is measured

1. **Right.** Each netlist, gate by gate, against a few lines of Python for the same design, for 2,000 clocks with pulses at random; and by those lines, the exact shares over 2^n pulses for 4x4, 6x6 and 8x8.
2. **Area** of the cells.
3. **Delay** of the slowest path between registers, by ABC. Not the registers' own time, which is the same for all.
4. **Energy a pulse**, from the netlist run gate by gate: half C V^2 for every change of a net, C being the input pins it drives. With a pulse on every clock, and on one clock in 16. Three ways: the data nets alone; with a clock that reaches every register on every clock; with a clock that reaches only the registers that change, which no real circuit quite does.
5. **Drift**: the most the count at any exit is off its share after any number of pulses from reset, over a full period or the first 2^17 pulses.

Left out for all: wires, what cells use inside, leakage, and glitches. Glitches would count against C most, wires probably against C and least against G.

## Predictions

1. Every netlist does what its lines say, and all four give the exact shares. *Firm.*
2. C is smaller than G at every size, and P from 6x6 up. *Firm.*
3. At 16x16 G has at least 5 times the area of C. *Weak.*
4. H is smaller than G at every size. *Weak.*
5. G's delay is within 20 in 100 the same at all sizes; C's at 16x16 is at least 1.5 times that at 4x4; G is quicker than C at every size. *Weak.*
6. P's delay is at most twice G's at every size. *Weak.*
7. On data nets alone G uses less a pulse than C at 16x16. With the clock at every register it uses the most of the four at every size. *Weak.*
8. G drifts less than C, P and H at every size. *Weak.*

## Decision rules

* The grid has an advantage in hardware if at any size it beats the best rival for the same outputs in area, or in energy with the clock at every register at either rate, or is at least 1.2 times as quick in no more than 1.2 times the area. For the first job the rivals are C, P and H; for the second, H.
* If not, the first line of the results says that a counter does the job in less, and no claim about hardware is made for this machine.
* Less drift is a claim of its own, and would have to be worth its area to somebody. It is not an advantage by the rule above.

## Results

*Run 26 December 2026. The text above is as committed in `d423338`: SHA-256 `fd2fe9a2cc27898ad7c5069d6c228910cb9c3bde4532c6a92e4a43beb11ed52e` over its first 4,040 bytes.*

**A counter does the job in less, and no claim about hardware is made for this machine.** At no size does the grid beat H, which has the same outputs, in area or in energy with the clock at every register. It is quicker, by 1.18 to 3.27 times, but in 1.24 to 1.65 times the area, and the rule allowed 1.2.

| | Prediction | Result |
|---|---|---|
| 1 | Netlists right, shares exact | **Held.** Shares checked up to 8x8, as planned. |
| 2 | C smaller than G everywhere, P from 6x6 | **Held.** |
| 3 | G at least 5 times the area of C at 16x16 | **Failed.** 2.97 times; 3.25 times S, the smaller way to write C. |
| 4 | H smaller than G everywhere | **Held.** |
| 5 | G's delay the same at all sizes, C's grows, G quicker | **Held.** G 119 ps at every size; C 750 to 6,431 ps, S 560 to 2,916 ps. |
| 6 | P's delay at most twice G's | **Failed.** 3.26 to 3.54 times. |
| 7 | G least on data nets against C at 16x16; most of the four with the whole clock | **First half failed**: 1,505 fJ against 1,499 with a pulse on every clock (1,646 against 1,703 at one in 16), and S takes 512. **Second half held.** |
| 8 | G drifts less than C, P and H | **Held.** |

G is the grid; C, P and H are as above; S is C written another way; V and W are described below.

Area, square microns:

| | 4x4 | 6x6 | 8x8 | 12x12 | 16x16 |
|---|---|---|---|---|---|
| G | 1,159 | 2,475 | 4,282 | 9,366 | 16,413 |
| C | 776 | 1,439 | 2,200 | 3,946 | 5,528 |
| S | 646 | 1,295 | 1,668 | 2,861 | 5,057 |
| P | 1,111 | 2,112 | 2,992 | 5,558 | 7,730 |
| H | 937 | 1,819 | 2,949 | 5,957 | 9,976 |
| V | 432 | 806 | 1,311 | 2,280 | 3,343 |
| W | 858 | 1,904 | 3,239 | 7,610 | 13,686 |

Slowest path between registers, ps:

| | 4x4 | 6x6 | 8x8 | 12x12 | 16x16 |
|---|---|---|---|---|---|
| G | 119 | 119 | 119 | 119 | 119 |
| C | 750 | 1,657 | 2,417 | 4,134 | 6,431 |
| S | 560 | 944 | 1,329 | 2,118 | 2,916 |
| P | 388 | 400 | 395 | 421 | 417 |
| H | 140 | 173 | 212 | 308 | 389 |
| V | 346 | 493 | 498 | 679 | 877 |
| W | 498 | 484 | 513 | 731 | 1,017 |

Energy a pulse, fJ, a pulse on every clock, with the clock at every register:

| | 4x4 | 6x6 | 8x8 | 12x12 | 16x16 |
|---|---|---|---|---|---|
| G | 520.5 | 964.4 | 1,511 | 2,897.3 | 4,666.9 |
| C | 467.2 | 653.7 | 948.7 | 1,544.2 | 1,865.3 |
| S | 384.3 | 586.8 | 605 | 662 | 878 |
| P | 445 | 798.7 | 1,079.2 | 1,848.9 | 2,463.8 |
| H | 369 | 613.6 | 907.8 | 1,592.7 | 2,443.9 |
| V | 207.7 | 325.9 | 478 | 561.9 | 729.9 |
| W | 417.7 | 789.4 | 1,245.5 | 2,387.2 | 3,581.9 |

Drift at the exits, in pulses:

| | 4x4 | 6x6 | 8x8 | 12x12 | 16x16 |
|---|---|---|---|---|---|
| G | 0.97 | 1.17 | 1.35 | 1.57 | 1.83 |
| C | 11.09 | 130.78 | 1,745.14 | 15,000.14 | 20,510.41 |
| S | 11.09 | 130.78 | 1,745.14 | 15,000.14 | 20,510.41 |
| P | 11.09 | 130.78 | 1,745.14 | 15,000.14 | 20,510.41 |
| H | 11.09 | 130.78 | 1,745.14 | 15,000.14 | 20,510.41 |
| V | 1.44 | 2.01 | 3.48 | 4.94 | 4.33 |
| W | 1.44 | 2.01 | 3.48 | 4.94 | 4.33 |

## Departures, and what was added after the freeze

* **Resets were taken out of all the designs**, and every register starts at 0. The first run had them and stopped before it printed a line; the area of the 4x4 grid with a reset was seen on the way.
* **ABC was given a script of its own**, the same for all designs, as the usual one prints no delay. The library's cells for low-power isolation were barred.
* **S** was written with the rest but is not in the frozen table.
* **V and W were added after the first full results were seen**, because G's low drift had no rival made for it. They read the counter's bits backwards, which spreads the numbers evenly, and find the stretch each number falls in. V has the exits only; W has a line for every site too, all on one clock. The 25 lines of the first run came out the same again.

## Drift, with rivals made for it

* **For the exits alone** V drifts 1.44 to 4.94 pulses against the grid's 0.97 to 1.83, in 37 to 20 in 100 of the area. Low drift does not need the grid.
* **With a line for every site** W drifts 1.12 to 4.33 at the sites against the grid's 0.94 to 2.75. The grid takes 1.20 to 1.35 times W's area and 1.21 to 1.30 times its energy with a pulse on every clock, and its slowest path is 4.1 to 8.6 times as quick. This is the grid's best showing. It was looked for after the results, against a rival that was not given stages, so it is a question and not a finding.

## Limits

* Delay leaves out the registers' own time, which every design pays, so real clocks would differ by less than these ratios.
* No wires, no placing, no leakage, no glitches, no power inside cells. One library, one corner, one synthesis script.
* Drift is over a full period up to 8x8, and the first 2^17 pulses above; at the sites, the first 2^14 where the period is longer.
* No rival here was tuned by a chip designer. A better one would only add to the case against the grid.

Tool: [gates.py](../experiments/native/gates.py). Output: [out-gates.txt](../experiments/native/out-gates.txt). Yosys 0.72 (YoWASP); library `sky130_fd_sc_hd__tt_025C_1v80.lib` from OpenROAD-flow-scripts, SHA-256 `ec0e1067a35c8bf20b11e58d1e8ac53326067e4dac84a125cc1b917a3518d0d9`. Neither is kept in this repository.
