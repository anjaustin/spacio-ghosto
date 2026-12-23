# An adder from gates: the first whole too large to list, and the curves on the way

**Design, predictions and decision rules, written 22 December 2026 before the tool was written or anything run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

Every whole so far was run on every case. [The join](join.md), [the join beyond a chain](join_nets.md) and [its red team](join_redteam.md) say a whole can be checked against a reference assembled from its parts' own files. Nothing has yet depended on that. And [no cost has been measured as a curve](bench_gaps.md): each has two or three points.

## What is built

A ripple-carry adder of width w: inputs a and b of w bits and a carry in, 2w + 1 input bits; answers w sum bits and a carry out.

The sixteen gate files have no exclusive-or. A full adder is nine gates from four files: b1 (a AND NOT b), b3 (b AND NOT a), b5 (AND), b8 (OR).

* x = (a AND NOT b) OR (b AND NOT a), three gates
* sum = (x AND NOT c) OR (c AND NOT x), three gates
* carry out = (a AND b) OR (c AND x), three gates

Each gate is on its own grid of two sites. A gate's **level** is one more than the highest level among the gates it reads; a gate reading only inputs is at level 1. A gate at level L starts at tick S(L - 1), where S is the **stride**. Gates on one level work in the same ticks, which no join so far has had. The carry leaves bit i at level 2i + 2 (bit 0 at level 4), so the adder has 2w + 2 levels and runs S(2w + 1) + 12 ticks. Joins are links from a tap to each place the reading gate's file puts a pulse for that input, as before.

The wholes are made straight in the runtime, since a cell file holds at most 8 grids, 7 input bits and 128 links.

Two strides: **12**, a gate's own window, as in every join so far; and **4**, the least that puts each reading after the tap it reads, so that gates on neighbouring levels overlap in time.

From the limits of the runtime (384 sites, 640 ticks, 2,048 links), by arithmetic and not yet by measurement: 18 sites a bit allow 21 bits, which is 43 input bits and 2^43 cases.

## What is measured

**Soundness.** For w = 1 to 8, every case (131,072 at w = 8). For w = 9 up to the widest that builds, 100,000 cases from a fixed generator and eight named ones (all zeros, all ones, the longest carry both ways, alternating bits). For every case: the answer against a + b + carry in; the whole exhaust, read at every site on every tick, against the one assembled from the four gate files' own exhausts; every switch ending as it started. NEON and scalar.

**Where it stops.** The first width that does not build at each stride, and which call of the runtime refuses it.

**Curves, at every width and both strides:** sites, ticks, links and input pulses; the size of the description in bytes, counted as a cell file would store it (2 a grid, 6 a conditional pulse, 8 a link, 4 a tap, a bit a site), and of the list of gates alone (5 bytes a gate); time to build; time a case for the answer alone, for the answer with the whole exhaust, and for the checker to assemble the reference and compare; time a case for a + b in C. Medians of nine, three runs, NEON and scalar. The cost of proof: the cases of the files used, against the cases of the whole.

**Faults.** A change is one element wrong: a pulse or a link deleted, a pulse moved, a link's source or its delivery moved, a pulse added on every case, a link added. For w = 1 and 2 at stride 12, every change on every case. For w = 4, 8, 16 and the widest, at both strides, 200,000 changes drawn from a fixed generator (kind first, each as likely as another, then the element and the place), each run on 128 cases drawn with it. A run at a time, as the red team asked: is the sum wrong on a case whose own exhaust is the reference for that case?

**A third witness.** A Python program sharing no code with the tool rebuilds the adder's description as the tool wrote it and runs it in the research simulator: every case for w = 1 to 3, 64 cases at w = 8 and 8 at the widest, both strides. Answers, final switches and every exit must match.

## Predictions

