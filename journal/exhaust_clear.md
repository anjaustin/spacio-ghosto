# Getting clear: the rule behind escapes, what happens next, and other couplings

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[The open ends](exhaust_open.md) left three things unclear. The shapes of the escapes were read from visits, with no rule for why the paths rejoin. 17,510 one-element changes are different cells that no declared case tells apart, and were not examined. And the only size series was copies that do not interact.

An **escape** changes an answer or a final switch on some declared case and keeps the exhaust on every one. Its **wrong states** are the final states it leaves that differ from the original's.

## The rule, stated before it is tested

The fabric is deterministic. If on some tick two runs have the same active sites, and their switches agree at every site either run visits from that tick on, then every visit and every exit from that tick on is the same. So a fault can hide from the exhaust only if its runs come back to the same active sites, and the switches it left different are never visited again in that run. Such a switch is wrong and unread.

## Part 1: do the escapes obey the rule?

The 29 one-element escapes and the 6 pair escapes, in `learn.simulate`, every declared case. For each case in which a visit differs: the first and last tick with a differing visit; whether the active sites are equal on every later tick; and whether any site whose switch ends different is visited on a later tick in either run.

## Part 2: what the next operation sees

A wrong state is wrong and unread within its own run. The next run may read it. For each wrong state W left by a one-element escape of the lesson or of a query, with F the state the original leaves: run the original operations from W and from F. For the four-key memory the operations are the lesson and the query, each with its 4 input values; for the eight-key memory, the query with its 8.

* **Caught** by an operation: its status, answer or exhaust differs between W and F.
* **Silent** for an operation: none of those differ. Then the two final states are compared: **healed** if equal, else still wrong, and the next operation is tried, to a depth of 3.

## Part 3: are the unseen different cells reachable?

For each of the nineteen cells: how many declared cases end in a declared starting state. If every one does, the declared states are closed under the cell. A changed cell that agrees with the original on every declared case, final switches included, then never leaves them either, and never reaches a start on which it differs.

## Part 4: other couplings

The two composites of [the closed loop](closed_loop.md): a router cell, a memory cell and an inverter on three grids, 20 sites, coupled by routing links; the routed lesson by answer (15 ticks) and the router lesson by input (24 ticks). Each as one cell: 16 starts (4 router states by 4 memory states), one input bit, taps on its yes and no signals. Every one-element change, as before.

## Predictions

1. **The rule holds.** In every case of all 35 escapes the active sites are equal on every tick after the last differing visit, and no site left different is visited again. *Firm.*
2. **The window is short.** Differing visits span at most 2 ticks. *Weak.*
3. **The next operation catches it.** Every wrong state is caught by at least one next operation, through the exhaust. *Weak.*
4. **Not every next operation.** For at least one wrong state, some next operation is silent. *Weak.*
5. **It can stay hidden.** For at least one wrong state, some sequence of 3 operations is silent throughout and leaves it still wrong. *Weak.*
6. **Closed.** Every declared case of the lesson and of both queries ends in a declared state. *Firm.* At least one gate is not closed. *Weak.*
7. **Composites, answers.** Neither composite has an answer escape. *Weak.*
8. **Composites, escapes.** Each composite has at least one escape, and escapes are fewer than 0.1% of the changes that change the outcome. *Weak.*

## Decision rules

* If prediction 1 fails, the rule as stated is not what makes an escape, and the cases that break it are the result.
* If prediction 3 holds, an escape is **deferred, not lost**: the exhaust of one of the next operations shows it. Prediction 5 then says how long it can wait.
* If the memory cells are closed, the unseen different cells are **unreachable**: no sequence of declared operations from a declared state can tell them from the original.
* If prediction 7 fails, completeness for answers does not hold for that coupling.

---

SHA-256 of everything above this line, taken before the first run: `26a43dabb616941fe5697d0ed1f89d4c25afca539b5029d2a201df68e4c6e5aa`.

# Results

22 December 2026. Apple M4. The first run is the one reported. Part 1 is [rule.py](../experiments/exhaust/rule.py) in `learn.simulate`; Parts 2 to 4 are the `after`, `closed` and `composite` modes of [open.c](../experiments/exhaust/open.c). Outputs are `experiments/exhaust/out-clear-*`.

**Witnesses.** Parts 2, 3 and 4 were run on NEON and again on the scalar backend, which runs each case alone: every line and every escape is identical.

## Part 1: the escapes obey the rule

