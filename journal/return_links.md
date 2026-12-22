# Return links: the fewest timed links that let a self-addressed memory learn

**Predictions and decision rules, written 21 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[Stage 1](combined_grid.md) found that the unchanged 3×3 gate reads one of two stored bits by key in 14 layouts, and that no fixed frame in an open rectangle can set a bit, because the arrivals at a site never depend on its own value. Recording a lesson so that repeating it changes nothing needs information to come back against the grid. In this repository that is a timed link.

## Question

In those 14 layouts, what is the fewest timed links that let one frame record a lesson idempotently, (a) when the key enters as a pulse and the grid routes it, and (b) when a host picks the frame for one address? If (a) exists, build the combined memory, keyed read and keyed write, in the native runtime and run it.

## Definitions

* **Link** `(t, i, u, j)`, as `sg_wire` builds it and `src/cpu.c` runs it: if site `i` is active at tick `t` after injection, a pulse enters boundary site `j` at tick `u > t`. The slot `(u, j)` is reserved, so no fixed pulse or other link uses it. A fired link that meets a pulse is a collision and the frame is refused. A link that does not fire injects nothing. Each link is one outside bit carried forward in time; the GPU harness counts them as copies.
* **Frame:** 12 ticks, the read's length, with fixed pulses at boundary sites. Everything drains by the last tick.
* **Contracts,** for address `a`, from each of the four stored states: **set** makes the bit at `s[a]` 1 and **clear** makes it 0. The program and the other bit return.
* **Dispatcher frame:** fixed pulses and links for one address. **Keyed frame:** the same plus the key, one pulse at one boundary site at tick `k0` for key 0 and `k1` for key 1, with identical fixed pulses and links for both keys. A keyed frame is a pair of dispatcher frames that differ only in the tick of one pulse, which is how the search finds them.

## Search

Exhaustive over the 14 layouts, by number of links `L`, with `P` the pulses of a dispatcher frame; a keyed frame counts its key among them.

| `L` | `P` | Role |
|---|---|---|
| 0 | ≤ 6 | Control: must find no set and no clear |
| 1 | ≤ 6 | |
| 2 | ≤ 4 | Only for a variant with no solution at `L = 1` |

A link whose source never fires, or always fires, acts as no link or as a fixed pulse. The search counts such links, but they cannot set a bit.

For a host without links, the same `L = 0` search asks whether a frame turns the addressed bit from 0 to 1 for both values of the other bit and returns everything else. If one exists, that host needs one reading of the addressed bit; otherwise two readings.

## Checks before believing the counts

* The simulator with links agrees with `learn.simulate`, the repository's link simulator, on 20,000 random frames with links.
* At `L = 1` and `P ≤ 3`, the fast search, which works out in which stored states a link fires, gives the same counts as a brute-force search over every link, for set, clear and a control contract with many solutions (every stored state returns).
* If `L = 2` runs, the same comparison at `P ≤ 1`.

## Predictions

1. `L = 0`: no set and no clear. A solution would mean a bug in the simulator or in the argument; stop.
2. Dispatcher, `L = 1`: a weak expectation that a set exists for some layout and address. No prediction of the count.
3. Keyed, `L = 1`: no prediction.
4. If keyed frames exist, they pass in the native runtime exactly as in the search. No prediction about OpenCL opening on this machine.

## Comparison and decision rules

Outside bits per lesson: each link counts one, and each host decision, on the key or on a reading, counts one.

| | Outside bits per lesson |
|---|---|
| Self-addressed | `L_key`, the fewest links of a keyed set |
| Dispatcher with links | 1 to pick the frame, plus `L_fix`, the fewest links of a dispatcher set for that address |
| Host without links | 1 to pick the frame, plus one per reading it needs |

Also report pulses, ticks, links scheduled and links fired per lesson.

* **No advantage** for self-addressed learning if `L_key > 1 + L_fix`.
* **Not within bounds** if no keyed set exists with `L ≤ 2`; then report the dispatcher result alone.
* **The combined memory passes** only if the keyed read (the gate) and the chosen keyed set match the contract from all four stored states in the search simulator, in `learn.simulate` and in `libsg` on scalar and NEON, and a random sequence of 100,000 lessons and queries from a random start matches a reference model on scalar and on NEON. If OpenCL opens, 10,000 operations there, reported separately.

The chosen keyed set has the fewest pulses, then the fewest links, then comes first in the search's order.

## Not tested here

More keys, four-word memories, a downstream receiver, frozen records, hardware other than this Mac, and energy.

## Results of the frozen runs

Run on 21 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code is in [experiments/links](../experiments/links). The section above is byte for byte the file whose SHA-256 was `da83316921e284215f464395aada3d70f24f0f202d537b3d752d8578170c772a` before any run.

### Checks

