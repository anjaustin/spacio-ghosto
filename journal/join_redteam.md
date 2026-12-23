# Red team of the join: five attacks on "a proof of the parts carries"

**Attacks, predictions and decision rules, written 22 December 2026 before any of them was run.** Results follow in a later section; this section is not edited after the run.

## What is attacked

[The join](join.md) and [the join beyond a chain](join_nets.md) say: checked against the reference assembled from its parts, a whole lets no one-element change give a wrong answer unseen. Each attack below goes at a place where that sentence could be saying more than was measured. The wholes are the ones whose faults were swept: the first 300 nets drawn at 2, 3 and 4 gates, all 96 wholes into a memory, all 32 out of one, and the 20 drawn through one.

## Attack 1: one run at a time

An escape was defined over every case at once: the exhaust the same on all of them. A checker at work sees one run. A change could give a wrong answer on one case with that case's exhaust untouched, and be seen only on some other case. Such a change was counted as caught.

For every one-element change and every case: is the answer wrong while the exhaust of that case is exactly the reference for that case? This is the checker who knows the input and the start. For wholes with a memory, a second checker knows the input and not the start: does a wrong answer come with an exhaust that is the reference for some start on that input?

## Attack 2: a part nobody reads

The claim needs every part's exhaust read. For every change that alters an answer: does the exhaust differ in one part only? Leaving that one part unread then lets the wrong answer through.

## Attack 3: two changes at once

50,000 pairs of one-element changes to two different elements (deletions and moves; no additions), from a fixed generator, for each of the first 20 wholes drawn at 4 gates, the first 20 into, the first 20 out of and the 20 through. A sample gives a rate and no bound.

## Attack 4: the wrong switch, one operation later

Every escape found left a switch wrong and no answer. For every escape of a whole with a memory, and every different state it leaves, the whole is run once more on every input, beside the same run from the right state. Two ways: with the correct whole (the fault came and went), and with the changed whole (the fault stays). In each: is the wrong state seen in the exhaust, does it give a wrong answer with the exhaust the same, or does it pass unseen with the answer right?

## Attack 5: who says so

Every soundness result came from one tool on two backends that share the program builder. 25 wholes of each of four shapes (4 gates, into, out of, through) are written out as cell files. A Python program sharing no code with the tool reads each file and runs every case in the research simulator; the answers, final switches and every exit must match the tool's, case by case, and the second verifier must accept every file. Also: how many of the 300 nets drawn at each size are the same net drawn again.

## Predictions

1. **One run at a time, start known: nothing passes.** No change gives a wrong answer on a case whose own exhaust is untouched, in nets or in wholes with a memory. *Weak.*
2. **Start not known: wrong answers pass** in wholes with a memory. *Weak:* query4 alone has 49 such changes.
3. **An unread part hides wrong answers.** In nets of four gates, more than one answer-changing change in a hundred has its exhaust differ in one gate only. *Weak.*
4. **No sampled pair is an answer escape.** *Weak:* 0 of 447,684 for the memories alone.
5. **The wrong switch gives no wrong answer unseen one operation later**, with the correct whole or the changed one, to a checker who holds the right state. *Weak.*
6. **Some wrong switches pass a second operation unseen** with the answer right. *Weak.*
7. **The Python recount agrees on every case** and the second verifier accepts every file. *Firm.*

## Decision rules

* If 1 fails, the sentence attacked is wrong as written: a wrong answer can pass a run. It is then restated with the count.
* If 4 fails, the rule holds for one wrong element and not for two.
* If 5 fails, a whole with a memory lets a wrong answer through on the second operation, and the join with a memory stands for one operation only.
* If 7 fails, nothing in the two journals stands until the difference is found.

---

# Results

Frozen text above: SHA-256 `8755dcdae4d357a4cda7f10bc2fb3f74ce8a2032b4cd62d1d793162223b33b46`, taken before the attacks were written into the tool.

Run on 22 December 2026 with `open join` in [open.c](../experiments/exhaust/open.c) and [nets.py](../experiments/exhaust/nets.py), on NEON. Outputs: [out-redteam-runs.txt](../experiments/exhaust/out-redteam-runs.txt), [out-redteam-pairs.txt](../experiments/exhaust/out-redteam-pairs.txt), [out-redteam-next.txt](../experiments/exhaust/out-redteam-next.txt), [out-redteam-after.txt](../experiments/exhaust/out-redteam-after.txt), [out-redteam-recount.txt](../experiments/exhaust/out-redteam-recount.txt). Before the attacks, the changed tool gave again, byte for byte, recorded soundness and fault output for chains, nets and wholes with a memory.

## Predictions

