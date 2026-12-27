# Where pulses met, read after the grid drains

**26 December 2026** · [Overview and applications](../reports/What%20a%20switch%20grid%20remembers.md) · [Counter arithmetic](native_counters.md) · [Reproduce the experiments](#reproduction)

**Given the starting switches, the settled switches and the number of pulses accepted at each input port, a single pass recovers every merger site if no site merged twice.** The pass also gives the number of visits to each site and the totals through each exit. There can be many mergers on one grid.

A simple way to guarantee the condition before running is to send at most one pulse per distinct boundary port during the entire frame. The launches may be simultaneous or staggered, provided the run is accepted and drains. The method needs no arrival times, identities, exit sensors or intermediate switch readings.

On the 6 by 64 grid, one pulse at each of the 69 ports on tick zero, the decoder located **117,595 mergers in 100,000 runs**. The final fields from scalar and NEON gave identical results on the same starts. These are checks of correctness. The cost of dedicated detection hardware, the cost of reading the switches on a device and the advantage over direct logging remain unmeasured.

## What counts as a merger

Use one rectangle with open north and east edges, no wires, no external edits to the switches and no pulses in flight at either snapshot. Coordinates start in the south-west. The site number is $x+Wy$ on a grid of width $W$. An input port is a **site** on the south row or west column. The corner belongs to both and is counted once.

An occupied switch sends its pulse north on 0 or east on 1, then flips. The destination handles it on the following tick. There are two distinct events in the [runtime rules](../RUNTIME.md#how-a-clock-runs):

| Event | What the machine does | Treatment here |
|---|---|---|
| Two internal neighbours send to the same destination on the same tick | The arrivals combine by OR. One visit takes place there, and one pulse is lost. | Record one merger **at the destination**. |
| An external drive targets a site with a pending arrival | `sg_execute` returns `SG_COLLISION`. | Discard the run. There is no accepted final field to decode. |

Count only accepted inputs, indexed by destination site. For example, 69 total inputs on an arbitrary schedule without their distribution over the ports would be insufficient. A duplicate drive on one site and tick cannot encode two independent arrivals.

## A two-by-two example

Number the sites as shown. The initial switch word is 4: only site 2 holds a one. Site 1 points north and site 2 points east. Either can reach site 3 in one step.

```text
         north
           ↑
       2 ───→ 3
              ↑
       0      1    → east

       start        together       staggered
        1 0           0 1             0 0
        0 0           0 1             0 1
       word 4        word 10         word 2
```

Give sites 1 and 2 one pulse each. With both launches on tick zero, site 3 receives two arrivals on tick one, makes one departure and flips once. Delaying either launch by one tick gives site 3 two separate visits and two flips. The input totals in all three runs are identical.

Now hide the ticks. Suppose the final word is 10. Read the sites in numerical order:

| Site | Initial → final | External | From neighbours | Total arrivals | Lost | Visits | Sent east, north |
|---:|:---:|---:|---:|---:|---:|---:|---:|
| 0 | 0 → 0 | 0 | 0 | 0 | 0 | 0 | 0, 0 |
| 1 | 0 → 1 | 1 | 0 | 1 | 0 | 1 | 0, 1 |
| 2 | 1 → 0 | 1 | 0 | 1 | 0 | 1 | 1, 0 |
| 3 | 0 → 1 | 0 | 2 | 2 | **1** | 1 | 0, 1 |

Site 3 received two pulses but flipped an odd number of times. One visit was lost there. With final word 2 the last switch is unchanged, so both visits took place. The two staggered orders give the same word 2. This already shows that locating a merger and learning the order of the launches are different questions.

## The decoder

At a site let $b,b'$ be its initial and final bits, $I$ its external input count, $A$ the number of arrivals before merging, $M$ the number lost, and $V$ the number of visits. Let $E,N$ be its east and north departure counts. Off-grid predecessors supply zero.

$$
A=I+E_{\rm west}+N_{\rm south},\qquad V=A-M,\qquad b'=b\mathbin{\mathrm{XOR}}(V\bmod 2).
$$

Consequently $M\bmod 2=(A\bmod 2)\mathbin{\mathrm{XOR}}b\mathbin{\mathrm{XOR}}b'$. If $M$ is either 0 or 1, this is the entire count. Alternation determines the outgoing totals:

$$
E=\left\lfloor\frac{V+b}{2}\right\rfloor,\qquad N=V-E.
$$

In particular a switch starting at one sends the odd extra visit east. A switch starting at zero sends it north.

```text
north[0..W-1] = 0
for y = 0 .. H-1:                         # south to north
    east = 0
    for x = 0 .. W-1:                     # west to east
        s = x + W*y
        arrivals = input[s] + east + north[x]
        lost[s] = (arrivals mod 2) XOR before[s] XOR after[s]
        visits[s] = arrivals - lost[s]
        east = floor((visits[s] + before[s]) / 2)
        north[x] = visits[s] - east
    east is the east exit count for row y
north now contains the north exit counts by column
```

**Proof.** At site 0 all arrivals are known. The parity calculation gives the exact loss under the stated bound. The switch rule then gives both exact departure totals. At every subsequent site the only internal predecessors have smaller site numbers, so both inputs to the same calculation are known by induction. A drained frame leaves no unprocessed arrivals. Hence every decoded entry is forced. This is a direct mathematical proof for any size; the new decoder has no Lean formalization.

The work is $O(WH)$ additions, parity tests and halvings, with $O(W)$ counts of working storage in addition to the inputs and requested outputs. The map can be streamed in row order. With exact reconstruction, total injections equal total exits plus total losses. A negative inferred visit count signals inconsistent data. Passing a consistency check alone cannot certify the loss bound or detect every corrupted snapshot.

### A sufficient input rule

Allow at most one external pulse per non-corner port in the whole frame. The corner may even receive **two** on separate ticks. Require legal injections throughout.

1. The corner processes at most two pulses. A switch processing at most two sends at most one along each outgoing edge, regardless of its starting bit.
2. Any other boundary site receives at most one external pulse and at most one pulse from its sole internal predecessor.
3. Each interior site receives at most one from the west and one from the south. By induction every site therefore has at most two arrivals, and can lose at most one.

Limiting launches to one per port **per tick** would be weaker and would not give this guarantee. The proof also explains why a frame with only two input pulses in total is safe to decode even if they enter at the same port. At most one merger can occur anywhere in that frame.

## How the counter arithmetic records losses

The local proof explains how to read the map. The [number system](native_counters.md#from-the-switch-rule-to-a-number) explains exactly which maps can be distinguished.

Put $Y=2-X$ in $R=\mathbb Z[X]/(X^W,Y^H)$, let $p_v=X^xY^y$ be the amount added by a pulse at $v=(x,y)$, and read a switch field $B$ as $\Phi(B)=\sum_v B_v(X-1)p_v$. Each processed visit adds its incoming weight and subtracts its outgoing weight. Summing all visits cancels each internal departure with the next arrival except for the copy discarded at each merger. Therefore

$$
\Delta=\Phi(B_{\rm start})+\sum_v I_v p_v-\Phi(B_{\rm end})
       =\sum_v M_v p_v .
$$

This subtraction is in the counter group. A bitwise XOR of the two snapshots alone omits the external input and the carries. In the 2 by 2 example, switch 1 and switch 2 also changed, although neither received a merged pair.

* **One merger.** The difference is exactly the amount of one pulse at its destination. On a blank grid that pulse sets a vertical run of ones from the destination through the top. Every starting site gives a different run.
* **At most one per site.** The loss vector itself is a switch field. Its reading is $(X-1)\Delta$. The reading is bijective, so two different such maps cannot give the same ending field for fixed start and inputs. The scan above computes this inverse without forming any polynomials.
* **Any number per site.** Replace every pair at a site by one unit north and one east, dropping carries off the grid. This preserves the difference because $2p_v=p_{\rm north}+p_{\rm east}$. It yields a unique binary map. Two histories with the same start and input counts have identical settled fields exactly when these reduced loss maps agree: $X-1$ is invertible, with inverse $-(1+X+\cdots+X^{W-1})$.

In the unrestricted case the decoder returns precisely that reduced map. To see why, suppose the computed incoming flows exceed the actual ones by $c_{\rm west}$ and $c_{\rm south}$, initially zero. Set $L=M+c_{\rm west}+c_{\rm south}$. The inferred loss is $L\bmod 2$, so the inferred visits exceed the true visits by $2\lfloor L/2\rfloor$. Each outgoing total is therefore larger by $\lfloor L/2\rfloor$, exactly the carry required at the next sites.

This extends the [earlier repair argument](../research_notes/Computing%20with%20cellular%20routing/rotors.md#L69-L76). If the losses are known, supplying the discarded visits after drain gives the loss-free final switch field. The native input API exposes only the boundary, so an interior repair is a model operation or a host-side state calculation. It cannot replay a missed sample, recover a discarded pulse's identity or undo an output already delivered.

### When two losses disappear

Use the same 2 by 2 start, word 4. Define A as a drive at site 1 and B as a drive at site 2. Both schedules below apply A three times and B three times. Let the grid drain after the last drive.

| Schedule | Tick 0 | Tick 1 | Tick 2 | Tick 3 | Actual mergers | Final word | Decoder reports |
|---|---|---|---|---|---|---:|---:|
| Together | A+B | A+B | A+B | — | Site 3 at ticks 1 and 3 | 2 | 0 |
| Offset | A | A+B | A+B | B | None | 2 | 0 |

In the first schedule the first and third pairs travel to the corner together. The intervening pair leaves directly at the other edges. In the second schedule the four arrivals at site 3 occur on four separate ticks. The difference is two losses at the north-east corner, whose two carries both leave the grid. The identical start, port totals and end make the two histories indistinguishable to **any** decoder given only those data. A separate total exit counter would distinguish this example (four exits versus six).

## What the map says about time

Along an internal path the quantity $\lambda=t-x-y$ stays constant: time and coordinate sum each advance by one. Two pulses can meet only if their launch labels agree. They also need paths reaching the same site. Equal labels alone do not ensure a meeting. Pulses launched on different diagonals can meet even when launched at different times.

With known sources, a meeting can therefore constrain a relative delay. In the 2 by 2 example the sources have equal rank $x+y=1$, so the merger proves simultaneous launch. In general the map gives neither a timestamp nor a list of contributing source pairs. Shifting every launch later by the same amount preserves the entire map; the two staggered orders above show that even relative order can be ambiguous.

For fixed start and totals satisfying the one-loss bound, **the final field and the merger map determine each other**. Once the map is known, the forward count equations determine the field. Thus a study of timing information in final fields can count distinct feasible merger maps. The full $2^{WH}$ state space is not the number of distinguishable timings of a particular input.

## Experiments and results

These are exploratory checks, including a rerun of a previously published range. The results were known before the checker was prepared for the repository. They are not held-out predictions.

The [checker](../experiments/native/mergers.c) separates three jobs. `run` routes each pulse at each tick and counts duplicate destinations before combining arrivals. `recover` sees only dimensions, two switch arrays and an input count array. `compare` checks **every site's loss count and visit count** against `run`. A wrong location with the right total fails. The deliberately ambiguous example is checked separately.

### Every two-pulse case on the small runtime shapes

Recreate the range of [`grid.c pairs`](../experiments/native/grid.c#L150-L199): all 24 runtime shapes of at most 12 sites, every starting field, every ordered pair of ports, and delay 0 through $W+H$ inclusive. Exclude driving the same site twice on the same tick. This part uses the independent tick simulator. The [earlier grid study](native_grid.md#order-and-timing) measured whether the field changed; here the decoder must name the destination. Counts by width come from [the original records](../experiments/native/out-pairs.txt).

| Width | Heights | Cases | Refused | Accepted, no merger | Accepted, one merger |
|---:|---:|---:|---:|---:|---:|
| 1 | 1–12 | 13,320,204 | 73,758 | 13,246,446 | 0 |
| 2 | 1–6 | 2,116,568 | 23,010 | 2,078,050 | 15,508 |
| 3 | 1–4 | 1,248,336 | 15,226 | 1,217,674 | 15,436 |
| 6 | 1–2 | 1,795,712 | 18,818 | 1,764,450 | 12,444 |
| **Total** | **24 shapes** | **18,480,820** | **130,812** | **18,306,620** | **43,388** |

All 18,350,008 accepted cases matched site for site. All 43,388 mergers were localized. All 18,306,620 clean cases gave empty maps. The 130,812 refused schedules contribute to neither result.

### One pulse at every port of a 6 by 64

Use all 384 switches. Drive all $6+64-1=69$ distinct boundary sites once at tick 0. Run 70 ticks including drain. Only the initial switches vary: 100,000 fields, one bit per site in increasing site order. The deterministic generator starts at `0x9e3779b97f4a7c15`; each draw applies `x ^= x << 13`, `x ^= x >> 7`, `x ^= x << 17` in unsigned 64-bit arithmetic, then takes the high bit.

For each field the checker also calls [`sg_execute`](../include/sg.h#L65-L78), requires `SG_OK`, and compares the final switches to the independent simulation. Only the last step's `bits` enter the decoder from the runtime. The caller still supplies a full trace buffer and `sg_execute` still writes it. The experiment tests how much the decoder needs to read.

| Merger sites in the run | Runs | Merger events |
|---:|---:|---:|
| 0 | 15,847 | 0 |
| 1 | 53,265 | 53,265 |
| 2 | 28,367 | 56,734 |
| 3 | 2,488 | 7,464 |
| 4 | 33 | 132 |
| 5 | 0 | 0 |
| **Total** | **100,000** | **117,595** |

**84,153** runs had a merger, including **30,888** with more than one. All loss locations and visit counts agreed on both scalar and NEON. Both backends used the same starts and the same input pattern. They give two implementations of one sample.

Why stop the histogram at five? With all launches on tick zero, the only equal-label pairs are the south and west ports at ranks 1 through 5. Each pair can merge at most once. This limits the test's density. Zero observed five-merger runs does not establish impossibility. The observed frequencies describe this schedule and this draw of initial fields.

## Reproduction

From the full checkout, with a C compiler and Make. Assertions are part of the checker. The scalar run works without NEON; request `neon` explicitly on ARM64.

```sh
make build/libsg.a
cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude experiments/native/mergers.c build/libsg.a -ldl -lpthread -o build/mergers
build/mergers scalar
build/mergers neon
```

The reference runs used Apple Clang 21 on ARM64. The NEON run also passed with the library and checker built with AddressSanitizer and UndefinedBehaviorSanitizer. [Recorded output](../experiments/native/out-mergers.txt) includes the five 2 by 2 controls. Their drive masks use value 2 for site 1, 4 for site 2 and 6 for both. The line with `lost 2 decoded 0` is the expected ambiguity outside the guarantee.

The test uses byte counts and six columns of scratch storage because of the chosen inputs and runtime shapes. The proof allows arbitrary rectangle sizes with sufficiently wide arithmetic. This experiment adds no library API. For the design implications, costs and proposed timing study, see [What a switch grid remembers](../reports/What%20a%20switch%20grid%20remembers.md).
