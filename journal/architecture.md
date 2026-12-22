# The architecture so far: what is measured, what it costs, and what it points at

Written 22 December 2026. This note gathers the results of eight experiments into one place. It makes no new measurement. Every number in the sections "What is measured" and "Laws" comes from the note it links to, where the frozen predictions, the raw output and the steps to reproduce it are. The sections "Hypotheses" and "Extrapolation" are not measured and say so.

All of it was run on one machine, an Apple M4 under macOS 26.7.3, on the scalar, NEON and OpenCL backends. "Measured" below always means: within the bounds of the search or test named, on that machine.

## The thesis

Cells that are **cellular, composable, self-addressing, autorouting, specialized**: small learners and memories built from one rule, that find each other through their interfaces and work together with no host deciding anything on their behalf.

## The parts

* **The rule.** A site holds one bit. A pulse at a site goes north if the bit is 0 and east if it is 1, and then the bit flips. All sites update together, and two pulses arriving at one site merge. Edges to the north and east are open: a pulse that leaves is gone.
* **A cell** is a 3×3 rectangle of sites with fixed starting bits (its layout). The memory cell used throughout is layout 2: program 240, word 0 at site 3, word 1 at site 1.
* **A frame** is a fixed schedule of pulses at a cell's boundary sites. The **gate frame** is five pulses in 12 ticks that read one of the cell's two words and return the cell to what it held.
* **A key** is the tick of one pulse: at site 1, tick 4 means 0 and tick 0 means 1. The value is carried in time, not in a wire.
* **A link** copies the activity of one site at one tick to a boundary site at a later tick. Links are fixed before a program runs. They are the only way information goes back against the grid.
* **A host decision** is a choice of program that depends on a key, an input or a reading. The host still chooses the kind of operation and writes the input as a pulse tick.
* **A contract** says what a frame does to every state the cell can hold. Nothing counts as working until it holds from all of them.

## What is measured

Each row is one pre-registered experiment. Predictions were frozen under a SHA-256 digest before any run.

| Note | Question | Result |
|---|---|---|
| [Memory layer](memory_layer.md) | Can many learners write labeled histories into one shared index and be found and rebuilt exactly? | 5,632 of 5,632 logs rebuild tick for tick; 179,982,576 bytes of trace from 1,038,360 bytes of logs. A fingerprint of what a learner knows finds its class first in 512 of 512 queries; a fingerprint of its answers was killed |
| [Combined grid](combined_grid.md) | Can one cell route, record and answer by key with no links? | It reads by key (two words). It cannot record: no set or toggle in 131,518,800 keyed frames |
| [Return links](return_links.md) | How many links make recording possible? | One link sets or clears a word (353,156, 2,800 and 368,528 frames). No keyed write with 2 links or fewer. A two-key memory works with one host decision per lesson |
| [Routing](routing.md) | Can one specialist's answer pick another's lesson? | Not by presence alone: a link can say "yes" but not "no". With an inverter cell, yes: 9 links, 32 of 32 cases, 0.6 of the host loop's time on the CPU |
| [Closed loop](closed_loop.md) | Can every operation run with no host decision? | Yes. The input's own pulse gives both "yes" and "no". 6 links per router lesson, 64 of 64 cases, 100,000 operations with no mismatch |
| [Scaling](scaling.md) | Do two two-key memories act as one four-key memory? | Yes, with no AND gate. 28 links per lesson and 24 per query, 64 of 64 cases, 100,000 operations with no mismatch |
| [Shared line](stacking_line.md) | Do the frames survive two cells sharing one grid? | Upstream, exactly (64 of 64). Downstream, never (0 of 64): 3 pulses cross on every operation, and the neighbour loses its entrances |
| [Lane](medium_lane.md) | Does a row of switches between the cells act as a medium? | As a drain, yes: one row and 4 fixed pulses (8,600 candidates). As an entrance or a signal path, no, within bounds. A row of 3 switches is a binary counter (128 of 128) |

### Strengths

