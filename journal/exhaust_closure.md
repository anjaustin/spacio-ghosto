# Closing the open ends of the exhaust

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The bounds](exhaust_bounds.md) left four things open: the exhaust costs 9 to 63 times the existing verification because it was read from one traced run at a time; faults were bits, so a fault that is wrong in a larger way was not tried; 134 pairs and 11 single bits were seen by neither observer and not examined; and one shape of fault, a link that skips a switch, hid from the exhaust.

An **escape** is a changed cell that runs every declared case without error, changes the outcome (an answer or a final switch) on some case and keeps the full exhaust on every case. An **answer escape** changes an answer and keeps the exhaust.

## Part 1: the exhaust through the lanes call

A switch changes only when a pulse visits it. So the direction a pulse takes at an edge site is the site's starting bit, flipped once for every earlier tick on which the site was active. Taps on every edge site on every tick therefore give the exhaust of up to 128 runs from one call of `sg_execute_lanes`, with no change to the library.

**Check.** The exhaust computed this way against the exhaust from traces, case by case: every declared case of the nineteen cells, and every case of every single-bit variant that runs (the 11,580 compared before).

**Cost.** For the four-key lesson, the four-key query and the eight-key query on NEON, median of 9: the existing verification; the same with a digest of the exhaust of every case added, through the lanes call; and the exhaust from traces.

## Part 2: one element wrong in any way

For each of the nineteen cells, every change of these kinds:

* **delete** one fixed pulse, one conditional pulse or one link;
* **move a pulse:** give one fixed or conditional pulse any other tick and site;
* **move a link's source:** any other tick and site;
* **move a link's delivery:** any other tick and site;
* **add a pulse:** a fixed pulse at any tick and site;
* **add a link:** from any tick and site to any tick and site.

Of those that build and run every declared case without error: caught by outcome and exhaust, escapes, answer escapes, caught by exhaust only, caught by neither. Counted per kind.

**Witnesses.** NEON for all; scalar for the eighteen smaller cells. Every escape is recounted in `learn.simulate` if there are at most 3,000, else an even sample of about 3,000.

## Part 3: what the unseen faults are

The 5 single-bit and 134 two-bit variants of the cell sections that neither observer saw and that keep the number of sites. Each is run against the original beyond the declared cases: on every possible starting state for cells of at most 18 sites, and on 65,536 random starting states for the eight-key query, with every input value. A case counts as different if the status, an answer, a final switch or the exhaust differs.

## Predictions

1. **Control.** The exhaust through the lanes call equals the exhaust from traces in every case checked. *Firm.*
2. **Cost.** Adding the exhaust digest through the lanes call less than triples the verification time of the eight-key query. *Weak.*
3. **Deletions.** No deletion is an escape. *Weak.*
4. **Moved deliveries escape.** At least one moved link delivery is an escape. *Firm,* since the bounds found two-bit ones.
5. **No answer escapes.** No change of any kind changes an answer and keeps the exhaust. *Weak.*
6. **Escapes are rare.** Over all kinds, escapes are fewer than 0.1% of the changes that change the outcome. *Weak.*
7. **Added pulses.** No added pulse is an escape. *Weak.*
8. **The unseen are mostly different cells.** More than half of the 139 differ from the original on some start beyond the declared ones. *Weak.*
9. **Some are the same cell.** At least one of the 139 is the same on every start tested. *Weak.*

## Decision rules

* If prediction 1 fails, Part 1's cost means nothing and the method is wrong.
* If prediction 5 holds, the exhaust is a **complete witness of the answer under any one-element fault** in these cells: a cell with one element wrong in any way cannot give a wrong answer with a right exhaust. If it fails, the count of answer escapes is the gap.
* The outcome and the exhaust are **jointly complete under one-element faults** only if nothing that changes a case beyond the declared ones is seen by neither; Part 3 tests that only for the bit faults.

---

SHA-256 of everything above this line, taken before the first run: `fe04f33fcd60e3fdfdd831777ad3032a5908158e8b8c349a1beb4a350f8f9a69`.

# Results

22 December 2026. Apple M4. The first run is the one reported. The tool is [closure.c](../experiments/exhaust/closure.c), built on the cell tool; the recount is [closure.py](../experiments/exhaust/closure.py). Outputs are in `experiments/exhaust/`.

**Witnesses.** The one-element counts are identical between NEON and scalar on the eighteen smaller cells. The Python recount found all 29 escapes to be escapes, each with a changed final switch and no changed answer.

## Part 1: the exhaust through the lanes call

**Check.** The 19 cells and the 11,621 single-bit variants that run: 20,430,740 cases. The exhaust from taps on the edge sites equals the exhaust from traces in every one. No call was refused.

**Cost.** Median of nine, NEON, nanoseconds per file, with the least and the most.

