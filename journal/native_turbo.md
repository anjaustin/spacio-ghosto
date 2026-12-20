# Verification record: native runtime

20 December 2026. Apple M4, macOS 26.7.3 (25G342), Apple Clang 21.0.0 (clang-2100.1.1.101), `-std=c11 -O3 -Wall -Wextra -Werror`. The [acceptance criteria](native_reflect.md) preceded these runs. See [the execution path](../RUNTIME.md) and [conclusions](native_synth.md).

## Checks

`make check` runs [the demo](../src/main.c), [native tests](../tests/test.c), [history log tests](../tests/history.c) and [capture readers](../tests/replay.c). `make sanitize` repeated all of them with AddressSanitizer and UndefinedBehaviorSanitizer. The [history log](#history-log) was added and checked after the other results on this page. A separate ThreadSanitizer build passed `test`. Clang static analysis emitted no findings. A build with `-U__aarch64__` exercised the scalar-only branch on the same machine. `otool -tvV` showed `shl.2d`, `ext.16b`, `eor.16b` in the routing code and `cmtst.16b` in the reader. The main executable linked to `libSystem`; OpenCL is loaded on request.

* The first native gate test failed: the late B launch used slot 5, which restored the word. Slot 4 reproduced `43, 283, 139, 187, 43` with outputs `0, 1, 1, 0`. The clean teaching demo deferred `224, 128, 0, 0` of the 256 requests after successive lessons.
* Every raw 12-bit history was tested in each placement, with a separate truth table for triplet majorities. The native reference pushes future events and the NEON implementation pulls past occupancy. Every active, switch and pending word agreed in 6,590,464 steps across the single-bank, three-bank and continuation comparisons. A separate 616-step AIE model comparison brought the host suite total to 6,591,080.
* Per placement: 4,096 three-round majority transcripts, 368 in budget, 349,700,096 explicitly protected retired site-ticks and zero retired visits. The two-report test classified 136 prefixes with a unique possible pin, 56 ambiguous and 64 inconsistent. All 896 continuations of ambiguous prefixes matched the corresponding suffixes of uninterrupted runs.
* Separate clean sessions compared record retention and bypass for 8,192 histories across both placements. The latter removed 61,440 record visits. The test compared all non-record active and switch bits and accounted for each retimed pending arrival.
* Both layouts passed all 256 candidate subsets × 256 input bytes and in-place lengths 1 through 129. For all eight installed pins in each placement, 256 instrumented reads each made 33 visits over 22 ticks. No frozen site was activated.
* Fault controls included a second write that restores the original bit, a retired visit, colliding injection, invalid port, undrained output, a corrupted device response and a mutation of each of the 384 saved bit positions. All 224 target-weighted transpositions of final destinations failed acceptance, including 56 that changed the winner.
* Concurrent writer processes produced a valid two-report hold. A subsequent process completed recovery. A fourth process answered all 256 bytes correctly. The tests rejected changes of order, sealed updates, corruption and truncation. In a separate interoperability run OpenCL wrote the hold, the AIE model resumed it, and the saved bytes matched uninterrupted NEON execution.

## History log

The same machine and compiler, at commit `a9e5c4a`. The acceptance criteria above did not cover the [log](../RUNTIME.md#history). `make check` and `make sanitize` passed in a clean clone, and `make test` passed as x86_64 under Rosetta.

[The tests](../tests/history.c) rebuilt 48 entries in 32 epochs, every state and all 16,625 ticks, from 6,528 bytes. NEON, scalar C and the AIE model agreed on each. They flipped all 5,440 bits of a five-entry log and all 1,920 bits of its witness. Every damaged log was refused; every witness with one damaged slot still served the intact log. They cut an append at each of its 135 interior bytes with the witness in both states, and ran 24 concurrent writer processes with the witness beside the log and in a separate directory. A separate run replayed a NEON log on OpenCL.

The following used temporary harnesses that are not part of this repository.

**Detection.** Four seeds gave 400 cases of each kind. The sixteen mutations were bit flips, random bytes, removed, duplicated, swapped and spliced entries, rehashed forgeries of the decision, circuit, trace and clock or executor, re-recorded evidence, removed last entries, a cut last entry, an entry added by someone else, replacement by another valid log, and a deleted witness. The seven legitimate kinds were an untouched log, later appends, three interrupted appends, another executor and another circuit.

| Configuration | Mutations refused | Legitimate logs refused | F1 |
|---|---:|---:|---:|
| `verify`, the default | 6,400 of 6,400 | 0 of 2,800 | 1.00 |
| `replay` | 6,400 of 6,400 | 0 of 2,800 | 1.00 |
| `verify` after the witness was replaced to match | 2,800 of 6,400 | 0 of 2,800 | 0.61 |

The last row is the limit of a witness that the same person can write. `status` and `ask` check only what their answer depends on. Over 3,200 mutations they refused 2,814 and accepted 386, and each accepted state equaled the true one.

**Interruption.** 361 of 640 writer processes were killed at random moments. The log and witness were valid after each. No acknowledged entry was lost; 92 unacknowledged entries had landed.

**Planted faults.** All 37 single changes to the implementation, such as skipping the intent, the lock or a comparison, made the tests fail.

| Measurement | Median |
|---|---:|
| Append 616 ticks with both flushes, log of 1 to 100,000 entries | 7.0 ms |
| Load the latest state, log of 1 to 100,000 entries | 19 to 22 us |
| Load the oldest of 100,000 entries | 104 ms |
| `replay`, per 616-tick entry | 0.69 ms |
| `verify`, 100,101 entries, one run | 0.11 s |

`status` on the 100,000-entry log had a peak resident size of 1.4 MB. The earlier execution path showed no measurable slowdown.

The log has run only on macOS. The `fsync` branch used elsewhere passed the same tests there, but no Linux or Android build of it was made. The Android binaries described below predate the log. A killed process is not a power failure; none was tested.

## Hardware and replay boundaries

`make gpu` on the **Apple M4 GPU** completed 63,088 dispatches. The sum of OpenCL event end minus start was 903,160,908 ns in this run. The tests compared 6,590,464 complete steps with the scalar reference, plus the clean bypass, reader, installation and fault checks. These event intervals omit host preparation and transfer. The run shared the machine with other checks.

`make replay` read the following **historical Moto observations**. No phone was contacted:

| Source | Compared by C |
|---|---|
| `ca_work/moto` and `ca_work/crossover` | Per capture: 128 preflight checksums with visits and fired copies, 65,536 individual responses across both layouts |
| PowerVR feedback and disjunction, original and repeat | 281,088 ticks and 334,080 scheduled copies per dispatch |
| PowerVR parity | 565,248 ticks and 884,736 scheduled copies; 9,024 correct determined unseen answers, 2,712 errors with the exclusion path cut |
| Paired AIE frames | 1,209,600 loop-66 bytes across seven captures and four inter-frame wiring transitions |

The PowerVR replay reconstructed all three traces, including padding, matching 7,864,320 bytes each. The AIE comparison decoded archived input pixels and evaluated the two sets of filter coefficients. It covered the final output tensor, not the whole vendor buffer. The native replay does not purport to repeat every historical study.

The new AIE **software model** used 463 frames for `(11,8,8)` and returned 256 correct answers after installation. A local C process tested a two-tick exchange with the actual socket transport and a one-frame budget. `make android` produced AArch64 ELF binaries for the runtime and the one-frame client with NDK r27d API 34. Neither was run on the handset. `make proofs` ran the 14 original Lean sources under 4.23.0. These results give no formal equivalence proof for the C translation.

## CPU measurements

Run `make -s bench`. The [benchmark](../tests/bench.c) alternates order across twelve blocks. Each row times 128 fresh calls to `sg_observe` on `(11,8,8)`, then 128 executions of the already compiled 616-tick program with audit and counters, then a single batch of 1,048,576 byte queries. `clock_gettime(CLOCK_MONOTONIC)` was selected by preprocessing on this host. Values below are integer nanoseconds. The benchmark compares the saved state, final execution field and every output byte outside the timers. It excludes disk and process startup.

| Total over 12 rows per backend | Scalar C | ARM64 NEON |
|---|---:|---:|
| 1,536 observations of three rounds each | 32,717,000 | 28,836,000 |
| 1,536 executions with full traces and audit | 20,410,000 | 16,083,000 |
| 12,582,912 answer-only queries | 5,668,060,000 | 449,000 |

NEON took less time in all twelve paired observations and all twelve paired full executions in this capture. The query row compares the scalar tick interpreter with a specialized bytewise reduction; the latter omits trace generation. The query difference cannot be attributed solely to SIMD. These are host observations. No clock-frequency, thermal, energy or handset performance inference is made.

Raw output, SHA-256 `d8c91fd85e0ab357edae1cface69fb8a1305ad1ba933b3e78125e18671f180b2` including the final newline:

```text
block,slot,backend,recoveries,questions,observe_ns,execute_ns,query_ns
0,0,scalar,128,1048576,2812000,1741000,480824000
0,1,neon,128,1048576,2442000,1370000,77000
1,0,neon,128,1048576,2438000,1360000,26000
1,1,scalar,128,1048576,2779000,1727000,471954000
2,0,scalar,128,1048576,2764000,1735000,465867000
2,1,neon,128,1048576,2379000,1361000,68000
3,0,neon,128,1048576,2381000,1334000,25000
3,1,scalar,128,1048576,2681000,1688000,468035000
4,0,scalar,128,1048576,2732000,1689000,470980000
4,1,neon,128,1048576,2442000,1354000,26000
5,0,neon,128,1048576,2427000,1346000,25000
5,1,scalar,128,1048576,2736000,1689000,471256000
6,0,scalar,128,1048576,2693000,1681000,469847000
6,1,neon,128,1048576,2398000,1298000,48000
7,0,neon,128,1048576,2312000,1339000,54000
7,1,scalar,128,1048576,2699000,1704000,476112000
8,0,scalar,128,1048576,2711000,1687000,470791000
8,1,neon,128,1048576,2394000,1329000,25000
9,0,neon,128,1048576,2405000,1325000,25000
9,1,scalar,128,1048576,2683000,1681000,471092000
10,0,scalar,128,1048576,2704000,1693000,478098000
10,1,neon,128,1048576,2411000,1331000,25000
11,0,neon,128,1048576,2407000,1336000,25000
11,1,scalar,128,1048576,2723000,1695000,473204000
```
