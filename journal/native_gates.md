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
