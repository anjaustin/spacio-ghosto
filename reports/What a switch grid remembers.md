# What a switch grid remembers

**Spacio Ghosto · 26 December 2026**

[Counter sizes and proofs](../journal/native_counters.md) · [Merger recovery and experiments](../journal/native_mergers.md) · [Run the checks](#run-the-checks)

A 6 × 64 rectangle can hold six independent 64-bit counts. The same rectangle can also tell us **where pulses met**, after all activity has stopped. Which question we can answer depends on the traffic we send and what we know about it.

When every arrival gets its own visit, each input adds a fixed amount. We can combine the results of separate runs, subtract a known batch or jump to the end of a long calculation. When two internal arrivals meet on one tick, the machine makes a single visit. The missing visit changes the number in a predictable way. With a known start, the accepted count at each port and the final switches, we can locate **all** such meetings if each site merged at most once.

This suggests a use for the switches that are already doing the routing: read them afterwards to diagnose interactions. Whether that saves work or hardware depends on the cost of obtaining the two switch fields, and on the cost of the best direct detector.

## Choose the observation first

| Question | What has to be available | What can be recovered |
|---|---|---|
| How many independent counters fit, and how wide are they? | Width and height | Exact moduli and the maximum period of a port. |
| Where will a batch leave the switches? | Initial field, per-port counts and a guarantee that all arrivals are preserved | Exact final field, visit counts and exit totals. |
| Where did pulses meet? | Initial and final fields, per-port counts, at most one merger per site | Exact merger locations, visit counts and exit totals in one spatial pass. |
| What if a site merged repeatedly? | The same snapshots and counts | A reduced map in which pairs of losses carry north and east. Some losses can disappear at the edges. |
| Did two particular inputs have a chosen relative delay? | Known launches, prepared paths and a common destination | A test for that delay, as in the six-switch example below. |
| Which pulse was where on each tick? | Timed inputs and simulation, or a suitable trace | A full history generally cannot be inferred from settled switches. |

Throughout, a **field** is the set of switch bits, a **frame** starts and ends with no pulses in flight, and a **bare** rectangle has no wires or outside edits. A zero switch sends its pulse north; a one sends east. It flips on departure. Two internal arrivals on the same tick merge. The runtime rejects injecting a pulse onto a pending arrival; discard that run. These distinctions matter when choosing between the [runtime interfaces](../RUNTIME.md#how-a-clock-runs).

## A timing test with six switches

Prepare a 2 × 3 grid with only site 4 set, the integer 16 in the runtime's bit order. Send A into site 1 and B into site 4, once each. Site 5 starts at zero.

```text
                north
                  ↑
      B →  4 ───→ 5     read switch 5 after drain
                  ↑
           2      3
                  ↑
           0      1
                  ↑
                  A
```

A travels two steps to site 5. B travels one. If B enters **one tick after A**, they arrive together. Site 5 processes one pulse and ends at one. For any other relative delay it processes two pulses and ends at zero. The paths are disjoint until site 5, so changing the order cannot change the route to it.

| Tick of A | Tick of B | Arrivals at site 5 | Final word | Switch 5 |
|---:|---:|---|---:|---:|
| 0 | 0 | Ticks 1 and 2 | 10 | 0 |
| 0 | 1 | Both at tick 2 | 42 | **1** |
| 0 | 2 | Ticks 2 and 3 | 10 | 0 |

All three inputs have the same port totals. An observer who knows that both events occurred can read a relative timing fact from one settled switch. If an input might be absent, a single surviving pulse could give the same one. A second trial also needs the prepared start again. The paths depend on that start.

The [earlier Python simulator](../research/ca_routing/fabric.py) checks every combination of launch ticks 0 through 5. From the repository root:

```sh
python3 -B -S - <<'PY'
import sys
sys.path.insert(0, "research/ca_routing")
from fabric import Frame, Grid

for a in range(6):
    for b in range(6):
        drives = tuple((2 if t == a else 0) | (16 if t == b else 0) for t in range(10))
        result = Frame(Grid(2, 3), drives, ()).run(16)
        match = b == a + 1
        assert result.state == (42 if match else 10)
        assert result.mergers == (((a + 2, 1 << 5),) if match else ())
print("36 launch pairs agree")
PY
```

This is the simplest kind of temporal recognition: a prescribed pair of routes tests one delay. Larger grids raise two separate questions. How many such relations can coexist without spoiling one another's routes? How many can an observer distinguish using the switches it can actually read?

## Counting when pulses stay separate

The all-zero field represents zero. Add two fields by summing their bits at each site. For each pair of ones, send one carry north and one east. Keep the remainder and discard carries off the grid. Work from the south-west in row order. A pulse acts like adding the vertical line of ones that the pulse would leave on a blank grid.

This gives a finite abelian group: we can regroup, reorder and undo additions. The exact group on a $W$ by $H$ grid is the additive group of $\mathbb Z[X]/(X^W,(2-X)^H)$. There are $\min(W,H)$ independent counters and $WH$ bits between them. Every field has a distinct value. A switch generally participates in several counter digits, and a single logical increment can flip switches across physical columns.

| Shape | Counter widths in bits | Consequence |
|---|---|---|
| 2 × 3 | 4, 2 | One counter modulo 16 beside one modulo 4. |
| 3 × 3 | 4, 4, 1 | Two counters modulo 16 and one parity bit. |
| 6 × 63 | 64, 64, 64, 64, 64, 58 | Six equal 64-bit words would overstate capacity. |
| 6 × 64 | 64, 64, 64, 64, 64, 64 | Each south port increments its own word. |
| 6 × 65 | 70, 64, 64, 64, 64, 64 | The mathematical next row exceeds the native 384-site limit. |

The [rectangle study](../journal/native_rect.md#the-number-system-of-a-bare-rectangle) already supplied a polynomial reading, a matrix calculation and tests. The [counter analysis](../journal/native_counters.md) establishes the bijection, gives an exact calculation for arbitrary sides, proves the width-three table, supplies the width-six table and explains equal pairs on rectangles with two even sides. It also shows why changing the choice of counters cannot make every switch a fixed XOR of binary digits on a genuine rectangle.

One design rule follows immediately. At widths 1, 2, 3 and 6 the south ports have independent counters of equal width precisely at heights divisible by 1, 2, 8 and 64 respectively. **All four single-grid layouts filling the current runtime qualify:** 1 × 384, 2 × 192, 3 × 128 and 6 × 64. Inputs on the west edge can update several of these values at once.

## Reading interactions after drain

A switch reveals the parity of its visits: it changed exactly when the number was odd. The incoming total at each site comes from the port counts and two already decoded neighbours. If the parity of that total disagrees with the switch change, an odd number of visits was lost there. Under the one-merger bound this identifies the exact loss. The initial switch direction and the remaining visits determine both outgoing totals. Continue across the row and then north.

One pulse per distinct boundary site **over the whole frame** guarantees the bound. A site with at most two visits sends at most one pulse to each successor; induction from the south-west limits every site to two arrivals. This allows many mergers across the grid. With heavier traffic, two losses at the same site can look like one loss at each successor. At the north-east corner both would leave the grid: [two explicit schedules](../journal/native_mergers.md#when-two-losses-disappear) produce identical observations although one loses two pulses and the other loses none.

The rule gives a precise answer to a question about information. **Fix the starting field and port totals. Under the bound, two legal schedules leave different fields exactly when they have different merger maps.** The decoder recovers the map from the field; the count equations recover the field from the map. Launch histories that give the same map have become indistinguishable to a final-field observer. Timed samples during a run can still distinguish them.

### What was checked

| Check | Observation | Scope |
|---|---|---|
| Counter sizes and carries | 9,751,690 states and 70,605,150 south-port transitions agreed on 66 shapes | Exhaustive pulse simulation for all oriented rectangles of at most 20 sites, including mathematical widths outside the runtime. |
| Six independent words | All 64 subsets of half-turns were distinct and restored by repetition. All 10,000 field round trips and 10,000 additions agreed. | `sg_count` on 6 × 64; counts supplied in batches. |
| Two pulses | All 43,388 mergers located and 18,306,620 clean cases correctly classified. The 130,812 refused injections were excluded. | Every field, ordered port pair and tested delay on 24 runtime shapes of at most 12 sites, using the tick simulator. |
| Many pulses | 117,595 mergers located; 30,888 runs had multiple mergers. All site visit counts agreed. | 100,000 initial fields on 6 × 64, 69 simultaneous inputs. Same cases checked on scalar and NEON against a separate tick simulator. |

The general arguments are hand proofs. The [existing Lean work](../journal/native_proof.md) covers the earlier pulse, order and timing laws. The [counter](../journal/native_counters.md#checks) and [merger](../journal/native_mergers.md#experiments-and-results) checks above are reproducible exploratory experiments. They do not measure a speed or energy advantage.

## Applications and the comparisons they need

### 1. Diagnosing a routing frame

If a system already saves a known start and reads the final field, it can identify unplanned meetings and count visits without retaining a timing log for the decoder. This could help debug pulse schedules or check whether a supposedly loss-free frame ran as intended. A merger is part of the specified machine behaviour; treating it as a fault depends on the intended schedule.

On 6 × 64 the two switch snapshots occupy 96 bytes together. For comparison, the 70-step `sg_execute` test supplies 70 sets of three 48-byte planes, or 10,080 bytes of trace payload. The snapshots still need the input totals, geometry and a trusted bound. The trace contains much more information, and the current test still produces it. An appropriate competing design could keep one persistent merger flag per site, 48 bytes here, or log just the few locations that actually meet. Compare acquisition, readback, storage and decoding against those alternatives.

### 2. Event-based sensing and temporal recognition

The six-switch example implements a coincidence test after accounting for path delay. A sensor interface could encode known events as boundary launches, then read selected bits at the end of an observation window. The experiment to run is a bank of delay tests with shared paths, timing jitter, missing events and the cost of restoring the prepared switches. Compare it with direct delay lines and coincidence gates. A prepared field that works for one pair does not establish a reusable multi-channel sensor.

The [earlier nine-switch experiment](Computing%20with%20cellular%20routing.md#a-missing-visit-writes-the-next-program) gives a complementary result. Two different orders of the same pair of timed frames left words 48 and 272 from blank. The next query distinguished them. This demonstrates a selected ordering effect with a specific probe. The merger analysis now gives a way to ask which distinctions survive when the observer has only settled fields.

### 3. Distributed accumulation and rollback

Suppose two workers start with the same field $B$ and independently process disjoint, loss-free batches, reaching $A$ and $C$. Their combined result is $A+C-B$. For a known batch, subtract its contribution to undo its effect on the field. The [signed carry sweep](../journal/native_counters.md#combining-and-undoing-work) performs both operations directly on switch patterns.

This could be useful when workers already hold routing fields and need to reconcile them. It requires a common baseline and protection against counting a batch twice. It cannot infer which updates were received, retract an external output, or predict mergers between the two batches if their launches are overlaid in time. For plain event totals, independent integer counters with the same moduli are the baseline.

### 4. Choosing a layout and advancing a simulation

The shape calculation lets a designer reject a layout with the wrong wrap periods before building a circuit. For a fixed loss-free grid a simulator can accumulate many updates in counter coordinates, then reconstruct the switches at a checkpoint. The [existing `sg_count` sweep](../RUNTIME.md#counting-without-running) already batches visits and returns site totals. Compare against that sweep and direct arithmetic, including conversion costs. If a downstream part reads a pulse on a particular tick, the settled value alone cannot provide the sample.

There are important prior results. In the [synthesis study](../journal/native_gates.md#results) the grid had short paths between registers, but a counter-based circuit furnishing the same outputs used less area. In the [clock-gating study](../journal/native_awake.md#results) the best grid estimate used 1.41 to 6.06 times the energy of the best matched rival. Those estimates cover the tested distribution circuits. A device that also has to report merger locations would need its own comparison.

The [moving-wall simulation](../journal/native_walls.md#results) found a speed advantage at 64 × 64 with a change after each pulse, and lost it at four pulses per change. That simulation changes the geometry. The fixed-rectangle counter laws here cannot be applied across those changes without a fresh argument.

## Next experiment: how much timing survives?

**Proposed study.** Hold the geometry, initial switches, per-port totals and an observation window fixed. Vary only legal launch times. The observer receives either the whole final field or a specified subset of bits. Give a separate reference simulator the schedule and record the actual mergers.

1. **Start small.** Enumerate bounded launch windows on 2 × 2, 2 × 3 and 3 × 3. Include clean, single-merger and multiple-site cases. Count rejected drives separately. Include repeated-site controls in a separate group outside the theorem.
2. **Group histories by what is visible.** For each starting field and input vector, group schedules by final word, then by merger map. Within the bound these partitions must coincide. Repeat with the selected readout bits; distinct maps may then become indistinguishable.
3. **Measure specific questions.** For each group test whether the order of two named launches, their delay, or a specified coincidence is constant. A single group containing two answers disproves exact recovery of that quantity. Show such schedule pairs alongside any successes.
4. **Report capacity and typical performance separately.** If $K$ distinct final words occur, $\log_2 K$ bits is an upper bound on the information a final word conveys about the schedule. Also report the distribution of group sizes and the error rate for each timing question under an explicit distribution over launches. A common time shift and serialized launches are useful controls.
5. **Charge the entire system.** Compare with a direct detector, a compact event log and replay from timed inputs. Include any start preparation, input counting, synchronization, field reads, decoder work and resets. Require the same timing resolution and outputs from each design.

The application is attractive when the field is already present, observation is easy and the timing question survives in the final bits. If two required answers collapse to the same observation, the design needs a different launch protocol or an additional observation.

## Run the checks

Use the full repository checkout. These are research tools, separate from the public C API and the learning CLI. Python uses only the standard library.

```sh
python3 -B -S experiments/native/counters.py 6 64
make build/libsg.a
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude experiments/native/counters_check.c build/libsg.a -ldl -lpthread -o build/counters_check
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude experiments/native/mergers.c build/libsg.a -ldl -lpthread -o build/mergers
python3 -B -S experiments/native/counters.py check build/counters_check
build/mergers scalar
```

On ARM64, also run `build/mergers neon`. Assertions must be enabled. Compare with the recorded [counter](../experiments/native/out-counters.txt) and [merger](../experiments/native/out-mergers.txt) outputs. The `lost 2 decoded 0` example is an intentional test of the limit.