1. **No host decisions.** In the two-key and four-key systems every lesson and query is a fixed program chosen only by its kind. The key is a pulse and the cells do the selecting. Random episodes of 100,000 operations on scalar and NEON and 10,000 on OpenCL gave no mismatch, in [the closed loop](closed_loop.md) and in [scaling](scaling.md).
2. **Selection without an AND gate.** A link copies one site, so nothing combines two signals. The four-key memory selects one cell of two by sending the word's pulses to both and a **complement** to the one not selected, which makes them pass without effect. Composition used only what was already there.
3. **Reading by key costs nothing.** The key pulse takes the place of a fixed pulse of the gate: 6 pulses in 12 ticks, no link, no decision, the same as the cheapest frame that reads one fixed address ([combined grid](combined_grid.md)).
4. **One-way flow gives isolation.** Nothing flows back against the grid, so an upstream cell behaves the same whether its edge is open or shared: 64 of 64 in both tilings ([shared line](stacking_line.md)). A cell can be reasoned about without knowing what lies downstream.
5. **One substance.** Memory, router, inverter and lane are the same switches with different starting bits and frames. Nothing in the system is a special part.
6. **Exactness that can be checked.** Every chosen program gives the same result, and where traces were compared the same trace, in `learn.simulate` and in `libsg` on scalar, NEON and OpenCL. The native runtime audits every tick of every run. Histories rebuild exactly from their logs.
7. **The interfaces are the composition.** A specialist answers at one site and tick and takes its input at one site and tick. Each lesson contract is a pair of frames, so whoever drives the signals picks the lesson. No specialist was changed to be composed.
8. **Small and fast.** A four-key lesson takes 0.45 to 0.54 µs on one core. A routed lesson in one program takes about 0.6 of the time of the host loop it replaces on the CPU and about 0.5 on the GPU.

### Costs

1. **Links grow with cells.** A lesson schedules 6 links for two keys and 28 for four; a query goes from 0 to 24. Every operation drives every cell, and about half the links fire.
2. **Removing a host decision costs links.** A routed lesson is 9 links against one decision and one link. By the count of outside bits the host loop is cheaper; the gain is the removed decision and execution.
3. **A cell holds little.** A 3×3 cell is a two-word memory. No program on its other sites makes it hold four.
4. **The in-grid medium is dear.** A one-row lane returns only every eighth pulse, so links remain the practical medium between cells.
5. **Self-addressed programs are slower than a frame the host picks.** The four-key lesson is a 24-tick program against a 12-tick frame: 0.45 to 0.54 µs against 0.27 to 0.30 on the CPU.

## Laws

These are the negative results. Each rests on an argument from the rule and on a measurement that agrees with it. They say where the architecture stops, and that is why they are worth as much as the positive ones.

1. **No fixed frame can set a bit it does not know.** The arrivals at a site never depend on the site's own value, so a frame changes it the same way whatever it held: it can toggle, never set. This holds for any rectangle, pulse count and length. Measured: 257,889 of 257,889 site checks on random frames in rectangles up to 6×6 ([combined grid](combined_grid.md)).
2. **Recording needs a return link.** A lesson that changes nothing when repeated needs information to go back against the grid. With no link there is no set or clear up to 6 pulses; with one link there are hundreds of thousands ([return links](return_links.md)).
3. **A link says "yes" and never "no".** It copies presence. Of 24,805 router frames, 1,848 have a "yes" site and none has a "no" site ([routing](routing.md)). The "no" has to be made: by an inverter cell, or by an input that arrives at one of two ticks.
4. **An upstream cell cannot tell what is downstream.** This is law 1's argument across a cell boundary ([shared line](stacking_line.md)).
5. **What leaves a cell is information about it.** Flush against a neighbour, every operation sends 3 pulses across, and where they cross depends on what the cell holds. One crossing equals a stored word for both inputs ([lane](medium_lane.md)).
6. **A medium made of switches cannot block and return.** A site that turns a pulse aside is left flipped, and the visit that flips it back sends a pulse through. Of 553,532 frame passes that made the exhaust harmless, none kept the neighbour untouched.
7. **A row of switches counts.** Driven from one end, a row of n sites holds (start + pulses) mod 2ⁿ. Measured for n = 3 in 128 of 128 cases. A medium therefore has state and a contract, like any other cell.

