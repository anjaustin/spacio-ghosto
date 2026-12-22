# Combined grid, stage 1: a self-addressed memory that learns, in one rectangle

**Predictions and decision rules, written 21 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Question

Can one open rectangle, with no timed links and no host decision during a frame, (1) route a lesson by its key to the learner it belongs to, (2) record it there idempotently, and (3) answer a query by key at one shared output? The learners are the smallest version-space learners: two keys, each with two candidate answers, each candidate eliminated by a contradicting lesson. That is four stored bits.

## Contract

Stored bits `e[k][c]`, key `k`, candidate `c`, each 0 or 1.

* **Lesson** `(k, y)` sets `e[k][1−y]` to 1 and changes nothing else. Repeating it changes nothing.
* **Query** `k` reads `(e[k][0], e[k][1])`: `(0,0)` defer, `(0,1)` no, `(1,0)` yes, `(1,1)` reject, the codes of the native reader.

The rules are the repository's composition criteria. The schedule is fixed before the frame. Each input bit enters as one pulse whose tick encodes it, as the gate's `A` and `B` do. Auxiliary pulses are fixed. Injections are at boundary sites, onto unoccupied sites. There are no timed links and no host decisions. Every frame drains within its length. Every bit not meant to change returns to its value.

## Read

The existing 3×3 read-restore gate, `fabric.gate(a, b, late_b=5)`, unchanged, with `A` the key and `B` the candidate: a query is two such frames. It works if four switches can hold the four bits independently, so that the answer for inputs `(A, B)` is the bit stored at the site for `(A, B)`, for all 16 contents. Test every program on the other five sites and every ordered choice of four sites.

**Prediction:** none for four words. My weak expectation is that two words, with `B` fixed, exist.

## Write

Exhaustive search, in the same rectangle and with the same program and sites as each read solution. Frames of at most 10 ticks: the key and the candidate each enter as one pulse at a boundary site, at one of two ticks, plus at most two fixed auxiliary pulses. Two contracts:

* **set:** the addressed bit becomes 1 from either value; every other bit returns;
* **toggle:** the addressed bit flips; every other bit returns.

**Prediction:** none. I do not know whether a fixed frame can set a bit whose value it does not know. The repository shows that no fixed input resets two unknown fields; that does not cover one unknown bit among known ones.

## Combined grid

If a read and a set-write share the program and the four sites, the two frames implement the contract. Verify every frame from every one of the 16 stored states, with the search's simulator and with `research/ca_routing/fabric.py`. Each frame returns the program and changes only what the contract says, so by induction every finite sequence of lessons and queries follows the contract.

## Comparison with a dispatcher

A dispatcher is a host that reads the key and starts the frame for that one learner: one decision per operation. Report host decisions, links, pulses and ticks per operation for the self-addressed frames and for the cheapest single-address frames the same search finds.

## Decision rules

* **Kill** the gate as a self-addressed memory if no two-word layout exists.
* **Kill** self-addressed learning in a 3×3 rectangle, within these bounds, if no set-write exists for any read solution. Then report the toggle results and say that learning needs links or a larger rectangle.
* The combined grid **passes** only if every frame from every stored state matches the contract in both simulators.

## Not tested here

A downstream receiver: the answer is a pulse at one site and tick, and using it as the input of another stage is the repository's unrun composition experiment. Also more keys, frozen records (a read visits every stored bit twice), hardware and energy.

## Results

Run on 21 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code and raw output are in [experiments/combined](../experiments/combined). The section above is byte for byte the file whose SHA-256 was `0609701a8106a3e367c0c3482f3a31aeb6e3437be54c03b9fc46a5167694d103` before the run.

| Part | Measured | Verdict |
|---|---|---|
| Read, four words | No program on the other five sites and no ordered choice of four sites makes the gate a four-word memory | No four-word layout |
| Read, two words | None with `B` fixed at 0; 14 with `B` fixed at 1, `A` the key | The gate stands as a two-word self-addressed memory |
| Write, frozen bounds | 131,518,800 keyed frames over the 14 layouts: no set and no toggle. No single-address set or toggle with up to 3 pulses | Killed within bounds |
| Combined grid | Not reached | Fails |

Even a write would have given two keys one bit each: the gate holds two words, and the two-candidate learner needs four. [Read](../experiments/combined/out-read-gate.json) · [write search](../experiments/combined/out-search-preregistered.json)

