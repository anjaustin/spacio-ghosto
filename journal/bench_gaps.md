# The gaps before a benchmark, and the first head-to-head

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The cell file](cell_file.md) already measured bytes against a conventional reference: a cell file is 11 to 116 times the machine code of a C function that computes the same thing, and smaller than its packed table only for the eight-key query. It measured the time to verify a file. It did not measure the two side by side doing the work.

## What a legitimate benchmark needs, and what exists

| Need | State before this experiment |
|---|---|
| 1. A workload stated apart from either implementation | The reference functions of `experiments/cellfile/ref.c`, for 19 cells. |
| 2. Proof that both sides compute the same thing on every case | Checked when the files were made; not checked inside a timing run. |
| 3. Time per operation, both sides, same cases, same process, same clock | **Missing.** |
| 4. A baseline with the same guarantee, not the bare function | **Missing.** The reference has no check on itself. |
| 5. Run-to-run spread | **Missing.** One run of nine repetitions was reported. |
| 6. Fault coverage of the baseline under a stated fault model | **Missing.** |
| 7. A workload larger than eight keys | **Missing.** No cell larger exists, and none is made from a specification: the gates were found by search and the memories designed by hand. |
| 8. A second machine | **Missing.** |

This experiment closes 2, 3, 4 and 5. It does not close 6, 7 or 8.

## Method

One tool, one process, the monotonic clock, the median of nine repetitions, and the whole run three times. For each of the 19 cells, over all its declared cases:

* **Cell, answer only:** one `sg_execute_lanes` call per 128 cases with the declared taps.
* **Cell with its exhaust:** the same with a tap on every edge site on every tick, and the directions worked out.
* **Reference:** the C function, called through a pointer the compiler cannot see through.
* **Reference twice:** called twice and the two results compared, the usual way to detect a fault without a stored table.
* **Reference checked:** called once and compared with a stored table of every case.

Building the cell's program is timed apart and left out of the per-case figures. Before timing, every case of the cell is compared with the reference: answer and next state.

## Predictions

1. **Control.** Cell and reference agree on every case of all 19 cells. *Firm.*
2. **The function is faster.** The reference is at least 5 times as fast per case as the cell's answer on NEON in every cell, and at least 100 times in every gate. *Weak.*
3. **Even run twice.** The reference run twice and compared is faster per case than the cell read with its exhaust, in every cell. *Firm.*
4. **The exhaust costs a small factor.** In the three memory cells, reading the exhaust takes between 1.5 and 4 times the answer alone. *Weak.*

## Decision rules

* If 2 and 3 hold, then in software on this machine there is no speed or size benchmark this architecture wins against a C function, and a legitimate benchmark of it has to be of something else: what its artifact proves per byte at a size where a table is large, and what its exhaust detects per unit of cost. Both need need 6 and need 7.
* If 1 fails, nothing else is reported.

---

# Results

Frozen text above: SHA-256 `733ee6412cbe969efee672585a9c0279da98f32668b750a9043f8db3e245f650`, taken before the tool was built.

Run on 22 December 2026 on an Apple M4 with Apple Clang 21.0.0, `-O2`, with `open bench` in [open.c](../experiments/exhaust/open.c). Output: [out-bench.jsonl](../experiments/exhaust/out-bench.jsonl), 114 lines: 19 cells, two backends, three runs.

## An error in the instrument, caught by the control

The first trial of the tool, on the four-key query alone, reported agreement on 48 of 64 cases. The fault was in the comparison: a memory answers with a pulse on one of several taps, and the tool compared the tap bits as a number with the function's one bit. The comparison was corrected to "any tap" against the bit, as the files were checked when made, and the run below followed. No timing from the first trial is reported.

## Predictions

| | Prediction | Result |
|---|---|---|
| 1 | Control: agreement on every case | **Held.** 2,240 of 2,240 cases, on both backends, in all three runs. |
| 2 | The function at least 5 times as fast in every cell, 100 times in every gate | **Half held.** At least 14.6 times in every cell. In the gates 90.1 to 102.0 times: 10 of 16 gates are under 100. |
| 3 | The function run twice beats the cell with its exhaust | **Held.** By 22.2 to 64.7 times on NEON. |
| 4 | The exhaust costs 1.5 to 4 times the answer in the memory cells | **Held.** 2.25, 2.28, 3.62. |

