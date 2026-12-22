# The ratio, measured three ways at once

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[Detection is not verification](exhaust_verify.md) found that a faulty query can show a wrong answer with an exhaust that is valid for the same input from another state: in 12,032 of 70,645,888 changed cases of the eight-key query. The proposal put to the work was that this ratio is the signal: the exhaust behaves like an error-detecting code, whose valid exhausts are the codewords. Three things would turn the ratio into a result, and they are measured here together, on the same cells and the same faults, so that each can be read against the others.

## Cells

The four-key lesson and the four-key query; two copies of each side by side (36 sites, 256 starts); and the eight-key query. Four copies are left out: their legal states number 65,536, a cell file declares at most 256, and a valid set that is not complete would count valid exhausts as invalid.

## The observer

Knows every input and nothing else. Over a session of L operations on one cell it keeps the set of starting states for which the correct cell, given those inputs, would have shown every exhaust and answer seen so far. It **accepts** the session while that set is not empty and no run has failed. For L = 1 this is the observer of the last experiment who knows the input.

An accepted session is **wrong in an answer** if some answer differs from the correct cell's from the true start, and otherwise **wrong in the state** if the faulty cell ends in a different state from the correct one.

## Part 1: distance

An exhaust is a string of bits, one for each tick, edge site and direction. For each cell: the least number of bits in which two valid exhausts differ; the least between two with different answers; the least between two that occur with the same input, and between two that occur with the same input and have different answers.

For every case of every one-element change whose exhaust differs from the reference: the number of bits in which it differs.

## Part 2: survival

Every one-element change that runs and changes an answer or a final switch on some declared case. Every session: every true start, every sequence of L inputs, L = 1 to 4. Counted exactly: sessions accepted and wrong in an answer; accepted and wrong only in the state; and the changes that have at least one of each. For the changes that have an accepted wrong answer at L = 1, the **impersonators**: the fraction of all their sessions that are accepted, for each L.

A change that alters neither an answer nor a final switch on any declared case is left out: the declared states are closed, so it never gives a wrong answer or a wrong state.

## Part 3: size

Parts 1 and 2 for one copy and two copies of the same cell, and for the four-key query beside the eight-key query.

## Predictions

1. **Control.** At L = 1 the accepted sessions wrong in an answer, and the changes that have one, are those of the last experiment: 216 and 49 for the four-key query, 12,032 and 216 for the eight-key query. *Firm.*
2. **Distance is at least 2 in the memory cells.** In the lesson, the queries and their copies, two valid exhausts differ in at least 2 bits. *Firm:* their cases all have the same number of exits.
3. **A fault moves the exhaust less than a codeword apart, mostly.** In each cell, more than half of the changed cases differ from the reference in fewer bits than the least distance between valid exhausts with different answers and the same input. *Weak.*
4. **Impersonators do not go away.** The number of changes with an accepted session wrong in an answer is no smaller at L = 4 than at L = 1. *Weak.*
5. **But their sessions do.** For the impersonators, the fraction of sessions accepted falls by at least half with each added operation. *Weak.*
6. **Copies do not change the distance.** Two copies have the same least distances as one. *Weak.*
7. **Copies dilute the ratio.** At L = 1 the fraction of changed cases accepted with a wrong answer is lower for two copies of the four-key query than for one. *Weak.*
8. **The lesson can be impersonated in its state.** At L = 1 some session of the lesson is accepted and wrong in the state. *Firm:* 1,472 accepted cases were found.

## Decision rules

* **The ratio is the signal** if prediction 5 holds: then the chance that a faulty cell passes falls geometrically with use, and the rate of that fall, with the distance behind it, is the measure of the exhaust as a detector.
* If the fraction does not fall, the ratio is a property of single operations and says nothing about a cell in service.
* If prediction 1 fails, the instrument is wrong and nothing else is reported.

---

# Results

Frozen text above: SHA-256 `299bda9e023fcb2ec2bb5583e9369f3e98487dcf293355f944214d7de75361b4`, taken before the tool was written.

Run on 22 December 2026 with `open concert` in [open.c](../experiments/exhaust/open.c). Outputs: [out-ratio.txt](../experiments/exhaust/out-ratio.txt), [out-ratio-moved.txt](../experiments/exhaust/out-ratio-moved.txt), [out-ratio-scalar.txt](../experiments/exhaust/out-ratio-scalar.txt). The whole run was repeated once and every one of its 66 output files was the same byte for byte. One copy of the lesson and of the query were also run on the scalar backend, with the same totals; the two-copy cells and the eight-key query were run on NEON only.