1. **Sound at stride 12** at every width that builds, on every case tried. *Firm.*
2. **Sound at stride 4.** *Weak:* gates overlapping in time have not been joined before.
3. **It builds to 21 bits and stops at 22**, at both strides, refused for sites. *Firm,* being arithmetic.
4. **No wrong sum passes a run.** In no change, exhaustive or drawn, is the sum wrong on a case whose own exhaust is untouched. *Weak.*
5. **The description grows in a straight line.** Bytes for each bit at w = 20 are within 5% of bytes for each bit at w = 10. *Firm.*
6. **Time with the exhaust grows as the square of the width**, being sites times ticks: a case at w = 20 costs between 3 and 5 times a case at w = 10, at stride 12 on NEON. *Weak.*
7. **Stride 4 is at least twice as fast as stride 12** with the exhaust at w = 21 on NEON. *Weak.*
8. **C is more than 10,000 times faster** than the answer with the exhaust at w = 21, stride 12, NEON. *Weak:* it was 22 to 65 times for the small cells against C run twice.
9. **The proof stays at 16 cases**, four files of four cases, at every width, while the whole has 2^(2w+1).
10. **The Python recount agrees on every case.** *Firm.*

## Decision rules

* If 1 holds to a width whose cases cannot be listed, and 4 holds, the project has its first whole that is checked by its parts and not by its table. The curves then say what that costs.
* If 1 fails, the join does not survive gates sharing ticks or this depth, and the width where it fails is the limit.
* If 2 fails and 1 holds, a part needs its own window, and depth costs 12 ticks a level.
* **The rule that ends the line:** if 4 fails, a wrong sum passes unseen at a size where no table can catch it.
* If 3 fails low, the limit that refuses is the first wall, and is named.

---

# Results

Frozen text above: SHA-256 `be26d1a102ae45a6a7a1b0e6b771f05ca4679b9ac34fd33b9854b6a98fb2bec9`, taken before the tool was written.

Run on 22 December 2026 with [adder.c](../experiments/adder/adder.c) and [adder.py](../experiments/adder/adder.py). Apple M4, Apple Clang, `-O2`. Outputs in `experiments/adder/`: [out-limit.txt](../experiments/adder/out-limit.txt), [out-sound.txt](../experiments/adder/out-sound.txt), [out-faults.txt](../experiments/adder/out-faults.txt), [out-recount.txt](../experiments/adder/out-recount.txt), [out-time.jsonl](../experiments/adder/out-time.jsonl), [out-negative.txt](../experiments/adder/out-negative.txt).

**A correction to the frozen text.** It says the carry leaves bit i at level 2i + 2. It leaves at level 2i + 4. The totals it gives, 2w + 2 levels and S(2w + 1) + 12 ticks, are right, and are what was built.

## Predictions

| | Prediction | Result |
|---|---|---|
| 1 | Sound at stride 12 | **Held.** 1,474,864 cases at widths 1 to 21: every one has the right sum, the assembled exhaust and the starting switches. |
| 2 | Sound at stride 4 | **Held.** 1,474,864 cases, the same. |
| 3 | Builds to 21 bits, stops at 22, for sites | **Held.** At both strides `sg_grid` refuses the 22-bit adder: 396 sites against 384. |
| 4 | No wrong sum passes a run | **Held.** 0 changes, of 3,924,558 that run in the exhaustive sweeps and 1,227,124 drawn. |
| 5 | The description grows in a straight line | **Held.** 420.5 bytes a bit at 10 bits, 420.4 at 20. |
| 6 | Time with the exhaust grows as the square | **Held.** A case at 20 bits costs 4.08 times a case at 10. |
| 7 | Stride 4 at least twice as fast | **Held.** 2.74 times at 21 bits with the exhaust. |
| 8 | C more than 10,000 times faster | **Failed.** 7,411 times at 21 bits, stride 12, with the exhaust. |
| 9 | The proof stays at 16 cases | **Held**, by construction: four files of four cases at every width. The whole at 21 bits has 2^43 = 8,796,093,022,208. |
| 10 | The Python recount agrees | **Held.** 480 of 480 cases, both strides, widths 1, 2, 3, 8 and 21. |

