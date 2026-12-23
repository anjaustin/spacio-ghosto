# One adder, three ways: gates, a column of switches, and lookup tables

**Design, predictions and decision rules, written 23 December 2026 before the tool was changed or anything run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The adder](adder.md) was built from gates: nine to a bit, 18 switches to a bit, 528 ticks at 21 bits. [Read only where a gate can act](adder_sparse.md), it is checked at about the cost of answering. It answers in 320 ns at 21 bits, 400 times slower than C.

Two things have been said since and not measured. One: the rule is itself addition, a pulse flips a switch and goes on one way or the other, so a column of switches should add with a switch a bit and no gates. Two: the reference the checker assembles from the gate files is already a network of lookup tables, so the whole could be ported to tables, of any size.

The question under both: what does the pulse mechanism give that a table does not, and at what cost.

## What is built

The same function three ways: a + b + carry in, on w bits.

**Gates.** As before, at strides 12 and 4, w up to 21.

**A column.** One grid, one site wide and w + 1 tall. A pulse at a site that holds 0 flips it and goes north to the next site; at a site that holds 1 it flips it and leaves east. So a site holds the complement of a bit, and going north is the carry. The switches start as the complement of a, with the top site 1. A pulse goes into site i at tick 0 if bit i of b is 1, and into site 0 at tick 1 if the carry in is 1. The sum is the complement of the final switches. No links, no taps, w + 3 ticks. Here a is the starting state, which the checker is given.

Its part is the single switch, and the reference is the rule applied by separate code in the tool, not a gate file. Its places would be most of its site-ticks, so it is read whole: every site on every tick.

**Tables.** A network of lookup tables evaluated by the tool, outside the runtime: each part has k inputs, a table of 2^k entries and a list of where its inputs come from. Five forms:

* L2: the nine gates a bit as nine 2-input tables, the tables being the gate files' own answers;
* L3: a full adder as one table of 8 entries, two bits out;
* L5, L9, L17: slices of 2, 4 and 8 bits as one table of 32, 512 and 131,072 entries, the carry passing from slice to slice; what is left over at the top is one smaller slice.

Every table larger than a gate's is made by running the gate files' tables on every one of its entries, and checked against a + b + carry in on every entry. Two evaluators: one case at a time by lookup; and 128 cases at once on NEON, each table worked as a tree of selections, for tables of up to 512 entries.

What a table network leaves behind, in place of an exhaust, is its **trace**: the index each part read.

## What is measured

**Soundness.** Column and every table form: every case for w = 1 to 8; 100,000 drawn and eight named for w = 9 to 31. Column: the sum, every exit, the presence of a pulse at every site on every tick, the final switches, against the reference; NEON and scalar. Tables: the sum, by both evaluators. Gates were done.

**Where each stops.** The widest column the runtime will build and which call refuses the next. Cases here are held in 64 bits, so nothing is run past 31 bits.

**Size.** Sites, ticks, links, pulses; bytes of description, written out and counted; cases that prove the parts (the entries of the distinct tables; 16 for the gate files; 2 for a switch).

**Time.** At every width, in one session, ns a case: gates, answer and answer with places, both strides; column, answer and answer with everything read, and its checker; each table form, by lookup, by lookup keeping the trace, and on NEON; turning 128 cases into the per-bit form NEON works on, by itself; a + b in C. Medians of nine, three runs.

**Faults: what one case reveals.** For a fault that gives a wrong sum on some case run, each case run is one of: the run fails; the sum is wrong; the sum is right but the evidence differs; nothing differs. The **reveal rate** of a level of evidence is the share of (harmful fault, case) pairs where that level shows something. Levels, runtime wholes: the sum alone; with the final switches; with those and the places; the sum with the whole exhaust. Tables: the sum alone; with the trace. A failed run counts as revealed at every level.

* Gates: every one-element change on every case at 1 and 2 bits, stride 12; 200,000 drawn changes on 128 drawn cases each at 8 and 21 bits, stride 12.
* Column: every one-element change (remove, move or add a pulse; add a link) on every case at 1, 2 and 3 bits, and on 128 drawn cases at 8, 21 and 31 bits.
* Tables, forms L2, L3, L9 and L17: every one-element change (flip one bit of one entry; take one input of one part from any other input or earlier part; take one output from anywhere else) on every case at 1 and 2 bits and on 128 drawn cases at 8 and 21 bits.