## Predictions

| | Prediction | Result |
|---|---|---|
| 1 | Control: 216 and 49, 12,032 and 216 | **Held.** |
| 2 | Distance at least 2 in the memory cells | **Held.** 2 in the lesson, 4 in the queries. |
| 3 | More than half of changed cases move less than a codeword apart | **Failed.** 45.0%, 44.8% and 42.2% in the three queries. Not defined for the lesson, which has no answers. |
| 4 | Impersonators do not go away | **Held.** They grow: 49 to 219, 172 to 908, 216 to 579. |
| 5 | Their accepted sessions halve with each operation | **Failed.** Halved once at most, then fell by 7% to 15% an operation. |
| 6 | Copies do not change the distance | **Held.** |
| 7 | Copies dilute the ratio | **Held.** 3.38 to 2.50 in 10,000 changed cases. |
| 8 | The lesson can be impersonated in its state | **Held.** 13,658 sessions. |

By the decision rule, the ratio is **not** shown to be the signal in the sense frozen above: the chance that a faulty cell passes does not fall geometrically with use. Nor is the other rule met cleanly: the fraction does fall, slowly.

## Part 1: distance

Least number of bits between two valid exhausts.

| Cell | Valid exhausts | Any two | Different answers | Same input | Same input, different answers |
|---|---:|---:|---:|---:|---:|
| Four-key query | 44 | 4 | 4 | 4 | 4 |
| Two copies of it | 592 | 4 | 4 | 4 | 4 |
| Eight-key query | 1,344 | 4 | 4 | 4 | 4 |
| Four-key lesson | 64 | 2 | none | 2 | none |
| Two copies of it | 1,024 | 2 | none | 2 | none |

How far a one-element change moves the exhaust, over every case it changes:

| Cell | Changed cases | Least | Median | Most | Fewer than 4 bits |
|---|---:|---:|---:|---:|---:|
| Four-key query | 638,402 | 1 | 5 | 40 | 45.0% |
| Two copies of it | 40,182,848 | 1 | 5 | 46 | 44.8% |
| Eight-key query | 70,645,888 | 1 | 5 | 56 | 42.2% |
| Four-key lesson | 583,532 | 1 | 3 | 36 |  |
| Two copies of it | 36,705,600 | 1 | 3 | 40 |  |

Where the accepted wrong answers sit (bits from the reference: cases):

* Four-key query: 4: 144; 8: 8; 12: 56; 16: 4; 20: 4.
* Two copies of it: 4: 7744; 8: 256; 12: 1792; 16: 128; 20: 128.
* Eight-key query: 4: 6272; 6: 4032; 8: 128; 10: 64; 12: 1344; 14: 64; 16: 128; 18: 4; 20: 76; 22: 60; 24: 4; 54: 48.

In the four-key query 144 of the 216 accepted wrong answers are exactly 4 bits from the reference, the least distance there is.

## Part 2: survival

Sessions the observer accepts, of all sessions of the changes that alter an outcome.

**Four-key query** (18,728 changes of 45,743 that run)

| Operations | Sessions | Accepted, wrong answer | In 10,000 | Accepted, wrong state only | In 10,000 | Changes with an accepted wrong answer | Changes with an accepted wrong state only |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 1,198,592 | 216 | 1.80 | 12,254 | 102.2 | 49 | 1,671 |
| 2 | 4,794,368 | 929 | 1.94 | 17,720 | 37.0 | 224 | 1,113 |
| 3 | 19,177,472 | 3,791 | 1.98 | 39,788 | 20.7 | 223 | 1,083 |
| 4 | 76,709,888 | 12,235 | 1.59 | 88,617 | 11.6 | 219 | 1,081 |

**Two copies of it** (74,254 changes of 181,904 that run)

| Operations | Sessions | Accepted, wrong answer | In 10,000 | Accepted, wrong state only | In 10,000 | Changes with an accepted wrong answer | Changes with an accepted wrong state only |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 76,036,096 | 10,048 | 1.32 | 743,104 | 97.7 | 172 | 6,794 |
| 2 | 304,144,384 | 50,368 | 1.66 | 1,068,064 | 35.1 | 918 | 4,552 |
| 3 | 1,216,577,536 | 197,568 | 1.62 | 2,393,248 | 19.7 | 916 | 4,424 |
| 4 | 4,866,310,144 | 600,288 | 1.23 | 5,314,688 | 10.9 | 908 | 4,420 |

**Eight-key query** (66,996 changes of 180,911 that run)

