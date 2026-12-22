# Memory layer: learners contributing labeled histories to one vector index

**Predictions and decision rules, written 21 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Question

Can many cellular learners contribute to one shared memory, each contribution labeled as its learner's, so that (1) a fresh partial observation retrieves learners that know the same thing, (2) every retrieved contribution rebuilds exactly, tick for tick, and (3) the bytes per contribution stay small? The shared index is LCVDB from [Moltar `de9669b37`](https://github.com/anjaustin/moltar/tree/de9669b3789053ee4640c2fa237db119d990da7c/research/lcvdb): 48 signed-byte dimensions, an exact scan and an approximate single-layer graph search.

## Learners

The persistent eight-pin learner of this runtime, order `low`, one round per log entry.

* **L1:** every possible single round, 4,096 learners, one entry each.
* **L3:** for each pin, each position of one bad round among three, and 64 bad readings drawn by a fixed generator: 1,536 learners. Rounds are appended one at a time until the session is no longer on hold.

Each learner keeps its own log and witness. Each state after an entry is one contribution, labeled with the learner's number and the entry's position.

## What "knows the same thing" means

Two contributions know the same thing when no continuation tells them apart by its answers. The measured lower bound: for each of the 4,096 possible next rounds, the error code and the 256 answers after it. Contributions with different signatures know different things.

## Fingerprints

* **Answers:** the 256 answers of `sg_query`, 2 bits each, projected to 48 dimensions by a fixed random ±1 matrix.
* **Knowledge:** status, the report of each round held and the candidate set, one-hot, 38 of the 48 dimensions.

## Predictions

1. All 4,096 L1 learners hold, and all give one identical answer fingerprint: every question deferred, as the runtime documents for a held session.
2. Their reports split 2,048 empty and 256 for each pin: each of the 16 majority codes has 4⁴ = 256 rounds, and 8 codes name no pin. The one-step signatures give at least 9 classes; I expect exactly 9.
3. So the answer fingerprint fails the kill criterion for learners on hold.
4. Every L3 learner ends ready with its true pin, by the one-bad-round guarantee. Sealed learners have one answer fingerprint per pin, which here matches their knowledge.
5. Learners whose applied rounds are equal have byte-identical logs and the same head hash. A log carries no learner identity, so the label must be kept outside it.
6. Every log verifies with a runtime: every tick of every entry rebuilds and matches its digests, 100%.
7. Under exact search, the knowledge fingerprint returns contributions of the query's class in all of its top 5 whenever that class has 5 or more stored contributions. No prediction for the graph search; it is measured against the exact one.
8. The answer fingerprint does no better than the share of the query's class among contributions with the same answers.

## Decision rules

* **Kill** the answer fingerprint as the memory key if any two contributions with different signatures share it.
* **Continue** to the combined grid only if every log rebuilds exactly and some fingerprint retrieves the query's class with precision 1 under exact search.
* A fingerprint that needs a learner's internal reports is a key, not a measurement of behavior; say so if it is the only one that works.

## Not tested here

Energy, hardware, any learner other than the eight-pin one, identity of the writer (a log proves order and integrity, not authorship), and composition inside the grid.

## Results

Run on 21 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21, from [the harness](../experiments/memory/memory.c). `memory run` took 283.3 s. Raw output: [run](../experiments/memory/result.json), [diagnostics](../experiments/memory/followup.json). The section above is byte for byte the file whose SHA-256 was `ce257e07ea694bc747f1723fc19e1b99d994130402a8ad164f4d7cecd267e4ae` before the run.

| # | Prediction | Measured | Verdict |
|---|---|---|---|
| 1 | Every L1 learner holds, with one answer fingerprint | 4,096 of 4,096 hold. All 6,099 held contributions, L1 and L3 before their last entry, share one answer fingerprint | Held |
| 2 | 2,048 empty reports, 256 per pin, exactly 9 classes | 2,048 empty and 256 for each pin; 9 classes | Held |
| 3 | The answer fingerprint fails the kill criterion | That one fingerprint covers 37 classes | Held: killed |
| 4 | Every L3 learner ready with its true pin; one answer fingerprint per pin | 1,536 of 1,536. 1,069 sealed after two entries, 467 after three. 8 answer fingerprints, each one class | Held |
| 5 | Equal rounds give an equal log | 5,632 logs, 5,124 distinct round sequences, 5,124 distinct heads, no equal head for unequal rounds | Held |
| 6 | Every log rebuilds exactly | 5,632 of 5,632 verified with NEON and with scalar C. 1,249,879 ticks, 179,982,576 bytes, rebuilt from 1,038,360 bytes of logs and 1,351,680 bytes of witnesses | Held |
| 7 | Knowledge fingerprint, exact search: all of the top 5 in the query's class | First result: 512 of 512. Top 5: 2,546 of 2,560 | Failed by 14 results |
| 8 | Answer fingerprint no better than the class's share, 0.3959 | First result: 279 of 512. Top 5: 1,275 of 2,560 | Failed as worded; see below |

