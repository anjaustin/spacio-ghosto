# Routing between specialists: a learned router sends a lesson to a memory, with no host decision

**Predictions and decision rules, written 21 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

[Return links](return_links.md) built a two-key memory in the native runtime. A query is the unchanged gate frame, keyed by the tick of one pulse. A lesson is a one-link frame, but the host has to pick it by key, so each lesson costs a host decision plus a link. The proposal is that specialists connect through their interfaces, address and contract, so that one specialist's output does the picking for another.

## Question

Can an upstream specialist's answer route a lesson into the memory inside one program, so that the host decides nothing and runs one execution where it ran two? What does that cost in links?

## The two specialists

* **Router `U`:** a 3×3 rectangle in layout 2 (program 240, key 0 at site 3, key 1 at site 1), read by the unchanged gate frame. The input `a` is the tick of the pulse at site 1: tick 4 for 0, tick 0 for 1. Its answer is `U.e[a]`, so the router is a learned table from input to route. It is taught by its own one-link lesson frames.
* **Memory `D`:** a second 3×3 rectangle with the same layout and lesson contracts as before. A lesson for key 0 clears site 3 and a lesson for key 1 sets site 1.

Both rectangles are in one program. `D`'s frame starts at an offset `Δ`. Links are fixed before the run.

**Measured before writing this, as a design check:** in layout 2, the gate frame has one site and tick whose activity equals the answer for both inputs and all four stored states: site 8 at tick 6, its answer. No site and tick equals the opposite of the answer. A link copies presence only, so the router can signal "yes" by a pulse and "no" only by its absence.

## Search R: routing by presence

The memory frame is a one-link lesson frame `P0` with link `l`, from the layout-2 lists of [return links](return_links.md). When the router's answer is 1, extra pulses `Q` enter `D` through routing links from site 8 at tick 6. Each extra pulse is one link. The link `l` stays in both cases. Two route functions:

* **(i)** `P0` is a clear for key 0. Answer 0 clears key 0; answer 1, with `Q` added, must set key 1.
* **(ii)** `P0` is a set for key 1. Answer 0 sets key 1; answer 1, with `Q` added, must clear key 0.

Bounds: `|Q| ≤ 3`, at boundary sites within `D`'s 12 ticks, on slots not used by `P0` or by the destination of `l`. Every route must hold from all four stored states of `D`, with the program and the other bit returned. `Δ` is the smallest offset that puts every routing link after tick 6.

## Search B: both rails, only if R finds nothing

Router frames with the gate's input interface, the key at site 1 on tick 4 or 0, plus at most 6 other pulses in 12 ticks. They must return `U` from all four states for both inputs and have both a "yes" site and a "no" site. Then pairs of a clear-for-key-0 frame and a set-for-key-1 frame from the layout-2 lists: the pulses they share are fixed, and the others enter through routing links from the matching rail. Both lesson links stay in the program.

## Checks

* The composite search uses the reference simulator of [links.c](../experiments/links/links.c), which agreed with `learn.simulate` on 20,000 frames. The composite is also checked in `learn.simulate` with both rectangles in one program.
* Every composite case: 4 router states × 4 memory states × 2 inputs = 32, in the search simulator, in `learn.simulate`, and in `libsg` on scalar, NEON and OpenCL.

## Predictions

1. Search R: no prediction about whether a composite exists. If one does, no prediction of the fewest routing links.
2. Search B, if run: no prediction.
3. Any composite found matches in all 32 cases in every simulator and backend.
4. Episodes in `libsg`, as in return links (1 to 8 operations from random states of both rectangles): routed lessons, queries of either rectangle, and lessons that teach the router, the last picked by the host. 100,000 operations on scalar and on NEON, 10,000 on OpenCL. Prediction: no mismatch.
5. Wall time per routed lesson, the composite (one execution) against the host loop (router read, host decision, memory lesson: two executions), 10,000 of each on scalar and NEON and 2,000 on OpenCL: no prediction.

## Decision rules

* **In-grid routing fails** within these bounds if neither search finds a composite.
* **It passes** only if every case matches everywhere and the episodes show no mismatch. Even then, report the cost honestly:

| Routed lesson | Executions | Host decisions | Links |
|---|---|---|---|
| Composite | 1 | 0 | routing links plus the lesson's link |
| Host loop | 2 | 1 | 1 |

If the composite needs more than 2 links, it costs more outside bits than the host loop. Its gain is then only the removed decision and execution, and the measured time says whether that gain is real.

The chosen composite has the fewest routing links, then the fewest ticks, then comes first in the search's order.

