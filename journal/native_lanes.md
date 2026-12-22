# Verification record: many runs in one pass

22 December 2026. Apple M4, macOS 26.7.3 (25G342), Apple Clang 21.0.0 (clang-2100.1.1.101), `-std=c11 -O3 -Wall -Wextra -Werror`. Timings are nanoseconds per run. Unless a line says otherwise, each is the median of nine repetitions from a temporary harness that is not part of this repository, linked against the library as built by `make`.

## What was asked and what was built

The request was to port the architecture to NEON-optimized C, in parallel wherever possible, with nothing guessed.

The single-run NEON router already existed. Earlier measurements had shown that its kernel was not the cost: a run spends its time following links, storing the trace and auditing it. The measured lever was to run many independent runs at once. [`sg_execute_lanes`](../include/sg.h) does that for up to 128 runs of one program. [The kernel](../src/lanes.c) keeps one 128-bit vector per site, with one bit per run.

Two programs are used below. **A** is the largest program the library compiles: the recovery of `(11, 8, 8)`, 616 ticks, 356 sites, 1,960 links. **B** is the four-key lesson of [the scaling experiment](scaling.md): 24 ticks, 18 sites, 28 links. In A, 64 of the 128 runs start empty and 64 start with random switches set, so that 117 succeed and 11 fail. In B, every fourth run has one switch flipped: 125 succeed.

## The contract

A run in a batch ends with the code that `sg_execute` gives the same run alone. The order of the checks is the same: a start outside the program, then an occupied injection at any tick, then the audit, which reads a protected visit before an undrained pulse and, on the last tick, reads them word by word. A failed run returns no tap bit and zeros for its final switches.

The batch returns verdicts, final switches and taps. It returns no trace and no counters and adds nothing to a history log. `sg_execute` remains the way to get those.

The scalar backend runs `sg_execute` once per run on a copy of the program with that run's inputs driven. It shares no code with the kernel beyond the argument checks. Other hosts than ARM64 have only this path. OpenCL and the AIE routes report `SG_UNAVAILABLE`.

A link now also sits in a list of the links that leave its tick, built by `sg_wire`. `sg_link` grew from 10 to 12 bytes, `sg_program` from 118,128 to 123,504 and `sg_runtime` from 210,480 to 215,856. `libsg.a` grew from 76,584 to 84,352 bytes, and exports 32 functions. The header version is 0.2.0.

## Checks

`make check`, `make sanitize` and `make header-check` pass, and `make test` passes as x86_64 under Rosetta, where both runtimes of the new test are scalar.

[The test](../tests/lanes.c) builds 480 random programs: grids of every width, up to all 384 sites, up to 640 ticks, with random drives, links, records, protection, inputs and taps. Starts are empty, sparse, dense or outside the program. It adds the recovery program and a program built for the last-tick order. Every run of every batch is also run alone, on another runtime, from a copy of the program that drives that run's inputs through `sg_drive`. Both backends must return the same status, final switches and taps as the run alone, and must leave untouched what lies past the last run.

* 32,596 runs in 482 batches agreed on both backends: 20,045 succeeded, 1,311 had an invalid start, 1,957 collided, 2,852 visited a protected site and 6,431 did not drain.
* 21 calls with a refused argument in that test, and 10 more through the public header alone in [the interface test](../tests/api.c), which now counts 132.
* Line and branch coverage of `src/` under `make check`, measured with llvm-cov as before: 2,406 of 2,406 lines and 2,408 of 2,408 branches. `src/lanes.c` accounts for 204 lines and 155 branches.

**Planted faults.** Forty single changes to `src/lanes.c` and `src/program.c`, each built in a copy of the tree and run against the test. Thirty-seven failed a check. Two never finished: a list of links that is not cleared closes into a cycle. One changed nothing: writing `lanes < 64` for `lanes <= 64` in the mask of the runs that exist gives the same mask, because at 64 the other arm is already zero. The faults covered the transpose, the load of each run, both invalid-start checks, the collision, both protections, the last-tick order, direction, the flip, link timing and content, masking of failed runs in taps and final switches, verdict priority, the run mask, inputs, stale state, the empty-site test, the scalar path's three outputs, the three argument rules and the new list in `sg_wire` and `sg_reset`.

## Measurements

Three runs of the harness. Each cell gives the lowest and highest of the three medians.

| | A | B |
|---|---:|---:|
| `sg_execute`, NEON, one run, no counters | 7,830 to 8,009 | 233.6 to 234.3 |
| `sg_execute`, scalar, one run, no counters | 10,580 to 10,798 | 257.2 to 258.8 |
| 128 runs, NEON: status, final switches, one tap | 198.7 to 201.2 | 7.1 |
| 128 runs, NEON: status only | 191.2 to 193.6 | 5.8 |
| 64 runs, NEON | 334.0 to 340.3 | 13.8 to 14.5 |
| 16 runs, NEON | 1,228.5 to 1,246.1 | 48.3 to 49.0 |
| 1 run, NEON | 19,031 to 19,250 | 702.2 to 704.1 |
| 128 runs, scalar | 10,522 to 10,617 | 290.1 to 292.0 |

