# Stacking in one dimension: two cells side by side in one grid

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

In [scaling](scaling.md), every cell is its own grid, and cells meet only through links. A pulse that leaves a cell's open edge is gone. This note asks what happens when two cells share one grid, so that the edge between them is not open: a pulse that leaves the first cell enters the second.

## Question

Do the existing interfaces, the gate frame as a query and the lesson pair of [scaling](scaling.md), still work unchanged when two layout-2 cells are tiled in a line in one grid?

## Design

Two layout-2 cells (`240 3 1`), cell 0 and cell 1, in one grid, in two tilings:

* **East line:** a grid 6 wide and 3 high. Cell 0 is columns 0 to 2 and cell 1 is columns 3 to 5. A pulse leaving cell 0 eastward enters cell 1's west column.
* **North line:** a grid 3 wide and 6 high. Cell 0 is rows 0 to 2 and cell 1 is rows 3 to 5. A pulse leaving cell 0 northward enters cell 1's bottom row.
* **Control:** two separate 3×3 grids, as in every earlier experiment.

Pulses move only north and east, so cell 0 is upstream of cell 1 in both tilings.

**Test A: the upstream cell works, the downstream cell stands by.** Four frames run in cell 0, each at the sites and ticks of [the scaling programs](../experiments/routing/out-scale.txt), driven by the host as in the host-picked frames there:

* the query for input 0 and for input 1: the gate's five pulses and the key pulse at site 1 (tick 4 for 0, tick 0 for 1);
* the lesson for key 0 and for key 1: the pair's shared pulses, K0 or K1, and its two lesson links.

Each runs from all 16 states (4 of cell 0 × 4 of cell 1): 64 cases per tiling. Programs are 24 ticks long, so that pulses crossing into cell 1 have time to leave. Measured per case:

* whether cell 0 ends in its contract's state, and for a query, whether site 8 of cell 0 on tick 6 equals the word asked for;
* whether cell 1 ends as it started;
* how many pulses enter cell 1 (visits to its sites on the shared edge), and the last tick with any activity.

**Test B: the downstream cell works.** The same four frames are built in cell 1. In a shared grid, cell 1's sites on the shared edge are no longer boundary sites, and both builders (`sg_drive` and `sg_wire` in `libsg`, `Program.check` in `learn.py`) refuse a pulse that does not enter at the boundary. Measured: how many of each frame's pulses and link destinations are refused.

**Witnesses.** Every case runs in `learn.simulate` and in `libsg` on scalar, NEON and OpenCL. The final fields of all four must agree.

## Predictions

1. **The upstream cell is exact.** In both tilings, cell 0 ends in its contract's state in 64 of 64 cases, and its queries answer correctly in 32 of 32. Reason: nothing flows back against the grid, so cell 0 cannot tell whether its edge is open.
2. **Control:** with separate grids, cell 1 ends as it started in 64 of 64.
3. **The downstream cell is disturbed.** In each tiling, cell 1 ends changed in at least one case. A weak expectation is that it is changed in most. No prediction of the count.
4. **No frame builds downstream.** In the east line the builders refuse pulses at cell 1's sites 3 and 6, and in the north line at its sites 1 and 2. Each of the four frames has a pulse or a link destination at one of those in both tilings, so none of the four builds in either.
5. **The witnesses agree** on the final field in every case: `learn.simulate`, scalar, NEON and OpenCL.
6. Every case drains within 24 ticks. A weak expectation is that the last activity is on tick 19 or earlier.

## Decision rules

* **The interfaces survive a shared line unchanged** only if cell 1 ends as it started in every case of test A and all four frames build in test B.
* **Otherwise they need frames made for a shared grid.** Then report how often the bystander is disturbed and by how many crossings. The next step is a search: upstream frames whose crossings leave the neighbour as it was, and downstream frames that enter only at the boundary sites it keeps.
* If prediction 1 fails, stop: the argument that nothing flows back would be wrong, and everything built on it would need another look.