## Not tested here

More than two routes, chains of routers, a router taught by routed lessons, larger rectangles, and hardware other than this Mac.

## Results of the frozen runs

Run on 21 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code is in [experiments/routing](../experiments/routing). The section above is byte for byte the file whose SHA-256 was `51da422a97e1d3e066a9dc446fbe7e30526b89e010a2ddb86c6c75d0e86b366b` before any run.

**Search R: no composite.** All 2,114 clear-for-key-0 frames and 1,400 set-for-key-1 frames of layout 2 meet their own contract alone. No set of 1 to 3 routed pulses turns one kind into the other, in either route function. A control, added after seeing the zero: the same search counts added pulses that keep a frame draining, and `learn.simulate` gives the same counts on the first frame of each list (34 and 607; 36 and 618). Across all 3,514 frames, no addition of 1 to 3 pulses even keeps a frame's own contract. These lesson frames have no slack for presence alone to steer.

**Search B: no composite.** 24,754 router frames with the gate's input and at most 6 other pulses return the router from all four states for both inputs. 1,848 of them have a "yes" site, and none has a "no" site. A control, added after seeing the zero: the gate's own frame is among them, with its "yes" at site 8 on tick 6 and no "no", as the design check found. The memory half works. With both lesson links in the program, 1,124,590 pairs of a clear frame and a set frame meet their contracts. The cheapest route 4 pulses, in 15,058 pairs.

| Predictions | |
|---|---|
| 1, 2 | No prediction was made. Neither search found a composite |
| 3 to 5 | Not reached |

**Decision: in-grid routing fails within these bounds.** The missing piece is exactly one signal: a "no" from the router. Given both signals, the memory side needs 4 routing links. [Search R](../experiments/routing/out-route-r.json) · [control](../experiments/routing/out-route-control.json) · [search B](../experiments/routing/out-both-6.json)

## Follow-up predictions, written 21 December 2026 after the frozen runs and before these

These runs are post-hoc and do not change the decision above.

1. **Larger router frames:** the same interface with 7 and with 8 other pulses. No prediction.
2. **An inverter, if (1) finds none:** a third rectangle, 1 wide and 2 high: `X` at the bottom, holding 0, and `Y` above it, holding either value. Two copies of the router's "yes" enter `X` on ticks 7 and 9. Fixed pulses enter `X` on ticks 8 and 10. A link copies `Y` at tick 9 into `Y` at tick 11. Worked out by hand and not yet run: `Y` is active on tick 9 exactly when the answer was 0, and the rectangle returns to its state. Prediction: this holds from both values of `Y` in every case.
3. **The composite:** the router frame from (1), or else the gate plus the inverter, with the memory pair and route function that give the fewest links, then the fewest ticks, then come first. The frozen predictions 3 to 5 then apply unchanged, with every case also run from both values of `Y`. In `libsg`, `Y` holds 0.

A composite will cost more outside bits than the host loop either way: 4 routing links and 2 lesson links with (1), or 9 links with the inverter, against one decision and one link. By the frozen rule its gain is then only the removed decision and execution, and the measured time says whether that gain is real.

## Follow-up results

The file above, through the follow-up predictions, is byte for byte the one whose SHA-256 was `62d066a4225b3a47287568d11238975e729a49b69bf2ec7ea55cc7c39f7f0320` before any follow-up run.

1. **Larger router frames: none.** With up to 8 other pulses, 24,805 router frames return the router. The same 1,848 have a "yes" site, and none has a "no" site. The gate control holds. [Output](../experiments/routing/out-both-8.json)
2. **The inverter works.** In `learn.simulate`, with router, memory and inverter in one program, `Y` is active on tick 9 exactly when the answer was 0. The inverter returns to its state in all 64 cases: 32, from both values of `Y`. Prediction: **held.** [Verify](../experiments/routing/out-verify.txt)
3. **The composite works.** It uses route (ii): answer 0 sets key 1's bit, and answer 1 clears key 0's bit. The offset is 3 and the program runs 15 ticks. [Composite](../experiments/routing/out-composite.txt)

