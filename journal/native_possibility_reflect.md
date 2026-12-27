# What a missing visit can write

**26 December 2026 · REFLECT · [Constraints](native_possibility_nodes.md) · [Designs and decisions](native_possibility_synth.md)**

**Choose where the pulses can meet to choose what survives: different sites can store separate answers, while repeated meetings at one site can add to a single answer.**

Three facts explain this distinction. Why does a site remember anything? Every visit flips it. Why can timing change the settled bits? Two internal arrivals on the same tick cost one visit. Why can that effect persist through later traffic? A lost visit subtracts a fixed [pulse weight](native_mergers.md#how-the-counter-arithmetic-records-losses) from the final reading, even if the routes of later pulses change. The weight is set by geometry.

These are mathematical arguments about a drained, open rectangle. They build on the earlier [running minimum](ca_applications_reflect.md#1-a-column-selects-one-event), [conditional decrement](ca_prior_synth.md), [counter arithmetic](native_counters.md) and [merger scan](native_mergers.md). Coordinates start at the south-west corner. A zero sends north, a one east. Drives on occupied sites invalidate the run. There are no wires in the three constructions below; a later experiment uses scheduled copies between separate rectangles.

## 1. Remove the input log

**Claim.** Given the two settled fields of a successful bare run with at most one drive per distinct boundary site over the whole frame, recover every port that fired, every merger site, every visit count and every exit total. Recovering just the set of ports needs only the two input edges of each field.

Let `changed = before XOR after` at a site. The incoming count `a` from the west and south is known from the sites already processed. Begin with zero at the corner.

* **South row or west column:** there is at most one internal predecessor, so no internal merger can occur here. An external drive cannot legally merge with a pending arrival. The unknown drive bit is therefore `changed XOR (a mod 2)`. Add that bit to `a` to get the visits.
* **All other sites:** no drive is possible. By induction each predecessor sends at most one pulse this way. With zero or one arrival there is no merger. With two arrivals the site merged if and only if it changed. Subtract that loss from `a` to get the visits.
* **Either:** if there are two visits, the switch sends one each way. If there is one, the initial direction decides. Thus the induction holds and each outgoing count is known.

This explains a useful asymmetry. For a fixed starting field, the input edges and the mask of fired ports determine each other, independent of timing. Every mask is feasible by launching its members together. All $2^{W+H-1}$ masks are distinguishable on the $W+H-1$ edge switches, even if the other switches are inaccessible. For a whole 6 × 64 grid this means 69 input bits. The interior can supply additional evidence about coincidences.

**Limit.** Start a 2 × 2 at zero. Two separate launches at the corner leave word 14. One simultaneous launch at each of its two successors also leaves 14. Neither run loses a pulse. Two visits at one input defeat the inference even when the total number of pulses is known. The [earlier decoder](native_mergers.md#a-sufficient-input-rule) can allow two at the corner because it is given the counts.

## 2. Put time into space

Prepare a **2 × (n + 1)** strip. Set the west switches in rows 1 through $n$ to one. All other switches start at zero. Leave the corner unused. Send a reference pulse into the bottom of the right column at tick $s$. Each west site above the corner may receive one event, at tick $t_y$.

```text
       west     right
 y=n     →        ↑     last observation
         ⋮        ⋮
 y=2     →        ↑
 y=1     →        ↑     first observation
 y=0     ·        ↑
                  s
```

Every west event turns east. The right column carries exactly one pulse north at every row because its first visit goes north. If there is a second visit it exits east. The moving pulse's label $\lambda=t-x-y$ is constant along an edge traversal, since a move adds one to both $t$ and $x+y$.

Set $r_0=s-1$. At row $y$ the event label is $l_y=t_y-y$ or $+\infty$ if absent. The north output is $r_y=\min(r_{y-1},l_y)$. The following table is the complete local calculation, including the settled result:

| West event | Visits at right | Final (west, right) | Label sent north |
|---|---:|---|---|
| Missing | 1 | (1, 1) | Previous reference |
| Tied with reference | 1 | (0, 1) | Previous reference |
| Later | 2 | (0, 0) | Previous reference |
| Earlier | 2 | (0, 0) | **Earlier event** |

### One input time, many possible positions

Treat $s$ as the unknown event time. Fire **all** the west sites at the same known tick $T=n-1$. Their labels $T-y$ strictly decrease up the strip. For $0\le s<n$, the first equality is at

$$
y=T+1-s=n-s.
$$

Below this row the reference wins every comparison. Above it each successive west event is strictly earlier than the previous minimum, so equality never recurs. Exactly one right switch above the bottom ends at one. The row number gives the event's time. All drives are on free ports. Every in-range time uses precisely the same input counts.

An event at $s=n$ leaves all upper right bits zero. An absent event leaves the first upper bit set because its row received only the west pulse. Read the bottom right bit to distinguish absence from $s=n-1$. An early event outside a shifted window and a late one can both miss all bins. This is a clocked, one-event measurement with a prepared start and a known strobe.

### One reference, many independent observations

Reverse the interface. Fix $s=0$. At each row independently choose absence, tick $y-1$ or tick $y$. These are precisely the first three cases in the table. The reference passes every row with its label unchanged. The settled strip stores **all $3^n$ possible strings** of missing, on-time and late events, using at most $n+1$ pulses. With a guaranteed event at each port, the right column alone stores $n$ independent timing bits with identical port counts.

For $n=191$ this fits 384 switches. The source at each row needs a known offset from the reference, or equivalent propagation delays. Sending an event **early** breaks independence. With all three events due at ticks `0,1,2`, advancing the second one to tick 0 also makes the third miss a reference that has moved one tick earlier. The more general measurement in that case is equality with the running minimum.

## 3. Make a repeated loss an arithmetic operation

The [ambiguous repeated-loss example](native_mergers.md#when-two-losses-disappear) lost two pulses at the last switch, where only parity survives. Give the meeting site more switches above it. Then two losses can carry into a higher bit. Arrange for **all** losses to occur at that one known site, and keep their total below the period if the exact number is needed.

Take a 2 × 8 bare rectangle. Only the left switch at row 1 starts at one, apart from a possible seven-bit starting value $q$ in the right column above the bottom, least significant bit first. The two entry switches are A at $(1,0)$ and B at $(0,1)$. Both point at M, the meeting site $(1,1)$.

```text
        x=0          x=1
 y=7     ↑           q6      weight 64
         ⋮            ⋮
 y=2     ↑           q1      weight 2
 y=1     B ───────→ M=q0     weight 1
                      ↑
 y=0     ·            A
```

Send 64 symbols. Each side sends two pulses per symbol. The first chooses a time slot using only its own bit; the second comes in the last slot, after either first pulse. This second visit restores both entry switches. A's second goes off the grid. B's second climbs the left column. The other traffic may still be moving when the next symbol enters.

| Count wanted | A's first slot for 0, 1 | B's first slot for 0, 1 | Second slot, both | Ticks per symbol |
|---|---|---|---:|---:|
| Hamming distance | 0, 1 | 1, 0 | 2 | 3 |
| Equal positions | 0, 1 | 0, 1 | 2 | 3 |
| Binary dot product | 0, 1 | 2, 1 | 3 | 4 |

Offsets are relative to the beginning of each symbol. In the first row the first pulses meet exactly when the bits differ. In the last row they meet only for `11`. No encoder needs the other operand. Pulses from distinct launch ticks cannot meet: both entries have $x+y=1$, so distinct ticks give distinct labels. The second pulses cannot meet because the one from A leaves immediately. A pair in the same first slot therefore produces exactly one loss, at M. This holds for every $q$.

### Why the seven physical bits give the answer directly

Let $D$ be the number of qualifying positions. M receives $128-D$ visits. B sends 64 pulses north. The left sites in rows 2 through 7 thus receive `64,32,16,8,4,2` visits, all even. They return to zero and send `32,16,8,4,2,1` east. These side inputs are essential to the arithmetic.

The right column is a binary **down** counter: a zero flips to one and borrows from the next bit north; a one flips to zero and exits east. Each entry from the left in row $y$ subtracts $2^{y-1}$. Hence, modulo 128, the new value is

$$
q' = q - (128-D) - (32\cdot2+16\cdot4+8\cdot8+4\cdot16+2\cdot32+1\cdot64)
    = q + D - 512 \equiv q+D .
$$

Every other switch is back at its starting value. With $q=0$ the answer is an ordinary seven-bit number. With $q=64-k$, $1\le k\le64$, the top bit alone answers “at least $k$?” With the **equal** code and $q=r$, $0\le r<64$, the same bit answers “within Hamming distance $r$?” A score of 64 is representable. Two successive scores of 64 wrap to zero.

In the [polynomial reading](native_counters.md#from-the-switch-rule-to-a-number), each symbol adds $2X+2(2-X)=4$ before losses. The 64 additions total 256, zero in the 2 × 8 group. Each loss changes the reading by $-X(2-X)=(X-1)X(2-X)$ since $X^2=0$. This is precisely the weight of the switch at M. A missing decrement increments the stored number.

### Reuse, length and scope

* **Accumulate:** another block starts from $q'$. Modulo 128 the sum is exact for every start. To restore a measurement without reading its value, replay the operands with one side complemented in the distance code. The two blocks together add 64. Two isolated drives at the top left then send one east, toggling the top right bit and restoring the top left. This returns the whole field to its starting value, at the cost of a faithful replay and two drives. The first answer must be used before erasure.
* **Change length:** on a 2 × $h$ strip use $N=2^{h-2}$ symbols, $h\ge2$. With the same initialization the left column restores. The side inputs contribute $N$ at each of $h-2$ higher rows, so $q'=q+D-hN\bmod 2N$. For even $h$ the offset vanishes. For odd $h$ add $N$ to the initial bias to cancel it. A partial block needs separate accounting or padding with symbols guaranteed to contribute zero. The 640-tick limit applies to each native run.
* **What disappears:** two streams with the same score leave the same entire field for a fixed start. It cannot identify which positions differed. One lost or retimed launch can change the result, including the phase of subsequent symbols. Neither the score nor the top bit certifies correct encoding.

## 4. Which predicates can the same counter accumulate?

The three score encodings suggest a more general question. Pick one Boolean function of two inputs before the block begins. Can the seven bits count the positions where it is true, with the two operands still arriving independently?

Use three possible first slots, then the common second visit in slot 3. A chooses a slot $f(a)$, B chooses $g(b)$. The predicate that increments the counter is exactly $[f(a)=g(b)]$. Its four-entry truth table has a simple classification:

* Zero or four true entries: choose different constant slots or the same constant slot.
* One true entry: assign its two inputs the same slot. Give the other two inputs distinct unused slots.
* Two true entries: a row or column is a test of one input against a constant. A diagonal is equality or inequality. Two slots suffice.
* Three true entries: impossible directly. Three equalities force all four slot choices equal. More available slots cannot change that.

So **12 tables have direct codes**. For the other four count the sole false pair instead, start at 63, and read the seven bits with inverted polarity. If $F$ positions fail, the physical value is $63+F\le127$ and its seven-bit complement is $127-(63+F)=64-F$. This covers all 16 with one pass per chosen predicate. The output polarity is a fixed readout choice. For just “at least $k$ successes?” preload $k-1$ in the failure counter and read the top bit active low.

This operation reduces a sequence to a count. The [earlier reusable gates](ca_program_synth.md) answered individual Boolean questions at chosen ticks. Here the only requested output arrives after an entire block, and the observer never has to count intermediate answers.

## Decisions from the constraints

1. **Location versus sum (1–3, 6–8).** Use one launch per port for a log. Use repeated losses at a known location with a long carry path for arithmetic. The requirements for unique decoding differ.
2. **Sharing versus interference (4–5).** For independent measurements keep every local event on or after the reference. For a timestamp deliberately sweep decreasing labels across the reference. The early-event control separates these behaviours.
3. **Useful comparison versus hidden work (9–12).** Compile the reference alone, admit the query at one port, and charge every copy. Check the top bit against a direct population count. Comparing already packed words is an especially strong conventional baseline.

These constructions resolve two assumptions that would otherwise discard useful designs: that the input log is always necessary, and that repeated losses always destroy the quantity of interest. They assume synchronous unit delays, correct initialization and complete drain. The arguments are hand proofs; the finite tests are recorded [separately](native_possibility_turbo.md).