* **Simulator.** On 20,000 random 12-tick frames with 0 to 3 links, 9,633 valid in `learn.simulate`, the reference simulator agrees on all 20,000. On the 5,502 frames with exactly one link, the fast search's own path agrees on all 5,502.
* **Fast against brute force,** one link, up to 3 pulses: identical counts. With only set, clear and "every stored state returns", every nonzero count was trivial: an empty frame with a link that never fires. So I added, after seeing that, two contracts with real solutions: a frame that drains from every stored state, and the half-set. Counts were identical again, including 664,552,998 one-link frames of 3 pulses that drain and 676,214 one-link half-sets of 2 pulses.
* **Fast against brute force,** two links, up to 1 pulse: identical, including 2,703,038,912 frames that drain and 982,344 half-sets.

### Counts

| Links | Pulses | Set, address 0 | Set, address 1 | Clear, address 0 | Clear, address 1 | Keyed set or clear |
|---|---|---|---|---|---|---|
| 0 | ≤ 6 | 0 | 0 | 0 | 0 | 0 |
| 1 | ≤ 6 | 353,156 | 2,800 | 368,528 | 0 | 0 |
| 2 | ≤ 4 | 0 | 0 | 0 | 0 | 0 |

Every one-link solution has exactly 6 pulses. By layout (index: program, site for key 0, site for key 1):

| Layouts | Sites | Set | Clear |
|---|---|---|---|
| 0 (240, 3, 0) and 1 (496, 3, 0) | 3, 0 | address 0 only: 176,578 each | address 0: 182,150 each |
| 2 (240, 3, 1) and 3 (496, 3, 1) | 3, 1 | address 1 only: 1,400 each | address 0: 2,114 each |
| 4 to 13 | | none | none |

The per-layout counts come from a rerun with that output added. The rerun reproduced every total and the example frames exactly. The searches took 340 s (one link) and 459 s (two links) on 10 cores.

A link does what the argument of stage 1 said was missing. Take the first one-link set the search found, in layout 0: pulses at sites 2 and 3 on tick 0, 3 on tick 1, 0 and 1 on tick 2, 0 on tick 3, and a link from site 4 at tick 1 to site 3 at tick 2. The tick-0 pulse at site 3 turns east to site 4 only if the bit was 1, and nothing else reaches site 4 at tick 1, so the link fires exactly when the bit was 1. Traced in `learn.simulate`, site 3 is visited three times when it held 0 and four times when it held 1, the link supplying the fourth, and ends at 1 from all four stored states. The program and the other bit return.

Without links, a frame turning the addressed bit from 0 to 1 for both values of the other bit exists with 2 pulses: 242 for each address. [Output](../experiments/links/out-search-1-6.json) · [two links](../experiments/links/out-search-2-4.json)

### Predictions

1. No links, no set or clear: **held.**
2. A one-link dispatcher set exists: **held,** for each address, but in no layout for both.
3. Keyed with one link: none found. With two links and up to 4 pulses, none either.
4. Native runtime: not reached under the frozen rules.

### Comparison and decision

| | Outside bits per lesson |
|---|---|
| Self-addressed | No keyed set with 2 links or fewer, within the bounds |
| Dispatcher with links | 1 + 1 = 2, for one of the two addresses in each layout |
| Host without links | 1 + 1 = 2, a reading of the addressed bit then a 2-pulse frame |

**Not within bounds.** No keyed set exists with two links or fewer in these bounds, so the frozen rules report the dispatcher result alone: two outside bits per lesson, the same with one link as with one host reading.

## Follow-up predictions, written 21 December 2026 after the frozen runs and before these

These runs are post-hoc and do not change the decision above.

A memory in which both keys record a lesson exists if the keys record with opposite polarity. In layouts 2 and 3, a one-link frame clears the bit of key 0 and another sets the bit of key 1. The reader then reads a stored 0 for key 0 as "recorded". This is a fixed convention of the layout, not a decision per operation. The frozen keyed search joined only set with set and clear with clear.

1. **Mixed keyed record:** the frozen one-link search, up to 6 pulses, also joining clear for key 0 with set for key 1, and set for key 0 with clear for key 1. No prediction. The set-with-set and clear-with-clear counts must come out the same as above.
2. **Native runtime:** every frame used below, plus the frozen dispatcher examples, from all four stored states, in `learn.simulate` and in `libsg` on scalar and NEON, and on OpenCL if it opens. Prediction: all match the search.
3. **A working two-key memory in `libsg`,** in the layout of the chosen frame, or in layout 2 if there is none. A query is the gate frame. A lesson is the mixed keyed frame if one exists: no decision, one link. Otherwise it is the two dispatcher frames: one decision and one link. 100,000 random operations from a random start on scalar and on NEON, and 10,000 on OpenCL if it opens, compared with a reference model. Prediction: no mismatch.

Outside bits per lesson: a mixed keyed frame would give 1, against 2 for either dispatcher. The chosen keyed frame has the fewest pulses, then comes first in the search's order, as before.

## Follow-up results

The file above, through the follow-up predictions, is byte for byte the one whose SHA-256 was `1e0765ab8f6f611a49950655876cb07ad960187f04e5795dea1ebee5c08277bc` before any follow-up run. An earlier digest, `ac911a04348d04e2269fb674faf16466a563ee269fc0498014f6ec24d2d734d7`, was replaced before any follow-up run, when I traced the example frame and corrected its paragraph.