### Checks and a larger search, added after the run

A search that finds nothing proves little unless it can find something. These were added after seeing the zeros.

* **Simulator.** On 20,000 random frames the C simulator agrees with `fabric.Frame.run` on every one, 9,523 valid and the rest refused. [Output](../experiments/combined/out-differential.txt)
* **The frozen bounds again,** with a second program that searches single-address frames first and joins them into keyed ones: zero again. [Output](../experiments/combined/out-extend-10-4.json)
* **Larger bounds: 12 ticks and up to 7 pulses,** beyond the gate's own 6 pulses in 12 ticks. No set and no toggle of an addressed bit, keyed or for one fixed address, in any layout. [Output](../experiments/combined/out-extend-12-7.json)
* **Positive controls in that same search.** 4,792,728 frames of six pulses and 1,266,736 of seven return every stored state, the gate's own read frame among them in all 14 layouts. Toggling a bit whose value is known works: 242 frames of two pulses, 840 of four, 1,626,540 of six and 1,897,152 of seven.
* **Reading one fixed address,** as a dispatcher would: no frame with 5 pulses or fewer; with 6, 4,631,840 frames for key 0 and 3,968,952 for key 1, in all 14 layouts. [Output](../experiments/combined/out-read-single-12-6.json)

### Why no frame can set a bit

Pulses move only north and east. Every site that can send activity into a site lies to its south, its west or both, and nothing from the site, or from anywhere it can reach, gets back to them. So the arrivals at a site, and with them its number of visits, never depend on its own value. Each visit flips the switch once. A fixed frame therefore changes a site the same way whatever it held: it can toggle a bit but never set one, and repeating a toggling lesson undoes it.

The research proves the independence step in Lean for one site of its prediction circuit, with that site's own switch left free ([`Prior.lean`, `isolation`](../research/ca_routing/Prior.lean#L138-L171)). The general case is the same induction; it is not checked in Lean here. Measured instead: in 14,182 random frames on rectangles from 3×3 to 6×6, all 257,889 site checks changed the site the same way for both of its values. [Script](../experiments/combined/corollary.py) · [output](../experiments/combined/out-corollary.txt)

The argument holds for any rectangle, pulse count and frame length, mergers included, so a larger rectangle cannot provide a set. It does not rule out toggling a bit of unknown value; for that, the search above found nothing in a 3×3 rectangle up to 7 pulses, which is a result within those bounds only.

### Comparison with a dispatcher

| Operation | Self-addressed: the key is a pulse | Dispatcher: the host picks the frame |
|---|---|---|
| Read one of two words | 6 pulses in 12 ticks, no decision, no link | Cheapest found: 6 pulses within 12 ticks, one decision, no link |
| Set a bit of unknown value | Impossible in any open rectangle with a fixed schedule | Impossible too, unless the host first reads the value; then a toggle takes 2 pulses, after one read and one decision |

For reads, addressing costs nothing here: the key pulse takes the place of a fixed one.

### Decision

* **By the frozen rules,** the gate stands as a two-word self-addressed memory, self-addressed learning in a 3×3 rectangle is killed within the bounds, and the combined grid fails.
* **More generally,** in an open rectangle with a fixed schedule, recording a lesson so that repeating it changes nothing needs information to flow back against the grid. That means a return link, as in every learner in this repository, or a host decision. This is where the grid stops: routing and reading by key happen inside it, and idempotent recording does not.
* **Next:** find the fewest return links that make idempotent recording possible, and compare them with the dispatcher's one decision per lesson.

### Reproduce

From the repository root, with a C compiler and Python 3:

```sh
mkdir -p build/combined
python3 -B -S experiments/combined/read.py build/combined/layouts.txt
cc -std=c11 -O2 -o build/combined/search experiments/combined/search.c
(cd build/combined && ./search layouts.txt)       # frozen bounds; writes solutions.txt
cc -std=c11 -O2 -o build/combined/extend experiments/combined/extend.c -lpthread
python3 -B -S experiments/combined/differential.py build/combined/extend
build/combined/extend build/combined/layouts.txt 12 7
build/combined/extend read build/combined/layouts.txt 12 6
python3 -B -S experiments/combined/corollary.py
```

The 7-pulse search takes about 50 seconds on 10 cores.
