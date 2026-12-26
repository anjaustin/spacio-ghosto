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
