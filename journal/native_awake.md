# Waking only the cells that have a pulse

**Design, predictions and decision rules, written 26 December 2026 before the gated designs were written or anything in the test was run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The grid as a circuit](native_gates.md) lost to a counter, and most of its energy was the clock: at 16x16, 68 in 100 with a pulse on every clock and 97 in 100 with one in 16. Few cells have a pulse at any time. This stops the clock where there is none, for the grid and for its rivals alike.

Declared: the earlier journal already gives the energy with a perfect clock that reaches only registers that change, and there the grid is above H at every size. The library's smallest gate for a clock, `dlclkp_1`, loads the clock with 4.15 fF; the two registers of a cell load it with 3.59.

## The designs

The job, sizes, library, script and measure are those of native_gates.md. Gates for the clock are `sky130_fd_sc_hd__dlclkp_1`, put in by hand.

* **By stage**, for G and H. All that a pulse can reach on its turn k is stage k. A line of bits, always clocked, says which stages may have a pulse; a stage gets the clock when one comes in or is there. One gate for 1, 2 or 4 stages: the least energy of the three counts, for each design apart.
* **By tile**, for G. Tiles of 4 by 4, or what is left of one at an edge, woken by a pulse in the tile or about to come in. No line of bits: this uses only what a tile and its neighbours know.
* **By cell**, for G. A gate for each cell.
* **V and W.** One gate for the counter, on when a pulse comes in; one for the rest, on then and a clock later.

Registers at the exits go with the last stage in the first, and stay on the plain clock by tile and by cell.

## What is measured

Every gated netlist against the plain one of the same design, all outputs on every clock, 2,000 clocks with pulses at 7 in 10 and 2,000 at 1 in 20. Area and delay. Energy a pulse with a pulse on every clock, one in 16 and one in 256: data nets, the clock's own pins on every clock, and the pins behind a gate when it is open. What the gate uses inside is left out, which flatters gating.

## Predictions

1. Every gated netlist gives the outputs of the plain one. *Firm.*
2. G by cell uses more than G with the plain clock, at every size and rate. *Firm.*
3. G by stage at 16x16 uses under a third of the plain G at one in 16. *Weak.*
4. G by tile uses less than the plain G at 16x16 at one in 16. *Weak.*
5. The best G uses more than H by stage at every size and rate. *Weak.*
6. V uses the least of all at every size and rate. *Weak.*

## Decision rules

* The grid has an advantage in energy if at any size and rate its best gated form uses less than the best gated rival with the same outputs, H or W.
* If not, the first line of the results says so, and energy is struck off for this machine as a clocked circuit. A circuit with no clock is not tested here.

## Results

*Run 26 December 2026. The text above is as committed in `fc7b987`: SHA-256 `3883ef23d995ad15c5e5d13ccf3f8ed1a7eda39c11e38a71f104be8f78a67724` over its first 2,970 bytes.*

**The grid has no advantage in energy at any size or rate, and energy is struck off for this machine as a clocked circuit.** Waking only what has a pulse saves it a great deal, and saves its rivals as much or more. Its best form uses 1.41 to 6.06 times the energy of the best rival with the same outputs:

| Pulses | 4x4 | 6x6 | 8x8 | 12x12 | 16x16 |
|---|---|---|---|---|---|
| Every clock | 1.41 | 1.57 | 1.66 | 1.82 | 1.91 |
| One in 16 | 2.30 | 2.42 | 2.29 | 2.15 | 2.03 |
| One in 256 | 1.89 | 3.25 | 3.92 | 5.25 | 6.06 |

| | Prediction | Result |
|---|---|---|
| 1 | Gated netlists give the plain outputs | **Held.** 50 of 50. |
| 2 | G by cell uses more than plain G everywhere | **Held.** 1.13 to 1.48 times. |
| 3 | G by stage under a third at 16x16, one in 16 | **Failed.** 35 in 100. |
| 4 | G by tile under plain G there | **Held.** 30 in 100. |
| 5 | Best G above H by stage everywhere | **Failed in 1 of 15.** At 4x4, one in 256, G by tile uses 0.85 times as much. In the other 14, 1.01 to 1.71 times. H was not given tiles. W uses about half of either there. |
| 6 | V the least of all everywhere | **Held.** |

At 16x16, energy in pJ a pulse:

| | Area, square microns | Slowest path, ps | Every clock | One in 16 | One in 256 |
|---|---|---|---|---|---|
| G plain clock | 16,413 | 119 | 4.67 | 52.2 | 811.1 |
| G by stage | 17,880 | 251 | 5.29 | 18.5 | 166.4 |
| G by 2 stages | 17,780 | 133 | 5.09 | 18.5 | 114.8 |
| G by 4 stages | 17,562 | 133 | 5.00 | 22.9 | 93.4 |
| G by tile | 18,147 | 384 | 4.74 | 15.4 | 111.8 |
| G by cell | 23,287 | 251 | 6.46 | 61.1 | 932.2 |
| H plain clock | 9,976 | 389 | 2.44 | 31.7 | 496.2 |
| H by stage | 11,328 | 391 | 3.05 | 15.1 | 163.0 |
| H by 2 stages | 11,064 | 401 | 2.84 | 13.8 | 110.1 |
| H by 4 stages | 10,870 | 365 | 2.73 | 15.8 | 86.3 |
| W plain clock | 13,686 | 1017 | 3.58 | 32.5 | 471.9 |
| W gated | 13,776 | 983 | 3.66 | 7.59 | 15.4 |
| V plain clock | 3,343 | 877 | 0.73 | 6.09 | 88.4 |
| V gated | 3,543 | 867 | 0.71 | 1.61 | 9.46 |

## What it says

* **Waking single cells costs more than it saves**, with this library: the gate loads the clock more than the two registers behind it.
* **Waking tiles saves 70 in 100 at one in 16**, with no more than a tile and its neighbours know. With a pulse on every clock no way of gating saves the grid anything.
* **W saves more because it does a pulse's work on one clock.** It is awake for two clocks a pulse. In the grid a pulse is under way for up to 31 clocks at 16x16, and something is awake all that time.

## Limits

* Those of [native_gates.md](native_gates.md), and what a clock gate uses inside is left out, which flatters every gated design.
* The clock's own wiring and buffers are left out. In a real circuit they would favour stopping the clock nearer its source.
* Other shapes of tile, gates in two levels, and circuits with no clock were not tried.

Tool: [awake.py](../experiments/native/awake.py), with [gates.py](../experiments/native/gates.py). Output: [out-awake.txt](../experiments/native/out-awake.txt).