## Not tested here

Frames searched for a shared grid, crossings used as signals between cells, the composed four-key programs, lines of more than two cells, and tilings in two and three dimensions.

## Results

Run on 22 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code and output are in [experiments/stacking](../experiments/stacking). The section above is byte for byte the file whose SHA-256 was `298317cd2ed41e9573a271926d15bce3647afae650bcf1efe3a8520d4d5f4132` before any run.

| | East line | North line | Control |
|---|---|---|---|
| Cell 0 ends in its contract's state | 64 of 64 | 64 of 64 | 64 of 64 |
| Cell 0's queries answer correctly | 32 of 32 | 32 of 32 | 32 of 32 |
| Cell 1 ends as it started | 0 of 64 | 0 of 64 | 64 of 64 |
| Pulses crossing into cell 1, per case | 3 | 3 | 0 |
| Visits to cell 1's sites on the shared edge, per case | 5 in 60 cases, 4 in 4 | 4 in 32 cases, 3 in 32 | 0 |
| Last tick with activity | 12 | 14 | 9 |
| Frames that build in cell 1 | 0 of 4 | 0 of 4 | not run |

1. **The upstream cell is exact:** 64 of 64 and 32 of 32 in both tilings. **Held.**
2. **Control:** cell 1 ends as it started in 64 of 64. **Held.**
3. **The downstream cell is disturbed** in every case, 64 of 64 in both tilings, by 3 crossing pulses each. **Held,** and the weak expectation with it.
4. **No frame builds downstream.** Each query has 2 of its 6 pulses refused, and each lesson 3 of its 8 pulses and link destinations, in both tilings. **Held.**
5. **The witnesses agree.** The output of `learn.simulate` and of `libsg` on scalar, NEON and OpenCL (Apple M4) is the same file, byte for byte: 192 cases of test A and 8 lines of test B. **Held.** [Output](../experiments/stacking/out-line.txt)
6. **Every case drains** within 24 ticks, and the last activity is on tick 14. **Held.**

**Decision: the interfaces do not survive a shared line unchanged. They need frames made for a shared grid.**

### What this means

* **Upstream, a shared edge costs nothing.** Cell 0 behaves exactly as it does alone, in every case. This is the no-return argument of [the combined grid](combined_grid.md), now measured across a cell boundary.
* **Downstream, it costs everything as built.** Every operation of cell 0 sends 3 pulses into its neighbour and changes it every time. The frames drain through the edges, and in a line one of those edges is the neighbour.
* **The downstream cell also loses its entrances.** Three of its five boundary sites become interior, and every existing frame uses at least two of them.
* **What is not shown.** These frames were found for a cell that stands alone. Nothing here says a shared line cannot work, only that it needs its own frames. The crossings are also not noise: 3 pulses cross in every case, and whether they can carry a signal to the neighbour, as a link does, was not tested.

### Correction after a red-team pass

The first version of these results said that 3 to 5 pulses enter cell 1. That number was the frozen measure, visits to cell 1's sites on the shared edge, and it counts a pulse again when it moves along the edge inside cell 1. The runners now also count crossings directly: a pulse on cell 0's last row or column that leaves toward cell 1. **Exactly 3 pulses cross in all 128 shared-grid cases.** The table and text above are corrected, the visits are kept as their own row, and every other column of the output is unchanged. The frozen section of [the lane note](medium_lane.md) repeats the old "3 to 5" and is left as written.

### Reproduce

After the [scaling](scaling.md) reproduce steps:

```sh
mkdir -p build/stacking
python3 -B -S experiments/stacking/line.py experiments/routing/out-scale.txt > build/stacking/py.txt
cc -std=c11 -O2 -Iinclude -o build/stacking/line experiments/stacking/line.c build/libsg.a -ldl -lpthread
for b in scalar neon opencl; do build/stacking/line experiments/routing/out-scale.txt $b | cmp - build/stacking/py.txt; done
```