Laws 1, 4 and 6 are arguments checked by measurement, not proofs. The research proves the step behind law 1 in Lean for one site of one circuit ([`Prior.lean`](../research/ca_routing/Prior.lean#L138-L171)); the general case is not checked there.

## Where the bounds are

* Cells are 3×3 and hold two words. Systems have at most two memory cells: four keys.
* Searches are bounded as each note states: pulses per frame, links per frame, 12 or 24 ticks.
* One machine. The AIE backend and any other hardware took no part in these experiments.
* The shared-grid tests used frames found for cells that stand alone, and the lane test covered the north line only.
* Lane counts for one and two rows per frame, and the entrance counts, rest on two simulators that agree with each other and with the witnesses; they were not recounted by an independent program.
* Speed work outside these notes: the audit's counts and the start check were vectorized and are in the runtime, with their measurements in the commit messages. A bit-sliced prototype that runs 128 starting states at once measured about 10 times the speed per run on a small program and about 2 times on a large one, but it returns no trace and no audit, was never committed, and its numbers are not recorded in this repository.

## Hypotheses

None of these is tested. Each names what would confirm it and what would kill it.

1. **Composition nests.** With two and three address bits, a lesson frame's shared pulses can be split among the bits, each with its own complement, so that only the cell matching every bit records. *Confirms:* a complement set exists for two bits and for three, and the eight-key and sixteen-key memories hold from every state. *Kills:* no complement set within bounds for two bits. *Why it matters:* each added bit would double capacity with no host decision.
2. **Exhaust is an output channel.** A downstream cell can learn its neighbour's stored word from the pulses that cross, with no query and no link. *Confirms:* a frame in cell 1 that ends with cell 0's word copied or answered, from all states. *Kills:* no such frame within bounds, or none that lets both cells return.
3. **Draining and signalling are one problem.** A cell and its lane, searched together, do better than a cell found alone and joined afterwards. *Confirms:* a jointly searched pair that drains with fewer pulses than 4, or that also carries the answer. *Kills:* joint search finds nothing the separate search did not.
4. **Counting is native.** Thresholds, tallies and timers can be built from rows instead of memory cells. *Confirms:* a row that, with a fixed frame, emits a pulse on exactly the k-th input and returns. *Kills:* the carry out of the row cannot be used without disturbing what it counts.
5. **A one-row lane is an entrance at 8 pulses.** The counter predicts the smallest returning delivery; the search stopped at 6. *Confirms:* a delivery of the query's pulses with 8 lane pulses that returns. *Kills:* none at 8 either.
6. **Cost can grow with depth, not with cells.** If a signal can be routed through cells rather than sent to all of them, links per operation would grow with the number of address bits. *Confirms:* an eight-key memory whose lesson schedules fewer links than the broadcast design of hypothesis 1. *Kills:* every routed design needs as many links as the broadcast one. This depends on hypothesis 1.
7. **Pipelines can be verified front to back.** By law 4, a line of cells can be checked one cell at a time, each given only what crosses from the one before. *Confirms:* a three-cell line whose whole behaviour equals the composition of its cells' measured behaviours. *Kills:* a case where it does not, which would also break law 4.
8. **Shared learning across specialists.** Learners that write labeled contributions into one memory are an addressing problem: a label is more address bits. *Confirms:* two learners recording into one nested memory under their own labels, each reading back only its own. This depends on hypothesis 1 and on [the memory layer](memory_layer.md).

**Order.** Hypothesis 1 first: 6 and 8 depend on it. Hypotheses 2 and 5 are small and independent and can run beside it.

**Update, 22 December 2026: hypothesis 1 was tested and killed for lessons.** In [nesting](nesting.md), a query selects one of four cells by two address bits (48 links, 2,048 of 2,048 cases), but no lesson does, for any of the 15,058 lesson pairs, and nothing nests to three bits. Broadcast and cancel stops at one address bit for writes. Hypothesis 6, routing a lesson to one cell instead of sending it to all, no longer depends on hypothesis 1: it is now the only way left to more keys in this layout.

**Update, 22 December 2026: the fabric has an AND.** [The logic basis](logic_basis.md) measured which functions of two signals a cell of up to 4 sites computes and still returns. Within its frozen bounds, none that depends on both signals. One pulse past them, AND, OR and AND-with-one-negated exist in two sites with 6 pulses and no link, and NOT with 3 pulses and one link. So strength 2 above, selection without an AND gate, was a workaround and not a necessity, and a decoder built from gates is a second way to more keys, beside routing. It is not built yet.

## Extrapolation

This section is opinion. Nothing in it is measured, and some of it will be wrong.

**The measured results keep landing on one distinction.** Forward flow is free and feedback is the cost. Everything that flows with the grid, reading, routing by key, selecting, counting, came at no cost in outside information: no links, no decisions. Everything that needed the grid to know something about itself, recording a lesson once, saying "no", closing a loop, cost links, and the number of links is a count that can be read off the program. Laws 1 to 3 are that boundary seen from three sides.

If that holds as the system grows, the architecture is pointing at four things.

1. **A way to price learning.** A link is one bit of information sent backward in time-order through a machine that otherwise only flows forward. A lesson cost 1 link with a host decision, 6 with none, 28 for four keys. That is a cost curve for learning in units that do not depend on the hardware. A system whose forward computation is free and whose every act of learning has a counted price is unusual: in most learning systems the two cannot be told apart. The question it raises is what the least number of return links per learned bit is, as capacity grows, and whether nesting changes the exponent.

2. **Learners that can be audited whole.** Each cell's contract is checked from every state it can hold, each run is audited tick by tick, and each history rebuilds exactly. Composition has so far kept all of that: the four-key memory was checked in all 64 cases, not sampled. If nesting keeps it too, the result is a learning system whose behaviour is known exactly at every size it has been built at, with a record that anyone can replay. That is the opposite trade from statistical learning: very small capacity per part, and nothing about any part left unknown. The memory layer is the same idea at the level of histories: many small exact learners, one shared index, every contribution labeled and rebuildable.

3. **A machine that is one material.** Memory, routing, inversion, counting and the medium between cells all came out as the same switches. The parts differ only in starting bits and in what is driven at their edges. With one-way flow, law 4 lets such a machine be built and checked from the upstream end, and nothing built later can disturb what was checked before. On hardware that is a fabric of identical sites with a sparse set of timed feedback wires, and the feedback wires are the only part that needs design. The existing GPU and AIE work is that fabric already; what these experiments add is the claim that the fabric needs no second kind of part.

4. **Computation where what is discarded is not noise.** Law 5 is the result I did not expect. A cell's exhaust is a function of its state: one crossing was a stored word. In this rule a pulse is never destroyed inside the grid except by merging, and it carries the history of the switches it met. A design that treats the edge as a drain throws that away, and the lane experiment says a drain is also the dearest thing to build. A design that treats every edge as an output would have no exhaust at all: each cell's leavings would be the next cell's input, as in a line where the only thing ever discarded leaves at the far end. Whether that can be made to work is hypothesis 2 and 3, and I think it is the most important open question here, more than nesting, because it decides whether cells compose by links (counted, external) or by contact (free, local).

**What would make this wrong.** If nesting fails at two bits, capacity stops at four keys and the cost curve in point 1 has two points on it. If links per lesson grow in proportion to cells with no routed design that does better, the architecture is exact but does not scale. If joint search of cells and lanes finds nothing, contact composition is dead in this rule and links are the only medium. Each of those is one bounded experiment.

**Where I would put the weight.** The strongest evidence is for point 2: exact, audited, self-addressed operation has held at every step so far. The weakest is for point 4, which rests on one crossing in one layout. Point 1 is a framing rather than a result until there are more than three points on the curve.