By the decision rules: 1 holds to 21 bits, whose 2^43 cases cannot be listed, and 4 holds. **This is the project's first whole checked by its parts and not by its table.** No rule that ends the line is met.

## Soundness

For widths 1 to 8, every case: 8, 32, 128, 512, 2,048, 8,192, 32,768 and 131,072. For widths 9 to 21, 100,000 drawn and eight named, at each. All 42 lines, both strides, have every count equal to the cases and no failed run. NEON and scalar give the same 42 lines.

At stride 4 a gate begins 4 ticks after the gates it reads, inside their 12-tick windows. Gates on one level share their ticks at both strides. Neither changes what any gate does.

**A check that the check can fail.** With one gate's value turned over when the reference is assembled, the 4-bit adder has the files' sum on 0 of 512 cases and the assembled exhaust on 0 of 512.

## Where it stops

| Stride | Widest that builds | Refused at | By | Sites | Ticks | Links |
|---:|---:|---:|---|---:|---:|---:|
| 12 | 21 | 22 | `sg_grid`: circuit capacity exceeded | 396 of 384 | 552 of 640 | 783 of 2,048 |
| 4 | 21 | 22 | `sg_grid`: circuit capacity exceeded | 396 of 384 | 192 of 640 | 783 of 2,048 |

Sites are the first wall. At stride 12 ticks would be the next: 24 bits need 600 and 26 need 648.

## The curves: size

| Width | Input bits | Gates | Levels | Sites | Links | Input pulses | Ticks, stride 12 | Ticks, stride 4 | Description, bytes | Gate list, bytes | Cases to prove the files | Cases of the whole |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 3 | 9 | 4 | 18 | 27 | 27 | 48 | 24 | 423 | 45 | 16 | 2^3 |
| 2 | 5 | 18 | 6 | 36 | 63 | 45 | 72 | 32 | 843 | 90 | 16 | 2^5 |
| 4 | 9 | 36 | 10 | 72 | 135 | 81 | 120 | 48 | 1,683 | 180 | 16 | 2^9 |
| 8 | 17 | 72 | 18 | 144 | 279 | 153 | 216 | 80 | 3,364 | 360 | 16 | 2^17 |
| 12 | 25 | 108 | 26 | 216 | 423 | 225 | 312 | 112 | 5,045 | 540 | 16 | 2^25 |
| 16 | 33 | 144 | 34 | 288 | 567 | 297 | 408 | 144 | 6,726 | 720 | 16 | 2^33 |
| 20 | 41 | 180 | 42 | 360 | 711 | 369 | 504 | 176 | 8,407 | 900 | 16 | 2^41 |
| 21 | 43 | 189 | 44 | 378 | 747 | 387 | 528 | 184 | 8,828 | 945 | 16 | 2^43 |

Every count is a straight line in the width: 9 gates, 18 sites, 36 links, 18 input pulses and about 420 bytes a bit. The whole's cases multiply by four with each bit.

## The curves: time

Nanoseconds a case, 128 cases a pass, medians of nine, the middle of three runs. The widest spread among the three runs of any figure is 15.4%.

**NEON, stride 12**

| Width | Build, ns | Answer alone | With the exhaust | Checker | C | Answer / C | With exhaust / C |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 5,000 | 21.9 | 37.9 | 37.1 | 0.78 | 28 | 49 |
| 2 | 5,600 | 32.0 | 81.6 | 81.3 | 0.78 | 41 | 105 |
| 4 | 7,300 | 62.1 | 259.0 | 178.9 | 0.78 | 80 | 333 |
| 8 | 10,700 | 113.7 | 891.0 | 446.5 | 0.77 | 147 | 1,151 |
| 12 | 13,300 | 178.1 | 1916.4 | 814.8 | 0.77 | 230 | 2,474 |
| 16 | 15,350 | 243.0 | 4319.1 | 1292.6 | 0.77 | 314 | 5,585 |
| 20 | 18,650 | 296.5 | 5321.1 | 1841.8 | 0.78 | 382 | 6,862 |
| 21 | 19,200 | 313.7 | 5740.2 | 2014.8 | 0.77 | 405 | 7,411 |

