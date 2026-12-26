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
