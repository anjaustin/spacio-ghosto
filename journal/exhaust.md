# Exhaust as a witness, and as a link in a chain

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

Every pulse ends by leaving a grid through its north or east edge. A pulse goes north on 0 and east on 1, so an exit shows the bit of the last switch it touched. In [the lane experiment](medium_lane.md) one crossing between two flush cells equalled the first cell's stored word. The question asked in conversation was whether this exhaust could be a proof in a chain. That is two claims, and neither has been counted.

## Definitions

An **exit** is a tick, a site and a direction: the site is active on that tick, and its switch points off the edge of its grid. The **exhaust** of a run is the set of its exits.

## Part 1: does the exhaust of a cell tell its cases apart?

**Cells.** The nineteen files of [the cell file experiment](cell_file.md): sixteen gates (4 cases each), the four-key lesson and query (64 cases each) and the eight-key query (2,048 cases).

**Counts, per cell.**

* **Separation:** the number of distinct exhausts over all cases.
* **Input given the start:** for how many starting states every input value has its own exhaust.
* **Start given the input:** for each input value, the number of distinct exhausts over the starting states.
* **Answer:** whether cases with the same exhaust always have the same tap bits.
* **Final state:** whether cases with the same exhaust always end in the same switches.

## Part 2: does a change upstream reach the end of a chain that is fed by exhaust alone?

**Chain.** N layout-2 cells of 3 by 3 stacked northward in one grid of 3 by 3N, for N = 2, 3 and 4. A pulse that leaves the top row of one cell northward enters the bottom row of the next. Only cell 0 is driven: the gate frame, pulses at (tick, site) (1,3), (2,0), (6,0), (7,2), (9,6), and one key pulse at site 1, on tick 0 for key 1 or tick 4 for key 0. Every other cell receives exhaust and nothing else. 40 ticks.

**Starts.** Cell 0 takes each of its 512 states. The cells downstream are set two ways: every one at the layout-2 base, bits 240; and one random draw from a fixed generator.

**Observed.** The **crossing** into cell 1: the ticks and columns of the pulses that enter it. The **downstream observable**: the final switches of cells 1 to N-1 and all their exits. The **last-cell observable**: the final switches of cell N-1 and its exits.

**Counts**, for each N, key and downstream setting: the distinct crossings, downstream observables and last-cell observables over the 512 states; and, of the 2,304 pairs of states of cell 0 that differ in one switch, how many differ in the crossing, in the downstream observable and in the last-cell observable.

**Witnesses.** The native runtime through `sg_execute`, and a recount in `learn.simulate` with its own geometry.

## Predictions

1. **Gates.** The four gates that depend on both inputs (AND, OR, a AND NOT b, b AND NOT a) have 4 distinct exhausts in 4 cases. The gates that ignore an input do not separate all four cases. *Firm.*
2. **Queries.** Neither query separates all its cases: the four-key query has at most 16 distinct exhausts in 64 cases. In both queries the exhaust determines the answer. *Weak.*
3. **Lesson.** The four-key lesson does not separate all 64 cases, and its exhaust does not determine the final state. *Weak.*
4. **Crossings are few.** For each key, the 512 states of cell 0 give at most 32 distinct crossings. *Weak.*
5. **Most single changes are lost.** Fewer than half of the 2,304 one-switch pairs differ in the last-cell observable, for every N, key and setting. *Weak.*
6. **Control.** The distinct last-cell observables never exceed the distinct crossings, and a pair with the same crossing never differs downstream. If either fails, the instrument is wrong. *Firm.*
7. **Length.** The number of pairs that differ in the last-cell observable does not grow from N = 2 to N = 4. *Weak.*

## Decision rules

* The exhaust of a cell is a **complete witness** if it separates every declared case, and a **witness of the answer** if it determines the tap bits.
* The exhaust is a **proof in a chain**, in the strong sense, only if every one-switch change upstream changes the last-cell observable. Otherwise it is a partial link, and the fraction that reaches the end is its strength.

---

SHA-256 of everything above this line, taken before the first run: `45f1063c76a022957e48cb832bc83692061d808ab15b28737f6dea478c306bf8`.

# Results

22 December 2026. Apple M4. The first run is the one reported. Part 1 is the `exits` mode of [the cell tool](../experiments/cellfile/cell.c) and [its recount](../experiments/exhaust/exits.py) in `learn.simulate`; Part 2 is [chain.c](../experiments/exhaust/chain.c) and [its recount](../experiments/exhaust/chain.py). Outputs are in `experiments/exhaust/`.

**Witnesses.** The nineteen lines of Part 1 are byte-identical between the native runtime and the Python recount. The twelve lines of Part 2 are byte-identical between NEON, scalar and the Python recount. No run failed.

## Part 1: the exhaust of a cell

