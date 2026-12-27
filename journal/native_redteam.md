# Trying to break the switch-grid shortcuts

**27 December 2026 · Starting revision `cc1f6af` · [Clock checks](../experiments/native/redteam.c) · [Counter and cut checks](../experiments/native/redteam.py) · [Output](../experiments/native/out-redteam.txt) · [Timing code](../experiments/native/redteam_bench.c)**

**The jump held up. The performance claim for flags needs a narrower comparison.** We could ask for a tick without saving a run, and every checked pulse and switch agreed. For just the final flags, ordinary Hamming distances can use the same trick of looking up eight partial sums. That control won 47 of 48 timed rounds with the templates prepared. The strongest use of the grid calculation here is recovering the intermediate events.

[One strip versus the whole bank](#how-much-of-the-input-does-one-tick-need) · [Audit controls](#what-the-audit-establishes) · [Stronger comparisons](#what-happened-to-the-speedups) · [Reproduction](#reproduction)

## How much of the input does one tick need?

The [original four-pair bound](native_wavefront.md#recovering-all-three-planes) holds. We can tighten it for one strip. At the start of symbol `i`, keep:

1. The two preceding pairs of query and template bits, using `00` for missing pairs at startup.
2. The starting bias minus the number of disagreements **before** those two pairs, modulo 128.

With the symbol index, these determine the switch field and all pending arrivals. Feed in the current pair to get the three ticks of this symbol, including their active planes. That is **three pairs per strip**. At drain there are no new pairs to read.

One way to see it in the formula: at the start of a symbol, the earliest right-column value still needed from the previous tick is `R(3i−8)`. That is slot 1 of symbol `i−3`. By then both first pulses of that symbol have been counted. Its timing has disappeared. All the older pairs enter through the single disagreement count. The implementation still extracts a four-bit window to use one uniform calculation for all phases.

### A finite induction using the switch rule

The [C check](../experiments/native/redteam.c) starts all 128 possible biases. It moves each active pulse in coordinates, merges arrivals at their destination and flips visited switches. It uses neither the counter formula nor the runtime's routing masks. At each symbol boundary it groups the results by the two items above. Every time two input histories reach the same group, **both the switches and pending arrivals must be identical**. Matching just the switches would leave open the possibility of a different next tick.

For every occupied group the checker tries all four next pairs, then groups the resulting states again. A pair leaving the two-pair window subtracts one from the residue if its bits differ. There are 128 groups initially, 512 after one symbol and 2,048 after each later symbol. That takes **510,464 extensions** and **380,928 comparisons where paths join**. All agree. The final 2,048 groups drain and give the specified seven-bit score with every other switch restored.

This covers arbitrary sequences in the **single-strip transition model** by induction: the initial set is complete, each possible continuation is taken, and equal states have equal futures. It does not enumerate every input to the compiled jump code. For that code there is a separate differential test.

### Why the whole bank can need four positions

Use 17 all-zero templates, bias 2, and request tick 12. Strip 0 is at the beginning of symbol 4. The other strips are one tick behind at the end of symbol 3. The relevant three-pair windows are `2,3,4` and `1,2,3`. Here are active masks from the independent clock, confirmed by the original scheduled program and the jump:

| Query, decimal | Set positions | Strip 0 | Each delayed strip |
|---:|---|---:|---:|
| 1 | 0 | `0096` | `00a6` |
| 2 | 1 | `0096` | `80a6` |
| 17 | 0, 4 | `0094` | `00a6` |

Keep positions 2 through 4 and an earlier disagreement count for each template. Queries 1 and 2 look identical: the count is one, and all three retained bits are zero. Yet the top switch of each delayed strip is visited only for query 2. Shift the shared window back to positions 1 through 3 and queries 1 and 17 look identical, but the immediate strip needs bit 4. This rules out a single contiguous three-position window with just the disagreement totals before it. Other encodings of the past might use less information.

### The compiled bank

We drove the physical schedule through the scalar executor and through packed time with a separate query input. Each run scheduled 2,048 copies and fired 1,024. The independent clock instead supplies each strip with its input words and its own delay. It compares every `active`, `bits` and `pending` plane, including unused bits, with both scheduled runs, the specialized sequential clock and both jump entry points. The final register and both flag implementations are also checked.

* Repeat one nibble 16 times in each input word. Use every query nibble and cycle each template through all 16 nibbles at all 128 biases. At any four adjacent in-range positions, the repeated pattern runs through every possible four-bit value. This gives 32,768 runs covering every local pair of excerpts in every lane. Older counts are correlated with those excerpts.
* Set every template to zero and sweep all 65 Hamming distances at each of the 128 biases. These 8,320 runs test 17-way ties, every threshold boundary and both sides of register wrap, including the exact match that fails at bias 64.

The **8,217,600 complete bank steps** matched. These structured cases complement the [earlier random and out-of-order tests](native_wavefront.md#checks). On portable builds `wf_step` delegates to `wf_step_words`, so those two results share an implementation.

## What the audit establishes

The common [`sg_audit`](../src/program.c) checks switch flips against the stated active sites, holds, written records and final drain. Changing a switch bit alone produced `SG_MISMATCH`. Adding a pending bit at the end produced `SG_PENDING`. Two more controls passed that audit and failed comparison with the independent clock:

* Change one bit of the intermediate pending plane at tick 12.
* Supply a complete, internally consistent trace for query 1 when the scheduled input was query 2. Even the **entire last step** is identical. The tick-12 active masks above give the difference away.

The audit assumes that the executor derived the active and pending planes correctly. A claim about exact routes needs additional evidence. The [original complete-trace benchmark](native_wavefront.md#measurements) also compared complete outputs outside its timers. Its audit cost is the cost of the common checks above.

## Packed time with feedback and failures

On a 1 × 2 column lasting four ticks, each of the two ports at tick `t` can be idle, driven or receive a copy from either site at any of `t` earlier ticks. This gives `(2 × 4 × 6 × 8)² = 147,456` programs. We ran all four starting fields with and without the upper site designated as a write-once record. A direct two-site clock computed the answer, including occupied injections taking precedence over an earlier protection failure.

| Result | Runs |
|---|---:|
| Success, every plane compared | 350,312 |
| Occupied injection | 497,216 |
| Protected visit | 233,912 |
| Undrained | 98,208 |

The scalar and packed executors agreed with the two-site clock in all **1,179,648 runs**. The packed final buffer retained its sentinel on failures. Trying all eight ways to partition the four ticks gave the same minimum number of windows as the [greedy compiler](native_temporal.md#from-a-switch-to-a-program) on every schedule. The minima 1, 2, 3 and 4 occurred 1,920, 57,792, 73,664 and 14,080 times. These counts assume increasing site order and respect all scheduled links, including silent ones. The earlier suite covers larger programs and 64-tick boundaries.

## Bare grids: counters, losses and cuts

**Counters.** We checked the [width calculator](../experiments/native/counters.py) on all 768 supported dimensions. For width `w` and height `h` we used the same mathematical presentation, the coefficients of `X^i (2−X)^h` below degree `w`. We replaced the pivot algorithm and special cases by integer determinants. The gcd of all minors of order `k` is the product of the first `k` Smith factors. Taking successive ratios gave the same widths in every case, across 62,848 minors. The link between the presentation and physical pulses is a separate [argument and small-state census](native_counters.md#checks).

**Cuts.** Starting with 448 generated schedules across seven shapes, we made 1,792 cuts at labels 0, 1, 17 and 53. Each schedule proposes drives at boundary sites for 72 ticks, suppresses occupied injections when constructing the case and leaves `w+h−2` ticks for drain. Replay must accept the remaining launches as given. We count each older merger from the original run, before combining the arrivals. This tests the sufficiency of the loss totals. It gives no cheaper way to obtain them.

The corrected field matched a direct diagonal reading of the full trace in every case. Replaying from this field matched every step from `c+w+h−2` onward, including the observed mergers. Of 1,322 cuts with older mergers, 1,130 had repeated losses at a site. In 1,047 cases, simply taking the parity of each site's losses gave a different map from [propagating the carries](native_mergers.md#how-the-counter-arithmetic-records-losses). The decoder always returned the propagated map. Omitting the losses entirely gave **1,291 wrong fields**.

Two boundary cases are useful when implementing the cut:

* **Cutting by launch tick can fail.** On a 2 × 3 starting at word 16, drive site 1 at tick 0 and site 4 at tick 1. Both have label −1 and meet at site 5. The final word is 42. Settling just the tick-0 launch and replaying the rest gives 10.
* **One tick earlier can fail.** On a blank 1 × 4, launch at the bottom on tick 0 and use `c=1`. At tick 3 the last old pulse is active at the top. The shortened clock already counted it. Both agree at tick 4, exactly `c+w+h−2`.

## What happened to the speedups?

Apple M4, macOS 26.7.3, Apple Clang 21, `-O3`, one thread. These are exploratory CPU measurements on a shared machine. We did not pin a core or measure frequency, cache misses or energy. Times are throughput in loops of requests. A round win means a strictly smaller elapsed time on the same inputs in that round. No round was removed.

### Repeating the previous benchmark

The [original run](../experiments/native/out-wavefront-bench.txt) and [repeat](../experiments/native/out-wavefront-repeat.txt) use the same workloads, seeds, controls and 15 measured rounds. The pairwise arithmetic function now lives in a [shared header](../experiments/native/wavefront_control.h). Each number below is a ratio of median elapsed times within one run.

| Task | Numerator / denominator | Original | Repeat | Repeat wins for denominator |
|---|---|---:|---:|---:|
| Flags, prepared | Pairwise NEON / hybrid | 1.48× | 1.08× | 12/15 |
| One random tick, prepared | Stopping clock / jump | 26.7× | 13.7× | 15/15 |
| Complete trace with common audit | Native NEON / specialized clock | 4.20× | 4.52× | 14/15 |

The absolute times moved too. For one random tick the stopping clock went from 264.231 to 577.667 ns and the jump from 9.908 to 42.257 ns. For flags, even the ordering changed for some workloads. The table-only method went from beating pairwise arithmetic in every round to winning two of 15. With a template replacement every 16,384 requests, pairwise and hybrid medians in the repeat were 5.194 and 5.199 ns. The original ratios describe one observation.

### Give both sides a table

On a byte, the number of meetings in the equality circuit is `8 − popcount(query_byte XOR template_byte)`. We tested four ways of returning the same complete mask:

* **Pairs:** the original vector XOR, byte population counts and pairwise sums.
* **Vertical:** transpose the templates by byte position and add one vector of XOR population counts per query byte.
* **Hamming table:** precompute those same vectors of distances for all 256 values at each byte position. Add eight vectors and compare with radius 13.
* **Hybrid:** the original `wf_batch` using tabulated meetings and the register's bias bit.

Each method handles the last template with a separate population count. The Hamming table uses 32,784 bytes including the last template and padding. The 58,920-byte `wf_plan` also contains support for snapshots, a variable bias and the table-only method. Both use a 32 KiB table for the first 16 comparisons. The Hamming control is specialized to radius 13. The measurements compare implementations; they do not establish that storing distances intrinsically costs less than storing agreements.

Three runs used different fixed seeds: [A](../experiments/native/out-redteam-bench.txt), [B](../experiments/native/out-redteam-bench-1.txt), [C](../experiments/native/out-redteam-bench-2.txt). Each workload has one warm-up and 16 measured rounds with rotating method order. The benchmark generates fresh input arrays outside each timer. Half the queries are pseudorandom words; half are templates with 0 to 14 distinct scattered flips. Every output is compared with direct scalar arithmetic outside the timer. The prepared bank uses the original rotations. Changing banks cycles through 63 other sets of 17 words and charges for preparation on **every** block, including the first.

| Prepared bank, 65,536 queries per round | A, ns/query | B | C | Fastest rounds |
|---|---:|---:|---:|---:|
| Pairs | 2.518 | 5.142 | 5.165 | 0 |
| Vertical | 3.067 | 6.492 | 6.492 | 0 |
| Hamming table | 1.541 | 4.532 | 4.532 | 47 |
| Hybrid | 1.724 | 4.959 | 4.990 | 1 |

For changed templates the direct methods reorder their inputs and the Hamming table is built afresh. The hybrid either replaces the templates in an existing plan (`retarget`) or prepares the entire plan (`rebuild`). Counts below are wins against **all three** other methods, in 48 rounds per row. A tie for first gives no win.

| Preparation | Queries per change | Pairs | Vertical | Hamming table | Hybrid |
|---|---:|---:|---:|---:|---:|
| Retarget | 1 | 46 | 2 | 0 | 0 |
| Rebuild | 1 | 47 | 1 | 0 | 0 |
| Retarget | 64 | 46 | 2 | 0 | 0 |
| Rebuild | 64 | 46 | 2 | 0 | 0 |
| Retarget | 1,024 | 26 | 2 | 20 | 0 |
| Rebuild | 1,024 | 22 | 1 | 25 | 0 |
| Retarget | 16,384 | 1 | 1 | 42 | 3 |
| Rebuild | 16,384 | 3 | 0 | 44 | 1 |

For flags alone, use direct arithmetic with frequent changes. A small table can pay for itself with sustained reuse. The data give no general speed advantage for deriving that table from meetings in a switch grid.

### Ask for one tick

Both methods return the same `sg_step`, without auditing the unrequested ticks. For each round of 4,096 queries we compare the stopping clock with the jump. In the logs `tick -1` means a fresh pseudorandom tick per query. The range below spans the three ratios of median elapsed times, **clock divided by jump**. Below one favors the clock. Each change charges the clock for `wf_clock_init`.

| Request | Queries per preparation | Clock / jump | Jump wins |
|---|---:|---:|---:|
| Prepared, tick 0 | — | 0.23–0.27× | 0/48 |
| Prepared, tick 7 | — | 1.02–1.16× | 44/48 |
| Prepared, tick 199 | — | 28.6–75.3× | 48/48 |
| Prepared, random tick | — | 14.1–15.9× | 48/48 |
| Retarget, random tick | 1 | 0.86–0.88× | 4/48 |
| Retarget, random tick | 4 | 1.49–2.07× | 44/48 |
| Retarget, random tick | 16 | 3.46–3.93× | 48/48 |
| Retarget, random tick | 64 | 7.13–8.53× | 47/48 |
| Rebuild, random tick | 1 | 0.126–0.128× | 0/48 |
| Rebuild, random tick | 4 | 0.18–0.24× | 0/48 |
| Rebuild, random tick | 16 | 0.64–0.69× | 5/48 |
| Rebuild, random tick | 64 | 2.07–2.34× | 46/48 |

Tick zero needs just one ordinary clock step. A fully prepared jump does roughly the same amount of work wherever it lands. When both sides start from bare templates, the jump pays to build a plan that also supports the flags calculation. A future snapshot-only plan could change these results. The timings above include actual setup; they do not assume a particular cache state.

### Ask for many ticks of the same query

Here a clock can save its 200 steps once, then copy the requested ones. We charged for producing the trace, even for a single request. Each of 256 queries gets a random starting tick followed by steps of 137 modulo 200, with no repeated tick. The jump writes the same requested snapshots in the same order. Neither method runs the common audit. This is a different output order and cost from the complete audited trace above.

| Distinct ticks requested | Save and read / jumps | Jump wins |
|---:|---:|---:|
| 1 | 22.5–27.1× | 48/48 |
| 16 | 2.25–2.46× | 46/48 |
| 64 | 0.73–0.79× | 17/48 |
| 128 | 0.47–0.51× | 3/48 |
| 200 | 0.36–0.43× | 3/48 |

If a trace already exists, the caller can index it directly. For a new query, the result depends on how many ticks will be needed. The samples favor jumps at 16 requests and a single clock run at 64. They leave the exact crossover open.

## How far the rerun reached

* Rebuilt the earlier [counter census](native_counters.md#checks), [merger experiments](native_mergers.md#reproduction) and [event recorder, Boolean scores and alignment](native_possibility_turbo.md#reproduction). Their output matched the three archived transcripts byte for byte, including the repeated-merger ambiguity, all 766,480 truth-table histogram cases and the distance-14 midpoint that raises no flag. Merger and scoring runs used both scalar and NEON. The [packed-time](../experiments/native/out-temporal.txt) and [wavefront](../experiments/native/out-wavefront.txt) checks also reproduced their transcripts.
* The independent C checks agreed on ARM64 NEON, forced portable code and x86-64 under Rosetta. The packed-time and wavefront tests, independent clocks and all 26 timing workloads also passed with AddressSanitizer and UndefinedBehaviorSanitizer. Only uninstrumented runs supplied performance numbers. The repository's native, C++ header, sanitizer, replay and evidence tests passed. A fresh extraction of `make dist` passed the native and C++ header checks.
* The local OpenCL test on the M4 compared 6,590,464 complete steps with scalar execution. The evidence suite skipped three optional references: the vendor ELF, original ITS chart and NumPy calculation. No new physical AIE submission was made.
* Lean 4.23.0 accepted the existing proofs. We queried the axioms of 108 theorems in [ProofGrid](../experiments/native/ProofGrid.lean) and 21 in [ProofCorner](../experiments/native/ProofCorner.lean). Only `propext`, `Quot.sound` and `Classical.choice` appeared. The research proof checkers checked 39 named results and rejected 18 deliberate changes. These proofs cover their own models. The new strip induction is executable finite reasoning, and the C implementation is tested empirically.

The inference stops at the stated input encodings. Dropping a launch, changing a copy delay or adding feedback can change which visits occur. Nothing here establishes an energy advantage, a faster physical switch array, or a general shortcut for compiling arbitrary programs.

## Reproduction

Use the full checkout. The independent C and Python checks are in `make evidence`. Timings are separate, require little-endian ARM64 and have no pass/fail speed thresholds.

```sh
make redteam
make check header-check evidence
make sanitize
make gpu                         # optional, requires OpenCL hardware
make proofs proofs-check         # requires Lean 4.23.0
make BUILD=build/rt-portable CPPFLAGS="-DWF_PORTABLE -DTIME_PORTABLE" redteam temporal wavefront
make BUILD=build/rt-san CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" MEMORY= redteam temporal wavefront
```

To check the older transcripts on ARM64, keep assertions enabled. The counter checker sends its large-grid summary to standard error, so capture that stream too.

```sh
set -e
make build/libsg.a
for test in counters_check mergers possibility; do
    cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude "experiments/native/$test.c" \
        build/libsg.a -ldl -lpthread -o "build/$test"
done
python3 -B -S experiments/native/counters.py check build/counters_check > build/counters.txt 2>&1
cmp build/counters.txt experiments/native/out-counters.txt
for test in mergers possibility; do
    "build/$test" scalar > "build/$test.txt"
    "build/$test" neon >> "build/$test.txt"
    cmp "build/$test.txt" "experiments/native/out-$test.txt"
done
```

To compute per-run medians, paired ratios and fastest-round counts from the three archives:

```sh
python3 -B -S experiments/native/redteam.py timings \
    experiments/native/out-redteam-bench.txt \
    experiments/native/out-redteam-bench-1.txt \
    experiments/native/out-redteam-bench-2.txt
```

To generate new observations, run the benchmarks sequentially without competing test jobs. Supply `build/wavefront-repeat.txt` to the [original reduction script](native_wavefront.md#recompute-the-timing-tables) by changing its `path`.

```sh
make build/redteam_bench
make -s redteam-bench > build/rt-a.txt
build/redteam_bench 1 > build/rt-b.txt
build/redteam_bench 2 > build/rt-c.txt
make -s wavefront-bench > build/wavefront-repeat.txt
python3 -B -S experiments/native/redteam.py timings build/rt-a.txt build/rt-b.txt build/rt-c.txt
```