**NEON, stride 4**

| Width | Build, ns | Answer alone | With the exhaust | Checker | C | Answer / C | With exhaust / C |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 5,100 | 20.3 | 28.9 | 33.6 | 0.78 | 26 | 37 |
| 2 | 5,450 | 30.9 | 52.7 | 68.0 | 0.78 | 40 | 68 |
| 4 | 6,600 | 57.8 | 128.5 | 145.3 | 0.78 | 74 | 165 |
| 8 | 8,700 | 110.2 | 392.6 | 313.7 | 0.78 | 142 | 507 |
| 12 | 11,600 | 164.8 | 733.6 | 521.5 | 0.78 | 212 | 943 |
| 16 | 14,150 | 225.4 | 1439.8 | 775.8 | 0.78 | 291 | 1,856 |
| 20 | 17,200 | 280.9 | 1926.6 | 1037.5 | 0.78 | 360 | 2,467 |
| 21 | 18,000 | 297.3 | 2096.1 | 1114.8 | 0.78 | 383 | 2,700 |

**Scalar, stride 12**

| Width | Build, ns | Answer alone | With the exhaust | Checker | C | Answer / C | With exhaust / C |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 5,000 | 472.3 | 755.9 | 36.7 | 0.78 | 604 | 966 |
| 2 | 5,650 | 760.2 | 1569.5 | 82.0 | 0.78 | 976 | 2,015 |
| 4 | 7,200 | 1369.1 | 4830.5 | 178.5 | 0.78 | 1,764 | 6,223 |
| 8 | 10,900 | 2562.5 | 13986.3 | 446.9 | 0.78 | 3,305 | 18,038 |
| 12 | 13,400 | 3839.4 | 28112.5 | 814.8 | 0.78 | 4,946 | 36,218 |
| 16 | 15,800 | 5505.1 | 48116.4 | 1291.0 | 0.78 | 7,103 | 62,086 |
| 20 | 18,500 | 6917.6 | 70929.7 | 1850.4 | 0.78 | 8,863 | 90,877 |
| 21 | 19,300 | 7309.0 | 77614.1 | 2020.7 | 0.78 | 9,426 | 100,096 |

All 21 widths, both strides, both backends and all three runs are in the output.

* **The answer alone grows in a straight line**, about 14.6 ns a bit on NEON: 21.9 ns at 1 bit, 313.7 at 21.
* **The exhaust grows as the square**, since every site is read on every tick: 37.9 ns at 1 bit, 5,740 at 21 at stride 12. At 21 bits the exhaust costs 18.3 times the answer.
* **Stride 4 cuts the ticks to 184 from 528** and the time with the exhaust to 2,096 ns.
* **The checker costs 2,015 ns a case** at 21 bits, stride 12, to assemble the reference and compare; 1,115 at stride 4.
* **C adds in 0.77 ns** through a call the compiler cannot see into, at every width. It is 405 times faster than the answer alone at 21 bits and 7,411 times faster than the answer with the exhaust; 2,700 at stride 4.
* On scalar the answer with the exhaust is 77,614 ns at 21 bits, 13.5 times NEON.

## Faults