| Cell | Cases | Verification | Exhaust, lanes | Both | Exhaust, traces |
|---|---:|---:|---:|---:|---:|
| Four-key lesson | 64 | 8,060 (7,800 to 9,520) | 10,240 (9,900 to 11,100) | 18,080 (17,440 to 19,940) | 81,540 (81,000 to 90,240) |
| Four-key query | 64 | 8,080 (7,880 to 9,140) | 10,140 (9,820 to 14,840) | 18,200 (17,740 to 19,760) | 84,640 (82,660 to 91,700) |
| Eight-key query | 2,048 | 62,860 (57,980 to 69,940) | 186,880 (167,100 to 222,280) | 246,380 (229,120 to 276,460) | 3,544,040 (3,451,100 to 4,030,300) |

Through the lanes call the exhaust of every case costs 8 to 19 times less than from traces. Verification with the exhaust added is 2.2 times the verification alone for the two small cells and 3.9 times for the eight-key query. "Both" builds and runs the program twice, once for each digest; one call carrying both sets of taps was not built.

## Part 2: one element wrong in any way

1,286,778 changes tried; 274,181 build and run every declared case.

| Kind | Tried | Run | Outcome and exhaust | Escapes | Answer escapes | Exhaust only | Neither |
|---|---:|---:|---:|---:|---:|---:|---:|
| Delete an element | 205 | 199 | 199 | 0 | 0 | 0 | 0 |
| Add a pulse | 2,016 | 659 | 659 | 0 | 0 | 0 | 0 |
| Move a pulse | 31,289 | 8,957 | 8,524 | 6 | 0 | 427 | 0 |
| Move a link's source | 63,882 | 37,609 | 37,125 | 0 | 0 | 0 | 484 |
| Move a link's delivery | 63,882 | 16,273 | 15,845 | 14 | 0 | 414 | 0 |
| Add a link | 1,125,504 | 210,484 | 44,315 | 9 | 0 | 0 | 166,160 |
| **All** | **1,286,778** | **274,181** | **106,667** | **29** | **0** | **841** | **166,644** |

* **No answer escape.** Of 106,696 changes that change the outcome, none changes an answer and keeps the exhaust.
* **29 escapes, all in the final switches.** 14 moved deliveries (8 in the lesson, 2 and 4 in the queries), 9 added links (7 in the lesson, 2 in the four-key query) and 6 moved conditional pulses, one in each of six gates. That is 0.027% of the changes that change the outcome.
* **Every deletion and every added pulse that runs is caught by both observers:** 199 of 199 and 659 of 659.
* **A changed source is all or nothing.** Moving a link's source, or adding a link, is never caught by the exhaust alone: it is caught by both or seen by neither. The 166,644 seen by neither are 61% of everything that runs, nearly all of them added links.

## Part 3: what the unseen faults are

The list had 145 variants, not 139: the six grid bits of the constant-0 cells were on it too. 16 change the number of sites, all in the two constant-0 cells, and were not compared. The other 129 were run on every starting state (4 for the gates, 262,144 for the lesson and the four-key query) or on 65,536 random ones (the eight-key query), with every input value.

| | Compared | Same on every start tested | Different on some start |
|---|---:|---:|---:|
| Gates | 6 | 6 | 0 |
| Four-key lesson | 42 | 28 | 14 |
| Four-key query | 35 | 19 | 16 |
| Eight-key query | 46 | 19 | 27 |
| **All** | **129** | **72** | **57** |

* **72 are the same cell as far as any start tested can tell**, among them all five single-bit lesson links. For the lesson and the four-key query that is every possible starting state.
* **57 are different cells that the declared cases cannot tell apart.** They differ only on starts the file does not declare.

## Predictions against results

1. **Control: held.** 0 differences in 20,430,740 cases.
2. **Cost: failed.** 3.9 times for the eight-key query, not less than 3.
3. **Deletions: held.** 0 of 199.
4. **Moved deliveries escape: held.** 14.
5. **No answer escapes: held.** 0 of 106,696.
6. **Escapes are rare: held.** 0.027%.
7. **Added pulses: held.** 0 of 659.
8. **The unseen are mostly different cells: failed.** 57 of 129.
9. **Some are the same cell: held.** 72.

## Reading

By the decision rules:

* **The exhaust is a complete witness of the answer under any one-element fault in these cells.** A cell with one pulse or one link deleted, moved anywhere or added anywhere never gave a wrong answer with a right exhaust. The four-key lesson has no answer taps, so for it the statement is empty; it rests on the sixteen gates and the two queries.
* **The exhaust is not a complete witness of the state.** 29 one-element faults leave a wrong switch behind and the right exhaust. The outcome digest sees all 29.
* **Joint completeness is not shown, and for bit faults it is refuted in the wide sense:** 57 two-bit variants differ from the original only outside the declared cases, where neither observer looks. A cell file proves what it declares and nothing more.

## Limits

* The 166,644 one-element changes seen by neither were not run beyond the declared cases. How many are the same cell is not known.
* The 29 escapes were not explained one by one. The moved deliveries match the shape found before, a pulse delivered a tick late to the next site; the added links and the moved gate pulses were not examined.
* For the eight-key query, "every start tested" is 65,536 random starts of 2 to the 36th.
* One element at a time. Two elements wrong in any way were not run.
* Nineteen small cells. Nothing here says how any count grows with the size of a cell.