| Operations | Sessions | Accepted, wrong answer | In 10,000 | Accepted, wrong state only | In 10,000 | Changes with an accepted wrong answer | Changes with an accepted wrong state only |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 137,207,808 | 12,032 | 0.88 | 838,112 | 61.1 | 216 | 5,632 |
| 2 | 1,097,662,464 | 61,600 | 0.56 | 2,094,592 | 19.1 | 589 | 3,443 |
| 3 | 8,781,299,712 | 451,152 | 0.51 | 9,305,744 | 10.6 | 585 | 3,442 |
| 4 | 70,250,397,696 | 3,064,128 | 0.44 | 42,339,840 | 6.0 | 579 | 3,438 |

**Four-key lesson** (18,989 changes of 44,025 that run)

| Operations | Sessions | Accepted, wrong answer | In 10,000 | Accepted, wrong state only | In 10,000 | Changes with an accepted wrong answer | Changes with an accepted wrong state only |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 1,215,296 | 0 | 0.00 | 13,658 | 112.4 | 0 | 2,599 |
| 2 | 4,861,184 | 0 | 0.00 | 33,685 | 69.3 | 0 | 2,386 |
| 3 | 19,444,736 | 0 | 0.00 | 92,527 | 47.6 | 0 | 2,349 |
| 4 | 77,778,944 | 0 | 0.00 | 257,269 | 33.1 | 0 | 2,349 |

**Two copies of it** (75,138 changes of 175,062 that run)

| Operations | Sessions | Accepted, wrong answer | In 10,000 | Accepted, wrong state only | In 10,000 | Changes with an accepted wrong answer | Changes with an accepted wrong state only |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 76,941,312 | 0 | 0.00 | 844,352 | 109.7 | 0 | 10,380 |
| 2 | 307,765,248 | 0 | 0.00 | 2,104,736 | 68.4 | 0 | 9,596 |
| 3 | 1,231,060,992 | 0 | 0.00 | 5,785,120 | 47.0 | 0 | 9,450 |
| 4 | 4,924,243,968 | 0 | 0.00 | 16,104,928 | 32.7 | 0 | 9,450 |

The impersonators of one operation, and the share of all their sessions that the observer accepts, right or wrong:

| Cell | Impersonators | 1 | 2 | 3 | 4 |
|---|---:|---:|---:|---:|---:|
| Four-key query | 49 | 52.9% | 26.1% | 22.1% | 19.7% |
| Two copies of it | 172 | 54.4% | 31.1% | 26.8% | 24.5% |
| Eight-key query | 216 | 45.5% | 31.0% | 27.2% | 25.3% |

## What the three show together

* **The valid exhausts are a code of least distance 4 in the queries and 2 in the lesson, and neither copies nor the larger memory change that.** A one-element change moves the exhaust by a median of 5 bits in the queries and 3 in the lesson, which is the same order as the distance. So a fault is not small beside the spacing of the code; it is rare for it to land on another codeword because the valid exhausts are few, not because they are far apart.
* **Use does not wash the ratio out.** For an observer who knows the inputs and not the start, the share of sessions that end accepted with a wrong answer is about the same at four operations as at one: 1.80 and 1.59 in 10,000 for the four-key query, 0.88 and 0.44 for the eight-key query.
* **More changes can pass with a wrong answer in two operations than in one**: 224 against 49, 918 against 172, 589 against 216. Over the same step the changes that pass with only a wrong state fall: 1,671 to 1,113, 6,794 to 4,552, 5,632 to 3,443.
* **A wrong state passes far more often than a wrong answer**: 102.2 in 10,000 sessions of one operation against 1.80 for the four-key query. The last experiment found 496 accepted cases with a changed exhaust in that cell, so at least 11,974 of the 12,254 are cases whose exhaust is unchanged. These are not escapes as defined before: the same change does alter the exhaust on some other case.
* **Size dilutes the ratio per changed case** (3.38, 2.50 and 1.70 in 10,000 for one copy, two copies and the eight-key query) and leaves the distance alone.

## Limits

* One observer was tested: one who knows the inputs and not the start. An observer who holds the start was not run over sessions here.
* Sessions were counted to four operations.
* The changes are the one-element changes; none was built to pass.
* Four copies were left out, as frozen.

## A step taken after the run and withdrawn

To count the sessions that go wrong at all, a count with no observer was added to the tool after the results above. It stopped with "too many states" in 35 of 66 jobs: with no observer to end a session, some changed cells pass through more than 8,192 states outside the declared ones. The addition was removed, the tool rebuilt, and the run repeated, giving the 66 identical files reported above. No figure here comes from that attempt.
