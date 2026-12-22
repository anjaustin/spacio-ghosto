# The logic basis: which functions of two signals the smallest cells compute

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

Every composition so far has worked around one missing part. A link copies the presence of a pulse, so one signal can start an operation but two signals cannot be combined. [Routing](routing.md) had to build a "no" with an inverter cell. [Scaling](scaling.md) avoided an AND by sending pulses to both cells and cancelling them in one. [Nesting](nesting.md) showed that this avoidance stops at one address bit for lessons. So the question under all of them is what the fabric can compute from two signals at all.

## Question

For each of the 16 functions f of two bits: is there a small cell that takes two signals a and b as pulses, returns to its starting bits in all four cases, and has one site and tick that is active exactly when f(a, b) = 1? What is the smallest such cell, in sites, pulses and links?

## Design

**Cells.** Every rectangle of at most 4 sites that `libsg` can build: 1×1, 2×1, 3×1, 1×2, 1×3, 1×4 and 2×2 (width × height). Every setting of its starting bits.

**Pulses.** Each pulse is at a boundary site on one of ticks 0 to 7, and is one of three kinds:

* **fixed:** present in every case;
* **a copy of a:** present exactly when a = 1, as a link from a signal would deliver it;
* **a copy of b:** present exactly when b = 1.

**Links.** None, or one link inside the cell: from any site at any tick to a boundary site at a later tick up to 7, on a slot no pulse uses. It fires when its source is active.

**A candidate** is a cell, its starting bits, a set of pulses and at most one link. It is **valid** if, in all four cases of (a, b), nothing collides, the cell is empty of pulses within 12 ticks, and its bits end as they started. For a valid candidate, every site and tick is an **output** of the function given by its activity in the four cases.

**Bounds.** Up to 5 pulses with no link, up to 4 pulses with one link.

**Cost.** Links first, then pulses, then sites. For each function the search reports the cheapest candidate, the first in its order, and how many candidates have that cost.

**Witnesses.** The search has its own simulator. The cheapest candidate for each function found is run in all four cases in `learn.simulate` and in `libsg` on scalar, NEON and OpenCL, with the copies driven by the host. Their traces must agree with the search's, tick for tick.

## Predictions

1. **The inverter is found.** [Routing](routing.md) built NOT a in a cell 1 wide and 2 high, with two copies of a, two fixed pulses and one link. That candidate is inside these bounds, so NOT a (and NOT b) must be found, at a cost no higher than 4 pulses and one link. This is the control for the whole search.
2. **A single copy never returns.** No valid candidate has exactly one copy of a signal: a pulse that is present in some cases and absent in others flips the sites on its path in those cases only. So every function that depends on a needs at least two copies of a.
3. **OR:** a weak expectation that it exists with no link, since two pulses that meet merge.
4. **AND:** a weak expectation that it exists within these bounds. Worked by hand and not run: a copy of a can turn a switch so that a copy of b is sent to a site it would not otherwise reach. I do not know whether the cell can then be returned within the pulse bound.
5. **Functions that are 1 when both signals are 0** (NOR, NAND, XNOR, NOT a, NOT b and the constant 1 among them) need a fixed pulse, because with no signal and no fixed pulse nothing is active. No prediction of which exist beyond prediction 1.
6. **The witnesses agree** on every candidate run.

## Decision rules

* **The basis is complete** if AND and a negation of it or of a signal are found (AND with NOT, or NAND, or NOR). Then any function of any number of signals can in principle be built from cells and links, at a cost this search gives per gate. That includes selecting one cell by any number of address bits, which is not built or tested here.
* **The basis is incomplete within bounds** if neither AND nor NAND nor NOR is found. Then report which functions exist and what they have in common.
* If prediction 1 fails, the search is wrong: stop and find out why before reading anything else.

## Not tested here

Any composition of the gates found, including an address decoder; cells of more than 4 sites; more than one link; signals carried as a pulse's tick instead of its presence; and hardware other than this Mac.

## Results of the frozen runs

