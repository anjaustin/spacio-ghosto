# Computing a switch's history in parallel

**27 December 2026 · [Executor](../experiments/native/temporal.c) · [Tests](../experiments/native/temporal_test.c) · [Alignment and timings](../experiments/native/temporal_bench.c) · [Checks](../experiments/native/out-temporal.txt) · [Measurements](../experiments/native/out-temporal-bench.txt)**

A switch's state after a tick is its starting bit XOR the parity of visits up to and including that tick. **One prefix XOR gives the state at every tick in a word.** This works with repeated mergers. It also gives both departure streams, which makes it possible to evaluate a grid a site at a time.

There are two separate results:

* The general executor reproduces the ordinary clock, including scheduled feedback, occupied injections, protection and drain. A 640-tick bare grid takes ten sweeps. A sufficiently tight feedback loop can require all 640.
* In the [17-offset alignment circuit](native_possibility_synth.md#execution-protocol), the timing of a pulse within a symbol can be omitted between rows and recovered when needed. This cut the time to return the 17 flags from 1,650 to 133 ns/query on the measured host. The general executor took 10,269 ns/query. The speedup belongs to the specialized rule.

## Run it

From the full checkout:

```sh
make temporal
make temporal-bench
make BUILD=build/time-portable CPPFLAGS=-DTIME_PORTABLE temporal
make BUILD=build/time-san CFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all" MEMORY= temporal
```

`make temporal` runs the differential checks, including the alignment example. It also runs under `make evidence`. The benchmark is optional. This is an experiment with the existing program representation; the runtime, default backends and public API are unchanged.

To use the [experimental interface](../experiments/native/temporal.h) with an ordinary program `p` and starting field `start`:

```c
static time_plan plan;
static time_trace history;
static sg_step steps[SG_TICKS];
sg_plane end;
sg_error rc = time_compile(&plan, p);
if (rc == SG_OK) rc = time_run(&plan, &start, NULL, 0, &end, &history);
if (rc == SG_OK) time_unpack(&plan, &history, steps);
```

Build with `-Iinclude -Isrc -Iexperiments/native`, `experiments/native/temporal.c` and `build/parts.a -ldl`. Keep `p` alive and unmodified. Reuse the plan for different starts and, optionally, an array of `time_input` in increasing port order. These extra drives may only use unclaimed ticks. In any of the three history planes, `(plane[t/64][s] >> (t%64)) & 1` reads site `s` at tick `t`. Only in-range sites and ticks are defined. Pass `NULL` for either unwanted output. On error discard the history; the final field is left alone.

The plan occupies 164,640 bytes on this build. A packed trace and the maximum ordinary trace each occupy 92,160 bytes. Packing changes which bits are adjacent. It saves space only if the caller leaves out an output or consumes the packed history directly without making a second copy.

## The calculation

Take the earliest tick as the low bit. At one site let `A` be the word of visits. If the starting switch is one, `B0` is all ones; otherwise it is zero. All operations below are on whole words:

```text
B = B0 XOR prefix_xor(A)    switch after each tick
N = A AND B                 north departures
E = A AND (NOT B)           east departures
```

On a visit, a one **after** the flip means a zero **before** it, hence north. On idle ticks both departures are zero. Bit `j` of the low half of the carryless product of `A` and an all-ones word is the XOR of bits 0 through `j` of `A`. The ARM version uses `PMULL`; the portable version applies `x ^= x << k` for `k = 1, 2, 4, 8, 16, 32`, doubling the span covered at each step.

For example, a zero switch visited at ticks 0 and 3 has `A = 0b1001`. Its history is `B = 0b0111`: it stays set through the two idle ticks. It sends north at tick 0 (`N = 0b0001`) and east at tick 3 (`E = 0b1000`).

### From a switch to a program

1. A north or east edge always leads to a higher-numbered site or off its rectangle. Visit the sites in increasing order. For each destination, OR the two local departure words. That is its **pending** word at the sending tick. Shift left one for arrivals and insert any pending bit from the preceding window at the beginning.
2. An overlap of two local arrivals is one visit. Overlap between a local arrival and an injection is `SG_COLLISION`. Otherwise OR local arrivals with fixed drives, extra drives and copies to form `A`. Copy the selected **active** bits, independent of their direction. Copies with the same source word, destination word and delay share a mask and rotation. The alignment program's 2,048 links use 80 masks.
3. A copy to a higher-numbered site in this window arrives before that site's turn in the sweep. For copies to the same or a lower-numbered site, cut the window immediately before the earliest delivery whose source is also in the window. Its source is then known before the next sweep. Every wire has positive delay, so the cut always advances. A 64-bit boundary also ends the window. This rule is conservative: even a wire that never fires can force a cut.
4. Induct first on windows and then on site number. Every local predecessor has supplied the needed departures, every incoming copy has been evaluated, and the starting state and pending carry come from the preceding window. Thus `A`, `B` and both departures match the synchronous clock. For multiple windows in one word, XOR each window's prefix into the initial constant history. Its final parity persists through all later bits of the word.

The sweep begins with scheduled ports and pending carries and adds local destinations as it goes. Idle sites retain their initial histories. A visit during a hold is forbidden; a visit to a record already at one is exactly an east departure from that record. Collisions take precedence over the subsequent audit. A protected visit before the last tick takes precedence over drain. At the last tick the [audit](../src/program.c) checks protection then pending traffic in each 64-site word before going to the next.

**How many sweeps are necessary?** Fix the site order, the 64-tick boundaries and the requirement to respect every scheduled copy. A backward copy sampled at `t` and delivered at `u` needs a cut in `(t,u]`. For the earliest outstanding delivery `u`, move the first required cut to `u`. Any interval it previously covered starts before that cut and ends at or after `u`, so it remains covered. Repeating this exchange proves that the greedy cuts minimize the number of windows under those restrictions. A different site order or knowledge of which copies fire can change the answer.

The number of site evaluations is at most `sites × windows`. Alignment permits at most 1,088 evaluations for its 54,400 site-ticks. This bound leaves out scanning the scheduled copy masks, loading inputs, writing outputs and preparing the plan. NEON also shares each site evaluation among up to 128 runs, which matters when comparing throughput.

The run can stop with the final switches or retain all three time planes. To return the ordinary array of `sg_step`, `time_unpack` transposes 64-site by 64-tick blocks. The experiment can then call the usual audit. This conversion can dominate a run in which very few sites were active.

## Where the alignment circuit saves more

Each strip starts two pulse streams at `(1,0)` and `(0,1)`. Symbol `i` uses slots `3i`, `3i+1`, `3i+2`. The first pulse on each side chooses slot 0 or 1 from its bit, and the second always uses slot 2. The first strip receives the query; the other 16 receive the two possible payload slots one tick later.

**Three words per site.** Use local time `t - (x+y-1) - delay`, where `delay` is zero in the first strip and one elsewhere. A move increases both `t` and `x+y` by one. The inter-strip copies increase both `t` and `delay` by one. All arrivals therefore keep their local slot. Pack the 64 occurrences of each of the three slots into words `X,Y,Z`. A single prefix XOR of `X XOR Y XOR Z`, adjusted for the starting bit, gives all 64 end-of-symbol states `B`. The three post-slot states are `B XOR Z XOR Y`, `B XOR Z`, `B`. Route the three masks with the ordinary switch rule.

**One bit per symbol between rows.** At the first meeting, equal bits merge into one visit. Unequal bits give two visits. A switch with two visits sends exactly one north; a switch with one sends north precisely when its end bit is one. The first upward stream therefore has at most one north departure per symbol.

There is only one slot-2 pulse per symbol climbing the left column above the entry. It can turn east at most once. The side masks `C` for different rows are consequently disjoint. A slot-2 arrival from below would require the same pulse to have turned east in a lower row. It cannot coincide with the current row's side input. Hence if a right site receives pulses both from below and from the side, it makes **two** visits. This also proves inductively that its north output has at most one pulse per symbol.

For each higher row, let `U` denote the symbols sent up by the preceding row, `C` its precomputed side mask, and `B0` the starting switch expanded to a word:

```text
one  = U XOR C
B    = B0 XOR prefix_xor(one)
next = (U AND C) OR (one AND B)
```

The first meeting uses `two = query XOR template`, `one = NOT two` and `next = two OR B`. The threshold is the last bit of `B` at the top. The computation still follows seven switches and their time histories. It uses no population count. Given the original inputs, the recorded end bits let the checker recover all intermediate slots with the same two XORs as above, starting at the first meeting and following the north departures upward.

This reduction depends on the slot-2 exclusion. In a different circuit, simultaneous arrivals would give a single visit where this formula assumes two. The general executor keeps the slot masks distinct down to individual ticks.

## Checks

The reference is `sg_execute` on the scalar runtime. For extra inputs the checker builds a copy with ordinary `sg_drive` calls. Every successful general case compares all active, switch and pending planes, then the audit statistics. A second run checks an in-place final field without a trace. Failed runs compare status and require the original final buffer to survive.

* All 65,536 combinations of starting field and four ticks of drives at the three ports of a 2 × 2: 27,648 accepted, 37,888 occupied injections. Accepted runs included 8,640 internal mergers.
* 4,096 generated programs of all supported widths, with 1,024 reruns with extra input streams; all 4,096 triples of four-bit majority words for the 616-tick recovery circuit; and cases for boundary ticks, feedback, records and competing failures.
* Total: **74,762** differential runs including 33,581 successes covering **3,325,033 ticks**. The failures were 39,246 collisions, 1,056 protected visits, 878 undrained and one invalid start. Additional argument refusals are outside these counts.
* On alignment, all three temporal methods agreed with the scalar trace for 512 queries × 272 sites × 200 ticks, including pending pulses. The two specialized methods also agreed on 4,096 pairs covering all 128 starting values. A further check compared the returned masks across five methods on 16,384 queries, including those 512.

The checks passed on the Apple M4 using both prefix implementations, in an ARM64 address/undefined-behavior sanitizer build and as an x86-64 build under Rosetta. These are finite tests and a hand argument. The experiment was exploratory: the sparse sweep and the symbol reduction followed measurements of earlier versions.

## Measurements

Apple M4, macOS 26.7.3, Apple Clang 21, `-O3`. [Raw observations](../experiments/native/out-temporal-bench.txt) give both elapsed (`CLOCK_MONOTONIC`) and calling-thread CPU time. Tables use medians of nine **elapsed** measurements after one warm-up, rotating the method order. The machine was shared and absolute times varied. Ratios below use medians within this run.

### Packed 64-bit query to 17 flags

Each round uses 16,384 fresh queries, half random words and half reference rotations with circular bursts of zero through 13 flips, as in the [earlier benchmark](native_possibility_turbo.md#cost-on-the-host). All fixed schedules and side masks are prepared before timing. Query encoding, execution and extracting the flags are timed. Generating queries, comparing masks and reconstructing detailed traces for verification are outside the timers.

| Method | ns/query |
|---|---:|
| Direct XOR, population count and threshold | 8.30 |
| NEON grid, 128 independent queries per call | 1,649.96 |
| General packed-time executor, four windows | 10,268.74 |
| Three slot masks, fixed geometry | 464.17 |
| One north bit per symbol, fixed geometry | **132.51** |

The general executor pays for arbitrary destinations, schedule handling, checks and a final field for each query. The specializations fix the schedule, source distribution and geometry in code, and in the timed path produce only the flags. The symbol method was **12.5× faster than batched grid simulation** and took **16× the time of direct arithmetic**. The corresponding CPU medians were 132.45, 1,649.95 and 8.29 ns. Nothing here measures dedicated hardware or energy.

### General programs

Microseconds per run. `Plan` is the extra one-time preparation after building the native program, averaged over 32 compilations per round. All other columns exclude compilation. Each round uses 512 runs, varying the initial bits except for recovery, which always starts empty. `Tick trace` and `Unpacked` both produce ordinary `sg_step` arrays with the common audit, without counters. `Packed` retains the same information by site and checks errors in the sweep. The last three columns return the final field and status only. `Lanes 128` is per-run throughput in a full batch.

| Program | Windows | Plan | Tick trace | Unpacked | Packed | Time final | Lanes 1 | Lanes 128 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| 2 × 8, two streams | 10 | 4.47 | 11.22 | 9.88 | 1.35 | 1.44 | 30.41 | 0.21 |
| 6 × 64, one pulse | 10 | 4.28 | 6.56 | 37.41 | 2.62 | 0.40 | 13.12 | 0.11 |
| 6 × 64, 570 pulses | 10 | 5.94 | 15.52 | 62.65 | 16.34 | 13.39 | 223.92 | 2.28 |
| 1 × 1, copy back every tick | 640 | 8.72 | 17.10 | 26.22 | 12.40 | 9.57 | 18.79 | 0.14 |
| Three-round recovery | 56 | 122.72 | 17.75 | 79.79 | 34.65 | 30.19 | 41.99 | 0.34 |

The first four programs reserve 640 ticks. The stream uses independent binary choices at each entry for 630 ticks. The two 6 × 64 programs drive the corner at tick zero or on each of the first 570 ticks. Recovery uses `(11,8,8)` with 356 sites and 1,960 links.

For single runs the most useful case here is a reused stream program when the consumer can read packed histories. The 6 × 64 single-pulse case benefits from skipping idle switches when only the final field is needed. The ordinary clock wins on recovery even against the packed final-only run. Given 128 independent runs, NEON had the best throughput on every general fixture. These results support keeping the choice of representation explicit.
