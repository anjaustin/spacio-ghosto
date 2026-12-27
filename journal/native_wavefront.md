# Jumping to a tick without replaying the grid

**27 December 2026 · [Code](../experiments/native/wavefront.c) · [Interface](../experiments/native/wavefront.h) · [Tests and benchmark](../experiments/native/wavefront_test.c) · [Checks](../experiments/native/out-wavefront.txt) · [Measurements](../experiments/native/out-wavefront-bench.txt)**

[Illustrated example](../reports/Skipping%20ticks%20in%20a%20switch%20grid.md) · [Run it in C](../USAGE.md#inspect-an-alignment-tick) · [Reproduce the small enumeration](#reproduce-the-small-enumeration) · [Recompute the timing tables](#recompute-the-timing-tables)

**Follow-up:** the [independent checks](native_redteam.md) tighten the bound to three pairs per individual strip, show why a shared window can still need four, and add a conventional table of Hamming distances to the timing controls. The measurements below are the original run.

**A snapshot of the [alignment circuit](native_possibility_synth.md#execution-protocol) needs the exact timing of at most four nearby symbols.** Everything earlier contributes one disagreement count per template. From those counts and the nearby pairs we can recover the active pulses, switches and pending pulses at any one of the 200 ticks, in any order. There is no saved run.

On an Apple M4, the cost depended on the requested output:

| Output for one packed query | Fastest method tested | ns/query | Comparison in the same run |
|---|---|---:|---|
| 17 acceptance flags, reused templates | Eight vector lookups and one population count | 1.304 | 1.48× faster than vectorized direct arithmetic |
| One randomly selected tick, all 272 sites | Jump to that tick | 9.908 | 26.7× faster than a specialized clock stopping there |
| All 200 ticks, ordinary trace and audit | Specialized sequential clock | 1,125.000 | 4.20× faster than the native NEON executor |

These are single-thread throughput measurements after preparation. The lookup is a conventional way to evaluate the circuit's final arithmetic. The jump also recovers intermediate events. Rebuilding the tables often, or cycling through many sets of templates, gave the lead back to direct arithmetic.

## The cut that works on a bare rectangle

Label a visit to site `(x,y)` at tick `t` by

```text
u = t - x - y
```

A north or east move increases both `t` and `x+y` by one. A pulse keeps its label. At a given switch, visits occur in increasing label order, and only pulses with equal labels can merge.

Choose a cutoff `c`. At each site, finish the work with `u < c` and record its switch. The resulting field takes its bits from different ticks: at `(x,y)` take the bit just before `c+x+y`. We can start the remaining launches from this field with no pending traffic and subtract `c` from their tick numbers. Each site sees the correct starting bit for the first remaining label. Induct on the label and, within it, on `x+y`: the incoming pulses, flip and departures agree. All traffic across an edge keeps its label, so there is no missing input from a smaller label.

For width `w` and height `h`, set `D = w+h-2`. From tick `c+D` onward **every site** has reached the cutoff. All three planes then agree with the full run. To reach a late tick `t`, choose `c=t-D`; only `D+1` ticks of the remaining clock through `t` are needed. The public `sg_execute` also requires drain, so the check runs the rest of the shortened program. On a 6 × 64, the first 508 labels can be summarized and a 132-tick run gives the final 64 steps of a 640-tick run.

**How to obtain the starting field.** If the old pulses cannot merge, [sg_count](../src/count.c) needs only the number of old launches at each port. One launch per old label suffices. This includes any stream injected at the corner alone. The new pulses can merge repeatedly. An old launch high up the west edge can even occur *after* a new one at the bottom.

If old mergers occur, their totals per site would suffice too: subtract each site's loss count from its incoming total before splitting the visits. For `n` visits and starting bit `b`, send `floor((n+b)/2)` east and the rest north; the bit becomes `(b+n) mod 2`. In general the loss counts may themselves require simulation. Plain `sg_count` assumes no losses. A two-pulse test at a 2 × 2 corner demonstrates the wrong answer from ignoring a merger. The argument assumes valid injections, a bare rectangle and no feedback across the cut. It does not certify earlier protection checks.

As a separate small check, I enumerated the 16 starting fields of a 2 × 2 and all `8^4` schedules of its three ports over ticks 0 through 3, with two ticks for drain. For each accepted schedule and `c=0,1,2,3`, I counted the old launches by port and the actual old mergers at `(1,1)` from the full run. Starting from the resulting field, I replayed only the remaining launches and compared from tick `c+2` through 5. All **110,592** schedule, start and cutoff combinations agreed. In 19,952 of them the old part included a merger. Omitting the loss correction changed the starting field in 19,168 of those cases; an even number of losses at the last switch is invisible.

For a concrete boundary case, take `c=4` on a 2 × 3. A west input at `(0,2)` on tick 5 has label 3 and goes into the count. A corner input on tick 4 has label 4 and goes into the replay at its tick 0. Even if the corner pulse goes straight north, it cannot reach `(0,2)` before tick 6. The counted switch there already includes the older arrival. At original tick 7, replay tick 3, the comparison is valid at every site. In general, times before `c+D` may contain active or pending pulses that we have processed in advance. The field used to start the replay can differ from every simultaneous snapshot of the original clock.

## An exact formula for the alignment circuit

The [previous method](native_temporal.md#where-the-alignment-circuit-saves-more) followed seven switches per strip, carrying one bit per symbol from row to row. We can remove that chain. The key is to read the seven bits at the **same local time**.

The first 2 × 8 strip starts immediately; the other 16 receive copies one tick later. Each strip's query entry `(1,0)` starts at zero and its template entry `(0,1)` at one. The seven sites `(1,1)` through `(1,7)` hold the bias, least significant bit first. Every other switch starts at zero. Only the query's two possible first-pulse slots are copied. Each strip has its own template and fixed second pulses.

Subtract the strip delay from the requested tick to get `T`. Both entries have `x+y=1`, so use `u=T-(x+y-1)`. Now every move and scheduled copy preserves `u`. Let `R(u)` have as bit `y-1` the switch at `(1,y)` after local time `u`, for rows 1 through 7. A pulse entering the right counter at row `y` subtracts `2^(y-1)` from this number modulo 128: a zero borrows from the next row north, a one turns the pulse out to the east.

Each symbol `i=0..63` has three slots. Each entry's first pulse chooses slot 0 or 1 by its bit. Both entries receive a second pulse in slot 2. The first pulses merge exactly on equality. At their meeting site:

* Count one visit in slot 0, except for pair `11`, which has to wait.
* By the end of slot 1 the count is one plus the disagreement bit.
* Slot 2 restores the entries. One pulse exits and one climbs the left column.

Before the last pulse of symbol `i` climbs, the six upper left switches read `-i mod 64` at a common local time. The pulse flips the trailing zeros and turns east at the first one. For `i=0` it leaves through the top. For `i>0` the right column therefore loses `2 * lowbit(i)`, where `lowbit(i)` is the least power of two present in `i`. For example, the first five side costs are `0, 2, 4, 2, 8`. The pulse keeps slot 2, so it cannot meet a first pulse higher up.

Let `n0,n1,n2` count how many occurrences of each slot have passed through local time `u`, inclusive. For slot `p` this is `clamp(1 + floor((u-p)/3), 0, 64)`. Let `d(k)` count disagreements in the first `k` pairs and `S(k)` sum the first `k` side costs. For initial register `bias`:

```text
R(u) = bias - n0 - d(n1) - S(n2) + [current slot is 0 and the pair is 11]  (mod 128)
```

The bracket is one only at `u=3i` for `0 ≤ i < 64` with both bits set. It restores the unit provisionally subtracted by `n0` while the two first pulses are still waiting. The next slot counts the pair once. For a disagreement the first visit has already happened at slot 0 and `d(n1)` accounts for the second.

Before startup `R=bias`. In symbols 1 through 63, the six possible nonzero side costs `2,4,8,16,32,64` occur `32,16,8,4,2,1` times, respectively. Each contributes 64, so `S(64)=384`. Thus `R=bias+64-d(64) mod 128`, the [settled counter result](native_possibility_reflect.md#3-make-a-repeated-loss-an-arithmetic-operation). For `bias=0..63` its top bit is one exactly when `d(64) ≤ bias`. For `bias=64..127` the unwrapped sum is between 64 and 191. The flag stays on only while that sum is below 128, equivalently `d(64) > bias-64`. In particular an exact match at bias 64 wraps to zero.

### Recovering all three planes

Right row `y` reads bit `y-1` of `R(T-y)`. Its active bit is the XOR with the same bit one tick earlier. Above the meeting site there are no injections, so the pending bit is the XOR with the same bit one tick later. The two entry switches directly determine the pulse pending at the meeting site. The left column above the entry depends only on how many third slots have passed there.

This needs eight consecutive counter values, `R(T-8)` through `R(T-1)`, plus the entries at `T`. Nine slots intersect at most four symbols. For example, at tick 150 the first strip uses slots 142 through 150, symbols 47 through 50. It needs only `d(47)` from the earlier pairs. The delayed strips use slots 141 through 149. The input words and compiled plan suffice even if tick 150 is the first request.

### Tick 150 from the input words

Take query A `dd1fd70ccb3fb27d` and template `dd1fd70ccb3fb27a` at strip 13 in the [example](../USAGE.md#inspect-an-alignment-tick). Their XOR is 7. With the one-tick delay, `T=149`. The first symbol we need is `floor((149-8)/3)=47`. The low 47 bits of the XOR contain three ones. The next four bits of both words are `1111`. Those are the only query-dependent inputs to the calculation for this strip.

| Local time `u` | Symbol, slot | `n0` | `d(n1)` | `S(n2)` | Waiting `11` | `R(u)` with bias 13 |
|---:|---|---:|---:|---:|---:|---:|
| 141 | 47, 0 | 48 | 3 | 286 | 1 | 61 |
| 142 | 47, 1 | 48 | 3 | 286 | 0 | 60 |
| 143 | 47, 2 | 48 | 3 | 288 | 0 | 58 |
| 144 | 48, 0 | 49 | 3 | 288 | 1 | 58 |
| 145 | 48, 1 | 49 | 3 | 288 | 0 | 57 |
| 146 | 48, 2 | 49 | 3 | 320 | 0 | 25 |
| 147 | 49, 0 | 50 | 3 | 320 | 1 | 25 |
| 148 | 49, 1 | 50 | 3 | 320 | 0 | 24 |

At `u=146` the pulse up the left column turns east with weight `2 * lowbit(48) = 32`. At `u=147` both first pulses wait, so the register stays at 25. At `u=148` they merge and it falls to 24. The low bit consequently changes from 1 to 0: site 3 is active at the requested tick.

For rows 1 through 7 take bit 0 of 24, bit 1 of 25, bit 2 of 25, bit 3 of 57, bit 4 of 58, bit 5 of 58 and bit 6 of 60. Only bits 3, 4 and 5 are set. In the strip these are sites 9, 11 and 13, giving `0x2a00`. The fixed left schedule and the entries contribute `0x1154`. The result is `0x3b54`. The [adjacent-tick check](../reports/Skipping%20ticks%20in%20a%20switch%20grid.md#checking-the-jump-by-hand) recovers the same value from the previous snapshot.

At drain the same strip has `13 + 64 − 3 = 74` in its right register. This sets sites 5, 9 and 15. The restored left entry adds site 2, giving `0x8224`. The final mask sets bit 13. These are three distinct quantities: the seven-bit register, a 16-site switch field and a 17-strip acceptance mask.

### Packing eight times or sixteen strips

In [`frames`](../experiments/native/wavefront.c), `first = floor((T-8)/3)` and `phase = (T-8) mod 3`. Across startup and drain `first` ranges from −3 to 63. The two four-bit excerpts are zero-padded at each end. Put `pos = phase+k` for byte `k=0..7`. The number of excerpt pairs whose slot 1 has passed is `floor((pos+2)/3)`. Counting their disagreements and subtracting the waiting-`11` indicator gives the local adjustment. The code adds one to both the fixed base and this adjustment so the stored adjustment is nonnegative. Only the bits below `first` go into the separate early count.

* **Word calculation.** Pack eight counter values into one 64-bit word. Each byte starts with the fixed contribution and a high guard bit. Subtract the early disagreement count replicated across the bytes and an eight-byte correction indexed by phase and the two four-bit excerpts. The guard prevents a borrow crossing into another byte. Three diagonal masks pick the previous, current and next bits. A multiply by `0x0101010101010101` sums each selection into its high byte; the selected powers of two are distinct.
* **NEON calculation.** Use the word calculation for the first strip. The other 16 share a delay. Count their early disagreements together and look up the eight corrections with one template per byte lane. Gather the same diagonals. Squaring a binary polynomial moves bit `i` to `2*i`, so byte-wise carryless multiplication followed by a shift of three places puts the right bits at sites `3,5,...,15` of each strip.

The early count is at most 63 and the stored adjustment at most 4. Each guarded byte starts at 128 or more, so ordinary 64-bit subtraction works. Its low seven bits give the desired residue. For row `y`, take bit `y-1` in byte `7-y` for the previous tick, `8-y` for the current tick and `9-y` for the next tick. The last index would be 8 at row 1; the current entries supply that pending pulse directly. This is why eight counter values suffice.

### When only flags are wanted

At a boundary after eight symbols the input-dependent change in the register is the number of mergers in that block. The two first pulses per pair and the side costs give a known offset. If a block starting at symbol `i` has `m` mergers, the register changes by `m − 16 − (S(i+8) − S(i))` modulo 128. Over eight blocks the fixed subtractions sum to 512, zero modulo 128. For query A and strip 13 the eight merger counts, low byte first, are `5,8,8,8,8,8,8,8`. Their sum is 61; adding the bias gives the same 74 as above.

Eight lookups give the full score for 16 templates in parallel. Each row contains 16 counts in the order `0,8,1,9,...,7,15`. Adding the rows and bias in byte lanes preserves bit 6 even on register wrap. A weighted sum packs that bit into a 16-bit mask.

There are two ways to handle the last template, `ref[16]`. The table-only version adds eight more byte lookups and uses no population count at query time. The hybrid uses one population count for that template. Both versions compute the same function as 17 Hamming comparisons with the specified bias and wraparound. Neither flag method simulates the intermediate pulses. The table builder starts with the scores for an all-zero byte. Turning on one more input bit changes each score by `+1` or `-1`, doubling the filled part at each round.

## Checks

The [checker](../experiments/native/wavefront_test.c) builds the ordinary scheduled program independently, with 2,048 links. Its reference is the scalar `sg_execute` trace. [Recorded output](../experiments/native/out-wavefront.txt):

* One generated schedule and starting field for each of **768 legal rectangle sizes**. The final 64 ticks matched after the cut in every case, including 48,590 old launches with tick greater than `c` and 5,824 mergers at `(1,1)` in the new part.
* **204,800 out-of-order snapshots**: all 200 ticks of 1,024 queries. Both jump implementations and the specialized sequential clock matched every active, switch and pending bit. Cases include all 128 biases, zero, all ones, repeated templates and ties.
* All **34,816** byte scores in the standard bank matched both the mergers counted from the trace and the observed register changes after undoing the fixed costs. Both flag methods passed the original 14,161 clean and burst-corrupted queries and the ambiguous midpoint.
* Five methods agreed on 65,536 masks and five on 4,096 random snapshots on ARM64. Three methods agreed on 64 complete audited traces. The changing-template tests also compare every returned mask. Benchmark rounds repeat the comparisons outside the timers.

Checks passed on ARM64 with the optimized and forced portable paths, under address and undefined-behavior sanitizers, and on x86-64 under Rosetta. On the portable path `wf_step` calls the word implementation. These are hand arguments and finite checks. The optimization and choice of controls were exploratory.

## Measurements

Apple M4, macOS 26.7.3, Apple Clang 21, `-O3`. [Raw elapsed and thread CPU times](../experiments/native/out-wavefront-bench.txt). Medians of 15 elapsed rounds, rotating method order. Each query workload first runs one unreported warm-up. The setup test uses 64 preparations per round after filling the banks. Times are per item in a loop of independent requests. Absolute timings varied between sessions; the previous symbol method and direct arithmetic were measured again here. Ratios use only this run.

**Flags.** One set of rotations −8 through +8 of `d6e8feb86659fd93`, bias 13. Each round supplies 65,536 fresh packed words, half random and half templates with circular bursts of zero to 13 flips. Each method writes the same unsigned mask per query. Pairwise arithmetic gets prearranged templates too; it uses vector XOR, byte population counts and pairwise additions.

| Method | Elapsed ns/query | CPU ns/query |
|---|---:|---:|
| Direct XOR, population count, compare | 3.307 | 3.305 |
| Previous one-bit-per-symbol recurrence | 54.173 | 54.131 |
| Table only | 1.623 | 1.599 |
| Hybrid | **1.304** | **1.302** |
| Pairwise NEON arithmetic | 1.925 | 1.924 |

The hybrid was 41.5× faster than the previous recurrence. Both lookup versions finished ahead of pairwise arithmetic in all 15 rounds. This is a result for a reused bank in CPU memory. It establishes no hardware or energy advantage for a physical grid.

**Changing templates.** The whole plan occupied 58,920 bytes and took 4,753.266 ns to build. The first 16 templates use a 32 KiB score table. Replacing the templates at the same bias took 791.016 ns. The separate sequential clock occupied 6,802 bytes and took 395.828 ns to prepare.

| Workload | Pairwise ns/query | Hybrid ns/query |
|---|---:|---:|
| Select one prebuilt bank on each call | 1.897 | 1.504 |
| Cycle through 8 prebuilt banks | 1.911 | 2.460 |
| Cycle through 64 prebuilt banks | 1.884 | 4.277 |
| Replace templates every 64 queries | 1.832 | 13.639 |
| Replace every 1,024 | 1.895 | 1.994 |
| Replace every 16,384 | 1.855 | 1.296 |

The first three rows use individual calls and random template sets. The last three include preparing each new set from 17 words, then answering in batches. Arithmetic pays for reordering its inputs and the hybrid pays for `wf_retarget`. The initial plan is already built. The hybrid won 0 of 15 rounds at 64 queries per change, 1 of 15 at 1,024 and all 15 at 16,384. The amount of reuse and the memory working set both matter.

For a rough budget, the fixed-bank saving was `1.925 − 1.304 = 0.621` ns per query. At that rate, replacing the templates would take about `791 / 0.621 ≈ 1,274` queries to pay back; building the entire plan would take about `4,753 / 0.621 ≈ 7,654`. These estimates charge the full preparation to the lookup and assume the fixed-bank rates persist. The rows above measure actual changes. They bracket the crossover for this workload; there is no universal query threshold. Likewise, the round-robin results measure the cost of switching banks without measuring cache misses directly.

**Snapshots and complete traces.** For each of 4,096 new queries choose one tick by reducing a pseudorandom word modulo 200. The ordinary clock writes a full audited trace and selects the requested step. The general packed-time executor constructs the history and extracts one step. The stronger sequential control uses one 16-bit lane per rectangle, delivers copies directly and stops at the requested tick. Neither it nor the jumps pays for an audit of the other ticks. The last column requests all 200 steps for each of 64 queries, including the common `sg_audit` without statistics for every method.

| Method | One tick ns/query | All ticks ns/query |
|---|---:|---:|
| Native NEON `sg_execute` | 4,460.612 | 4,723.297 |
| General packed time | 5,720.490 | |
| Specialized sequential clock | 264.231 | **1,125.000** |
| Jump, one strip at a time | 56.234 | |
| Jump, 16 delayed strips together | **9.908** | 2,593.109 |

One jump took 9.878 ns of thread CPU time versus 264.201 ns for stopping the specialized clock. For a complete trace the clock reuses the previous state at every tick and avoids repeating the prefix counts. The jump is useful for sparse requests.

## Run it

From the full checkout:

```sh
make wavefront
make wavefront-bench
make BUILD=build/wf-portable CPPFLAGS="-DWF_PORTABLE -DTIME_PORTABLE" wavefront
make BUILD=build/wf-san CFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all" MEMORY= wavefront
```

`make evidence` includes the C checks. The [runnable C example](../USAGE.md#inspect-an-alignment-tick) compiles the [experiment](../experiments/native/wavefront.h) directly, asks for ticks out of order and compares all three planes with a complete run. The shortcuts assume the specified launches and starting switches. Use the general runtime for arbitrary wiring, faults, holds or feedback.

### Recompute the timing tables

The following reads the archived observations without running a benchmark. To examine a local run instead, save `make -s wavefront-bench > build/wavefront-local.txt` after building the experiment and change `path` below. The columns follow each section's heading. The ratios above divide the medians of the elapsed observations. A round win compares two elapsed observations in the same row.

```sh
python3 -B -S - <<'PY'
from pathlib import Path
from statistics import median

path = Path("experiments/native/out-wavefront-bench.txt")
lines = path.read_text().splitlines()
for i, heading in enumerate(lines):
    if "ns/" not in heading:
        continue
    print(heading)
    names = heading.split(": ")[1].split()
    rows = [line.split() for line in lines[i+1:i+31]]
    assert [r[0] for r in rows] == ["wall", "cpu"] * 15
    assert all(len(r) == 1 + len(names) for r in rows)
    for kind in ("wall", "cpu"):
        values = [list(map(float, r[1:])) for r in rows if r[0] == kind]
        print(kind, *(f"{median(col):.3f}" for col in zip(*values)))
        if kind == "wall" and names == ["arithmetic", "hybrid"]:
            print("hybrid wins:", sum(b < a for a, b in values), "of 15")
PY
```

### Reproduce the small enumeration

This independent Python 3 check supplements `make wavefront`. It deliberately reads the old loss total from the reference run to test whether that information suffices. On a 2 × 2 the only internal meeting site is site 3. Departures on tick `t` that meet there arrive on `t+1` with label `t+1−2`. Reject a schedule if an injection overlaps a pending arrival. The final two ticks have no launches.

```sh
python3 -B -S - <<'PY'
from itertools import product

def run(bits, drives):
    pending, trace = 0, []
    for drive in drives:
        if pending & drive:
            return None
        active = drive | pending
        east = (active & bits & 0b0101) << 1
        north = (active & ~bits & 0b0011) << 2
        bits ^= active
        pending = east | north
        trace.append((active, bits, pending, bool(east & north)))
    assert not pending
    return trace

def settle(bits, ports, losses):
    visits = ports.copy()
    for s in range(4):
        n = visits[s] - (losses if s == 3 else 0)
        east = (n + ((bits >> s) & 1)) // 2
        if s % 2 == 0:
            visits[s+1] += east
        if s < 2:
            visits[s+2] += n - east
        bits ^= (n & 1) << s
    return bits

cases = merged = changed = 0
for start in range(16):
    for schedule in product(range(8), repeat=4):
        full = run(start, schedule + (0, 0))
        if full is None:
            continue
        for c in range(4):
            ports, tail = [0]*4, [0]*(6-c)
            for t, drives in enumerate(schedule):
                for s, depth in enumerate((0, 1, 1)):
                    if drives & (1 << s):
                        if t - depth < c:
                            ports[s] += 1
                        else:
                            tail[t-c] |= 1 << s
            losses = sum(row[3] for t, row in enumerate(full) if t+1-2 < c)
            past = settle(start, ports, losses)
            assert run(past, tail)[2:] == full[c+2:]
            cases += 1
            merged += losses > 0
            changed += past != settle(start, ports, 0)
assert (cases, merged, changed) == (110592, 19952, 19168)
print(cases, merged, changed)
PY
```
