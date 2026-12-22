# The bounds of exhaust as a validator

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The fault sweep](exhaust_faults.md) found that no single-bit fault of a cell changed its outcome and kept its exhaust. Its limits were: single bits only, the finest exhaust only, eleven faults seen by nothing and not examined, and no cost. This experiment pushes on each.

## Part 1, the lower bound: how little exhaust is enough?

Five **grains** of the exhaust of one case, from finest to coarsest:

* **full:** the set of exits (tick, site, direction);
* **timeless:** the number of exits at each site in each direction;
* **placeless:** the number of exits on each tick in each direction;
* **two counts:** the number of northward exits and of eastward exits;
* **one count:** the number of exits.

Full refines timeless and placeless; each of those refines two counts; two counts refines one count.

**Counts.** For each grain: the distinct values over the declared cases of each of the nineteen cells; and over the 1,520 single-bit faults of the cell (grids, fixed pulses, conditional pulses, links), how many are caught, and how many of the 1,319 that change the outcome are missed.

## Part 2, the upper bound: two faults at once

Every pair of bits in the cell sections (grids, fixed pulses, conditional pulses, links) of each of the nineteen files, flipped together. Of those that read, build and run without error on every declared case and keep the number of cases: caught by outcome and full exhaust, by outcome only, by exhaust only, by neither. A variant is counted as caught by both as soon as one case differs in the exhaust and one in the outcome.

**Witnesses.** NEON for all nineteen files; scalar for the eighteen smaller ones. Every pair counted as outcome only is recounted in `learn.simulate` if there are at most 2,000, else every kth to give about 2,000; and every 997th listed pair of the rest, for the eighteen smaller files.

## Part 3: the eleven faults seen by nothing

For each of the five links of the four-key lesson and the six grid bits of the constant-0 cells: which field the bit is in, and whether the changed element ever acts in a declared case (for a link: whether its source site is active on its tick in any case, before and after the flip).

## Part 4: cost

The time to compute the full exhaust of every case of a file, one `sg_execute` with a trace per case, against the time of the existing verification (the lanes kernel), for the four-key lesson, the four-key query and the eight-key query on NEON. Median of 9 timings of a loop.

## Predictions

1. **Control: order.** No grain catches a fault that a finer grain misses, and the full grain misses 0 of the 1,319. *Firm.*
2. **Timeless.** The timeless grain misses at least one and at most 10% of the 1,319. *Weak.*
3. **Placeless.** The placeless grain misses at least one and at most 5% of the 1,319. *Weak.*
4. **Counts are not enough.** The one-count grain misses more than 75% of the 1,319. *Weak.*
5. **Separation.** The timeless grain still separates all 64 cases of the four-key lesson. The two-counts grain separates fewer than 16. *Weak.*
6. **Two faults break it.** At least one pair changes the outcome and keeps the full exhaust on every case; such pairs are fewer than 1% of the pairs that change the outcome. *Weak.*
7. **Where.** If such pairs exist, none is in a gate; all are in the lesson or the queries. *Weak.*
8. **The eleven.** Each of the five lesson links has a source that is active in no declared case, before or after the flip. *Weak.*
9. **Cost.** Computing the exhaust of the eight-key query takes more than 50 times its existing verification. *Weak.*

## Decision rules

* The **lower bound** is the coarsest grain that misses none of the 1,319. If only the full grain qualifies, timing and place are both needed.
* The **upper bound**: if no pair changes the outcome and keeps the exhaust, validation holds to two faults in these cells. If some do, validation by exhaust alone is bounded at one fault, and the count is the gap; whether outcome and exhaust together still catch them is then the question that matters.
* If prediction 1 fails, or the single-bit counts differ from 1,520 and 1,319, the instrument is wrong.

---

SHA-256 of everything above this line, taken before the first run: `229271c2285ae07f9fad1cc057a3105152a67c316754ab1fef6dd1f60a5bd7b1`.

# Results

22 December 2026. Apple M4. Parts 1, 2 and 4 are the `grains`, `pairs` and `time-exits` modes of [the cell tool](../experiments/cellfile/cell.c). The recounts are [bounds.py](../experiments/exhaust/bounds.py). Outputs are in `experiments/exhaust/`.

**A correction to the instrument, after the first run of Part 1.** The first run broke the control of prediction 1: in the two constant-0 cells, the timeless grain caught 3 grid faults that the full grain did not. The cause was the instrument. It hashed a table with one row per site, so an empty exhaust hashed differently in a grid of a different size. The table now lists only the places and ticks that have exits. Six numbers in two lines changed and nothing else; the first output is kept as `out-grains-first-run.txt`. The numbers below are from the corrected run. The pair sweep does not use the grains and ran once.

**Controls and witnesses.** The single-bit counts are 1,520 faults of the cell and 1,319 that change the outcome, as before. No grain caught a fault that a finer grain missed. The distinct values of every grain in every cell are identical between the native tool and the Python recount. The pair counts are identical between NEON and scalar on the eighteen smaller files. The Python recount classified 113 of 113 pairs the same way: all 3 counted as outcome only, and every 997th of the rest in the eighteen smaller files.

## Part 1, the lower bound

Over the 1,520 single-bit faults of the cell, 1,319 of which change the outcome:

| Grain | Faults caught | Outcome changed and missed |
|---|---:|---:|
| Full: tick, site, direction | 1,509 | 0 |
| Placeless: exits per tick and direction | 1,507 | 2 |
| Timeless: exits per site and direction | 1,272 | 47 |
| Two counts | 1,253 | 66 |
| One count | 1,171 | 148 |