35 escapes, 4,654 cases with a differing visit. In every one the active sites are equal on every tick after the last differing visit, and no site whose switch ends different is visited again in either run. **No case breaks the rule.**

The differing visits span 1 tick in 4,590 cases and 2 ticks in 64. The two runs are apart for one or two ticks and then are the same run.

## Part 2: the next operation

1,234 wrong states: 146 from the 15 escapes of the lesson, 64 from the 4 of the four-key query, 1,024 from the 4 of the eight-key query.

| | Wrong states | Caught by some next operation, through the exhaust | With a silent next operation | Still wrong and silent after 3 operations |
|---|---:|---:|---:|---:|
| Four-key lesson | 146 | 146 | 40 | 40 |
| Four-key query | 64 | 64 | 16 | 16 |
| Eight-key query | 1024 | 1024 | 512 | 512 |
| **All** | **1234** | **1234** | **568** | **568** |

* **Every wrong state is caught by the exhaust of at least one next operation.** 1,234 of 1,234.
* **Not by every one.** For 568 wrong states some next operation is silent. A wrong state is caught by as few as 2 of the 8 next operations of the four-key memory and as few as 4 of the 8 queries of the eight-key memory.
* **It can wait.** For 568 wrong states there is a sequence of three operations that is silent throughout and leaves the state still wrong. The numbers for one, two and three operations are the same: 568, 568, 568.
* For 11 of the 23 escapes every next operation catches every wrong state.

## Part 3: the unseen different cells are unreachable

Every declared case of every one of the nineteen cells ends in a declared starting state: 4 of 4 for each gate, 64 of 64 for the lesson and the four-key query, 2,048 of 2,048 for the eight-key query. Every gate ends in the state it started in.

So the declared states are closed under each cell. A changed cell that neither observer sees agrees with the original on every declared case, final switches included, so it is closed over the same states. The 17,510 that differ from the original do so only on starts that no sequence of declared operations from a declared state can reach. This step is a deduction from two measured facts, not a third measurement.

## Part 4: other couplings

| Composite | Sites | Ticks | Links | Cases | Run | Outcome and exhaust | Escapes | Answer escapes | Exhaust only | Neither |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Routed lesson by answer | 20 | 15 | 9 | 32 | 21,622 | 4,907 | 9 | 0 | 48 | 16,658 |
| Router lesson by input | 20 | 24 | 6 | 32 | 66,118 | 12,921 | 9 | 0 | 46 | 53,142 |

* **No answer escape in either.** Here the answers are the router's yes and no signals.
* **Nine escapes each,** all in the final switches: moved deliveries, added links and, in the routed lesson, two moved pulses. That is 0.18% of the changes that change the outcome for the routed lesson and 0.070% for the router lesson.

## Predictions against results

1. **The rule holds: held.** 0 of 4,654 cases break it.
2. **The window is short: held.** 1 or 2 ticks.
3. **The next operation catches it: held.** 1,234 of 1,234, through the exhaust.
4. **Not every next operation: held.** 568 wrong states have a silent one.
5. **It can stay hidden: held.** 568 wrong states, through three operations.
6. **Closed: half held.** The lesson and both queries are closed. So is every gate, where at least one was predicted not to be.
7. **Composites, answers: held.**
8. **Composites, escapes: half held.** Both have escapes; the routed lesson's rate is 0.18%, over the 0.1% predicted.

## Reading

By the decision rules:

* **The rule is what makes an escape.** A fault hides from the exhaust when its run rejoins the original within a tick or two and the switch it left wrong is not read again in that run. Nothing else was found.
* **An escape is deferred, not lost.** The wrong switch is unread only until an operation reads it, and then the exhaust shows it. Every wrong state found is one operation away from being caught. Which operation matters: one that does not pass the wrong switch says nothing, and can go on saying nothing.
* **The unseen different cells are unreachable.** Within its declared states and operations, a cell that passes its file is the cell.
* **Completeness for answers holds for both other couplings.** With the gates, the queries, the tilings and these two, no fault of one element has given a wrong answer with a right exhaust anywhere it was looked for.

## What is still not known

* **Size.** Nothing larger than 36 coupled sites exists in this architecture. The tilings reach 72 sites without coupling. Every statement here is about cells that small.
* **Two or more elements wrong in any way** are sampled, not exhausted.
* **Completeness for answers is measured, not proved.** The rule explains why an escape costs only an unread switch. It does not by itself forbid a wrong answer with a right exhaust; no such fault was found among the 494,496 one-element changes that change an outcome, across the nineteen cells, the tilings and the two composites, and none in the pairs.
