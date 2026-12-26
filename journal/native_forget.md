# Exactly when a wire forgets, in every grid

**Statements, predictions and decision rules, written 26 December 2026 before any of them was proved in Lean and before any run.** Results follow in a later section; this section is not edited afterwards. Unlike the entries before it, this text is committed alone, before the proofs, the tools and the results exist, so that the history of the repository shows the order.

## Where this starts

[Running the machine backwards](native_reverse.md) measured that a wire forgets exactly when it closes a loop, on 2,737 tame wires. [The reasons, proved](native_proof.md) proved one half for every grid (`wire_keeps`: no loop, nothing forgotten) and the other half for columns only (`wire_forgets_column`), and named two gaps: other grids, and that the count in the statement is the one a run takes. In a loop the equation "k is what the source saw" can have more than one solution.

## The argument

Known before this text was written, worked on paper, nothing run. Let the wire go from s to d, and let D be one pulse put in at d. D is one-to-one (`pulse_one_to_one`), and order does not matter (`batch_add`).

Put the pulse in at d itself. If it does not pass s the wire is silent and the end is D(b). If it passes s, the wire puts in one more pulse at d, which meets the state D(b). So the end from b is the end from D(b). These are two different states, since D turns the bit at d, and they end as one. Some state sends the pulse from d through s as soon as s is at or east and at or north of d.

So the wire does not mix states in some complicated way. It runs the same reversible step again until a pulse misses the source, and a machine that repeats a step until a condition holds cannot say how often it did.

## What is stated

Grid w by h, any size. The pulse goes in at i, the wire goes from s to d; all three are sites of the grid, ports or not. "Below" means at or west of and at or south of. The count of a state b is the **least** k with k = `visits (wireLoad i d k) b s`.

1. **Exactly when.** There are two different states, each with a count, that end as one state if and only if d is below s, d is not s, and i is below s. *Firm.*
2. **The count is the one a run takes.** In the setting of `wire_run` (all sites together, a standing wire of any delay of at least 1, no two pulses arriving together, at rest), the k of the run is the least solution. *Firm.*
3. **One step.** If i = d and the pulse from b passes s, then b and D(b) have the same end, the count of b being one more than that of D(b). *Firm.*
4. **How much.** If i = d, with a sites east and c sites north from d to s, a + c > 0, then of the 2^(wh) states exactly 2^(wh) (1 - C(a+c, a) / 2^(a+c)) are the end of some state. The reason: the ends are the states D(z) for z whose pulse misses s, and a pulse reaches s from d along C(a+c, a) routes of a+c bits each. To be measured; Lean only if time allows. *Firm.*

If d = s, a wire that fires never stops; states that come to rest have count 0 and nothing is forgotten.