| | Changes tried | Refused | That run | With a wrong sum on some case | With a wrong sum on a case whose exhaust is untouched | Such cases | With a wrong switch, right sum, exhaust untouched | Such cases | With the exhaust differing | With a failed run | With nothing differing |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Every change, 1 bit, 8 cases | 817,317 | 418,662 | 398,655 | 29,935 | 0 | 0 | 15 | 42 | 87,915 | 5,579 | 310,491 |
| Every change, 2 bits, 32 cases | 7,164,225 | 3,638,322 | 3,525,903 | 188,080 | 0 | 0 | 30 | 336 | 552,695 | 34,366 | 2,972,694 |
| Drawn, 4 bits, stride 12 | 200,000 | 45,618 | 154,382 | 58,759 | 0 | 0 | 4 | 208 | 138,801 | 7,791 | 15,565 |
| Drawn, 8 bits, stride 12 | 200,000 | 45,113 | 154,887 | 57,932 | 0 | 0 | 0 | 0 | 138,806 | 7,526 | 16,075 |
| Drawn, 16 bits, stride 12 | 200,000 | 44,313 | 155,687 | 58,201 | 0 | 0 | 1 | 29 | 139,433 | 7,450 | 16,250 |
| Drawn, 21 bits, stride 12 | 200,000 | 44,745 | 155,255 | 57,837 | 0 | 0 | 0 | 0 | 138,766 | 7,366 | 16,488 |
| Drawn, 4 bits, stride 4 | 200,000 | 51,385 | 148,615 | 55,050 | 0 | 0 | 1 | 65 | 134,443 | 7,944 | 14,135 |
| Drawn, 8 bits, stride 4 | 200,000 | 48,809 | 151,191 | 56,645 | 0 | 0 | 1 | 33 | 136,370 | 7,742 | 14,809 |
| Drawn, 16 bits, stride 4 | 200,000 | 46,461 | 153,539 | 56,941 | 0 | 0 | 2 | 61 | 137,767 | 7,691 | 15,768 |
| Drawn, 21 bits, stride 4 | 200,000 | 46,432 | 153,568 | 56,502 | 0 | 0 | 1 | 35 | 137,687 | 7,580 | 15,879 |

**No change gives a wrong sum on a case whose own exhaust is the reference.** A wrong switch with the sum right and the exhaust untouched does happen: 15 changes at 1 bit, 30 at 2, and 0 to 4 of each 200,000 drawn.

One shard of the drawn changes at 8 bits stride 12 and at 21 bits stride 4, and one of the exhaustive changes at 1 bit, were repeated on scalar with identical output.

## What this shows

* **A 21-bit adder of 189 gates does what its four gate files say**, on every case tried: 2,949,728 cases over both strides, with 1,474,864 at each. Its 2^43 cases were not listed and cannot be.
* **The reference for any one of those cases is assembled from 16 cases of four files and a list of 189 gates**, in about 2 microseconds.
* **Against that reference no single wrong element gave a wrong sum unseen**, at any width, on any case run.
* **Size is linear in the width; the exhaust is quadratic; the first wall is 384 sites.**
* **It is not fast.** C adds 405 times faster than the adder answers, and thousands of times faster than the adder answers with its exhaust.

## Limits

* The gate list is trusted. The proof is 16 cases of the files and the claim that the list is an adder; that claim was checked here against a + b on the cases run, and by nothing else.
* The comparison with the files is the tool's own. The Python recount covers what the whole does on 480 cases.
* Drawn changes are a sample, each on 128 cases of the whole's 2^(2w+1); a change that matters on a rarer case was not seen. Every change on every case was run at 1 and 2 bits only.
* One wrong element. No pairs, no second operation, no memory in the whole.
* One machine. The C figure is mostly the cost of the call.
* 21 bits is where this runtime stops, not where the method does: the next bit needs 12 more sites than a plane has.

## Footprint

*Measured after the results above, on 2026-12-23. Nothing here was predicted and nothing was frozen: it is measurement after the fact. The tool gained two modes, `save` and `footprint`, and there is a new program, `run.c`; with them the tool's `sound` output at 5 bits is byte for byte what it was.*

**A correction to the sizes above.** The description and gate-list bytes in the curves were counted from a rule, not written. Written out, the description is 4 bytes longer at every width (a 20-byte header, not 16) and the gate list is longer by a 12-byte header and 2 bytes an output: **8,832 and 1,001 bytes at 21 bits**, not 8,828 and 945.

