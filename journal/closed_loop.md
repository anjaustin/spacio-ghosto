# Closing the loop: every lesson and query without a host decision

**Predictions and decision rules, written 21 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

In [routing](routing.md), a router's answer picks the memory's lesson inside one program. The one host decision left in that system is teaching the router: the host picks the router's lesson frame by key.

## Question

Can the router's own lessons be picked inside the grid too, so that no operation in the system needs a host decision? A **host decision** here is a choice of program that depends on a key, an input value or a reading. The host still chooses the kind of operation and writes the key or input as the tick of one pulse, as it already does for queries.

## Design

A chain of routers must end in something that does not learn, or each teacher needs its own teacher. The end is the input itself. The router's interface carries its input as a tick: a pulse at site 1 on tick 4 for 0 and on tick 0 for 1. So the input provides both signals at no cost if those two site-ticks are clean:

* **"yes": site 1 on tick 0.** Nothing else is active on tick 0, so it is active exactly when the input is 1.
* **"no": site 1 on tick 4.** Site 1 is on the bottom row, so its only other source is site 0 one tick earlier. Site 0, the corner, receives only injections, and the gate frame injects nothing there on tick 3. So site 1 on tick 4 should be active exactly when the input is 0.

**A router lesson is then one program of 24 ticks.** The gate frame reads the router for input `k` on ticks 0 to 11 and returns it. On ticks 12 to 23, a lesson pair runs in the router's own rectangle: a clear-for-key-0 frame and a set-for-key-1 frame from the layout-2 lists, with both lesson links in the program. The pulses the two frames share are fixed, and the others enter through routing links from the matching input signal. Input `k` records key `k`. The memory and the inverter take no part and must return.

The search: every valid pair from [routing](routing.md) search B, choosing the fewest routing links, then the first. The offset is fixed at 12, so every link runs forward in time.

## Predictions

