# Skipping ticks in a switch grid

**Spacio Ghosto · 27 December 2026**

[Run the example](../USAGE.md#inspect-an-alignment-tick) · [Derivation and checks](../journal/native_wavefront.md) · [Raw timings](../experiments/native/out-wavefront-bench.txt)

Ask for tick 150 first. Then tick 7. Then tick 149. For a pattern matcher made of 272 switches, we can give the position of every active pulse, the direction of every switch and the pulses already on their way to the next tick. We can do it with the original inputs and a prepared description of the circuit. We never have to save a run.

The shortcut comes from **how little of the past we need to keep**. Each comparison needs the exact timing of at most four nearby pairs of bits. For all earlier pairs we need only the number of disagreements. Later pairs have yet to affect the result.

**What survived a second look?** A [separate clock](../journal/native_redteam.md) confirmed every switch and pulse in over eight million snapshots. Three nearby pairs suffice for any one strip. Because the strips start a tick apart, they can need four positions between them. For the final match alone, an ordinary table of bit differences was faster in 47 of 48 rounds with the templates prepared.

## Three queries with the same answer

The machine compares a 64-bit query with 17 rotations of a reference word, from eight places right to eight places left. Each rotation gets a strip of 16 switches. We set the strips to accept up to 13 differences. For this reference the closest two rotations differ in 28 places, so at most one strip can accept.

```text
Reference               d6e8feb86659fd93
Rotated left five       dd1fd70ccb3fb27a
Query A                 dd1fd70ccb3fb27d
Query B                 dd1fd70ccb3fc27a
Query C                 3d1fd70ccb3fb27a
```

Each query has three bits flipped relative to the same rotation. All three light the same acceptance bit: strip 13, the rotation by +5. Look inside **just that strip**. Each entry in the table is the state of its 16 switches after the indicated tick, written in hexadecimal. Bit 0 is the bottom left switch.

| Query | Flipped positions, counting from bit 0 | Tick 7 | Tick 150 | Tick 199, after drain |
|---|---|---:|---:|---:|
| A | 0, 1, 2 | `0748` | `3b54` | `8224` |
| B | 12, 13, 14 | `07ea` | `3b54` | `8224` |
| C | 61, 62, 63 | `07ea` | `3bdc` | `8224` |

At tick 7 only A has encountered any changes. At tick 150 the changes in A and B have passed through the strip. Their locations no longer matter to this comparison. C's changes have yet to arrive. At tick 199 even that distinction has disappeared.

This is why the shortcut still takes the input words. Strip 13's settled switches alone could never tell us which of those three histories occurred. A count sufficient for tick 150 need not be sufficient for tick 7. We take a fresh count up to the right point for each request.

## How much timing do we need?

A switch at zero sends a pulse north. A switch at one sends it east. Each visit flips the switch. Two pulses arriving together count as one visit.

Each pair of input bits is one symbol, occupying three ticks. The query enters at site 1, initially zero, and the template at site 2, initially one. Each sends a first pulse in slot 0 or 1 according to its own bit. On equal bits the pulses meet at site 3 and make one visit. On unequal bits they make two visits. A second pulse from each side in slot 2 restores the two entry switches.

```text
         left      right                 local site numbers
row 7     14        15     ← acceptance bit
row 6     12        13
row 5     10        11
row 4      8         9
row 3      6         7
row 2      4         5
row 1      2  ────→  3     ← first meeting
                     ↑
row 0      0         1
```

Sites 3, 5, 7, 9, 11, 13 and 15 form a seven-bit counter. A pulse entering at site 3 subtracts one. A zero flips to one and passes the pulse north, borrowing from the next bit. A one flips to zero and sends the pulse out of the strip, ending the borrow. A pulse entering higher up subtracts the weight of that bit. The left column supplies the higher pulses on a known schedule. Each meeting at site 3 saves one subtraction.

There is one complication: the seven counter bits belong to seven different stages of a moving pulse. Read them on a diagonal through space and time, allowing one tick for every step north. At that common stage of the calculation they form an ordinary number. To recover a snapshot at one tick of the grid we reverse the operation, taking a different bit from each of seven consecutive numbers.

To tell whether a switch was visited, compare it with its preceding value. To tell what is pending at a site with no outside input, compare it with its next value. Together the seven rows need eight consecutive counter values. The entries supply one more slot. A span of nine slots touches at most four three-slot symbols, even when it starts partway through a symbol.

For example, strip 13 receives its query one tick late. At tick 150 its nine slots are 141 through 149, covering symbols 47, 48 and 49. For query A, the first 47 pairs disagreed three times. The next three pairs all read `11`. Those facts and the fixed schedule determine every bit of this strip at tick 150.

### Checking the jump by hand

Here are two separate requests for query A. Each result is a 16-bit mask in the diagram's numbering.

| Tick | Active now | Switches after the flip | Pending for the next tick |
|---:|---:|---:|---:|
| 149 | `0046` | `3a5a` | `0108` |
| 150 | `010e` | `3b54` | `0410` |

At tick 150, sites 3 and 8 receive the pending pulses from tick 149. Both entry switches also receive their slot-2 pulses, at sites 1 and 2. That gives `0108 OR 0006 = 010e`. Flip just those switches: `3a5a XOR 010e = 3b54`. Sites 2 and 8 send north to 4 and 10. The other two pulses exit to the east. That leaves `0410` pending.

This calculation checks the result using the preceding tick. The jump itself obtains tick 150 directly. The [worked calculation](../journal/native_wavefront.md#tick-150-from-the-input-words) shows the eight counter values.

## What actually got faster?

The same pattern matcher has three useful outputs. Each rewards a different way of doing the work. These are median elapsed times per query in loops of independent requests on one Apple M4 CPU thread, with setup complete.

| Request | Work we can skip | Result in the [recorded run](../journal/native_wavefront.md#measurements) |
|---|---|---|
| Just the 17 acceptance bits | Precompute how many meetings each possible query byte contributes to each template. Add the eight contributions. | 1.304 ns using lookups for 16 templates and a direct count for the last, versus 1.925 ns for vectorized direct comparisons. |
| One randomly chosen tick | Count the older differences and keep precise timing only near the requested tick. | 9.908 ns for the jump versus 264.231 ns for a clock specialized to these strips and stopped at that tick. |
| All 200 ticks, including the trace audit | Run the strips side by side and deliver the known copies directly. Carry the state from one tick to the next. | 1,125 ns for this clock, 2,593 ns for 200 separate jumps and 4,723 ns for the general NEON runtime. |

The [first comparison](../journal/native_possibility_turbo.md#cost-on-the-host) found that simulating the grid cost about 200 times as much as direct arithmetic for those 17 flags. [Packing time into bits](../journal/native_temporal.md#packed-64-bit-query-to-17-flags) sped up the simulation 12.5×. The latest flag calculation goes further: it evaluates a formula derived from the grid and skips the evolution of the switches entirely. The program that reconstructs a tick is a separate calculation. The three studies used separate timing runs; multiplying their ratios would give a misleading speedup.

The flag result depends on reuse. Preparing the whole plan took about 4.75 microseconds. Replacing just its templates took about 0.79 microseconds. When the templates changed every 64 queries, direct arithmetic took 1.83 ns per query and the lookup took 13.64 ns including preparation. At 16,384 queries per change the lookup led again. Cycling through many prepared tables also cost time. These measurements concern CPU software; they tell us nothing about the energy cost or speed of a physical switch array.

The [follow-up measurements](../journal/native_redteam.md#what-happened-to-the-speedups) put limits on the jump too. A prepared jump beat a clock stopped at a randomly chosen tick in every round, by 14–16× across three runs. At tick zero the clock won every time. For a single request with new templates, preparing the plan cost more than the jump saved. And if we ask many questions about the same query, saving the whole run becomes useful again: jumps won at 16 requests per query, while saving and reading the trace had the lower median at 64.

## What carries over to other grids?

A north or east step adds one to both the tick and the distance from the bottom left. Their difference stays constant. Pulses with different values of that difference can occupy the same switch at different times, but can never meet. This lets us finish older groups of pulses in bulk and run only the more recent groups on the clock.

There is a price: if old pulses met, we need to account for the lost visits. The alignment circuit puts all those meetings in a known place and makes them easy to count. In another grid, finding the losses may take the very simulation we hoped to skip. Feedback can also break the timing argument.

We checked the [general rule](../journal/native_wavefront.md#the-cut-that-works-on-a-bare-rectangle) on all 768 rectangle sizes supported by the runtime, with older pulses kept separate and newer ones allowed to meet. For the alignment circuit, **204,800 snapshots** requested out of order matched the scalar simulator in all three masks at every site. The four-symbol bound belongs to this circuit's geometry and launch schedule.