**What was done.** `adder save` writes the whole as bytes and its list of gates as bytes. `run.c` is the least program that runs the saved whole: 87 lines, only what `sg.h` declares, linked with `libsg.a` alone. `adder footprint` reads the sizes of the runtime's own structures, asks the system which of their pages are in memory, runs a call on a stack painted beforehand to see how much of it is written, and counts what 12,800 drawn cases do at each width. Process memory is `/usr/bin/time -l`, five runs. Machine: Apple M4, 16,384-byte pages.

**Checks.** At every width and both strides the list of gates alone gives back the description byte for byte (42 of 42). `run` on every saved whole gives the right sum on 12,800 of 12,800 drawn cases, on NEON and on scalar (84 runs). In `footprint`, 12,800 of 12,800 right at every width, stride and backend, and NEON and scalar count the same activity.

### On disk

| Width | Description | gzip -9 | xz -9e | Gate list | gzip -9 | The same whole as text |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 427 | 197 | 224 | 61 | 77 | 980 |
| 2 | 847 | 345 | 344 | 108 | 103 | 1,908 |
| 4 | 1,687 | 646 | 544 | 202 | 153 | 3,779 |
| 8 | 3,368 | 1,282 | 948 | 390 | 253 | 7,965 |
| 16 | 6,730 | 2,558 | 1,668 | 766 | 462 | 16,654 |
| 21 | 8,832 | 3,314 | 2,100 | 1,001 | 616 | 22,084 |

Stride 12. At stride 4 the description and the list are the same length; compressed they differ by at most 94 bytes at any width.

* The four gate files are 123 bytes each, 492 together.
* `run`, stripped, is 118,960 bytes, the same at -O2 and -Os: 63,068 bytes of code, of which the library is 62,111. An empty C program is 16,832 and a C program that adds three numbers and prints is 33,504.
* `libsg.a` is 84,352 bytes and comes in whole: it is one object.
* So everything needed to run the 21-bit adder is 118,960 + 8,832 = **127,792 bytes**, and to rebuild and check it from its parts 1,001 + 492 = 1,493 bytes and the tool.

### In memory

| | 1 bit | 8 bits | 21 bits, stride 12 | 21 bits, stride 4 |
|---|---:|---:|---:|---:|
| Switches, bits | 18 | 144 | 378 | 378 |
| Program: bytes the runtime can read for this whole | 7,918 | 36,688 | 90,118 | 39,206 |
| Program: bytes that are not zero | 277 | 2,600 | 8,899 | 8,379 |
| Program: pages in memory | 8 | 8 | 8 | 8 |
| Inputs of a call, 128 cases | 648 | 3,672 | 9,288 | 9,288 |
| Taps of a call, answer alone | 48 | 216 | 528 | 528 |
| Taps of a call, whole exhaust | 20,736 | 746,496 | 4,790,016 | 1,669,248 |
| Checker's table of exits, each of two | 27,648 | 995,328 | 6,386,688 | 2,225,664 |

* **The program is a fixed structure of 123,504 bytes** whatever the whole, in a mapping of 196,608. All 8 of its pages are in memory at every width, because its tables are spread through it. Of the bytes the runtime can read for the 21-bit adder, 8,899 are not zero.
* **The runtime is a fixed structure of 215,856 bytes** in a mapping of 327,680. On NEON one page of it is in memory, before and after a call. On scalar 9 to 14 pages are, because scalar keeps a trace there.
* **A NEON call writes 69,920 bytes of stack** at every width and stride, with the exhaust or without. Scalar writes 36,928. An idle thread writes 272 to 320.
* **Starting switches, final switches and verdicts for 128 cases** are 6,144, 6,144 and 512 bytes at every width.
* **Reading the whole exhaust is what costs memory**: 24 bytes a tap, a tap for every site on every tick, 4.79 million bytes at 21 bits against 528 for the answer. The checker's two tables are 6.39 million bytes each.

