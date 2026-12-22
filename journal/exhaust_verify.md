# Detection is not verification: three tests of what an observer can conclude

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

Every result so far compares a faulty cell's exhaust with what the correct cell gives for the same input and start. That is detection against a reference. A review of the work asked three things it does not answer: whether a faulty run can show an exhaust that is valid for some other case, so that an observer holding only the answer and the exhaust would accept it; whether the exhaust still works when part of the boundary is concealed; and whether a wrong state can be found in bounded time.

## The instrument

The lanes observer of [the open ends](exhaust_open.md): status, answers, final switches and exhaust of up to 128 runs a call. Its one-element sweep was checked against traces count for count.

## Part 1: impersonation

For each of the nineteen cells, the **valid set** is the exhaust of every declared case, each with the answer and the input values it occurs with. In every cell an exhaust has one answer.

Every one-element change that runs every declared case, and every case of it whose exhaust differs from the reference for that case. Three observers:

* **Blind:** sees the answer and the exhaust. Accepts if the exhaust is in the valid set with that answer.
* **Knows the input:** accepts if, further, that exhaust occurs with the input given.
* **Knows the input and the start:** accepts only the reference. This is the detection already measured.

An **impersonation** is an accepted case whose exhaust is not the reference. It is a **wrong-answer impersonation** if the answer also differs from the correct one.

## Part 2: a concealed boundary

The eight-key query has four grids of 3 by 3. For each of the 15 sets of grids, the observer sees only the exits of those grids.

* Over the 2,048 declared cases: the distinct restricted exhausts, and whether the restricted exhaust determines the answer.
* Over every one-element change that runs and changes the outcome: how many keep the restricted exhaust on every case, and how many of those change an answer.

The same for the four-key query and the four-key lesson, which have two grids, and for north exits alone and east exits alone.

## Part 3: a scrub

The wrong states left by the one-element escapes: those of the lesson and the four-key query together for the four-key memory, those of the eight-key query for the eight-key memory. A **probe** is one operation with one input value: 8 for each memory.

* **Cover:** the fewest probes such that every wrong state is caught by at least one, each tried on the wrong state itself.
* **Sequence:** the shortest fixed sequence of probes, run one after another, that catches every wrong state at some step, searched to length 4. A sequence fails if a state is repaired without being caught.

## Predictions

1. **Blind impersonation exists.** In at least one gate and at least one query, some case is a wrong-answer impersonation for the blind observer. *Weak.*
2. **Knowing the input is not enough for a query.** In at least one query, some case is a wrong-answer impersonation for the observer who knows the input. *Weak.*
3. **It is enough for a gate.** No gate has an impersonation for the observer who knows the input. *Firm:* a gate has one start, so that observer holds the reference.
4. **Impersonations are a minority.** Fewer than 10% of the cases with a changed exhaust are accepted by the blind observer. *Weak.*
5. **One grid is not enough.** No single grid of the eight-key query determines the answer, and each single grid misses more than 25% of the changes that change the outcome. *Weak.*
6. **Concealment costs answers.** For some set of three grids, at least one change changes an answer and keeps the restricted exhaust. *Weak.*
7. **Control.** With all four grids, none does; and no restricted exhaust catches a change the full exhaust misses. *Firm.*
8. **No single probe is a scrub.** For each memory the cover needs at least 2 probes and at most 3. *Weak.*
9. **A short sequence is.** For each memory some sequence of at most 4 probes catches every wrong state. *Weak.*

## Decision rules

* If prediction 2 holds, the exhaust is **not an independent proof of the answer** for a stateful cell: the observer must also hold the start, which is the state the proof was meant to vouch for. The count is the gap.
* If prediction 6 holds, verification through a partial boundary is not shown, and the smallest set of grids with no answer escape is the bound.
* If prediction 9 holds, the length of the shortest sequence is the **latency bound** for these wrong states under a scrub; with no scrub there is none, as [getting clear](exhaust_clear.md) showed.

---

SHA-256 of everything above this line, taken before the first run: `1c505fa98406139ba8136cff1b8da3236d1cf65142698fb1f47fc312d48bd02a`.

# Results

22 December 2026. Apple M4. The first run is the one reported, with one exception: the first scrub of the eight-key memory printed the tool's usage line, because the tool refused a call with one operation; the argument check was corrected and that scrub run. The modes are `confuse`, `conceal`, `wrong` and `scrub` of [open.c](../experiments/exhaust/open.c). Outputs are `experiments/exhaust/out-verify-*`.

**Witnesses.** The scrub of both memories, the impersonation counts of the eighteen smaller cells and the concealment counts of the lesson and the four-key query were run again on the scalar backend, which runs each case alone: identical. The eight-key query's impersonation and concealment counts are from NEON alone.

**Controls.** The numbers of changes that run (44,025, 45,743 and 180,911 for the three memory cells) and of those the full exhaust misses (15, 4 and 4) are those of the closure.

## Part 1: impersonation

Cases of changed cells whose exhaust is not the reference, and what each observer makes of them.

| Cell | Changes that run | Cases with a changed exhaust | Accepted blind | with a wrong answer | Accepted knowing the input | with a wrong answer | Changes with a wrong answer accepted, knowing the input |
|---|---:|---:|---:|---:|---:|---:|---:|
| NOT a, NOT b (single grid) | 342 each | 574 each | 2 each | 2 each | 0 | 0 | 0 |
| The other fourteen gates | 2,818 | 4,405 | 0 | 0 | 0 | 0 | 0 |
| Four-key lesson | 44,025 | 583,532 | 1,472 | no answers | 1,472 | no answers | no answers |
| Four-key query | 45,743 | 638,402 | 496 | 216 | 496 | 216 | 49 |
| Eight-key query | 180,911 | 70,645,888 | 100,960 | 12,224 | 100,704 | 12,032 | 216 |