At 128 runs a run in the batch takes 39 to 40 times less time than `sg_execute` on A, and 33 times less on B. Most of the cost of a pass does not depend on how many runs it carries: a pass of A takes 19 to 20 microseconds with 1 run or with 16, and 25 to 26 with 128. One run alone therefore costs 2.4 to 2.5 times what `sg_execute` costs on A and 3.0 times on B, so a single run belongs with `sg_execute`.

`make -s bench` now has a `lanes_ns` column: the mean of 64 calls, each 128 runs of A from the empty start. Three runs gave NEON medians of 19,515 to 21,000 ns per call, against 1,236,000 to 1,292,500 ns for the 128 calls of `sg_execute` with counters in the `execute_ns` column. That is 59 to 66 times. Those 128 runs are identical, which the table above avoids. The scalar medians were 1,451,492 to 1,503,429 ns.

## How the kernel got there

Each step was measured before it was kept. The first table is from the scratch prototypes that preceded the library code, one harness run each.

| Scratch prototype | A | B |
|---|---:|---:|
| Every site, every tick, 128 runs | 3,746 | 31.3 |
| Only the sites a pulse could reach | 222 | 5.2 |
| Loading the 128 starts bit by bit, on top of either | 474 | 24.3 |

The scratch kernel left out the per-run contract and its figure excludes the load. Loading bit by bit cost more than the kernel, which is why the library turns the starts with a vector transpose.

The second table is the library code at each step, status only. The saved source of every step was rebuilt and all were run in turn, five rounds, in one session. Each cell is the lowest, the median and the highest of the five. An earlier session had given figures about 15% higher for the same sources, so only comparisons inside this table mean anything.

| Step | A | B |
|---|---:|---:|
| First library version | 320.8 / 321.3 / 339.0 | 10.8 / 11.2 / 12.0 |
| Reach from the router's shifts; protection kept in a register; smaller clears | 276.4 / 280.1 / 302.8 | 6.8 / 6.8 / 6.9 |
| Spread only from occupied sites, without a branch | 252.6 / 272.3 / 292.8 | 6.9 / 7.9 / 8.1 |
| The same, skipping a site where no run has a pulse | 211.2 / 213.5 / 218.0 | 6.3 / 6.7 / 7.0 |
| Deliver only the links whose source fired in some run | 186.5 / 216.2 / 233.2 | 5.5 / 6.4 / 6.7 |
| As committed: the same code with one expression named | 189.5 / 200.2 / 216.5 | 5.4 / 6.1 / 6.2 |

The last two rows are the same machine code measured twice, and they differ by as much as the step before them gained. So the link step is not separable from the noise by time on A. It was kept for what could be counted: on a batch of 128 empty starts of A, the sites visited over the 616 ticks fell from 7,092 to 4,948 with exact occupancy and to 3,728 when unfired links stopped adding their destinations. It also removed a clear of one array per call.

A profile of the kernel with the cycle counter, after those steps, gave shares of the time on A: visiting sites 57%, delivering links 14%, collecting what links carry 14%, taps and the next reach 8%, loading the starts 3.5%, final switches 2.6%, verdicts 0.1%. The counter reads are inside those shares.

**Tried and not adopted**, in the same five rounds:

| Variant | A | B |
|---|---:|---:|
| Exact reach from the two halves of each delivery, no branch, no shift step | 210.8 / 223.8 / 237.9 | 7.6 / 7.8 / 8.6 |
| The same with one reduction across the vector instead of two lane reads | 208.5 / 214.3 / 233.7 | 7.4 / 8.3 / 8.7 |
| Reach bits kept in two registers per word | 193.8 / 198.9 / 241.1 | 6.5 / 6.6 / 6.8 |
| Both of the last two | 191.3 / 215.0 / 223.8 | 6.0 / 6.2 / 7.1 |

None is faster than the committed code on B, and on A the best two cannot be told from it. They are longer, so they were left out. Choosing drive and protection by branch instead of by mask was measured once at an early stage, 316 against 325 on A, and was not pursued.

## What it does not do

* It vectorizes across runs, not across sites. Within a tick the occupied sites are visited one at a time, because each reads and writes the sites its pulses move to.
* It keeps about 69 KB on the stack: five arrays of one vector per site, one vector per link and two lists. That figure is the sum of the declared sizes, not a measurement.
* The searches under `experiments/` still call `sg_execute` or their own simulators. None has been moved to the batch.
* Nothing here was run on a second ARM64 machine or on Linux. CI will be the first.