The fault sets differ because the things differ. Rates are compared; counts are not.

Also counted: faults with a right sum on every case run that the evidence shows on some case, and those it shows on none.

**A third witness.** Python, sharing no code with the tool, runs the column in the research simulator: every case for w = 1 to 3, 64 at w = 8, 8 at w = 21 and 31. Sum, final switches and every exit must match.

## Predictions

1. **The column is sound**: every case has the right sum, the reference's exits, pulses and final switches; none fails; NEON and scalar agree. *Firm.*
2. **The column is w + 1 sites, w + 3 ticks, w + 1 pulses and no links**, and the runtime builds it to 383 bits, refusing 384 at `sg_grid`. *Firm.*
3. **The column answers at 21 bits in under 40 ns a case**, an eighth of the gates' 320, and more than ten times C's 0.78. *Tentative.*
4. **The column's time is no worse than a straight line**: 20 bits under 2.5 times 10 bits. *Tentative.*
5. **Every table form is sound**, by both evaluators, and every larger table equals the gate files' tables run on each of its entries. *Firm.*
6. **Every table form answers faster than the gates at 21 bits and slower than C**; by lookup, L9 is faster than L3. *Tentative.*
7. **The best table form is faster than the column** at 21 bits. *Tentative.*
8. **In the gates, evidence reveals more than the sum does**: with final switches and places, the reveal rate is at least 1.3 times the sum's alone, at 1, 2, 8 and 21 bits. *Tentative.*
9. **In the column, it does not**: the sum alone reveals at least 95% of what the sum with the whole exhaust reveals, at every width. Every pulse counts in a counter, so a wrong pulse is a wrong sum. *Tentative.*
10. **In the tables, the trace adds less than the places add to the gates**: at 21 bits, for L3 and L9, the reveal rate with the trace is under 1.3 times the sum's alone. For L2 it is more than for L3. *Tentative.*
11. **Large tables hide faults from the cases run**: at 21 bits on 128 cases, more than 90% of L17's one-element changes change nothing on any case. *Firm.*
12. **Python agrees** on every column case it runs. *Firm.*

## What would change the conclusion

* If the column is not faster than the gates, the claim that the rule adds natively is worth nothing in practice.
* If evidence reveals as much more in the tables as in the gates, the pulse mechanism is not what makes the evidence useful, and the port loses nothing.
* If evidence reveals nothing more in the gates either (prediction 8 fails), the exhaust's worth is not in revealing faults on cases that come out right, and what it is for has to be said again.
* If prediction 9 fails, a counter does hide wrong pulses, and how is reported.

## Results

*Run 23 December 2026. The text above is as frozen: SHA-256 `d081938523c87824052ac1fb01193e7be5d1c12f347c7238b2f64e3f1a3ae493`.*

**Controls.** The gate tool, changed to carry a column and a general sweep, still gives byte for byte the `sound`, `faults`, `paired`, `sparse` and `dump-places` output it gave before. NEON and scalar agree on every column soundness line (31 of 31) and on the two repeated fault sweeps.

**Departures.**

* *Added after freezing:* 128 drawn cases on the widest column, 383 bits, run straight through the runtime and compared with addition done a word at a time. The design said nothing past 31 bits would be run.
* *The timing session was run twice.* The first showed the gates answering in 411 ns where every earlier session had 320. The cause was mine: a change made for the column had slowed the gates' own path. Old and new tools side by side gave 320 and 402 three times over; with the change mended, 324. The first session's times are discarded. Eight of the jobs already run were repeated on the mended tool with identical output.
* The gates' times come from `adder time-sparse`, run in the same loop as `three time`, not from one process.
* A table network's checker was not timed apart: it is the lookup that keeps the trace, and a comparison.
* Where a slice is wider than the adder, the form is one table of the whole width: L9 and L17 are the same thing up to 4 bits.

