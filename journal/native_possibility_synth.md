# What else can Spacio Ghosto do?

**26 December 2026 · [Lincoln Manifold Method](https://github.com/anjaustin/lmm/tree/55719c0a2308d1a3f29ca656ed7b6287be33bca2) · SYNTHESIZE**

[Application brief](native_possibility_raw.md) · [Constraints](native_possibility_nodes.md) · [Derivations](native_possibility_reflect.md) · [Tests and reproduction](native_possibility_turbo.md)

**Sixteen switches can compare two streams of 64 bits and leave the number of disagreements in seven of those switches.** The senders work independently. With a different choice of launch times the same rectangle counts agreements or positions where both bits are one. With a preset bias, a single settled switch answers a threshold question.

The useful distinction for this architecture is **what to forget**. The score deliberately forgets which positions differed. An event recorder needs those positions. A long strip can keep them, and a reference pulse gives them a meaning in time.

## Results

* **Input recording.** Recovered every fired port and merger from just the two switch fields in 405,824 accepted small-grid runs. Each port could fire at most once.
* **Time measurement.** Distinguished all 191 possible ticks on a 2 × 192 strip. With a different launch protocol the same strip stored 191 separate missing, on-time or late decisions.
* **Counting a condition.** The 16-switch construction works for **every two-input Boolean predicate**, one predicate per block. Twelve have direct codes. Four count failures and invert the seven output bits. All 766,480 predicate and input-histogram cases passed.
* **Pattern alignment.** A bank of 17 comparisons picked the correct offset in all 14,161 clean and corrupted test queries. A deliberately ambiguous query lit no acceptance bit.

The same tests passed on scalar and NEON. For packed queries, direct C returned the same 17 decisions about **200 times faster** than the NEON simulation on the tested Apple M4. The strongest practical candidate is reading events on a grid already doing the routing. [Measurements, controls and limits](native_possibility_turbo.md)

## Try a noisy alignment

The following two packed words look quite different. The first is a circular rotation of the second, with three bits changed. From the full checkout:

```sh
make build/libsg.a
cc -std=c11 -O3 -Wall -Wextra -Werror -Iinclude experiments/native/possibility.c build/libsg.a -ldl -lpthread -o build/possibility
build/possibility scalar compare dd1fd70ccb3fb27d d6e8feb86659fd93
```

The unshifted distance is **37**. The nearest candidate is **+5**, with distance **3**. Try any two hexadecimal words up to 16 digits long. The program also reports the counts for all two-input truth tables. A positive shift rotates the second word left. Short words have leading zeros; every comparison covers 64 bits.

The [program](../experiments/native/possibility.c) runs separate score blocks, then a single bank of 17 comparisons. The bank receives one query stream, with fixed links to the other 16 rectangles. It gives a score for each offset. The references are encoded in the launch schedule. Choosing the largest score, if needed, is a reader operation.

## Design choice

Build an instrument that takes events at its boundary and leaves a readable answer after it stops. There are three choices for what to retain: **which inputs fired, when they coincided, or how often they agreed**. Each requires a different arrangement of the same switches.

| Requested answer | Construction | Read after drain | Ordinary alternative |
|---|---|---|---|
| Which of 69 contacts fired, and where did their pulses meet? | One bare 6 × 64; at most one pulse per port per frame | Initial and final input edges for the contacts; whole fields for the meetings | Per-contact latches and internal merger flags |
| When did a single pulse arrive? | One 2 × 192; fire the 191 west references together | One set bit among 191 positions, plus a presence bit | Capture a free-running counter on the edge |
| Which channels were missing, on time or late? | Same strip; one reference from the bottom, events from the side | Two bits per row, one if presence is guaranteed | Per-channel sample latches and a clock distribution tree |
| How different are two 64-bit sequences? | One 2 × 8; encode the two sides independently | Seven switches hold Hamming distance; one switch suffices for a preset threshold | XOR and population count |
| How often is a chosen Boolean condition true? | Same 16 switches, different launch slots | Seven bits with a fixed read polarity; includes the binary dot product | Bitwise operation and population count |
| Which of several offsets fits a known pattern? | 17 such strips, one query source and fixed timed copies | One threshold bit per candidate or all 17 scores | Circular shifts, XOR and population count |

The [derivations](native_possibility_reflect.md) specify the initial states, input times, readout and reset conditions. There are two ways to exploit a missing visit:

* **Store its address.** On a 2 × 192, launch one pulse up the right side. On tick 190 send a pulse from the left into every row above the bottom. A pulse launched at tick 50 meets this simultaneous input at row 141. After drain, row 141 is the only upper right switch set. Reverse which times are known and the same strip can remember 191 separate timing decisions.
* **Accumulate at its address.** On a 2 × 8, the two entry switches point at a common destination. Each differing pair is timed to meet there. With all 64 comparisons done, the ordinary traffic would have taken the rectangle through a whole number of cycles. Every missing visit suppresses one decrement of the right column. The seven right switches above the bottom therefore hold the number of differences.

There is also a simpler result for any bare rectangle. If each port may fire at most once, the starting and ending switches suffice to recover **both the inputs and the merger map**, with no port totals supplied. The key is that a south or west input site cannot suffer an internal merger. This strengthens the [earlier recovery result](native_mergers.md) under the stricter input rule. With repeated inputs the earlier version remains useful.

## Execution protocol

Use `sg_execute` on scalar and NEON, with the same schedules. Verify the port and merger decoder against drives and intermediate activity that the decoder cannot read. For the other machines, compare the **whole final field** with a specification computed independently of the routing. Include controls outside each guarantee. These are exploratory constructions, separate from the earlier frozen studies.

1. **Input recovery.** On 2 × 2, 2 × 3 and 3 × 3 enumerate every starting field. Each port is either unused or fires on tick 0, 1 or 2. Count refused schedules separately. Check a full-size sample and a two-drive ambiguity.
2. **Time.** Exercise all 191 possible strip lengths and all event positions, including the two end bins, a late event and no event. Exercise every eight-channel string in the three-symbol code. Check the full 191-channel layout. Advance one event and require interference with a later comparison.
3. **Score.** Cross all 65 distances with all 128 starting values. Include independent word pairs for the three codes and a replay that restores the field. Test the length rule for both even and odd heights. Test wraparound and the effect of shifting a single launch. For the [general predicate](native_possibility_reflect.md#4-which-predicates-can-the-same-counter-accumulate) extension, check all 16 truth tables against all possible counts of the four input pairs in a 64-position block.
4. **Alignment.** Compile rotations −8 through +8 of a fixed 64-bit template. Use the equal-position code with an initial bias $r$ in each strip. The final value is $r+64-d$, where $d$ is the distance. Choose $r=\lfloor(d_{\min}-1)/2\rfloor$, using the smallest pairwise distance between templates. By the triangle inequality at most one candidate can be within this radius. Check every candidate, each starting position of a circular burst of up to $r$ flipped bits, and a query halfway between two closest candidates. At the halfway point require a tie in scores and **no** acceptance bit.

For alignment, compile the template and the fixed second pulses before supplying any queries. The query enters only the first strip. For each of 64 symbols, copy both possible first-pulse slots to 16 other strips, one tick later. Shift their local schedules by one tick too. This takes 272 sites, 200 ticks and exactly $64\times2\times16=2,048$ scheduled links. Use `sg_execute_lanes` with no taps to read the final fields. The 17 offsets are **within** a program; lanes merely run independent queries through it. No software routine may select an offset before the grid executes.

## Where to use these results

**First choice: diagnostics on a grid already routing events.** If the starting field is known and an end-of-frame read already exists, eliminating a separate per-port log is a direct simplification. Recover visits and meetings when a frame behaves unexpectedly. If any port can fire twice, retain the counts or shorten the window. The current trace audit still has a separate job: checking events on particular ticks.

**Best physical experiment: a timing fixture.** Test a bank of contacts against a shared reference. A missing input, an on-time input and a late one have distinct settled codes. Sweep the arrival across both sides of the intended tick. Measure how often one early pulse spoils the next row. Compare with a latch per contact, accounting for synchronization, readback and rearming. This use starts with events that already exist in time.

**Useful mathematical primitive: count a condition across a stream.** For example, `10` and `01` counts measure directional disagreement between two sensors. Comparing a binary sequence with a one-step rotation counts circular transitions. A binary dot product counts overlap. For signals represented by −1 and +1, the ordinary inner product is $64-2d$, where $d$ is the measured distance. These are exact reductions. The senders still need the specified pulse encoding.

**Keep the packed CPU operation for software alignment.** A conventional implementation compares the 17 rotations directly. The [timed comparison](native_possibility_turbo.md#cost-on-the-host) measures the substantial extra work in expressing packed inputs as timed pulses and running this general simulator. A hardware experiment would need a reason to start from the pulses themselves.

### Other directions and stopping tests

| Direction | Transfer from this pass | What would stop it |
|---|---|---|
| Detect drift between a sensor and a stored periodic pattern | Compare several shifts, flag only candidates within a calibrated distance | Repeated patterns can make two shifts identical. Measure minimum separation first. Drift within a frame violates the fixed-offset model. |
| Compare streams of categorical events | Give each symbol its own time slot and reserve a last slot for the second visit. Equal symbols merge. A block of 64 positions over a four-symbol alphabet fits in 327 ticks including drain. | Test source jitter and clock cost. Reject the code if neighbouring slots cannot be separated. |
| Count errors only at selected positions | Give the reference a third payload slot at ignored positions so those positions can never meet either query symbol | Account for the reduced maximum score and compare with a mask and population count. |
| Accumulate partial results from separate windows | Keep the register between 64-position blocks, or combine independent fields using [signed carries](native_counters.md#combining-and-undoing-work) | The seven-bit register wraps at 128. Concurrently overlaying the two schedules can create extra meetings. |
| Find where simulated signals interfere | Store one loss per site while also routing the pulses, using the recovered map as an interaction measure | Verify that coalescence and directed motion fit the phenomenon. [Moving walls](native_walls.md) require a different geometry argument. |

These last extensions are design proposals. Separate questions remain about jitter, the cost of reset, and physical readout. Earlier [circuit estimates](native_awake.md#results) favour conventional counters for distribution. The [earlier classifier](ca_prior_synth.md) also depended on its feedback path. None of these new score comparisons trains the reference pattern.