By the decision rule: predictions 2 and 3 hold in the sense the rule uses. In software on this machine there is no speed or size benchmark these cells win against a C function.

## Nanoseconds per case, NEON

The median of the three runs; a range is over the cells of the row.

| Cell | Cell, answer | Cell with exhaust | Reference | Reference twice | Reference checked |
|---|---:|---:|---:|---:|---:|
| Sixteen gates, 4 cases | 93.0 to 104.8 | 105.9 to 130.8 | 1.02 to 1.06 | 1.91 to 2.05 | 1.03 to 1.32 |
| Four-key lesson, 64 cases | 15.6 | 34.9 | 0.81 | 1.58 | 1.07 |
| Four-key query, 64 cases | 15.6 | 35.6 | 0.81 | 1.57 | 1.06 |
| Eight-key query, 2,048 cases | 11.0 | 39.7 | 0.75 | 1.50 | 1.00 |

## Nanoseconds per case, scalar

| Cell | Cell, answer | Cell with exhaust | Reference | Reference twice | Reference checked |
|---|---:|---:|---:|---:|---:|
| Sixteen gates, 4 cases | 460.0 to 536.3 | 490.5 to 527.0 | 1.05 to 1.10 | 2.04 to 2.16 | 1.05 to 1.36 |
| Four-key lesson, 64 cases | 324.4 | 446.0 | 0.82 | 1.60 | 1.08 |
| Four-key query, 64 cases | 321.0 | 445.4 | 0.83 | 1.60 | 1.09 |
| Eight-key query, 2,048 cases | 413.7 | 705.6 | 0.76 | 1.51 | 1.01 |

## Ratios, NEON

| | Gates | Four-key lesson | Four-key query | Eight-key query |
|---|---:|---:|---:|---:|
| Cell answer over reference | 90.1 to 102.0 | 19.2 | 19.3 | 14.6 |
| Cell with exhaust over reference twice | 52.8 to 64.7 | 22.2 | 22.7 | 26.4 |
| Exhaust over answer | 1.1 to 1.3 | 2.25 | 2.28 | 3.62 |

On scalar the cell's answer is 387.7 to 545.7 times the reference.

Building a program takes 3.2 to 5.9 µs and is not in the figures above. A gate's four cases are one call, so its per-case figure is a quarter of the cost of a call; the eight-key query fills sixteen calls of 128 lanes.

## Spread

Across the three runs, the largest difference between the highest and lowest of any one figure is 20.4% of its median on NEON and 38.8% on scalar.

## The needs, after this experiment

| Need | State |
|---|---|
| 1. A workload stated apart from either implementation | Exists, for 19 cells. |
| 2. Both sides compute the same thing | **Closed.** Checked in the timing tool before every timing. |
| 3. Time per operation, side by side | **Closed.** |
| 4. A baseline with the same guarantee | **Closed for detection by repetition and by a stored table.** Not for a stated fault model: see 6. |
| 5. Run-to-run spread | **Closed** for this machine. |
| 6. Fault coverage of the baseline | **Open.** The cell's coverage is counted for one-element changes; the function has no such count. It needs a fault model that applies to both, and none has been chosen. |
| 7. A workload larger than eight keys | **Open, and the one that decides.** It is not a matter of tooling: no cell larger exists, the nest stopped at two address bits, and nothing makes a cell from a specification. |
| 8. A second machine | **Open.** |

## Limits

* The reference is a bare function on a word. A cell does more than the function is asked to: it carries its state in switches and leaves an exhaust. The "twice" and "checked" baselines are the nearest conventional equivalents and are not the same guarantee.
* The cell runs in a software model of the rule. No figure here is of the rule in hardware.
* One machine, one compiler, one optimisation level.