| | Prediction | Result |
|---|---|---|
| 1 | The column is sound | **Held.** 2,474,944 cases, widths 1 to 31: every one with the right sum, the rule's exits, pulses and final switches; none failed. |
| 2 | w + 1 sites, w + 3 ticks, w + 1 pulses, no links; builds to 383 bits | **Held.** Refused at 384 by `sg_grid`. At 383 bits, 128 of 128 drawn cases right. |
| 3 | The column answers 21 bits in under 40 ns, an eighth of the gates, over ten times C | **Held.** 19.1 ns: a seventeenth of the gates' 324.6, and 24.4 times C's 0.78. |
| 4 | The column's time is no worse than a straight line | **Held.** 20 bits costs 1.55 times 10 bits. |
| 5 | Every table form is sound, and every table is the gate files' tables run on each entry | **Held.** 12,374,720 cases over five forms and 31 widths, all right by lookup and, where the tables allow, 128 at once. Every entry of every table also equals a + b + carry. |
| 6 | Every table form faster than the gates and slower than C; L9 faster than L3 by lookup | **Held.** 228.8, 53.8, 34.1, 29.5 and 27.4 ns by lookup at 21 bits. |
| 7 | The best table form is faster than the column | **Failed.** The column, 19.1 ns, is faster than every table form; the best is L17 at 27.4. |
| 8 | In the gates, evidence reveals at least 1.3 times what the sum reveals | **Held.** 1.49, 1.53, 1.60, 1.59 times at 1, 2, 8 and 21 bits. |
| 9 | In the column, the sum alone reveals at least 95% of what the whole exhaust adds | **Held.** 100%, at every width: nothing is revealed by the exhaust, the pulses or the switches that the sum does not reveal. |
| 10 | The trace adds under 1.3 times for L3 and L9; more for L2 than L3 | **Held.** 1.00 for L3 and L9; 1.64 for L2 at 21 bits. |
| 11 | Over 90% of L17's changes change nothing on 128 cases | **Held.** 99.4% at 21 bits. |
| 12 | Python agrees | **Held.** 248 of 248 column cases. |

## Size, at 21 bits

| | Gates | Column | L2 | L3 | L5 | L9 | L17 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Parts | 189 gates | 22 switches | 189 | 21 | 11 | 6 | 3 |
| Sites | 378 | 22 | | | | | |
| Ticks | 528, or 184 at stride 4 | 24 | | | | | |
| Links | 747 | 0 | | | | | |
| Description, bytes | 8,832 | 157 | 1,025 | 213 | 217 | 682 | 264,345 |
| Cases that prove the parts | 16 | 2 | 16 | 8 | 40 | 520 | 133,120 |

The column builds to 383 bits, the gates to 21, on the same plane of 384 sites. L17's tables are 133,120 entries, a quarter of a megabyte, for three parts.

## Time

NEON host, ns a case, the median of three runs of medians of nine. The machine was busier than in earlier sessions: 71 of 1,606 figures spread more than 20% across the three runs, the widest 174%. Gates and column run 128 cases at once in the runtime; "lookup" is one case at a time; "at once" is 128 cases on NEON, each table a tree of selections.

| Width | Gates, answer | Gates, with places | Gates, stride 4 | Column, answer | Column, all read | Column, checker | L2 lookup | L2 at once | L3 lookup | L3 at once | L5 lookup | L9 lookup | L17 lookup | C |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 22.7 | 23.4 | 21.5 | 6.6 | 8.2 | 7.0 | 12.8 | 4.7 | 2.8 | 4.3 | 2.8 | 2.8 | 2.8 | 0.79 |
| 4 | 64.8 | 67.2 | 61.3 | 8.6 | 13.3 | 12.9 | 44.6 | 13.8 | 7.9 | 13.0 | 6.0 | 5.7 | 5.6 | 0.79 |
| 8 | 124.2 | 132.4 | 116.0 | 10.9 | 19.9 | 20.3 | 90.1 | 25.7 | 15.9 | 23.9 | 11.8 | 10.6 | 10.7 | 0.78 |
| 16 | 248.4 | 267.6 | 236.7 | 16.0 | 34.8 | 37.1 | 178.5 | 49.9 | 38.6 | 46.3 | 24.5 | 21.0 | 20.3 | 0.79 |
| 21 | 324.6 | 350.0 | 303.9 | 19.1 | 46.9 | 48.0 | 228.8 | 65.1 | 53.8 | 60.1 | 34.1 | 29.5 | 27.4 | 0.78 |
| 31 | n/a | n/a | n/a | 26.2 | 74.2 | 76.2 | 331.7 | 96.0 | 90.5 | 88.1 | 52.1 | 42.9 | 40.4 | 0.78 |