1. Site 1 on tick 0 and site 1 on tick 4 are clean input signals in the gate frame, from all four router states.
2. A router-lesson program exists with 4 routing links and 2 lesson links. Reason: 15,058 pairs route with 4 pulses, and pair validity does not depend on where the signals come from once every link runs forward.
3. In `learn.simulate`, every case holds: 2 inputs × 4 router states × 4 memory states × 2 values of the inverter's upper site = 64.
4. In `libsg`, all 32 cases hold on scalar, NEON and OpenCL (the inverter's upper site holds 0).
5. **Closed-loop episodes** in `libsg`: 1 to 8 operations from random states, mixing queries of either rectangle, routed lessons and router lessons. Every program is chosen from the random operation kind and input alone, and traces are read only to check them. 100,000 operations on scalar and on NEON, 10,000 on OpenCL. Prediction: no mismatch.
6. Time per router lesson, the 24-tick program against the host-picked 12-tick lesson frame, 10,000 of each on scalar and NEON and 2,000 on OpenCL: a weak expectation that the program is slower on the CPU and about equal on the GPU.

## Decision rules

* **Closing fails** if prediction 1 fails and no inverter fixes it, or if no router-lesson program exists among the valid pairs.
* **It passes** only if predictions 3 to 5 hold.
* Then report the whole system's costs per operation:

| Operation | Executions | Host decisions | Links |
|---|---|---|---|
| Query of either rectangle | 1 | 0 | 0 |
| Routed lesson | 1 | 0 | 9 |
| Router lesson | 1 | 0 | routing links plus 2 |

## Not tested here

More keys or routes, deeper chains, a memory taught by key in the same way, other rectangles and hardware other than this Mac.

## Results

Run on 21 December 2026 on an Apple M4 under macOS 26.7.3 with Apple Clang 21 and the Python standard library. Code is in [experiments/routing](../experiments/routing). The section above is byte for byte the file whose SHA-256 was `823510e4e01f5cde87f7541adc6f40b7a4e62ff362bc313148a91de28e71e4cc` before any run.

1. **The input's own signals are clean.** In the gate frame, site 1 is active on tick 0 exactly when the input is 1, and on tick 4 exactly when it is 0, in all 8 cases (2 inputs × 4 router states). **Held.** [Output](../experiments/routing/out-both-input.json)
2. **A router-lesson program exists** with 4 routing links and 2 lesson links, in 24 ticks. **Held.** [Program](../experiments/routing/out-composite-teach.txt)

| Part | Pulses and links (lesson ticks are its own; add 12 for the program's) |
|---|---|
| Read | The gate frame for input `k`, ticks 0 to 11. "Yes" is site 1 on tick 0 and "no" is site 1 on tick 4 |
| Lesson, always | Sites 1, 2, 3 and 6 on tick 0; links from site 6 at tick 2 to site 3 at tick 3, and from site 2 at tick 2 to site 1 at tick 4 |
| Lesson, on "yes" | Site 1 on tick 1, site 3 on tick 4: with the rest, a set of key 1 |
| Lesson, on "no" | Site 0 on ticks 0 and 2: with the rest, a clear of key 0 |

3. **`learn.simulate`: 64 of 64** for the router lesson, and still 64 of 64 for the routed lesson. **Held.** The first run of the check left out the idle inverter when a program does not use it, so it covered 32 cases. I made the check always include the inverter, as the prediction says, before reading the native results. [Output](../experiments/routing/out-verify-loop.txt)
4. **`libsg`: 32 of 32** for both programs on scalar, NEON and OpenCL (Apple M4). **Held.**
5. **Closed-loop episodes: no mismatch.** **Held.**

| | Scalar | NEON | OpenCL, Apple M4 |
|---|---|---|---|
| Operations, mismatches, errors | 100,000, 0, 0 | 100,000, 0, 0 | 10,000, 0, 0 |
| Router lessons, of which new | 24,967, 9,372 | 24,967, 9,372 | 2,509, 940 |
| Routed lessons, of which new | 25,111, 8,617 | 25,111, 8,617 | 2,514, 857 |
| Queries of router, of memory | 24,985, 24,937 | 24,985, 24,937 | 2,469, 2,508 |
| Links fired per router lesson, of 6 | 2.38 | 2.38 | 2.37 |
| Links fired per routed lesson, of 9 | 3.85 | 3.85 | 3.87 |

6. **Time per router lesson.** Ranges over three runs; apart from time, the three outputs are identical. The program was slower on the CPU and overlapped on the GPU, as the weak expectation said. [Runs](../experiments/routing/out-loop-1.json) · [2](../experiments/routing/out-loop-2.json) · [3](../experiments/routing/out-loop-3.json)

| µs per router lesson | Scalar | NEON | OpenCL, Apple M4 |
|---|---|---|---|
| The 24-tick program | 0.41 | 0.41 | 434 to 451 |
| Host-picked 12-tick frame | 0.24 to 0.27 | 0.24 to 0.25 | 412 to 597 |

**Decision: closing passes.** No operation in the system needs a host decision. The host chooses the kind of operation and writes its input as a pulse tick, and every program runs in the grid with the timed links fixed before it starts.

### The whole system

| Operation | Executions | Host decisions | Links scheduled | Links fired, mean | Ticks |
|---|---|---|---|---|---|
| Query of either rectangle | 1 | 0 | 0 | 0 | 12 |
| Routed lesson | 1 | 0 | 9 | 3.85 | 15 |
| Router lesson | 1 | 0 | 6 | 2.38 | 24 |

### What this means

* **The router lesson is a keyed write.** Its fixed pulses and links are the same for both keys, and only the tick of the input pulse differs. [Return links](return_links.md) found no keyed write with 2 links or fewer in 12 ticks. This one uses 6 links in 24 ticks. The key's own pulse, read through the router's interface, provides both signals that a link cannot make on its own.
* **The specialists connect only through their interfaces.** The router answers at one site and tick, and the input arrives at one site and tick. Each lesson contract is a pair of frames, so whoever drives the signals picks the lesson.
* **What it costs:** more links than a host decision (6 or 9 per lesson, against one decision and one link), in one execution per operation. Against the host loop, the routed lesson took about 0.6 of the time on the CPU and 0.5 on the GPU. The router lesson took about 1.6 times as long on the CPU and about the same on the GPU.

### Changes to shared code

`verify.py` now takes the target rectangle and the source of the signals, and always includes the inverter. On the routing composite it still gives 64 of 64; only its first words changed. `both.c` gained the `input` mode. Its `inverter` output is unchanged, as the reproduce run below confirms.

### Reproduce

After the [routing](routing.md) reproduce steps:

```sh
cd build/routing
./both layouts.txt solutions-clear0.txt solutions-set1.txt input > both-input.json && mv composite.txt composite-teach.txt
./both layouts.txt solutions-clear0.txt solutions-set1.txt inverter > both-inverter.json     # rewrites composite.txt
cd ../..
python3 -B -S experiments/routing/verify.py build/routing/composite-teach.txt
python3 -B -S experiments/routing/verify.py build/routing/composite.txt
cc -std=c11 -O2 -Iinclude -o build/routing/loop experiments/routing/loop.c build/libsg.a -ldl -lpthread
build/routing/loop build/routing/composite.txt build/routing/composite-teach.txt build/links/memory.txt
```

Run as written, both search outputs and both programs are identical to the saved ones byte for byte, both checks give 64 of 64, and the native run matches the saved runs in everything but time. Its times per router lesson were 0.40 µs for the program and 0.25 µs host-picked on scalar, 0.41 and 0.25 on NEON, and 448 and 428 µs on OpenCL.
