# Testing the event recorder, counter and alignment circuit

**26 December 2026 · [Results and applications](native_possibility_synth.md) · [Proofs](native_possibility_reflect.md) · [C experiment](../experiments/native/possibility.c) · [Output](../experiments/native/out-possibility.txt)**

These are exploratory tests on the existing native runtime. The constructions were derived before testing. The general truth-table test was added after the first three scores and the alignment circuit worked. The experiments have no independent preregistration. Scalar and NEON run the same cases. Their counts below describe one sample.

## Reproduction

From the full checkout with a C compiler and Make. Keep assertions enabled. `scalar` works without NEON. On ARM64 the second set of commands also exercises the packed executor and the 128-lane implementation.

```sh
make build/libsg.a
cc -std=c11 -O3 -Wall -Wextra -Werror -Iinclude experiments/native/possibility.c build/libsg.a -ldl -lpthread -o build/possibility
build/possibility scalar
build/possibility scalar compare dd1fd70ccb3fb27d d6e8feb86659fd93
```

```sh
build/possibility neon
build/possibility neon bench
```

The [transcript](../experiments/native/out-possibility.txt) concatenates the two test runs without `compare` or `bench`. Both also passed with AddressSanitizer and UndefinedBehaviorSanitizer on ARM64. The test generator starts at `0x9136ac58ef0247bd` and applies `x ^= x << 13`, `x ^= x >> 7`, `x ^= x << 17` with unsigned 64-bit arithmetic per draw. No changes to the runtime or hardware submissions were needed.

## Did the switches record the inputs?

For each small shape, vary every starting bit and give every distinct input site four choices: absence or a launch on tick 0, 1 or 2. There are $2^{WH}4^{W+H-1}$ attempts. Simulate $W+H+1$ ticks to cover the latest possible exit. Skip only `SG_COLLISION`; any other error fails the test.

`decode` receives only the dimensions and the two switch fields. The judge, `check_log`, knows the drives and checks the whole runtime trace. For every active site it counts the visit, follows the pre-flip direction and records any second arrival at the same destination before the OR. Require exact agreement for the input, loss, visit, north departure and east departure counts at every site, including exits.

| Grid | Attempts | Refused | Accepted | Merger events | Most distinct endings for one fixed start and mask |
|---|---:|---:|---:|---:|---:|
| 2 × 2 | 1,024 | 128 | 896 | 64 | 2 |
| 2 × 3 | 16,384 | 3,136 | 13,248 | 1,664 | 4 |
| 3 × 3 | 524,288 | 132,608 | 391,680 | 89,120 | 10 |
| **Total** | **541,696** | **135,872** | **405,824** | **90,848** | |

Every accepted run agreed. The last column counts distinguishable timing outcomes in this three-tick window. It is a maximum over starting fields and masks. For example, on 3 × 3, starting word 128 with all five inputs present admits ten distinct final words. It does not identify ten individual schedules: many schedules share each word.