* **The reviewer's case exists.** 49 one-element faults of the four-key query and 216 of the eight-key query give, on some case, a wrong answer with an exhaust that is valid for that same input from another starting state. An observer who holds the answer, the exhaust and the input accepts it.
* **It is rare and it is real:** 12,032 of 70,645,888 changed cases of the eight-key query, 0.017%; 216 of 180,911 changes, 0.12%.
* **A gate cannot be impersonated to an observer who knows the input.** Two gates can be to a blind one, in one change each.
* **Almost every changed exhaust is not a valid exhaust at all.** The blind observer accepts 0.14% of the changed cases of the eight-key query, 0.078% of the four-key query's, 0.25% of the lesson's.
* **The lesson's 1,472 are impersonations of another state.** Its exhaust separates all 64 cases, so each of those is the complete, valid exhaust of a different starting state with the same key.

## Part 2: a concealed boundary

**The eight-key query**, 66,996 changes that change the outcome, 35,528 of them an answer.

| Grids seen | Distinct exhausts in 2,048 cases | Exhausts with two answers | Outcome changes missed | Answer changes missed |
|---|---:|---:|---:|---:|
| One of four | 28 to 30 | 22 to 24 | 45,840 to 46,465 (68.4% to 69.4%) | 22,636 to 23,313 |
| Two | 96 to 108 | 48 to 64 | 28,762 to 29,403 (42.9% to 43.9%) | 13,470 to 14,301 |
| Three | 352 to 384 | 96 to 128 | 13,488 to 14,119 (20.1% to 21.1%) | 5,980 to 6,661 |
| All four | 1,344 | 0 | 4 | 0 |
| All four, north exits only | 1,336 | 8 | 11,011 (16.4%) | 1,580 |
| All four, east exits only | 1,252 | 0 | 6,435 (9.6%) | 501 |

**The two-grid cells.** Seeing one grid of two misses 44.4% of the lesson's 18,989 outcome changes and 43.4% to 43.6% of the four-key query's 18,728, with 3,684 and 3,755 answer changes missed; one grid of the query has 6 or 8 exhausts with two answers.

* **Each concealed grid costs about a fifth to a quarter.** Seeing three of four grids misses a fifth of the outcome changes and 5,980 to 6,661 changed answers. Seeing one misses more than two thirds.
* **No part of the boundary determines the answer.** Every proper set of grids has exhausts shared by cases with different answers. Only the whole does.
* **East exits alone come closest:** they determine the answer, and miss 9.6% of outcome changes and 501 changed answers.

## Part 3: a scrub

| | Wrong states | Each probe alone catches | Fewest probes that cover all | Sequences of 1 | of 2 | of 3 | of 4 that catch all |
|---|---:|---|---:|---:|---:|---:|---:|
| Four-key memory | 100 | 72 to 96 | 2 | 0 of 8 | 10 of 64 | 174 of 512 | 2,062 of 4,096 |
| Eight-key memory | 1,024 | 768 each | 2 | 0 of 8 | 32 of 64 | 384 of 512 | 3,584 of 4,096 |

The four-key memory has 100 distinct wrong states; the 210 counted before were per escape. For it the lesson with inputs 0 and then 1 is a scrub. For the eight-key memory the query with inputs 0 and then 2 is.

**Two probes in a fixed order catch every wrong state found.** No single probe does.

## Predictions against results

1. **Blind impersonation exists: held.** Two gates and both queries.
2. **Knowing the input is not enough for a query: held.** 49 and 216 changes.
3. **It is enough for a gate: held.**
4. **Impersonations are a minority: held.** At most 0.25%.
5. **One grid is not enough: held.**
6. **Concealment costs answers: held.** 5,980 to 6,661 with three grids.
7. **Control: held.**
8. **No single probe is a scrub: held.** 2 probes.
9. **A short sequence is: held.** Length 2.

All nine held. That is the first time in this series, and it is the series' most unwelcome result.

## Reading

By the decision rules:

* **The exhaust is not an independent proof of the answer for a stateful cell.** It is a proof given the start. An observer who does not hold the starting state can be shown a wrong answer with a valid exhaust, by one wrong element. What the exhaust does without the start is reject nearly everything: at most 0.25% of changed cases pass.
* **For a stateless cell and a known input, it is one.** No gate can be impersonated to an observer who knows what went in.
* **Verification through a partial boundary is not shown, and the bound is the whole boundary.** Composition by concealment fails here: hide one grid in four and at least 5,980 changes with a wrong answer pass.
* **Under a scrub the latency bound for the wrong states found is two operations.** Without one there is none.

So the claim, corrected: the exhaust is a complete **fault detector against a reference** for answers under one wrong element, and a strong filter without one. It is not a certificate that stands apart from the state and the whole boundary.

## Limits

* One fault model: one element wrong in any way. Faults built to impersonate were not searched for; these were found by enumeration.
* The valid set is the declared cases.
* Concealment was by whole grids and by direction. Concealing ticks, or single sites, was not run.
* The scrub covers the wrong states of the 23 known escapes, not every state a fault could leave.
* The eight-key query's Part 1 and Part 2 counts have one backend.
