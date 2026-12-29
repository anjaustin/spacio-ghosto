# Verification record: native runtime

20 December 2026. Apple M4, macOS 26.7.3 (25G342), Apple Clang 21.0.0 (clang-2100.1.1.101), `-std=c11 -O3 -Wall -Wextra -Werror`. The [acceptance criteria](native_reflect.md) preceded these runs. See [the execution path](../RUNTIME.md) and [conclusions](native_synth.md).

## Checks

`make check` runs [the demo](../src/main.c), [library replacement tests](../tests/system.c), [native tests](../tests/test.c), [wrong results](../tests/refuse.c), [history log tests](../tests/history.c), [simulated power cuts](../tests/crash.c), [command line tests](../tests/cli.c) and [capture readers](../tests/replay.c). `make sanitize` repeated all of them with AddressSanitizer and UndefinedBehaviorSanitizer. The [history log](#history-log), the [replacements for library functions](#standing-alone) the [power cut and command line tests](#closing-the-test-gaps) and the [tests of wrong results](#checks-that-had-never-fired) were added and checked, in that order, after the other results on this page. A separate ThreadSanitizer build passed `test`. Clang static analysis emitted no findings. A build with `-U__aarch64__` exercised the scalar-only branch on the same machine. `otool -tvV` showed `shl.2d`, `ext.16b`, `eor.16b` in the routing code and `cmtst.16b` in the reader. The main executable linked to `libSystem`; OpenCL is loaded on request.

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

At that commit the log had run only on macOS. [Linux followed](#standing-alone). The Android binaries described below predate the log, and no newer ones were built. A killed process is not a power failure. [Simulated ones followed](#closing-the-test-gaps).

## Standing alone

The program was then taken off the C library, with commit `0a2d1a4` as the reference. [What it stands on](../RUNTIME.md#what-it-stands-on) describes the result. macOS runs used the machine above. Linux runs used Debian, GCC 14.2.0 and kernel 7.0.14 in a container on it. Intel binaries ran there under emulation.

**What was possible.** On macOS a static program without `libSystem` was killed at launch (exit 137), and the linker refused a dynamic one. One that loads the library and imports nothing ran. `sg` went from 52 imported symbols to 24: 17 kernel calls, three for the GPU driver, and four for stack protection and the error number. `make standalone` on Linux has none. Its demo made 7 kernel calls and opened no file; the normal build made 35 and opened two.

**Same behavior.** Random command sequences ran through the old and the new binary, with damaged files, unusable paths and malformed arguments among them. Output, exit codes and files were compared after masking clocks and the hashes that cover them. Both then read the same files with nothing masked.

| Host | Commands | Unmasked readings | Differences |
|---|---:|---:|---:|
| macOS, ARM64 | 3,043 | 8,388 | 0 |
| Linux, ARM64, normal and standalone | 5,524 | 14,904 | 0 |
| Linux, x86-64, standalone | 462 | 1,248 | 0 |

Two differences are intended. Output that cannot be written now gives exit code 1; a short one was lost with exit code 0. When both streams share a pipe, results now precede messages, as they always did on a terminal.

**Same results.** [The tests](../tests/system.c) compare 400,000 memory operations, 2,000,000 sets of numbers, strings and formats, 160,902 dates and 2,000 digest lengths with the host's library or the portable version. The [capture decoder](../tests/xz.h) equaled `xz` on all 35 archives in this repository (82,286,713 bytes) and on 400 generated ones, and gave the same verdict on 3,000 damaged ones. `make check` and `make sanitize` passed on macOS and Linux, `make test` as x86_64 on macOS, and `make gpu` on the M4. The repository's tests caught 66 of 68 planted faults. Two in the command line were caught only by a temporary harness: a misread letter in the hash given to `verify`, and exit code 0 after lost output. [New tests](#closing-the-test-gaps) now catch both. That harness and those for comparison, damage and timing are not part of this repository.

**Interruption.** On Linux 924 of 1,200 writers were killed, on macOS 49 of 200. The log and witness were valid after each, and no acknowledged entry was lost.

**Speed.** Medians, old and new alternating, nothing else running:

| macOS | Before | After |
|---|---:|---:|
| One recovery of three rounds, in memory | 18.4 us | 18.0 us |
| One 616-tick execution with audit | 10.42 us | 10.38 us |
| SHA-256 | 263 MB/s | 3,102 MB/s |
| `status`, whole process | 1,004 us | 971 us |
| `verify`, 100,101 entries | 111 ms | 49 ms |
| `history`, 100,101 entries | 256 ms | 91 ms |
| `replay`, 60 entries | 41.1 ms | 7.2 ms |
| `renew` with disk flushes | 10.0 ms | 9.0 ms |
| Size of `sg` | 89,360 bytes | 88,816 bytes |

| Linux, ARM64 | Before | Normal | Standalone |
|---|---:|---:|---:|
| `status`, whole process | 145 us | 135 us | 66 us |
| `demo`, whole process | 206 us | 197 us | 121 us |
| `replay`, 60 entries | 77.2 ms | 76.5 ms | 78.1 ms |
| Size | 77,424 bytes | 142,640 bytes | 73,712 bytes |

A generic Linux build has no SHA-256 instructions; with `-march=armv8-a+crypto` the normal build replayed the 60 entries in 5.8 ms. Its file grew because 1.3 KB more code crossed a 64 KB alignment boundary. Two things are slower. Reserving and releasing a runtime takes 8.1 us instead of 1.7 us, once per process, for pages that end at a guard. The decoder takes 20 ms where `xz` takes 12 ms on the largest GPU capture, in `make replay` only.

Two measurements changed the code. The first memory functions were up to 1.8 times slower than the system's on large blocks and were rewritten. Compiling as C99 slowed an execution by 2%, because only C11 lets the compiler assume that loops end; the default flags therefore stayed at C11.

## Closing the test gaps

An audit of commit `6fdf40b` planted 25 faults in the command line, file formats, flushes and device transport, and ran only `make check`. It caught 3. The hosts below are those of the previous section.

**New tests.** [One](../tests/cli.c) runs `sg` 185 times and compares output, messages, exit codes and files for every command and option. [The other](../tests/crash.c) compiles the state file and log code against a simulated disk. At each disk operation it cuts the power, tears a write or makes the operation fail, then reads every combination of flushed and unflushed names and contents that could remain: 1,900 disks for the state file and 8,600 for the log. Each was readable, and no acknowledged entry was missing. The bytes of all three file formats are now fixed by digests of files that earlier builds also wrote. `make check` now catches all 110 faults planted so far, those of the audit and of the previous section among them. At that point it executed 91.1% of the lines in `src/`, before 85.4%. Of the 184 lines left, 157 were GPU code that `make gpu` runs, five were GPU statistics printed by `sg --backend opencl`, and 22 were run by neither.

**Two defects found.** Both are older than these tests.

| Defect | Effect | Now |
|---|---|---|
| Power lost during the first write of a new witness | Every later append and `adopt` was refused as `invalid saved state` until `LOG.head` was deleted by hand. No acknowledged entry was lost. | An unfinished first record counts as no witness. Any other content is still refused and left alone. |
| macOS sometimes does not report `shutdown()` to the reader of a shared socket | The device client waited for the end of its input, and the caller for the client, without limit: 15 of 9,000 exchanges | The client's input has its own socket, which is closed: 0 of 9,000 |

A separate program without any code from this repository showed the same: 55 of 30,000 exchanges stopped with one shared socket, none of 30,000 with two. The second defect concerns the library's device transport only. No command uses it, and no device was contacted.

**Builds.** A change of compiler or flags now rebuilds; before, old objects were kept. `make BUILD=elsewhere clean` removed `build/` instead of `elsewhere`; it now removes the directory it names, if `make` created it.

`make check` and `make sanitize` passed on macOS and Linux, `make test` as x86_64 on macOS, `make standalone-check` on Linux for ARM64 and x86-64, and `make gpu` on the M4.

**Not covered.** The simulated disk keeps or loses what was not flushed. It does not model a file system that lengthens a file before its data arrives, which could leave zeros as the last, unacknowledged entry. With zeros put there, `verify` and the next append refused the log; removing those 136 bytes by hand restored it. No real power cut was made.

## Checks that had never fired

An executed line is not a tested one. After commit `baaa2ad`, 284 comparisons that refuse something or handle a failure had never gone the other way in `make check` or `make gpu`. Switched off all at once, both still passed. Of these, 32 refuse a wrong result and 24 refuse invalid contents of a saved file. Those 56 now fire in `make check`. Each was then switched off alone:

| Switched off alone | Checks | Noticed by `make check` |
|---|---:|---:|
| Wrong result of an executor | 32 | 32 |
| Invalid contents of a state file or log | 24 | 19 |

The other five are in the log decoder and have another check behind them that refuses the same entry. One of them, the limit of three rounds, also prevents a write beyond the end of an array; the sanitizers report that write when it is removed.

[The new test](../tests/refuse.c) runs each circuit correctly and then changes one bit of the trace. For all 709,632 bits of a three-round recovery, acceptance refused 3,464 and the independent check of the field 372 more. The session was right in every other case. An instrumented read was refused or right for each of 25,344 bits. Of 17,496 replies of an AIE device for one site, 76 were accepted, all of them right. A simulated GPU driver returned good and bad lanes in every combination. [Log entries](../tests/history.c) with valid hashes broke one rule each. [Reads](../tests/crash.c) of state files, logs and witnesses failed, or returned one wrong bit: 25,024 of these never gave a wrong answer.

A lesson of the separate [teaching interface](../RUNTIME.md#learning-and-authorization) checks its taps and exclusions, not every switch. A program outside this repository left one switch wrong after one lesson and taught the others correctly, in 49,152 cases. The error was refused at once in 2,048, by a later lesson in 28,304, and changed no answer in the other 18,800.

`make check` now executes 95.4% of the lines, 99.2% together with the GPU runs. Decisions are covered less: 79.8% and 83.3%. Most of what remains is bad arguments from a library caller and failures of the system or GPU driver. `make check` and `make sanitize` passed on macOS and Linux, `make test` as x86_64 on macOS and `make standalone-check` on Linux, and all 110 planted faults were still caught.

## Every line and every decision

An audit after commit `5917fee` traced the remaining gaps to five causes. The state file was flushed less carefully than the log. Nothing stood between the code and the operating system, so no test could make a system call fail. Nothing separated the public interface from the internals. The log was read one entry at a time. Every size is fixed when compiling. The first four were addressed; the sizes are still fixed. The hosts are those of [Standing alone](#standing-alone).

**One seam.** Every kernel and loader call now goes through [one table](../src/system.h). [A new test](../tests/fail.c) replaces its entries and makes each call of 21 operations fail, be interrupted or transfer half, in turn: 1,755 runs on macOS, 1,143 on Linux. A simulated GPU driver and misbehaving device clients run through the same table. [Another test](../tests/inside.c) does the same to 9,073 calls between the library's own modules, which nothing outside can make fail. [A third](../tests/api.c) sees only `sg.h` and `libsg.a` and makes 113 calls that must be refused. `libsg.a` now exports the 31 functions of the header and no other name; `make test` checks this, and `make header-check` builds [a C++ program](../tests/header.cpp) against them.

**Coverage.** llvm-cov over `make check` alone, every file in `src/`:

| `make check` | `5917fee` | `44031fc` |
|---|---:|---:|
| Lines | 95.4%: 95 of 2,074 not run | 100%: 2,134 |
| Decisions | 79.8%: 430 of 2,125 outcomes not taken | 100%: 2,189 |
| Regions | 87.5%: 453 of 3,612 not run | 100%: 3,691 |
| Functions | 98.2%: 3 of 170 not run | 100%: 174 |

llvm-cov scores a static function that several test programs compile into themselves by its best single copy, not by all of them together. So that its report counts what the tests do, [main.c](../src/main.c) has no static functions, and a test compiles into itself only the module whose calls it replaces. The one decision that depends on the processor, clearing memory a cache line at a time, is taken both ways by telling `memset` what another processor would report.

**Defects found.**

| Defect | Effect | Now |
|---|---|---|
| A state file renamed into place without flushing its directory, and with `fsync` alone on macOS | Under the macOS rules of the [simulated disk](../tests/crash.c), a power cut after the first acknowledged update left no file | `F_FULLFSYNC`, then the directory. If the directory cannot be flushed, the previous file is put back and `SG_IO` returned |
| A witness read cut short | Taken for no witness | `SG_IO` |
| An interrupted `F_FULLFSYNC` | Fell back to `fsync`, which leaves the data in the drive's cache | Repeated |

[The test of failing calls](../tests/fail.c) also caught a mistake in the new handling of zeroed entries before it was committed: an append over one, with a witness that could not be opened, called the log damaged instead of reporting `SG_IO`. The planted faults exposed three weaknesses of the tests. The simulated disk counted an operation that failed and was then repeated successfully as never acknowledged, so an `adopt` that skipped its flush on the second attempt went unnoticed. Two faults in the device transport made `make check` wait for ever instead of failing, and a fault in `memset` did the same by hanging the demo before the memory test ran. The transport test and its client now stop after 60 seconds with a message, and `make check` runs the tests before the demo. Seventeen faults were restated because their code had moved behind the table. All 110 were then caught, each by a failing test and none by a timeout.

GCC found four mistakes in the new tests and the static analyzer two, such as a 4-step buffer passed where the interface requires 22. The gate circuit lost two inputs that were always zero. OpenCL now requires a little-endian host when compiling.

**Speed.** Medians, old and new alternating three times, nothing else running. Ranges give the three medians:

| macOS | `5917fee` | `44031fc` |
|---|---:|---:|
| `sg_update`, one round | 132 to 156 us | 7.1 to 7.6 ms |
| `sg_log_append`, one round | 6.98 to 6.99 ms | 6.98 ms |
| Load the newest of 100,101 entries, 4,001 times | 17.5 to 17.6 us | 17.5 to 17.6 us |
| Load the oldest of 100,101 entries | 37.4 to 38.1 ms | 12.3 to 12.8 ms |
| `sg_log_verify`, 100,101 entries | 46.8 to 47.9 ms | 14.5 to 14.9 ms |
| Reads by `verify`, 100,101 entries | 100,104 | 421 |
| Size of `sg` | 88,864 bytes | 121,792 bytes |
| Code in `sg` | 58,572 bytes | 60,944 bytes |
| A program that observes once, linked with `libsg.a` | 88,040 bytes | 104,984 bytes |

A state update now costs what an append costs, because both ask the drive to write its cache. Walking the log reads 240 entries at a time. The file `sg` grew by two 16 KB pages: its code crossed a page boundary, and the table of system calls is its first initialized writable data, which needs a page of its own. `libsg.a` is now one object, so a program takes all of it unless the linker strips what is unused; with `-Wl,-dead_strip` the small program has 29,248 bytes of code, 584 more than before. Clearing a cache line at a time stayed. A recovery in memory took 17.8 to 18.0 us with it and 18.2 to 18.4 us without, and clearing 1 MiB 7.3 to 7.7 us against 12.3 to 12.4. Resetting a 616-tick program over and over was slower with it: 858 to 918 ns against 666 to 674.

`make check`, `make sanitize` and `make header-check` passed on macOS and Linux, `make test` as x86_64 on macOS, `make standalone-check` on Linux for ARM64 and x86-64, and `make gpu` on the M4. The static analyzer and strict C99 found nothing in the 26 files that build on macOS. The kit from `make dist` passed `make check`. [A workflow](../.github/workflows/check.yml) repeats `check`, `sanitize`, `standalone-check` and `header-check` on macOS and on Ubuntu for x86-64 and ARM64 after every push.

**Not covered.** The GPU code runs in `make check` against a simulated driver; only `make gpu` runs it on a GPU. No device was contacted and no real power cut was made.

## Red team

After commit `06d6c01` the program and the library were attacked end to end, by programs written for the purpose and kept outside the repository. The hosts are those of [Standing alone](#standing-alone).

**What held.** A fuzzer changed 1,000,000 logs and 1,000,000 state files at random under AddressSanitizer and UndefinedBehaviorSanitizer and checked every answer against the true one: no wrong answer was accepted and the sanitizers reported nothing. What it accepted was by design: 53,680 logs rolled back together with their witness, 62,499 logs rechained with a witness to match, and 3,493 state files with a recomputed checksum that decide the same. SHA-256 gave the digests of macOS's CommonCrypto for 12,604 inputs, and the memory functions the results of the system's for 619,956 calls. 24 writers and 24 readers on one log, and three `observe` commands on one file at once, stayed in order. Odd paths and files of the wrong kind were refused.

**Two defects fixed.**

| Defect | Effect | Now |
|---|---|---|
| A failure reported after the change had landed | `sg observe FILE ROUND` with its output closed exited 1 without a message, and with a pipe that nobody reads it died of `SIGPIPE`, both with the round saved. `sg_update` returned `SG_IO` with the new state in place when the disk failed both the directory flush and putting the old file back, and `sg_log_append` with the entry in a log that passed `verify` when the final witness write and the withdrawal failed. The documented response, submitting the same rounds again, counted them twice. When the first round from a pin 0 source was the bad one, that installed pin 3 and sealed the session. | A change can name its position: the rounds or entries the file must hold (`--at` in `sg`). A repeat of one that landed is refused with `SG_STALE`. `sg` ignores `SIGPIPE` and exits 3, with a message, when it saved a change but could not report it. |
| The final witness record of an append was not flushed | After a power cut that lost it, cutting the acknowledged entry off the log alone passed `verify`. A later power cut that tore the next append's first record left the log refused in 111 of 119 places it could tear; with two or more entries `adopt` refused it too | The record is flushed before success. Once it is written the entry stays, since the witness may already name it; a failed flush returns `SG_IO` |

Neither was caught before. [The simulated disk](../tests/crash.c) treated what an operation started from as flushed, and lost a file's unflushed writes all together or not at all. It now carries unflushed writes from one operation into the next, loses each one on its own, and cuts the acknowledged entry off the log after every interruption: with the final record unflushed it fails at that check, and without the check because a later power cut left the log refused. Its counts fell, from 2,460 to 912 disks for the state file and from 9,576 to 4,000 for the log, because the old one counted two choices for every file, also where both gave the same disk. [The test of failing calls](../tests/fail.c) now repeats every failed append at its position: 4 had already named their entry, which stayed, and the repeat was refused. [The command test](../tests/cli.c) repeats each change at its position and loses the output of a saved one both ways. Fourteen new planted faults undo the fix a piece at a time, such as skipping the final flush, ignoring a position or letting a closed pipe end `sg`. The first run caught 11 of them: `adopt` with lost output was not tested, and two faults did not compile. With the test added and the faults restated, `make check` caught all 124, each by a failing test and none by a timeout, and still ran every line, decision, region and function in `src/`: 2,151 lines, 2,209 outcomes, 3,728 regions and 174 functions.

**Claims corrected.** The documents said that every read refuses an edited log. A read of the current state, and an append, check only the current epoch and the witnessed head: with one byte of entry 0 of 7 changed, `status`, `ask` and `renew` succeeded and only `verify` and `history` refused. The fuzzer saw 6,719 appends accepted onto logs with older entries changed, and `verify` refused each of them afterwards. This keeps a read at four entries for any history; the documents now say so. The recovery guarantee assumes one fixed pin. An output that inverts a pin is learned as another one: NOT x3 gives the four test bytes the answers of x4, in either order, and pin 4 then answers 128 of the 256 bytes as NOT x3 would. 8 of the 16 possible four-answer patterns are accepted as a pin; constant outputs end in conflict. The README says this now.

**Left as they are.** `verify LOG HASH` succeeds when entries follow the hash, which the documents already call not vouched for. The hint after `SG_WITNESS` suggests `adopt`, which writes the default witness if the directory in `SG_WITNESS` was only forgotten. Any process that can open a log can hold a shared lock on it and make writers wait without limit; the files are private to their owner. A log rolled back together with its witness, and logs sharing a witness name, are described under [the witness](../RUNTIME.md#the-witness).

**Limit at the time of this test.** Two faults in a row could leave a log refused: a failed flush of the final record, then a power cut that tears the first record of the next append. A separate test of that tore the record after each of 1 to 119 of its 120 bytes. 111 of them left the log refused, also by `adopt` once it had two entries; removing the unacknowledged last entry, 136 bytes, restored each of those. With that entry alone, `adopt` accepted the log. [Successive writers](#successive-writers) records the fix and repeat test.

**Speed.** Medians of 183 calls each, old and new alternating three times with nothing else running:

| macOS | `06d6c01` | Now |
|---|---:|---:|
| `sg_update`, one round | 7.05 to 7.94 ms | 7.06 to 7.98 ms |
| `sg_log_append`, one round | 6.98 to 6.99 ms | 9.97 to 9.98 ms |

The added flush costs an append 3 ms. Checking the position costs nothing measurable.

`make check` and `make sanitize` passed on macOS and on Linux for ARM64 with GCC 14, `make test` as x86_64 on macOS, `make header-check` on both, and `make standalone-check` on Linux for ARM64 and, emulated, x86-64. Emulated x86-64 `make check` stops where a device client that does not exist must fail to start, at `06d6c01` as now; [the workflow](../.github/workflows/check.yml) runs it on x86-64 itself. At that revision the macOS library followed a failed `F_FULLFSYNC` with `fsync`. On Linux a flush had no fallback, so there the simulated disk also failed the final flush itself: 4,184 combinations for the log, 960 for the state file. [The later tests](#short-writes-and-flush-errors) explain why the fallback was removed.

## Audit

After commit `478b11b` the repository was audited from a clean export and the defects below were fixed. Mutants come from a program that changes one operator, constant or statement of `src/` at a time and runs `make test`; planted faults are hand-written edits run under `make check`. Both programs, like those of [Red team](#red-team), are kept outside the repository. Hosts: macOS 26.7.3 on an Apple M4 with Apple Clang 21.0.0, and Ubuntu 24.04 for ARM64 in a container with GCC 13.3.0, Clang 18.1.3 and glibc 2.39.

**Seven defects fixed.**

| Defect | Effect at `478b11b` | Now |
|---|---|---|
| A log could be its own witness | `sg_log_append` with `{path, path}` succeeded on a new log and left a 240-byte witness record in its place: `verify` then answered `SG_CORRUPT`, and so did every later append | `SG_INVALID`, by the name, another spelling or a second link, and nothing is written |
| A refused first append left an empty log | `sg --at 1 record n.log ROUND` exited 1 and left `n.log` with 0 bytes, which `verify` refused | The log is removed while still locked, if it is empty and still under its name |
| `sg` asked the system for calls RUNTIME.md did not list | Seven: `socketpair`, `send`, `waitpid`, `posix_spawn` and three `posix_spawn_file_actions` calls, which only the AIE client in the library makes | Those go through their own table, `sg_client`, in the client's file. `make imports` compares what `sg` asks for with the table and runs under `make test` |
| A killed `observe` left its temporary file | 70 of 300 commands killed at random moments left 32 files, and another update of each left all 32 | One name, `FILE.tmp.sg`, made with `O_EXCL`. The next update removes one that is left and makes its own: 0 left on APFS, at most 5 on four test volumes and 0 after one more update |
| An update reset the file's permissions | A state file set to 640 was 600 after the next `observe` | The permission bits are kept when the new file has the same owner and group, else it is private |
| `--at` was ignored where it means nothing | `verify`, `replay`, `history` and `adopt` with `--at 0` exited 0 | Exit 2, and the usage says so |
| Three smaller ones | The kit linked to a workflow it did not contain; with `-j`, `make check` ran the demo beside the tests it stands on; an empty `SG_WITNESS` was undocumented | The workflow is in the kit, `check` runs `test` first, and the documents say that an empty value counts as not set |

**The first fix of the empty log lost entries.** It decided from the link count whether another writer had removed the log in the meantime. exFAT and FAT report one link for a removed file. Twelve commands at once on a missing log, six appending and six refused for a position it never holds, 40 rounds on each volume: 15 acknowledged entries missing on exFAT and 43 on FAT, none on HFS+ or APFS, none with `478b11b`. The fix now asks whether the file of that name is still the one opened, by device and file number. On each of the four, and on the container's overlay and `tmpfs`, a file opened again had the same numbers 2,000 times in 2,000, and a new file under the name of a removed one still open never had its numbers. With the final code, 100 rounds on each volume lost nothing: 600 entries acknowledged and 600 refused, and the same on the overlay and `tmpfs` with `sg` and `sg-standalone`. A file system that never gave a file the same number twice would make a waiting writer start over without end; it stops after 1,000 tries with `SG_IO`. [The test of failing calls](../tests/fail.c) now reports one link for every file, as those volumes do, gives each opened file descriptor 0 with a stale `errno`, and has another process take or remove the log at the moment of creating or locking it.

**Two more found on Linux.** `make imports` failed there: the C library's startup file asks for `abort` on ARM64, and Clang calls `bcmp`. The check now links `sg`'s own objects alone, and [the memory functions](../src/memory.c) supply `bcmp` outside Apple systems. Built for x86_64 on macOS, the same check found `fstat$INODE64`; that suffix is now dropped, as a version suffix is on Linux.

**Gaps closed.** A sample of 700 mutants of `478b11b` gave 576 killed, 98 survived, 7 timeouts and 19 that did not build; another 700 of the fixed tree, 605, 79, 5 and 11. All 17 unmutated controls passed in each. Each survivor was read. Where it changed a result, a test now fails on it:

* [the simulated GPU driver](../tests/fail.c) runs `route.cl.h` itself as C, on 512 histories with every batch size, 2,048 links and the largest request, and finds its library under each name; with questions that differ in every batch; [the AIE model](../tests/test.c) lays out boards of every width and of 1 to 3 rows side by side and above one another, after a program that leaves pixels behind, and the weights sent to the device are pinned by their SHA-256;
* [the memory functions and the digest](../tests/system.c) work on 2,400 ranges against an inaccessible page, and a comparison sees one differing bit at every position;
* the log: every byte of the head before a torn entry and both ends of that entry's own hash, the second and third report, turn 2^56 written and read, a tail that only the named log may excuse, a device as log, a refused first append whichever open got descriptor 0;
* the clients: the AIE client resumes an interrupted transfer and not a failed one, the GPU library is opened under each of its names and a failed platform's device is not used;
* the rest: the switches a reader puts back, the installation's visits and footprint, the last answer of each lesson, the ceiling of the filters, the most questions `ask` takes, a bad sample refused before the log is opened.

Faults planted to undo each fix and each new check: `make check` caught all 60, each by a failing test and none by a timeout, and passed without one. Seven that read or write one element past an array were caught by `make sanitize` alone; three more that stay inside the same structure, by neither.

The survivors of both samples and of earlier runs over the changed functions, 151 mutants, rerun on the final tree: 19 killed, 127 survived, 5 timeouts. Of the 127: 54 give the same result by construction, such as a majority that does not change or a date formula checked on all 146,097 days of its cycle; 25 change only speed or a limit; 25 change only the size of an array, buffer or parameter; 8 touch bytes of the same structure that are then overwritten or unused; 6 are not compiled on this host; 5 read past an array and are caught by `make sanitize`; and 4 are allowed by the contract, need a path no kernel accepts or set a field nothing reads. The 5 timeouts are loops that no longer end.

`make check` alone still runs every line, decision, region and function in `src/`: 2,179 lines, 2,251 outcomes, 3,773 regions and 176 functions.

**Speed.** Medians of 183 calls each, old and new alternating three times on mains power:

| macOS | `478b11b` | Now |
|---|---:|---:|
| `sg_update`, one round | 6.09 to 6.97 ms | 5.93 to 6.89 ms |
| `sg_log_append`, one round | 10.89 to 10.97 ms | 10.05 to 10.93 ms |
| `sg_log_load` | 16 to 18 µs | 16 µs |

On macOS `sg` is 121,440 bytes, 400 fewer.

`make check`, `make -j8 check`, `make sanitize`, `make header-check` and `make gpu` (63,360 dispatches, 6,590,464 steps compared) passed on macOS, and `make test` as x86_64, with `-std=c99 -pedantic`, without NEON and the SHA-256 instructions, and under ThreadSanitizer; `make check` also inside the unpacked kit. The static analyzer reported nothing, as for `478b11b`. On Linux for ARM64, `make check`, `make standalone-check` and `make header-check` passed with GCC and `make sanitize` with it, `make check` and `make standalone-check` with Clang. Emulated x86-64 passed `make standalone-check` and `make header-check`, and every test program but one, which stops where the device client cannot start, as at `478b11b`. Every command block in the documents ran and exited 0.

**Not covered at the time.** No phone and no GitHub workflow ran this tree. This audit did not cover a failed flush followed by a power cut. A name ending in `.tmp.sg` beside a state file is taken for one that a killed update left.

## Successive writers

28 December 2026, compared with `c1a10c8`. [The disk test](../tests/crash.c) now stops one writer and starts another with the first writer's dirty files still visible. Only the subsequent power cut discards cached changes. It runs with the witness beside the log and in a second directory.

* An `adopt` that failed or stopped before its directory flush left a visible witness that could disappear after a successful append. Each append now flushes the witness directory before writing the log.
* A completed entry could be visible before its log flush. If the next writer accepted it, published a new intent and stopped, the witness could name a missing entry. A failed witness write could also leave a truncation in memory and the withdrawn entry on disk. The next writer now flushes the log in both cases. A failed flush stops the append.
* After a failed final witness flush, a torn retry could destroy the only durable slot. The next append now flushes the existing witness before reusing its other slot. The test tears the retry after each of 1 through 119 bytes, and also tests an interrupted first intent on an empty log.
* A fresh copy could disappear after a successful `adopt` or append. The test copies a log without flushing its bytes or its name. It then adopts it, or copies the witness too and appends. Adoption now flushes the log, and both operations flush both parent directories when they differ.

In this first revision, the new sequences accounted for 1,968 simulated restart combinations on each system. Including the original sweeps, macOS ARM64 passed 6,524 log and 912 state combinations. Linux ARM64 (Alpine 3.22.8, GCC 14.2.0, virtual machine) passed 6,732 and 960. No acknowledged entry or update was lost under that version of the model. These timings and coverage counts precede the [short-write and flush changes](#short-writes-and-flush-errors).

**Cost on the Apple M4.** On macOS 26.7.3, Apple Clang 21, `-O3`, a one-round `sg_log_append` starting a new epoch on a nonempty log made four file flushes and one flush per directory; the old version made three file flushes. All used `F_FULLFSYNC`. Twelve pairs of blocks per location alternated which build ran first. Each block used a fresh log, an untimed first entry, 128 timed appends with NEON, then an untimed append counting the flushes and a verification of all 130 entries. Times are nanoseconds from `CLOCK_MONOTONIC_RAW` for the timed calls only.

| Witness location | Version | Appends | Median ns | Total ns |
|---|---|---:|---:|---:|
| Beside | `c1a10c8` | 1,536 | 9,973,646 | 15,006,852,339 |
| Beside | Revised | 1,536 | 9,973,729.5 | 15,193,813,725 |
| Second directory | `c1a10c8` | 1,536 | 9,973,249.5 | 15,016,437,864 |
| Second directory | Revised | 1,536 | 9,977,520.5 | 15,110,940,071 |

**Checks on this revision.** `make check header-check` passed on macOS ARM64, macOS x86-64 under Rosetta and Linux ARM64. The Linux standalone executable passed the history and CLI tests on ARM64 and under QEMU 10.0.0 for x86-64. The ARM64 macOS run compared 6,594,920 complete steps with scalar execution and 32,596 runs in 482 batches with individual runs. The CLI tests included a single closed pipe for both output streams: `observe`, `record`, `renew` and `adopt` each exited 3 after saving.

On macOS ARM64, `make check` with `CFLAGS='-O2 -g -fprofile-instr-generate -fcoverage-mapping' MEMORY=` covered all 2,468 lines, 2,481 branch outcomes, 4,177 regions and 187 functions reported by `llvm-cov` for 17 C files. This includes `memory.c` through `tests/system.c`. The report used `sg` and the test executables except `api`, which links a second copy of the library. It excludes the Linux-only `linux.c`.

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

## Short writes and flush errors

28 December 2026. A second review reproduced two storage failures after the successive-writer changes. Both involved calls that returned to the writer, so a test that killed the process during the call missed them.

**Final record.** A scalar log began with one untimed round `{0,0,0,7}`. A second append at position 1 used the same round and each clock reading from 1 through 1,024. The final witness write transferred 119 of 120 bytes. At 465, 503 and 548 the unwritten byte already matched: all 240 witness bytes equaled a successful control. The writer truncated the log, leaving the witness one entry ahead. Verification, adoption and retry all failed.

The writer now retains the flushed entry after any positive final transfer. All 1,024 appends reported `SG_IO`, all 1,024 logs verified with both entries, and every retry at position 1 returned `SG_STALE`. At readings 465 and 466, all 119 positive short lengths worked with each witness location, including all 3,808 simulated restart combinations. The [permanent test](../tests/crash.c) uses different rounds and found four matching suffixes per 1,024 readings. These are deterministic fixtures; they give no frequency for real disks.

**First record.** A short first intent leaves no new log entry. The reader must check only slots present in full. Otherwise a zero in the read buffer can stand in for the missing byte at file length 239. In a scalar sweep this blocked seven of 1,024 retries. After the change all 1,024 succeeded. Separately, [the format test](../tests/history.c) kept a complete first slot and tried all 360 wrong lengths from 120 through 480 bytes. Verification, adoption, load and append each returned `SG_CORRUPT` and left both files unchanged.

**Darwin flushes.** In the model, the log and witness can be on separate devices. Losing the log's volatile writes after `F_FULLFSYNC` failed with `EIO` or `ENOTSUP` and `fsync` succeeded used to lose an acknowledged entry. Both failures now give `SG_IO`, make zero calls to `fsync` and leave the previous entry verifiable after restart. The tests also cover `EINVAL`, `ENOTTY` and interruptions. With mode `0300` on the shared directory, the log directory alone or the witness directory alone, macOS completed the append, verification and adoption through search access. Linux needs a readable directory to flush it.

**Counting restarts.** `make check` exercised 960 state and 10,668 log combinations, including 5,904 with successive writers. No acknowledged update or entry was lost. Different choices can leave identical files. Per witness location the 2,952 successive-writer combinations covered 368 interruption scenarios. Counting distinct ordered pairs of visible log and witness bytes, including absence, gave 710 when counted separately by scenario and 242 when pooled. No physical power cut was made.

**Test scope.** macOS ARM64, strict C99, x86-64 under Rosetta and the ARM64 address and undefined behavior sanitizer build passed `make check`. On Linux ARM64, Alpine 3.22.8 with GCC 14.2.0 passed `check`, `header-check` and `standalone-check` in a virtual machine. The system and history tests also passed as uid 65534. Under QEMU 10.0.0 the Linux x86-64 standalone executable passed the history and CLI tests. The Apple M4 OpenCL run compared 6,590,464 complete steps with scalar execution in 63,366 dispatches. The Android build was cross-compiled. There was no new handset run.

With the [same profiling flags](#successive-writers), Apple LLVM 21 reported zero misses in each column on macOS ARM64. The first row sums the 17 C files, excluding Linux's `linux.c`. The second includes the inline code in `internal.h`. Neither counts the test code, research scripts or experiments.

| Sources | Regions | Functions | Lines | Branch outcomes |
|---|---:|---:|---:|---:|
| 17 C files | 4,197 | 187 | 2,473 | 2,491 |
| 17 C files and `internal.h` | 4,208 | 193 | 2,483 | 2,493 |

## Checking the evidence and source kit

* `make proofs proofs-check` with Lean 4.23.0 examined 3,915 declarations across 16 modules. The inventory matched 340 named theorems with source ranges, including 14 generated projections. Four valid controls passed, nine invalid controls failed, and the four original suites rejected 31 changes. A same-count rename of `NativeCorner.no_full_reset` was reported as one missing and one extra name.
* `make evidence` checked 19 cell files and 2,240 cases. A separate comparison of C and Python on 14,497 cell structures gave 1,930 acceptances with zero verdict differences. The wall replay required all 40 recorded inputs and compared every site's readings using fractions. It accepted the original and reversed orders and rejected empty, duplicated and incomplete runs.
* The net checker rejected all 20 altered reports from the review, 15 of which passed before. It accepted a grid named `every-start`. Across 317 captured layouts, 3,925 individual grid exit counts agreed with the independent simulator. Altering the stated number of successful cuts in each of the 28 reports giving a partial count was detected every time.
* Failure counts can overlap. In eight layouts some starts had a pulse inside a grid at a flip, preventing both the flip at rest and a cut there. Changing the failed-cut count to zero was detected in all eight. A separate six-tick net had four unsettled flips with the pulse in a wire: all four runs could still be cut.
* A disposable copy combined four changes: a protected theorem relying on an extra axiom, all starts counted as refused, forty empty wall grids and omission of `query8.cell`. Both Make targets had passed on this combination before the fixes. `proofs-check` now identifies the axiom and theorem; `evidence` fails the net, start-count, wall and cell-inventory tests.
* In twelve cleanup trials, every unmarked directory survived, including under `-i`, `--ignore-errors` and inherited `MAKEFLAGS=i`. The source kit preserved all 48 journal files byte for byte and all 33 declared prefix hashes. Its two guides carry eight inline labels and an index of 86 journal/target pairs. All 124 file contents matched on a fresh repack and after replacing every staged file with a newer, incorrect copy. This comparison excludes tar metadata.