Distinct values over the declared cases:

| Cell | Cases | Full | Placeless | Timeless | Two counts | One count |
|---|---:|---:|---:|---:|---:|---:|
| Four-key lesson | 64 | 64 | 64 | 1 | 1 | 1 |
| Four-key query | 64 | 44 | 44 | 1 | 1 | 1 |
| Eight-key query | 2,048 | 1,344 | 1,128 | 1 | 1 | 1 |
| AND, OR and the two AND NOT gates | 4 | 4 | 4 | 3 | 3 | 3 |

* **Only the full grain misses nothing.** By the decision rule, the lower bound is the full exhaust: timing and place are both needed.
* **Timing carries almost all of it.** Dropping the place costs 2 of 1,319, both in the two single-grid NOT cells. Dropping the timing costs 47.
* **In the memory cells, where and how many pulses leave is the same in every case.** The timeless grain has one value across all 64, 64 and 2,048 cases. What a memory cell did is written entirely in when its pulses leave.
* **Counting is better than predicted and still not enough.** The number of exits alone catches 1,171 of 1,520 faults and misses 148 that change the outcome.

## Part 2, the upper bound

12,825,696 pairs of bits tried; 336,227 read, build and run on every case.

| | Pairs that run | Outcome and exhaust | Outcome only | Exhaust only | Neither |
|---|---:|---:|---:|---:|---:|
| Sixteen gates | 1,741 | 1,616 | 0 | 109 | 16 |
| Four-key lesson | 52,155 | 51,587 | 0 | 531 | 37 |
| Four-key query | 56,294 | 54,535 | 1 | 1,723 | 35 |
| Eight-key query | 226,037 | 223,308 | 2 | 2,681 | 46 |
| **All** | **336,227** | **331,046** | **3** | **5,044** | **134** |

* **Three pairs change the outcome and keep the exhaust**, of 331,049 that change the outcome. By the decision rule, validation by exhaust alone is bounded at one fault.
* **All three are the same fault** ([decoded post hoc](../experiments/exhaust/escapes.py)). Both bits are in one link, and move its delivery one tick later and one site east: (4, 10, 18, 0) to (4, 10, 19, 1), and (4, 10, 18, 18) to (4, 10, 19, 19). The pulse arrives where it would have gone next, without passing the switch before. No answer changes; the final switches differ in half the cases (32 of 64; 1,024 of 2,048); the exhaust is the same in every case.
* **The outcome catches all three.** Outcome and exhaust together miss 134 of 336,227, which is 0.04%. The exhaust catches 5,044 that the outcome misses; the outcome catches 3 that the exhaust misses.

## Part 3: the eleven

* The six grid bits change the width or height of a grid in the two constant-0 cells, which have no pulses.
* The five lesson links: each bit moves a link's source tick from 4 to 12, at site 10. That site is active in 32 cases on tick 4 and in 32 cases on tick 12. So the changed link still fires; the prediction that it never acts was wrong.

## Part 4: cost

Median of nine, NEON, nanoseconds per file. First run, with the rerun in brackets; the rerun was taken after the pair sweep.

| Cell | Cases | Existing verification | Exhaust of every case | Ratio |
|---|---:|---:|---:|---:|
| Four-key lesson | 64 | 6,885 (7,605) | 61,850 (79,300) | 9.0 (10.4) |
| Four-key query | 64 | 7,820 (7,670) | 122,900 (75,800) | 15.7 (9.9) |
| Eight-key query | 2,048 | 53,510 (49,715) | 2,675,150 (3,129,450) | 50.0 (62.9) |

The first timing of the four-key query ranged from 62,000 to 131,550 over its nine loops; the rerun ranged from 75,500 to 83,650.

## Predictions against results

1. **Control, order: held** after the instrument was corrected; it failed on the first run for the reason given above.
2. **Timeless: held.** Misses 47 of 1,319, 3.6%.
3. **Placeless: held.** Misses 2, 0.2%.
4. **Counts are not enough: failed.** One count misses 148, 11.2%, not more than 75%.
5. **Separation: half held.** The timeless grain gives 1 value over the lesson's 64 cases, not 64. Two counts gives 1, fewer than 16.
6. **Two faults break it: held.** 3 pairs, 0.0009% of those that change the outcome.
7. **Where: held.** None in a gate.
8. **The eleven: failed.** The five links' sources are active in 32 cases before and after.
9. **Cost: not settled.** 49.99 times on the first run, 62.9 on the rerun, against more than 50.

## Reading

* **Lower bound.** The validator needs the whole exhaust. When pulses leave matters most; in the memory cells it is the only thing that varies.
* **Upper bound.** One fault never hides from the exhaust. Two can, in one shape found here: a link that skips a switch. The outcome sees that shape. Neither observer covers the other: together they miss 0.04% of two-bit faults that run, and neither alone is the bound.
* **Cost.** Reading the exhaust one run at a time costs 9 to 63 times the existing verification. The lanes kernel does not report exits; that is why.

## Limits

* The decision rule's question, whether outcome and exhaust together catch the pairs the exhaust misses, has the trivial answer yes, since those pairs are defined by a changed outcome. The number that matters is the 134 seen by neither, and those were not examined.
* Faults of two bits in the cell sections only. Three or more, and faults across the starting states or taps, were not run.
* Why the five lesson links are equivalent at tick 4 and tick 12 was not examined.
* The cost is of this tool's method, a trace per case. An exhaust read inside the lanes kernel was not built.
* Nineteen cells, all small.