All 512 queries had at least five stored contributions of their class. The graph search, for which I made no prediction, returned the query's class first for 136 of 512 queries with the answer fingerprint and 188 with the knowledge fingerprint, against 279 and 512 for the exact scan.

The 179,982,576 rebuilt bytes are 173 times the logs, or 75 times logs and witnesses together; a short log pays 240 bytes of witness. This is the determinism of the machine. The evidence itself does not shrink: each entry stores its 12-bit round in 136 bytes.

### Diagnostics added after the run

These were written after seeing the results, to test my explanations of them. They rebuilt all 7,635 contributions from the stored logs alone and found the same 45 classes.

* **Prediction 8.** The exact scan breaks ties by the lowest node number, and the first five contributions are the single rounds 0 to 4: four with an empty report, one naming pin 1. All 369 queries on hold got contribution 0 first. Predicting each query's result from those five numbers alone gives exactly 279 and 1,275. The fingerprint told held from ready and one pin from another; the order of insertion did the rest.
* **Prediction 7.** The 14 wrong results come from 10 queries, each two rounds on hold, whose knowledge fingerprint had only 3 or 4 identical stored contributions. The rest of their top 5 went to the nearest other fingerprint, of another class. A class spans several fingerprints, 200 fingerprints for 45 classes, but no fingerprint spans two classes.
* **Graph search and duplicates.** One knowledge fingerprint was shared by 2,296 contributions. Storing each of the 200 distinct knowledge fingerprints once, with its learners as labels, raised the graph search from 188 to 512 of 512 first results, equal to the exact scan.

### Decision

* **Killed: finding learners by their answers.** Every contribution on hold answers `defer` to all 256 questions, across 37 classes. That is the runtime's safety policy: premature answers were wrong 4,224 times under one inverted majority ([red team](ca_redteam_synth.md)), so it should not be relaxed to make learners searchable.
* **The continue rule did not say how many results.** With one result the knowledge fingerprint has precision 1, 512 of 512; with five, 2,546 of 2,560. It is also built from the learner's internal reports, so it is a key, not a measurement of behavior.
* **Held: labeled contributions that rebuild exactly.** Every tick of every entry matched on two executors. The label must live outside the log: 5,632 learners left only 5,124 distinct logs, because equal evidence gives an equal log.
* **For the combined grid,** the shared memory should hold each distinct state of knowledge once, carrying the labels of every learner that reached it. Here 200 such states fit an exact scan. A graph index needs far more distinct states, with a meaningful nearness between them, to earn its place; that was not tested.

### Reproduce

From the repository root, with Moltar checked out at `de9669b37`:

```sh
make -C experiments/memory LCVDB=/path/to/moltar/research/lcvdb
build/memory/memory run /path/to/empty/directory
build/memory/memory followup /path/to/empty/directory
```

The run writes 5,632 logs and their witnesses, about 2.4 MB. The LCVDB files compiled, by SHA-256:

```text
65f66c98fc1a54503eb774afe97338dd313c5b8c017843b57f45b565aac58947  lcvdb.h
50dd6e70a13a394291160fde67973a313446cca8a7cd94a20d4b3d47caccb48f  lcvdb_internal.h
d5ff6cec14b319c65495ca10669e1b35f0b766727aa242e4c57bb463d96be30f  init_ref.c
9457c09d42346eb1a63aaad3f4fa1adddb57975531858d4ee4ba2d9000cbed02  build_ref.c
38838fb153ff0fab8f4c9997b185a1e8c464478d1ebd968c33ed18d60bc42b2c  search_ref.c
a3c2e9cb8d46ed382adbf0164d20f88a2b03d6487bc0726585f7472274bac729  distance_ref.c
```
