# Does the exhaust validate a cell?

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The exhaust experiment](exhaust.md) compared the cases of correct cells with each other: the exhaust determines the answer in all nineteen cells, and separates every case of the lesson and of the two-input gates. It was then called a fingerprinted contract validation mechanism. Fingerprint and contract are measured. Validation is not: no faulty cell has been run and its exhaust looked at.

## Question

When a cell is changed, does its exhaust change? In particular: is there a changed cell whose answers or final switches are wrong while its exhaust is the same on every case, and is there one whose answers and final switches are all right while its exhaust differs?

## Design

**Variants.** For each of the nineteen files of [the cell file experiment](cell_file.md), every single-bit flip of the structure that still reads, builds and runs without error on every declared case. That experiment counted 11,621 of them at its third level; the same number here is a control.

**Observers.** For each case of a variant, against the same case of the original: the **answer** (tap bits), the **final switches**, and the **exhaust** (the set of exits: tick, site, direction). An observer **catches** a variant if it differs on at least one case. The **outcome** is the answer and the final switches together, which is what the cell file's digest covers.

**Sections.** Results are split by where the flipped bit is: the tick count, grid sizes, fixed pulses, conditional pulses, links, taps and starting states. A flip in a tap moves the observer and leaves the cell alone. A flip in a starting state changes a declared case and leaves the cell alone. The other sections are **faults of the cell**.

A variant with a different number of cases from the original is counted apart.

**Witnesses.** The native runtime on NEON and on scalar. A recount in `learn.simulate` of every listed variant of the eighteen smaller files and of every 37th listed variant of the eight-key query, with its own reader, geometry and exhaust.

## Predictions

1. **Control: taps.** No variant in the taps section is caught by the exhaust. *Firm.*
2. **Control: ticks.** No variant in the tick count is caught by the exhaust. *Firm.*
3. **No wrong cell with a right exhaust.** Among faults of the cell, at least 99% of the variants whose outcome changed are caught by the exhaust. *Weak.*
4. **The exhaust sees more than the outcome.** Among faults of the cell outside the tick count whose outcome did not change, more than half are caught by the exhaust. *Weak.*
5. **States.** Every variant in the starting states of the four-key lesson is caught by the exhaust. Fewer than all are caught in the two queries. *Weak.*
6. **Ranking.** Over all variants, the exhaust catches more than the answer does and more than the final switches do. *Weak.*

## Decision rules

* The exhaust **validates the cell**, in the sense tested, if no fault of the cell changes the outcome and leaves the exhaust the same on every case. If some do, it validates in part, and their number is the gap.
* The exhaust is **stronger than the outcome** if it catches at least one fault of the cell that the outcome does not.
* If prediction 1 or 2 fails, or the number of variants is not 11,621, the instrument is wrong.

---

SHA-256 of everything above this line, taken before the first run: `6cc12804343ced030f97dad9067133cf7450ecdee80777316546f56ddfa253bf`.

# Results

22 December 2026. Apple M4. The first run is the one reported. The sweep is the `faults` mode of [the cell tool](../experiments/cellfile/cell.c); the recount is [faults.py](../experiments/exhaust/faults.py). Outputs are in `experiments/exhaust/`.

**Controls and witnesses.** The sweep found 11,621 variants, the number counted before. Every variant that ran in a batch also ran one case at a time. The lines from NEON and from scalar are byte-identical. The Python recount classified 1,970 of 1,970 listed variants the same way: every listed variant of the eighteen smaller files and every 37th of the eight-key query.

## By section

Each variant is caught, or not, by the outcome (the answer or the final switches) and by the exhaust.

| Section | Variants | Outcome and exhaust | Outcome only | Exhaust only | Neither |
|---|---:|---:|---:|---:|---:|
| Grid sizes | 48 | 42 | 0 | 0 | 6 |
| Fixed pulses | 167 | 92 | 0 | 75 | 0 |
| Conditional pulses | 161 | 144 | 0 | 17 | 0 |
| Links | 1,144 | 1,041 | 0 | 98 | 5 |
| **Faults of the cell** | **1,520** | **1,319** | **0** | **190** | **11** |
| Tick count | 178 | 0 | 0 | 0 | 178 |
| Taps | 104 | 0 | 90 | 0 | 14 |
| Starting states | 9,778 | 9,760 | 18 | 0 | 0 |

A further 41 variants, all flips of the count of input bits, have a different number of cases and were not compared.

Over all 11,580 compared variants, the answer catches 8,007, the final switches 11,058 and the exhaust 11,269.

* **No fault of the cell changed the outcome and kept the exhaust.** All 1,319 faults that change an answer or a final switch also change the exhaust.
* **190 faults of the cell change the exhaust and nothing else.** The cell still gives every right answer and ends in every right state, and the exhaust shows it is not the same cell. These are 190 of the 215 variants outside the tick count that the cell file's outcome digest accepted.
* **11 faults of the cell are seen by neither.** Six are grid sizes of the two constant-0 cells, which have no pulses at all. Five are links of the four-key lesson.
* **Starting states.** Every flipped starting bit of the lesson (256 of 256) and of the eight-key query (9,216 of 9,216) changes the exhaust. In the four-key query, 272 of 288 do. The 18 the exhaust misses are those 16 and one each in the constant-0 cells.

## Predictions against results

1. **Control, taps: held.** 0 of 104 caught by the exhaust.
2. **Control, ticks: held.** 0 of 178.
3. **No wrong cell with a right exhaust: held, without exception.** 1,319 of 1,319, against the 99% predicted.
4. **The exhaust sees more than the outcome: held.** Of the 201 faults of the cell outside the tick count that leave the outcome unchanged, 190 are caught by the exhaust.
5. **States: half held.** The lesson, all 256. The four-key query, fewer than all. The eight-key query, all 9,216, where fewer were predicted.
6. **Ranking: held.** The exhaust catches 11,269, the final switches 11,058 and the answer 8,007.

## Reading

By the decision rules:

* **The exhaust validates the cell, in the sense tested.** No single-bit fault of a cell's grids, pulses or links changed what the cell does while leaving the exhaust the same on every case.
* **The exhaust is stronger than the outcome.** It catches 190 faults that the answer and the final switches both miss.
* **It does not replace the outcome.** It cannot see a moved tap, and it misses 18 changed starting states that the final switches catch. The two together miss 203 variants: 178 changes of the tick count that change nothing a cell does, 14 moved taps that read the same, 6 grid sizes of cells with no pulses and 5 links of the lesson.

So "validation" is earned, for single-bit faults of these nineteen cells, with two measured edges: the exhaust validates the cell and not the observer, and a cell with no pulses has no exhaust to check.

## Limits

* Faults were single bits of the file. A fault built to keep the exhaust was not searched for.
* The exhaust compared includes the tick of every exit. A coarser exhaust, such as counts or sites without ticks, was not tested.
* Nothing in the runtime records or checks the exhaust yet. The cell file's digest covers status, taps and final switches. Putting the exhaust into that digest is the step that would make this a mechanism, and it was not built here.
* The five lesson links seen by neither observer were not examined.