| | Prediction | Result |
|---|---|---|
| 1 | One run at a time, start known: nothing passes | **Held.** 0 changes, 0 cases, in 1,041 wholes. |
| 2 | Start not known: wrong answers pass | **Held.** 3,796 changes in wholes with query4. |
| 3 | An unread part hides wrong answers | **Held.** 32.0% of the answer-changing changes in nets of four gates. |
| 4 | No sampled pair is an answer escape | **Held.** 0 of 1,202,739 sampled pairs that alter an outcome. |
| 5 | The wrong switch gives no wrong answer unseen one operation later | **Held.** 0 of 129,504 second operations with the correct whole, 0 with the changed one. |
| 6 | Some wrong switches pass a second operation unseen | **Held.** 17,864 with the correct whole, 9,256 with the changed one. |
| 7 | The Python recount agrees on every case | **Held.** 17,736 of 17,736 cases; 178 of 178 files accepted. |

No decision rule is met. **The sentence attacked stands, for a checker who knows the input and the start.** What the attacks add is below: the sentence was about answers, and the count of escapes understated what happens to switches.

## Attack 1: one run at a time

| Wholes | | Changes that run | That change an answer | With a wrong answer on a case whose exhaust is untouched | Such cases | With a wrong switch, right answer, exhaust untouched on that case | Such cases | Answer-changing, exhaust differs in one part only | Share |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Nets, 2 gates | 300 | 886,828 | 60,966 | 0 | 0 | 354 | 1,307 | 31,590 | 51.8% |
| Nets, 3 gates | 299 | 4,327,659 | 196,388 | 0 | 0 | 543 | 2,006 | 72,329 | 36.8% |
| Nets, 4 gates | 294 | 12,618,585 | 434,236 | 0 | 0 | 645 | 2,527 | 138,879 | 32.0% |
| Into a memory | 96 | 15,642,256 | 847,464 | 0 | 0 | 274,772 | 3,516,128 | 699,328 | 82.5% |
| Out of a memory | 32 | 4,590,485 | 252,447 | 0 | 0 | 52,470 | 383,648 | 37,795 | 15.0% |
| Through a memory | 20 | 7,199,239 | 219,092 | 0 | 0 | 32,197 | 557,172 | 28,392 | 13.0% |

**No wrong answer passes a single run.** In every case where an answer is wrong, that case's own exhaust differs from the reference.

**A wrong switch does, far more often than the escapes say.** An escape keeps the exhaust on every case; there were 220, 339 and 411 in the nets and 1,288, 146 and 243 in the wholes with a memory. Counted a run at a time, the changes that leave a switch wrong on some case with that case's exhaust untouched are 354, 543 and 645 in the nets and 274,772, 52,470 and 32,197 with a memory. They are seen on some other case, which a checker of one run does not have.

The checker who does not know the start:

| Wholes | Changes with a wrong answer and the exhaust of some start on that input | Such cases | Where the answer is that start's as well | Such cases |
|---|---:|---:|---:|---:|
| Into a memory | 2,948 | 30,848 | 2,948 | 30,848 |
| Out of a memory | 588 | 2,592 | 588 | 2,592 |
| Through a memory | 260 | 2,608 | 260 | 2,608 |

All of these are in wholes with query4; lesson4 has no answer. Whenever the exhaust is that of another start, the answer is too: the whole behaves exactly as if it had started somewhere else.

## Attack 2: a part nobody reads

The last two columns of the first table. Of the changes that alter an answer, the exhaust differs in one part only for 51.8%, 36.8% and 32.0% in nets of 2, 3 and 4 gates, 82.5% into a memory, 15.0% out of one and 13.0% through. Leave that one part unread and each of them is a wrong answer unseen.

## Attack 3: two changes at once

| Wholes | | Pairs drawn | That run | That alter an outcome | Escapes | Answer escapes |
|---|---:|---:|---:|---:|---:|---:|
| Nets, 4 gates | 20 | 1,000,000 | 644,240 | 625,439 | 9 | 0 |
| Into a memory, first 20 | 20 | 1,000,000 | 201,703 | 195,929 | 14 | 0 |
| Out of a memory, first 20 | 20 | 1,000,000 | 168,642 | 168,287 | 0 | 0 |
| Through a memory | 20 | 1,000,000 | 218,669 | 213,084 | 5 | 0 |

Every escape leaves a switch wrong and no answer. A sample, and no bound.

## Attack 4: the wrong switch, one operation later

For the escapes of the wholes with a memory, as frozen. A run that fails is reported by the runtime and counts as seen.