* **The column is 17 times faster than the gates** at 21 bits (19.1 against 324.6 ns) on 17 times fewer sites, and 24 times slower than C.
* **Reading every site of the column on every tick costs 46.9 ns**, and its checker 48.0: a checked sum in 94.9 ns, where the gates read at their places take 937.1.
* **Tables get faster as they get larger, then stop**: 53.8, 34.1, 29.5, 27.4 ns for 3, 5, 9 and 17 inputs. From L9 to L17 the table grows 256 times and the time falls by 7%.
* **128 at once helps small tables only**, and is mostly the cost of turning cases into per-bit form: that alone is 57.5 ns a case at 21 bits, of L3's 60.1. L2 falls from 228.8 to 65.1; L9 rises from 29.5 to 117.0.
* On scalar the column answers in 291.0 ns at 21 bits; the tables are unchanged, being the same code.

## What one case reveals

For each change that gives a wrong sum on some case run: the share of its cases on which a level of evidence shows something. A failed run counts at every level.

**Runtime wholes.**

| | Changes that run | Harmful | The sum alone | With final switches | With those and the places | The sum with the whole exhaust | Evidence over sum | Harmless, shown by switches, places or a failure | Harmless, shown only by the whole exhaust | Harmless, shown by nothing |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Gates, 1 bit, every change, every case | 398,655 | 29,935 | 27.9% | 41.2% | 41.5% | 41.5% | 1.49 | 58,229 | 0 | 310,491 |
| Gates, 2 bits, every change, every case | 3,525,903 | 188,080 | 27.0% | 41.3% | 41.4% | 41.4% | 1.53 | 365,129 | 0 | 2,972,694 |
| Gates, 8 bits, drawn | 154,887 | 57,932 | 29.6% | 47.3% | 47.3% | 47.3% | 1.60 | 80,880 | 0 | 16,075 |
| Gates, 21 bits, drawn | 155,255 | 57,837 | 29.7% | 47.2% | 47.2% | 47.2% | 1.59 | 80,930 | 0 | 16,488 |
| Column, 1 bit, every change, every case | 42 | 31 | 54.8% | 54.8% | 54.8% | 54.8% | 1.00 | 4 | 0 | 7 |
| Column, 2 bits, every change, every case | 138 | 105 | 46.8% | 46.8% | 46.8% | 46.8% | 1.00 | 10 | 0 | 23 |
| Column, 3 bits, every change, every case | 340 | 263 | 41.5% | 41.5% | 41.5% | 41.5% | 1.00 | 18 | 0 | 59 |
| Column, 8 bits, every change, 128 cases | 5,355 | 3,903 | 30.5% | 30.5% | 30.5% | 30.5% | 1.00 | 103 | 0 | 1,349 |
| Column, 21 bits, every change, 128 cases | 145,222 | 69,049 | 23.1% | 23.1% | 23.1% | 23.1% | 1.00 | 978 | 0 | 75,195 |
| Column, 31 bits, every change, 128 cases | 609,312 | 245,698 | 20.6% | 20.6% | 20.6% | 20.6% | 1.00 | 2,175 | 0 | 361,439 |

**Tables.** The evidence is the trace.