**Proved** means what it means in [the earlier entry](native_proof.md#what-counts): Lean 4.23.0, `import Std`, no `sorry`, `axiom` or `native_decide`, and only Lean's own axioms.

## What is measured

A Python program written from the rule, sharing no code with the Lean file or the tools before it.

* **Every case.** Every shape with at most 10 sites, w and h from 1; every i, s and d; every state. One pulse at a time, the wire's pulse going in after the last has left. A state not at rest after 2^(wh) + 1 pulses counts as never resting. For each triple: is the map from the resting states to their ends one-to-one, against statement 1; the least count against the number of times the wire fired; and for i = d the number of ends, against statement 4.
* **The machine.** The pairs of states the Lean proof gives, through the runtime on scalar and on NEON: a standing wire of delay w + h + 1, for every i, s and d of statement 1 where i and d are ports, on shapes the runtime builds, of at most 36 sites. Different starts, no refusal, at rest, one end.

## Predictions

1. Statement 1 is right on every triple. *Firm.*
2. The least solution is the number of times the wire fired, for every state that rests. *Firm.*
3. Statement 4 is right for every shape and every pair d, s. *Firm.*
4. Only d = s ever fails to rest. *Firm:* a cycle of D sends pulses along every route from d equally often, and some route misses s.
5. Every pair through the machine ends as one state. *Firm.*

## Decision rules

* One triple against statement 1 ends it as stated; the counterexample is reported first.
* If Lean accepts statement 1, "a wire forgets exactly when it closes a loop" may be said of every grid, for one pulse and one wire, with "the source can be reached from where the pulse goes in" added. If it is only measured, that word is used.
* If statement 2 is not proved, statement 1 is about counts and not about runs, and the text says so.

## Not covered

More than one wire, more than one pulse from outside, runs in which pulses meet, and whether any of this is new outside this repository.

## Results

*26 December 2026. The text above is as committed in `4481d05`: SHA-256 `197e979cc3b1b86987e45f725d8c1c0a9f18d3d91c8a26fa9ffa35fbfc6c004a` over its first 5,135 bytes.*

**A wire forgets exactly when the pulse it sends can come back to its source, and the source can be reached from where the pulse goes in. Proved for every grid, one wire, one pulse.** No statement was changed.

| | Statement | Verdict | Where |
|---|---|---|---|
| 1 | Exactly when | **Proved**, any w and h, any three sites | [`ProofGrid.lean`](../experiments/native/ProofGrid.lean): `forgets_iff` |
| 2 | The count is the one a run takes | **Proved** | `wire_run_least` |
| 3 | One step | **Proved** | `one_step` |
| 4 | How much | **Measured**, 500 of 500 pairs d, s. Not proved in Lean | [`forget.py`](../experiments/native/forget.py) |

Lean 4.23.0 accepts the file. The three theorems rest on `propext`, `Quot.sound` and `Classical.choice` and nothing else.

| | Prediction | Result |
|---|---|---|
| 1 | Statement 1 on every triple | **Held.** 10,298 triples i, s, d on the 27 shapes of at most 10 sites; 2,960 forget; 0 against. |
| 2 | The least solution is how often the wire fired | **Held.** 5,762,660 states at rest, 0 against. |
| 3 | Statement 4 | **Held.** 500 pairs, 0 against. |
| 4 | Only d = s ever fails to rest | **Held.** 132,046 states never rest, none where d is not s. |
| 5 | Every pair through the machine ends as one | **Held.** 183,648 pairs on NEON and the same on scalar; no two pulses inside on any tick. Without the wire, none of them ends as one. |

Outputs: [every case](../experiments/native/out-forget-cases.txt), [the machine](../experiments/native/out-forget-machine.txt).

## What it says

* **Forgetting is repeating until.** A looped wire runs one reversible step again until a pulse misses the source. What is lost is how often it did.
* **It can be counted.** With the pulse put in where the wire delivers, a wire that comes back over n steps, a of them east, leaves C(n, a) / 2^n of all states out of reach for good. One step back: half. The straight way back over n steps: one in 2^n.
* **The earlier rule needed one more clause.** "Exactly when it closes a loop" is about the grid as a whole. For one place to put a pulse in, the source must also be reachable from there; the measurement of [native_reverse.md](native_reverse.md) had this as the ports spoiled.

## How the proof goes

For i = d it is the argument above. For other i two pairs of states are given, by where the ways from i and from d to the source come together. If they meet before it, D turns the switch where they meet, and the pulse from i misses in one state and passes in the other. If they meet only at the source, the pulse from i passes in both, and the wire fires once from one and twice from the other.

## Limits

* These are theorems about the model in the file, as in [the earlier entry](native_proof.md#limits). The C runtime is measured, not proved.
* `wire_run_least` starts from a run that comes to rest with no two pulses arriving together. That such a run exists for the pairs is measured on the machine, not proved.
* The other half is about runs without that gap: any two runs as in `wire_run_least` with no loop and one end had one start.
* Delay w + h + 1 only, on the machine. One wire, one pulse from outside.
* Nothing here says that the result is new.

## To check it again

```
lean experiments/native/ProofGrid.lean
python3 experiments/native/forget.py cases 10
make all
cc -std=c11 -O2 -Iinclude -o build/forget experiments/native/forget.c build/libsg.a -ldl
for w in 1 2 3 6; do h=1; while [ $((w*h)) -le 36 ]; do python3 experiments/native/forget.py pairs $w $h; h=$((h+1)); done; done | build/forget
```