### As a process

| | Most memory resident | Peak memory footprint |
|---|---:|---:|
| An empty C program | 1,392,640 | 983,352 |
| C: add three numbers and print | 1,392,640 | 966,968 |
| `run`, 1 bit, one case | 1,589,248 | 1,130,808 to 1,147,216 |
| `run`, 21 bits, one case | 1,671,168 | 1,212,728 to 1,229,136 |
| `run`, 21 bits, 12,800 cases | 1,687,552 | 1,212,728 |
| `run`, 21 bits, one case, scalar | 1,867,776 | 1,392,952 to 1,409,360 |
| The tool, 21 bits, soundness with the exhaust | 20,611,072 | 20,103,528 to 20,119,936 |

Bytes. The 21-bit adder answering on NEON holds **278,528 bytes more than an empty program** resident, 17 pages, and 229,376 more of footprint. The tool that checks it holds 20 million, nearly all of it the taps and tables of the whole exhaust.

### In sites and ticks

12,800 drawn cases at each width. A site-tick is one site on one tick.

| Width | Site-ticks, stride 12 | Stride 4 | With a pulse, mean a case | Least | Most | Exits, mean a case | Most sites with a pulse on one tick | Site-ticks some case used |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 864 | 432 | 30.1 | 0 | 44 | 22.6 | 6 | 75 |
| 2 | 2,592 | 1,152 | 59.9 | 0 | 88 | 44.9 | 12 | 150 |
| 4 | 8,640 | 3,456 | 120.3 | 0 | 176 | 90.2 | 24 | 300 |
| 8 | 31,104 | 11,520 | 239.8 | 32 | 352 | 179.9 | 48 | 600 |
| 16 | 117,504 | 41,472 | 480.4 | 172 | 704 | 360.3 | 96 | 1,200 |
| 21 | 199,584 | 69,552 | 630.6 | 284 | 924 | 473.0 | 114 | 1,575 |

* **A case of the 21-bit adder puts a pulse on 631 site-ticks on average, of 199,584** at stride 12: 0.32%. Of 69,552 at stride 4: 0.91%. The counts with a pulse, the exits and the places used are the same at both strides.
* **The site-ticks that any of the 12,800 cases used are 75 a bit, exactly, at every width from 1 to 21**: 1,575 at 21 bits, 0.79% of the plane's site-ticks at stride 12 and 2.26% at stride 4.
* **Activity is a straight line in the width**: 30.0 site-ticks with a pulse a bit, 22.5 exits a bit.
* At most 114 of the 378 sites hold a pulse on one tick at 21 bits.

### What the footprint shows

* **The adder itself is small and the fixed machinery is not.** 378 bits of switches, 8,832 bytes of description, 1,001 of gate list; under them a 123,504-byte program structure, a 215,856-byte runtime structure, 69,920 bytes of stack and 118,960 bytes of program on disk, none of which shrink for a 1-bit adder.
* **Answering needs 17 pages more than an empty program.**
* **The exhaust is read 127 times wider than it is used.** The tool reads 199,584 site-ticks a case at 21 bits; 1,575 were ever used by any drawn case, and a case uses 631. The quadratic cost of the exhaust, in time and in memory, is the cost of reading where nothing happens. Not tried: reading only those 75 places a bit.

### Limits of the footprint

* One machine, one compiler, one page size. Pages are 16,384 bytes here, so page counts are coarse.
* Pages in memory are what the system reported at the moment asked. The stack figure is the deepest byte written and misses a frame whose deepest byte happens to equal the paint.
* The places used are those 12,800 drawn cases used, not every case; that the count is 75 a bit at every width, including widths where every case was likely drawn many times over, was not turned into a proof.
* Process memory includes the system's own loader and library; the empty program is there to show how much.