| Cell | Cases | Distinct exhausts | Starts whose inputs all differ | Distinct over starts, per input | Exhausts with mixed answers | Exhausts with mixed final states | Exits per case |
|---|---:|---:|---:|---:|---:|---:|---:|
| AND, OR, a AND NOT b, b AND NOT a | 4 | 4 | 1 of 1 | 1 | 0 | 0 | 0 to 6 |
| NOT a, NOT b (either build), a, b | 4 | 2 | 0 of 1 | 1 | 0 | 0 | 0 to 6 |
| 0, 1 | 4 | 1 | 0 of 1 | 1 | 0 | 0 | 0 or 2 |
| Four-key lesson | 64 | 64 | 16 of 16 | 16 | 0 | 0 | 24 |
| Four-key query | 64 | 44 | 16 of 16 | 4 to 16 | 0 | 12 | 24 |
| Eight-key query | 2,048 | 1,344 | 256 of 256 | 64 to 256 | 0 | 320 | 42 |

* The four-key lesson's exhaust separates all 64 cases. For each key, the 16 starting states give 16 different exhausts: the exhaust of a lesson reads out the whole memory, not only the bit it writes.
* In both queries the exhaust determines the answer: no exhaust is shared by cases with different tap bits. It does not determine the state. In the four-key query, 12 exhausts are shared by cases that end in different switches; in the eight-key query, 320.
* In every memory cell the exhaust tells the keys apart from any one starting state.
* No exhaust in any cell is shared by cases with different answers.

## Part 2: a chain fed by exhaust

Each row is one chain length, downstream setting and key, over the 512 states of cell 0 and the 2,304 one-switch pairs.

| N | Downstream | Key | Distinct crossings | Distinct downstream | Distinct at last cell | Pairs differing: crossing | downstream | last cell |
|---:|---|---:|---:|---:|---:|---:|---:|---:|
| 2 | base | 0 | 64 | 34 | 34 | 1,657 | 1,504 | 1,504 |
| 2 | base | 1 | 64 | 29 | 29 | 1,719 | 1,509 | 1,509 |
| 2 | random | 0 | 64 | 34 | 34 | 1,657 | 1,528 | 1,528 |
| 2 | random | 1 | 64 | 35 | 35 | 1,719 | 1,557 | 1,557 |
| 3 | base | 0 | 64 | 34 | 5 | 1,657 | 1,504 | 786 |
| 3 | base | 1 | 64 | 29 | 4 | 1,719 | 1,509 | 752 |
| 3 | random | 0 | 64 | 30 | 1 | 1,657 | 1,486 | 0 |
| 3 | random | 1 | 64 | 30 | 1 | 1,719 | 1,489 | 0 |
| 4 | base | 0 | 64 | 34 | 1 | 1,657 | 1,504 | 0 |
| 4 | base | 1 | 64 | 29 | 1 | 1,719 | 1,509 | 0 |
| 4 | random | 0 | 64 | 20 | 1 | 1,657 | 1,415 | 0 |
| 4 | random | 1 | 64 | 20 | 1 | 1,719 | 1,408 | 0 |

No pair with the same crossing differed downstream, in any row.

With two cells, 65% to 68% of one-switch changes in cell 0 change what the second cell does. With three, 33% to 34% reach the third cell from the base setting and none from the random draw. With four, nothing reaches the fourth cell: it does the same thing for all 512 states.

## Predictions against results

1. **Gates: held.** The four two-input gates separate all four cases; every other gate has 1 or 2 exhausts.
2. **Queries: half held.** Neither separates all its cases and the exhaust determines the answer in both. The four-key query has 44 distinct exhausts, not at most 16.
3. **Lesson: failed.** It separates all 64 cases, so its exhaust also determines the final state.
4. **Crossings are few: failed.** 64 distinct crossings for each key, not at most 32.
5. **Most single changes are lost: failed for N = 2, held for N = 3 and 4.** With two cells about two thirds of the changes reach the end.
6. **Control: held.** The distinct last-cell observables never exceed the 64 crossings, and no pair with one crossing differed downstream.
7. **Length: held.** 1,504 to 1,557 pairs at N = 2, at most 786 at N = 3, none at N = 4.

## Reading

By the decision rules:

* **The exhaust of a cell is a complete witness for five kinds of cell:** the four two-input gates and the four-key lesson. For the lesson that is stronger than expected: its exhaust alone identifies the key and the entire prior state.
* **It is a witness of the answer for both queries**, and for every gate, and not a witness of the state.
* **It is not a proof in a chain in the strong sense.** No chain carried every one-switch change to its end. Fed by raw exhaust alone, the link is partial at two cells and gone by four.

## Post hoc

Not predicted. [A count](../experiments/exhaust/reach.py) of the pulses crossing each boundary of the four-cell chain, over all 512 states, both keys and both settings: 6 pulses are injected into cell 0; exactly 3 enter cell 1, exactly 1 enters cell 2 and none enters cell 3. 6 leave eastward. The numbers are the same in every one of the 2,048 runs. So the chain ends because the pulses run out, and how many pulses cross did not depend on any switch in these runs. Why the count is fixed was not examined.

## Limits

* One chain: layout-2 cells stacked northward, the gate frame and a key on cell 0. An eastward chain, other frames and other cells were not run.
* The chain used exhaust alone. A chain in which each cell is also driven, or in which links carry a cell's exits to the next cell's ports, is a different design and was not tested.
* One random downstream draw per length.
* Changes upstream were single switches of cell 0.