| | Escapes | Wrong states | Second operations | That fail | Seen in the exhaust | Wrong answer, exhaust the same | Wrong switch still, answer right, exhaust the same | Share | Nothing differs |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Into, correct whole | 1,288 | 12,416 | 99,328 | 8,064 | 79,680 | 0 | 11,584 | 11.7% | 0 |
| Into, changed whole | 1,288 | 12,416 | 99,328 | 9,216 | 84,480 | 0 | 5,632 | 5.7% | 0 |
| Out of, correct whole | 146 | 2,264 | 9,056 | 64 | 6,664 | 0 | 2,328 | 25.7% | 0 |
| Out of, changed whole | 146 | 2,264 | 9,056 | 64 | 7,688 | 0 | 1,304 | 14.4% | 0 |
| Through, correct whole | 243 | 2,640 | 21,120 | 416 | 16,752 | 0 | 3,952 | 18.7% | 0 |
| Through, changed whole | 243 | 2,640 | 21,120 | 992 | 17,808 | 0 | 2,320 | 11.0% | 0 |

No second operation gives a wrong answer with the exhaust the same. No wrong state is put right by a second operation. Between 5.7% and 25.7% of second operations leave it wrong and unseen.

## Attack 5: who says so

* 178 wholes were written as cell files: 25 nets of four gates, 25 through, and all 96 into and all 32 out of a memory (the frozen text said 25 of each; all were written).
* The Python recount, with its own reader and the research simulator, gives the same answers, final switches and exits as the tool on 17,736 of 17,736 cases.
* The second verifier accepts 178 of 178 files.
* Of the 300 nets drawn, 298 are different at two gates, 300 at three and 300 at four. The 20 drawn through are 20 different wholes.

The recount checks what the tool sees a whole do. The comparison of a whole with its parts is still made by the tool alone.

## Added after the run: every wrong switch that passes a run

Not frozen. Attack 1 found far more wrong switches passing single runs than there are escapes, and Attack 4 as frozen followed only the escapes. So the same second operation was run from every state left wrong on a case whose own exhaust was untouched, for every change, in all 1,041 wholes.

| | Changes | Wrong states | Second operations | That fail | Seen in the exhaust | Wrong answer, exhaust the same | Wrong switch still, answer right, exhaust the same | Share | Nothing differs |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Nets, 2 gates, correct whole | 354 | 354 | 2,832 | 1,090 | 1,214 | 0 | 528 | 18.6% | 0 |
| Nets, 3 gates, correct whole | 543 | 543 | 4,344 | 1,612 | 1,996 | 0 | 736 | 16.9% | 0 |
| Nets, 4 gates, correct whole | 645 | 645 | 5,160 | 1,972 | 2,380 | 0 | 808 | 15.7% | 0 |
| Into, correct whole | 274,772 | 1,294,832 | 10,358,656 | 599,872 | 9,115,184 | 0 | 643,600 | 6.2% | 0 |
| Into, changed whole | 274,772 | 1,294,832 | 10,358,656 | 984,240 | 9,118,240 | 0 | 256,176 | 2.5% | 0 |
| Out of, correct whole | 52,470 | 332,280 | 1,329,120 | 128 | 1,108,968 | 0 | 220,024 | 16.6% | 0 |
| Out of, changed whole | 52,470 | 332,280 | 1,329,120 | 113,952 | 1,123,208 | 0 | 91,960 | 6.9% | 0 |
| Through, correct whole | 32,197 | 200,615 | 1,604,920 | 832 | 1,326,358 | 0 | 277,730 | 17.3% | 0 |
| Through, changed whole | 32,197 | 200,615 | 1,604,920 | 163,246 | 1,333,236 | 0 | 108,438 | 6.8% | 0 |

For the nets the changed whole gives the same counts as the correct one. Again no second operation gives a wrong answer with the exhaust the same, of 13,305,032 with the correct whole and as many with the changed one.

## What survived, and what did not

* **Survived: no wrong answer unseen.** Per run, for one changed element, for a checker who knows input and start and reads every part. Also on the operation after, from every wrong state found. Also in 4,000,000 sampled pairs of changes.
* **Did not survive as stated: "escapes are rare."** That was true of escapes as defined, over all cases at once. A run at a time, a wrong switch passes unseen in 274,772 changes into a memory against 1,288 escapes. The earlier figures for escapes are right and answer a different question from the one a running checker asks.
* **Confirmed as conditions, with their cost:** the checker must know the start (else 3,796 changes give a wrong answer that looks like another start's right one), and must read every part (else 13% to 83% of answer-changing changes are hidden by one unread part).
* **A wrong stored state does not heal and is not always seen.** It gave no wrong answer on the next operation in any run here. What it does over many operations in a whole was not run.

## Limits

* One operation after the wrong one, not a session. [Sessions](exhaust_atoms.md) were measured for the memories alone.
* Pairs are sampled; the second-operation runs use one changed element.
* The comparison with the parts is the tool's own; the recount covers the whole's behaviour.
* Everything in [the two](join.md) [journals](join_nets.md) about size still holds: nothing here is too large to run whole.