Run on 22 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code is in [experiments/basis](../experiments/basis). The section above is byte for byte the file whose SHA-256 was `62d6827269068f737c73dc61efdb56132caae31ab2ae08c9ec100731c1d8c575` before any run. The census took 32 seconds on 10 cores: 1,201,496,878 pulse sets over the 58 cells and starting bits, with 1,873,090 valid candidates with no link and 15,393,630 with one. [Output](../experiments/basis/out-basis.json)

| Function | Found | Cheapest |
|---|---|---|
| 0 | yes | nothing at all |
| 1 | yes | 2 fixed pulses, 1×1, no link |
| a, b | yes | 2 copies, 1×1, no link |
| NOT a, NOT b | yes | 3 pulses and one link, in a cell 2 wide and 1 high |
| AND, OR, XOR, NAND, NOR, XNOR, a AND NOT b, b AND NOT a, a OR NOT b, b OR NOT a | **no** | |

1. **The inverter is found: held.** It is also cheaper than the one [routing](routing.md) built: 3 pulses and one link against 4 and one, with 4,200 candidates at that cost.
2. **A single copy never returns: held with no link, failed with one.** With no link, 0 of 1,873,090 valid candidates have exactly one copy of a signal. With one link, 812,672 do: the link's pulse can be the second visit.
3. **OR: failed.** Not found.
4. **AND: failed.** Not found.
5. No prediction was made beyond the inverter. Of the functions that are 1 when both signals are 0, only NOT a, NOT b and the constant exist.
6. **The witnesses:** run below, with the follow-up's candidates.

**Decision: the basis is incomplete within bounds.** No cell of up to 4 sites, with up to 5 pulses and no link or up to 4 pulses and one link, computes any function that depends on both signals. What the six functions found have in common: each depends on at most one signal.

## Follow-up predictions, written 22 December 2026 after the frozen runs and before these

These runs are post-hoc and do not change the decision above.

Worked by hand after seeing the result, and not yet run. Take a cell 2 wide and 1 high, both sites holding 0, and drive the west site with a copy of b, then two copies of a, then a second copy of b, on ticks 0 to 3. The first copy of b stores b in the west site. The first copy of a then goes east exactly when b is stored, so the east site is active on tick 2 exactly when a and b. The remaining copies undo the west site. That leaves the east site visited twice when both are present, once when one is, and never when none is, so it needs one more copy of a and one more of b driven straight into it. That is 6 pulses: one more than the frozen bound.

1. **AND exists with 6 pulses and no link,** in the 2×1 cell. If the hand trace is right it is found there; whether a cheaper form exists in another cell is not predicted.
2. **Up to 6 pulses with no link, same cells and ticks:** no prediction for the other nine functions of both signals. A weak expectation that OR exists, by the same accounting: every site must be visited an even number of times in every case, and 6 pulses give three copies of each signal.
3. **Up to 5 pulses with one link:** no prediction.
4. If AND and NOT are both found, the basis is complete by the frozen decision rule, with the cost per gate that this follow-up measures. It stays a post-hoc result.

## Follow-up results

The file above, through the follow-up predictions, is byte for byte the one whose SHA-256 was `0babd36a663ae4b539b73c5df9a110c860a9f2eccc35df43eec365ec66b1ff7f` before any follow-up run. The census with up to 6 pulses and no link, or up to 5 and one link, took 9 minutes on 10 cores: 14,957,919,334 pulse sets, 10,920,338 valid candidates with no link and 110,859,676 with one. The frozen run reproduces unchanged with the default bounds. [Output](../experiments/basis/out-basis-6-5.json)

| Function | Fewest pulses, no link | Fewest pulses, one link | Smallest cell |
|---|---|---|---|
| 0 | 0 | | |
| 1 | 2 | 1 | 1×1 |
| a, b | 2 | 1 | 1×1 |
| NOT a, NOT b | 6 | 3 | 2 sites |
| **AND** | **6** | 5 | 2 sites |
| **OR** | **6** | 5 | 2 sites |
| a AND NOT b, b AND NOT a | 6 | 5 | 2 sites |
| NAND, NOR, XOR, XNOR, a OR NOT b, b OR NOT a | none | none | |