| Part | Pulses and links (memory ticks are its own; add 3 for the program's) |
|---|---|
| Router | The unchanged gate. "Yes" is site 8 on tick 6 |
| Inverter | "Yes" copied into `X` on ticks 7 and 9, pulses into `X` on ticks 8 and 10, `Y` at 9 copied into `Y` at 11. "No" is `Y` on tick 9 |
| Memory, always | Sites 1, 2, 3 and 6 on tick 0; links from site 6 at tick 5 to site 3 at tick 6, and from site 2 at tick 8 to site 1 at tick 9 |
| Memory, on "yes" | Site 3 on tick 4, site 1 on tick 6: with the rest, a clear of key 0 |
| Memory, on "no" | Site 1 on tick 7, site 3 on tick 9: with the rest, a set of key 1 |

| | Scalar | NEON | OpenCL, Apple M4 |
|---|---|---|---|
| Composite cases | 32/32 | 32/32 | 32/32 |
| Episodes: operations, mismatches | 100,000, 0 | 100,000, 0 | 10,000, 0 |
| Routed lessons, of which new | 24,999, 8,678 | 24,999, 8,678 | 2,485, 868 |
| Router lessons, picked by the host | 24,859 | 24,859 | 2,481 |
| Links fired per routed lesson, of 9 | 3.85 | 3.85 | 3.86 |
| µs per routed lesson, composite | 0.33 to 0.46 | 0.33 to 0.34 | 412 to 572 |
| µs per routed lesson, host loop | 0.53 to 0.54 | 0.52 to 0.53 | 830 to 912 |

Times are the range over four runs of the final program: three in a row, then the run of the reproduce steps below. Apart from time, the four outputs are identical. An earlier run of the same code, before a cleanup of its input checks, gave times inside these ranges, except 0.55 µs for the scalar host loop. In the timed runs, the composite and the host loop agreed on every resulting state. Predictions 3 and 4: **held.** Prediction 5 made no prediction; the composite took about 0.6 of the host loop's time on the CPU and about 0.5 on the GPU. [Runs](../experiments/routing/out-router-1.json) · [2](../experiments/routing/out-router-2.json) · [3](../experiments/routing/out-router-3.json) · [4](../experiments/routing/out-router-4.json)

### What it costs

| Routed lesson | Executions | Host decisions | Links scheduled | Time, NEON | Time, GPU |
|---|---|---|---|---|---|
| Composite | 1 | 0 | 9 | 0.33 to 0.34 µs | 412 to 572 µs |
| Host loop | 2 | 1 | 1 | 0.52 to 0.53 µs | 830 to 912 µs |

The 9 links: 4 carry the pulses where the two lessons differ (they share the other 4), 3 build the "no", and 2 are the lessons' own.

### What this means

* A router's answer can pick a lesson inside one program. The host decides nothing and runs one execution, and the result holds in every case on CPU and GPU. Meanwhile the router keeps learning, through its own lessons picked by the host, which changed the routes 24,859 times in the episodes.
* It costs more outside bits than the host loop: 9 links against one decision and one link. It takes less time, because it is one execution instead of two.
* The interface view held. The router's interface is its input tick and its answer at one site and tick. The memory's interface is its two lesson contracts. Joining them needed exactly one adapter, a "no", because a link copies presence only. No router frame up to 8 extra pulses has one, and a 2-site rectangle with 3 links supplies it.

### Reproduce

From the repository root, after the [return links](return_links.md) reproduce steps, which build `build/links/links` and `build/links/memory.txt`:

```sh
mkdir -p build/routing && sed -n 3p build/links/layouts.txt > build/routing/layouts.txt
cd build/routing
../links/links dump layouts.txt 1 6 > dump.json     # writes solutions-*.txt
cc -std=c11 -O2 -o route ../../experiments/routing/route.c
./route layouts.txt solutions-clear0.txt solutions-set1.txt 3            # search R
./route layouts.txt solutions-clear0.txt solutions-set1.txt 3 control
python3 -B -S ../../experiments/routing/control.py layouts.txt solutions-clear0.txt solutions-set1.txt 2
cc -std=c11 -O2 -o both ../../experiments/routing/both.c -lpthread
./both layouts.txt solutions-clear0.txt solutions-set1.txt 6             # search B
./both layouts.txt solutions-clear0.txt solutions-set1.txt 8
./both layouts.txt solutions-clear0.txt solutions-set1.txt inverter      # writes composite.txt
cd ../..
python3 -B -S experiments/routing/verify.py build/routing/composite.txt
make build/libsg.a
cc -std=c11 -O2 -Iinclude -o build/routing/router experiments/routing/router.c build/libsg.a -ldl -lpthread
build/routing/router build/routing/composite.txt build/links/memory.txt
```

Run as written, the outputs match the saved ones. Five, and `composite.txt`, are identical byte for byte. The two search B outputs differ only by an `"inverter": false` field, which the program gained when the inverter mode was added after those runs. The check gives 64/64, and the native run matches the saved runs in everything but time.