| Form | Width | Cases | Changes | Harmful | The sum alone | With the trace | Trace over sum | Harmless, shown by the trace | Shown by nothing | Share shown by nothing |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| L2 | 1 | 8 | 146 | 143 | 32.7% | 47.6% | 1.46 | 2 | 1 | 0.7% |
| L2 | 2 | 32 | 532 | 529 | 31.0% | 47.9% | 1.55 | 2 | 1 | 0.2% |
| L2 | 8 | 128 | 8,224 | 8,221 | 29.6% | 48.0% | 1.63 | 2 | 1 | 0.0% |
| L2 | 21 | 128 | 56,506 | 56,503 | 29.5% | 48.3% | 1.64 | 2 | 1 | 0.0% |
| L3 | 1 | 8 | 30 | 30 | 29.2% | 29.2% | 1.00 | 0 | 0 | 0.0% |
| L3 | 2 | 32 | 70 | 70 | 42.9% | 42.9% | 1.00 | 0 | 0 | 0.0% |
| L3 | 8 | 128 | 856 | 856 | 49.2% | 49.2% | 1.00 | 0 | 0 | 0.0% |
| L3 | 21 | 128 | 5,770 | 5,770 | 50.3% | 50.3% | 1.00 | 0 | 0 | 0.0% |
| L9 | 1 | 8 | 30 | 30 | 29.2% | 29.2% | 1.00 | 0 | 0 | 0.0% |
| L9 | 2 | 32 | 137 | 137 | 17.1% | 17.1% | 1.00 | 0 | 0 | 0.0% |
| L9 | 8 | 128 | 3,127 | 1,567 | 18.6% | 18.6% | 1.00 | 0 | 1,560 | 49.9% |
| L9 | 21 | 128 | 6,635 | 5,860 | 35.3% | 35.3% | 1.00 | 0 | 775 | 11.7% |
| L17 | 1 | 8 | 30 | 30 | 29.2% | 29.2% | 1.00 | 0 | 0 | 0.0% |
| L17 | 2 | 32 | 137 | 137 | 17.1% | 17.1% | 1.00 | 0 | 0 | 0.0% |
| L17 | 8 | 128 | 1,180,145 | 1,649 | 15.5% | 15.5% | 1.00 | 0 | 1,178,496 | 99.9% |
| L17 | 21 | 128 | 1,195,629 | 6,741 | 27.9% | 27.9% | 1.00 | 0 | 1,188,888 | 99.4% |

* **In the gates, one case reveals a harmful change 30% of the time by its sum and 47% with the evidence.** Nearly all of that is the final switches: at 21 bits 47.2% with them, 47.2% with the places as well, and the whole exhaust adds nothing to that.
* **In the column, evidence reveals nothing the sum does not.** The sum is the final switches, and every pulse counts: a pulse too many, too few or in the wrong place is a different total.
* **In tables of three inputs or more, the trace reveals nothing the sum does not.** Each part's output goes straight into the sum or into a carry that changes it.
* **In the gates as tables (L2), the trace reveals as much as the evidence does in the gates as pulses**: 1.64 times the sum at 21 bits, against 1.59.
* **Large tables hide faults.** At 21 bits 99.4% of L17's one-element changes touch an entry no case of 128 reads; for L9, 11.7%; for L3 and L2, none or one.

## What this shows

* **The rule adds, and far better than gates built on it.** A column is a switch a bit, a tick a bit, no links, 157 bytes, and 17 times faster than the gates. It fills the plane at 383 bits where the gates stop at 21.
* **The column is faster than every table form tried**, including a table of 131,072 entries. That was predicted the other way.
* **It is still 24 times slower than C.**
* **What evidence is worth depends on masking, not on pulses.** Where a wrong value inside can be covered by what comes after, as in a net of gates, evidence beyond the answer reveals half as much again; and it does so whether the gates are pulses or tables. Where nothing inside is covered, as in a counter or a table that feeds the sum directly, the answer already shows everything the evidence would.
* **So the port to tables loses nothing that this measure sees.** By the rule frozen above, the pulse mechanism is not what makes the evidence useful here. The earlier finding that a stray pulse always leaves a mark is about the mechanism's own faults; a table network has no stray pulses to leave marks, and no such fault to catch.
* **What tables cost is cover.** A fault in a table shows only on a case that reads that entry. The larger the table, the more of it a given set of cases never reads.

## Limits

* The fault sets differ: pulses and links in the runtime, entries and wiring in the tables. Rates are compared across them; they are not the same faults.
* "Harmful" is judged on the cases run: every case at 1 to 3 bits, 128 drawn elsewhere. A change that is wrong only on a case not run counts as harmless here.
* The column takes a as its starting switches. It is an accumulator, not a part that hands its answer on as a pulse; joining it to other parts was not tried.
* The table evaluators are this tool's, written plainly. A faster one is possible; the per-bit forming in particular is a simple loop. The comparison with C is against a call the compiler cannot see into.
* One fault at a time. One machine, and a busy one for the timings.
* An adder only. A counter is the best case for a column of switches; what the rule does natively beyond counting was not asked.