On the full 6 × 64, draw 4,096 initial fields and independent masks of the 69 possible inputs, driving the selected sites simultaneously on tick zero. All 4,096 masks and 1,215 merger events were recovered. The 2 × 2 control with two launches at the corner gave the same word 14 as two different ports, as [predicted](native_possibility_reflect.md#1-remove-the-input-log).

## What time information survived?

Check the [two-column construction](native_possibility_reflect.md#2-put-time-into-space) against a directly constructed expected field, including the unused corner, west switches, presence bit and every upper right bit.

| Use | Cases | Result |
|---|---:|---|
| Timestamp, $n=1$ through 191 | 18,336 in-window launches | All returned the single row $n-s$. |
| Outside that window | 191 absent and 191 one tick late | All absent cases left only site 3 set. All late cases left only site 1 set. |
| Independent channels, $n=8$ | All $3^8=6,561$ strings | All missing, on-time and late decisions recovered. |
| Independent channels, $n=191$ | 4,096 drawn strings | All fields agreed. |
| Earlier event, $n=3$ | Two schedules | `0,1,2` left word 170. `0,0,2` left word 10. Changing row 2 changed row 3 as well. |

The timestamp test reserves $2n+1$ ticks including drain. The independent channel test reserves $n+2$ ticks; a late event is one tick late. The longer strip can express $3^{191}$ strings by the local induction. The finite test sampled this space. In the two-code version each channel fires once and only its phase varies: the same input counts support $2^{191}$ distinguishable settled words.

## What could a repeated merger count?

The [score circuit](native_possibility_reflect.md#3-make-a-repeated-loss-an-arithmetic-operation) launches four pulses per pair of bits, 256 for the block. It reserves 199 ticks for distance or equality and 263 for the four-slot code, including drain. `block` accesses each operand separately through a slot table. Each assertion compares the entire settled rectangle with a word constructed from the expected answer. The `compare` mode extracts the answer from the physical switches.

* All 65 possible distances crossed with all 128 initial values returned the sum modulo 128. For the first 64 biases the highest switch alone gave all 4,160 threshold decisions.
* For 4,096 drawn word pairs the three blocks agreed with `popcount(a XOR b)`, `64 - popcount(a XOR b)` and `popcount(a AND b)`. Complemented replay followed by two top-left inputs restored every initial field. Two maximal distance blocks in succession wrapped to zero. Moving one first pulse by one tick changed a zero score to one.
* For $h=2$ through 9, test 512 drawn pairs each at lengths 1, 2, 4, 8, 16, 32, 64 and 128. All distances agreed using the odd-height correction.
* For a general predicate, try the $3^4=81$ assignments of three time slots to the four local input values. **Twelve** tables have direct codes. The four tables `7,b,d,e` require inverted readout in this construction. The [classification](native_possibility_reflect.md#4-which-predicates-can-the-same-counter-accumulate) explains why.

For each of the 16 predicates, enumerate every histogram of ordered bit pairs: four nonnegative counts adding to 64. There are $\binom{67}{3}=47,905$. Use one representative with consecutive runs of `00,10,01,11` for each histogram. Compare with the sum of qualifying run lengths. **All 766,480 cases agreed.** The proof that different positions cannot interact by merger extends these results to arbitrary orders. The census itself tests one order per histogram.

In `compare`, table number $f$ uses bit $a+2b$ for input pair $(a,b)$, where $a$ comes from the first word. For the example:

```text
distance 37 matches 27 binary dot product 21
counts by truth table (bit a+2*b): 0:0 1:6 2:19 3:25 4:18 5:24 6:37 7:43 8:21 9:27 a:40 b:46 c:39 d:45 e:58 f:64
distance by left rotation of reference: -8:35 -7:33 -6:31 -5:27 -4:31 -3:37 -2:29 -1:29 +0:37 +1:29 +2:29 +3:35 +4:27 +5:3 +6:27 +7:35 +8:31
```

For example, the `10` and `01` counts are 19 and 18. Their sum gives the 37 disagreements. Table `8` counts `11` and table `e` counts either input set. The example runs a separate block for each table. It does not obtain sixteen counts from one seven-bit register in one run.

## How well did the alignment circuit work?

The reference is `d6e8feb86659fd93`. Rotate it by −8 through +8 places, positive left, wrapping around 64 bits. These 17 templates have minimum pairwise Hamming distance 28. Set the initial register to 13 in every strip, then count equal positions. Each top bit is one precisely for distance at most 13. For arbitrary user references `compare` instead starts at zero and reports **all** distances: there may be no separation between rotations.

The [fixed program](native_possibility_synth.md#execution-protocol) contains 3,264 predetermined drives: the template payload and both second pulses for every position in all 17 strips. The 64 query payloads enter only site 1. Of 2,048 reserved links, 1,024 fire per query. The template is in the program; the initial biases are independent of the query. The checker receives a final plane from each successful lane, without taps. It compares every bit to the direct calculation and checks which top bits are set.

* For each rotation, try the original plus every circular burst of 1 through 13 flipped bits at every starting position. All $17(1+13\cdot64)=14,161$ queries selected the intended offset. All **240,737** scores agreed.
* The distance bound applies to **any** set of at most 13 flips under this template and encoding. If a second template were within 13 of the same query, their separation would be at most 26. The experiments enumerated contiguous bursts.
* For a pair at distance 28, rotations −8 and +2, change half the differing bits toward the other template. The best distance is 14, attained at least twice. All threshold bits correctly remained clear. A larger corruption can put a query inside another candidate's radius. The device has no independent evidence of which source produced the bits.

## Cost on the host

Apple M4, macOS 26.7.3, Apple Clang 21, `-O3`. A timed query starts with a packed 64-bit word and ends with a 17-bit mask of the candidates within distance 13. Both methods prepare their fixed references before timing. Direct C uses XOR, `__builtin_popcountll` and comparison for each template. The grid path includes encoding the query slots, copying initial fields, running `sg_execute_lanes` with 128 lanes, checking statuses and packing the top bits. This is a comparison of two ways to solve the same software problem on this host.

Use one warm-up pair and nine measured pairs, alternating order. Each pair uses 16,384 new queries, half drawn words and half rotations with a circular burst of 0 through 13 flips. Generation and the check of identical output masks are outside the timers. Use `CLOCK_MONOTONIC`. Both runs agreed on every mask. [Observations in execution order](../experiments/native/out-possibility-bench.txt).

| Median ns per query | Direct C | Grid, NEON | Ratio of medians |
|---|---:|---:|---:|
| First measurement | 8.73 | 1,798.71 | 206× |
| Rebuild including the general predicate tests | 6.84 | 1,370.48 | 200× |

The timings varied; the conclusion did not. For packed words on this CPU the direct calculation wins decisively. This comparison includes the simulator's costs and excludes physical sensors, wiring delay, power and switch readback. It gives no measurement of a dedicated event-driven circuit.