1. **Mixed keyed record: none.** All four joins give 0 with one link and up to 6 pulses. Every frozen total, and the example frames, came out identical. [Output](../experiments/links/out-search-1-6-followup.json)
2. **The frames match everywhere.** In `learn.simulate`, the five dispatcher frames involved match from all four stored states: the three frozen examples, plus the set and clear of layout 2 from a search of that layout alone. The gate reads both keys in layout 2. In `libsg`, every frame of the memory matches from every stored state, 16 of 16, on scalar, NEON and OpenCL, which opened on the Apple M4 GPU. Prediction: **held.** [Verify](../experiments/links/out-verify.txt)
3. **The memory works,** in layout 2 (program 240, key 0 at site 3, key 1 at site 1). There is no keyed frame, so lessons use the dispatcher frames. Prediction: **held,** with the caveat below.

| Operation | Pulses (site at tick) | Ticks | Link | Host decisions |
|---|---|---|---|---|
| Query, key `k` | The gate: the key is the tick of the pulse at site 1 | 12 | none | 0 |
| Lesson, key 0: clears site 3 | 0, 1, 2, 3, 6 at 0; 0 at 2 | 12 | site 6 at tick 2 → site 3 at tick 3 | 1 |
| Lesson, key 1: sets site 1 | 1, 2, 3, 6 at 0; 1 at 1; 3 at 3 | 12 | site 2 at tick 2 → site 1 at tick 3 | 1 |

| | Scalar | NEON | OpenCL, Apple M4 |
|---|---|---|---|
| Frozen sequence: operations, mismatches | 100,000, 0 | 100,000, 0 | 10,000, 0 |
| Episodes: operations, mismatches | 100,000, 0 | 100,000, 0 | 10,000, 0 |
| Episodes: lessons, of which new | 49,893, 14,547 | 49,893, 14,547 | 5,019, 1,451 |
| Episodes: links fired in new lessons, in repeats | 14,547, 0 | 14,547, 0 | 1,451, 0 |

The frozen sequence passed but tested little. It began in the recorded state, so all 49,959 of its lessons (4,982 on OpenCL) were repeats and no link fired. A record that only moves one way stays put once both keys have learned. So, added after seeing that, the episodes start from a random stored state and run 1 to 8 operations each. The link fired in every new lesson and in no repeat, and each link ends at the recorded bit's own site. [Output](../experiments/links/out-memory.json)

### What it costs

| Per lesson | Outside bits | Frames | Pulses |
|---|---|---|---|
| This memory: the host picks the frame, which has one link | 2 | 1 | 6, plus 1 when the link fires |
| Host without links, for a set: it reads the bit, then turns it if needed | 2 | 2 | 6, then 2 |
| Self-addressed | none found | | |

### What this means

* One timed link is enough for a 3×3 grid to record a lesson so that repeating it changes nothing, and the result runs in the native runtime on CPU and GPU. The link fires only when the lesson is new.
* The link replaces the host's reading of the bit, not its routing: the host still picks the frame by key. With the key entering as a pulse, no frame of any polarity records a lesson with one link up to 6 pulses, or with two links up to 4.
* Self-addressed writing would beat the dispatcher's two outside bits only with a keyed frame of one link. The search rules that out up to 6 pulses in 12 ticks. Two links could at best tie.
* Next, the one search that could still change this: a keyed frame with one link and 7 pulses, or in a longer frame.

### Reproduce

From the repository root, with a C compiler and Python 3:

```sh
mkdir -p build/links
python3 -B -S experiments/combined/read.py build/links/layouts.txt
cc -std=c11 -O2 -o build/links/links experiments/links/links.c -lpthread
python3 -B -S experiments/links/differential.py build/links/links
cd build/links
./links brute layouts.txt 1 3 > brute-1-3.json && ./links search layouts.txt 1 3 > fast-1-3.json
./links brute layouts.txt 2 1 > brute-2-1.json && ./links search layouts.txt 2 1 > fast-2-1.json
./links search layouts.txt 2 4                       # two links, up to 4 pulses
./links search layouts.txt 1 6 && cp frames.txt frames-1-6.txt
mkdir -p layout2 && sed -n 3p layouts.txt > layout2/layouts.txt && (cd layout2 && ../links search layouts.txt 1 6)
cd ../..
python3 -B -S experiments/links/verify.py build/links/memory.txt build/links/frames-1-6.txt build/links/layout2/frames.txt
make build/libsg.a
cc -std=c11 -O2 -Iinclude -o build/links/memory experiments/links/memory.c build/libsg.a -ldl -lpthread
build/links/memory build/links/memory.txt
```

Each search writes `frames.txt` in its directory, so the two-link search runs before the one-link search. The brute-force and fast outputs must agree in their `without_links_by_pulses` and `with_links_by_pulses` counts. On 10 cores the one-link search over all layouts took between 6 and 18 minutes, depending on what else the machine was running, and the two-link search took 8. The two-link output was made before the mixed joins were added. At two links there is no dispatcher solution, so there is nothing to join. The saved fast check outputs also predate the per-layout and mixed-join lines. Rerun as written above with the final program, their counts are identical, the brute-force outputs are identical byte for byte, and the memory harness reproduces its saved output byte for byte.