1. **AND exists with 6 pulses and no link: held.** It is in the cell 2 wide and 1 high, both sites holding 0, with three copies of each signal, and equally in every line of 2 to 4 sites; 310,800 candidates have that cost. The cheapest found, as the search's order gives it:

| AND | |
|---|---|
| Copies of a | west site on ticks 0 and 2, east site on tick 0 |
| Copies of b | west site on ticks 1 and 3, east site on tick 1 |
| Output | east site on tick 2 |

2. **OR exists with 6 pulses: the weak expectation held.** So do a AND NOT b and b AND NOT a. And NOT a exists with no link at all, with 3 fixed pulses and 3 copies. The six functions still missing are NAND, NOR, XOR, XNOR and the two ORs with one signal negated.
3. **One link saves one pulse** for each two-signal function: 5 pulses instead of 6.
4. **By the frozen decision rule the basis is complete:** AND and NOT are both found. This is a post-hoc result.

**The 2×2 cell computes none of the two-signal functions** within these bounds, and the 1×1 cell none at all. Every one found is in a line of 2 to 4 sites.

### Witnesses

The cheapest candidate for each function, 6 from the frozen run and 10 from the follow-up, in all four cases: the search's simulator, `learn.simulate` and `libsg` on scalar, NEON and OpenCL (Apple M4) give the same lines, every tick's activity and the final bits, and the output equals the function in every case: 24 of 24 and 40 of 40. Prediction 6: **held.** [Gates](../experiments/basis/out-basis-gates-6-5.txt) · [traces](../experiments/basis/out-gates-6-5.txt) · [frozen gates](../experiments/basis/out-basis-gates.txt) · [traces](../experiments/basis/out-gates.txt)

### What this means

* **The fabric has an AND.** Two signals can be combined in two sites, with no link and no stored state left behind. Every composition before this worked around its absence. Selecting one cell by any number of address bits is then a matter of gates: a cell is selected when the AND of its matching signals is present, and that one signal can drive the one-bit design of [scaling](scaling.md), which 1,232 lesson pairs support. That decoder is not built or tested here.
* **The price is copies.** A gate's cost is not in sites but in the number of times each signal has to be delivered: three copies of a and three of b for an AND, and each copy is a link from wherever the signal lives. An AND of two signals therefore costs 6 links to feed, plus whatever its output drives.
* **Why 6, and why the frozen bound missed it.** Every site must be visited an even number of times in every case, or it does not return. With no link, no valid candidate anywhere has a single copy of a signal: 0 of 10,920,338. Storing b, reading it with a and undoing both leaves the second site with one visit too few in exactly the cases where one signal is present, and one more copy of each pays that. The frozen bound of 5 was one short, and my weak predictions of AND and OR within it both failed.
* **Functions that are 1 with no signal present cost more.** NOT needs fixed pulses as well as copies, and NAND and NOR were not found. They can be had by composition, an AND or OR followed by a NOT, at the sum of the costs.
* **What is still unmeasured.** Gates of more than 6 pulses, more than one link or more than 4 sites; whether XOR exists as one cell; and any composition of gates. A gate's output is a pulse at one site and tick like any other signal here, but the copies it needs must arrive at fixed ticks, so the timing of a composed circuit has to be built and checked, not assumed.

### Reproduce

```sh
mkdir -p build/basis && cd build/basis
cc -std=c11 -O2 -o basis ../../experiments/basis/basis.c -lpthread
./basis > basis.json                     # the frozen bounds, about 30 seconds
python3 -B -S ../../experiments/basis/gates.py basis-gates.txt > gates-py.txt
cc -std=c11 -O2 -I../../include -o gates ../../experiments/basis/gates.c ../libsg.a -ldl -lpthread
for b in scalar neon opencl; do ./gates basis-gates.txt $b | cmp - gates-py.txt; done
./basis replay basis-gates.txt | cmp - gates-py.txt
./basis 6 5 > basis-6-5.json             # the follow-up, about 9 minutes on 10 cores; rewrites basis-gates.txt
```
