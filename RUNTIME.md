# From observations to answers

**[Command reference and C examples](USAGE.md) · [Public header](include/sg.h) · [Measured results](journal/native_turbo.md)**

The native library runs finite synchronous switching programs. Its persistent service solves the eight-pin identification experiment. The one-fault guarantee requires a stationary hidden pin, reliable circuitry and at most one arbitrary observation round across the entire session. Two agreeing bad rounds can select an incorrect pin. Start a new file when the physical source changes.

Run `make` for the native demo and `make check` for verification. From a fresh directory the following uses three separate processes to learn, recover and answer:

```sh
build/sg observe state.sgs 111111000111 000000000111
build/sg observe state.sgs 000000000111
build/sg ask state.sgs 0 1 2 255
```

## The execution path

| Boundary | Code | What crosses it |
|---|---|---|
| Command → session | [main.c](src/main.c), [storage.c](src/storage.c) | Raw triplets, lesson order and the last validated state |
| Session → program | [session.c](src/session.c), [compiler.c](src/compiler.c) | Rectangle geometry, injection times, delayed copy addresses, protection masks |
| Program → executor | [program.c](src/program.c), [sg.h](include/sg.h) | Checked clock, initial switch field and output capacity |
| Executor → audit | [cpu.c](src/cpu.c), [opencl.c](src/opencl.c), [aie.c](src/aie.c) | Occupancy, updated switches and pending traffic at every tick |
| Audit → authorization | [session.c](src/session.c) | Validated dual voter rails, frozen bank reports, vote taps and installed field |
| Commit → restart | [storage.c](src/storage.c) | Versioned evidence, placement, reports and all switch bits |
| Observation → history | [history.c](src/history.c), [sha256.c](src/sha256.c) | Raw rounds, the decision, circuit and trace digests, the preceding hash, the witnessed head |
| Query → answer | [reader.c](src/reader.c) | Eight working switches, a byte stream and one answer code per byte |
| Program → kernel | [system.c](src/system.c), [memory.c](src/memory.c), [linux.c](src/linux.c) | Pages, files, the clock and formatted text |

Use one `sg_runtime` per concurrent caller. A runtime owns scratch storage. An `sg_session` owns the knowledge and can move between executors. `sg_observe` stages a transition in private memory. Failed computations leave the previous session intact. The file interface `sg_update` also holds a writer lock over the read, transition and publication. `sg_load` and `sg_query` are read-only. Discard outputs on errors.

## How a clock runs

`sg_program_new` reserves up to 640 ticks, in memory straight from the system. `sg_program_reset` empties a program for another circuit in the same memory. [Measured](experiments/native/out-reuse.txt) on an Apple M4 with 570 pulses on 6 by 64: 21.9 µs for a run with a new program each time, 13.6 µs with one emptied and built again, 9.8 µs with one run again as it is. With `sg_count`, for the totals alone, 7.2 µs with a new program and 1.2 µs with one kept. Add rectangles with `sg_grid`, boundary injections with `sg_drive`, and strictly forward delayed copies with `sg_wire`. Add write-once sites with `sg_record` or protect every site in a range from a given tick with `sg_freeze`. A program supports 384 sites, 2,048 links and rectangle widths 1, 2, 3 and 6. A grid starts at its southwest corner; east increases the site number by one, north by the width. A pulse leaving its own grid disappears.

Each tick merges the scheduled drives with arriving local traffic. Injection over an arrival is an error. Two local arrivals at a destination merge by OR. A zero switch routes north and a one routes east. Every occupied switch flips by XOR after routing. A delayed copy samples the source's occupancy before departure. The last pending plane must be empty.

The [common audit](src/program.c) checks `new bits = old bits XOR active` at every tick, forbids even temporary visits to a retired site or an already written record, and requires the last pending plane to be empty. The executor is responsible for deriving the active sites from the drives, copies and local routes. The audit alone can accept a trace for a different query or an incorrect intermediate pending plane. The [independent clock tests](journal/native_redteam.md#what-the-audit-establishes) compare all three planes with the specified inputs.

Logical visits count occupied sites summed over ticks. Footprint counts distinct occupied sites over the execution. Scheduled links include zero sources; fired links count only active sources. An idle tick has no occupied site. Protection counters sum explicit hold masks and previously written records separately; the sets can overlap. These quantities are independent of the processor's instruction count and elapsed time.

## Learning and authorization

`--order low` presents `AA CC F0 69` and maps logical pins to positions `0 4 2 6 1 5 3 7`. `--order high` presents `F0 CC AA 69` and uses straight placement. Both yield the same physical drive sequence and group surviving siblings in the reduction tree. Query bytes use the same permutation. Three sample bits are supplied for each drive. Each polarity has a 3 × 4 cellular voter. Only its timed taps can launch the corresponding label. The compiler receives neither a hidden target nor a precomputed majority.

The full 356-site program has three 92-site banks, a shared 12-site voter and a 68-site final reader. Tick intervals are half-open:

| Ticks | Action |
|---|---|
| `[0,136)` | Four lessons in bank 0, drain and capture its complementary eligibility rails |
| `[136,272)` | Repeat in bank 1; bank 0 is frozen |
| `[272,376)` | Eight checkpoint votes check the intersection of the two reports |
| `[376,512)` | Teach and retire bank 2 |
| `[512,616)` | Vote three exclusion rails per pin and install exclusions into a fresh reader |

Each report is empty or names one possible pin. After one round, every true pin is still possible. After two, the **union** of both reports is the set of possible truths under the fault premise. With one valid and one empty report the original checkpoint alone would withhold authorization. The host now checks both reports. A singleton is authorized and installed using a separate three-tick pulse program if the call ends here. Two different valid pins require a third round. An empty union is a conflict.

Supplying all three rounds in one call executes the full clock. A pin must appear in at least two reports. The host checks each final tap against its actual destination, then checks the installed record, working switch and terminal sink. It also derives the expected drained banks independently from the raw triplets, including residual sink parities. The circuit computes the transitions; the independent calculation can veto publication. A wrong destination or unexpected field fails the transaction.

When a session resumes, the compiler omits completed ticks. A saved positive rail and its complement replace copies sampled before retirement. No future pulse is routed through the retired bank. A ready session accepts no more observations; neither does a conflict. `hold` returns `defer` on all questions and `conflict` returns `reject`. A ready session answers `0` or `1`. This policy withholds service until the pin is authorized.

### Trusted observations

`sg_clean_start`, `sg_teach` and `sg_predict` are a separate in-memory interface for interleaving queries with four trusted lessons. The caller must ensure each majority is correct. The reader may already decide some questions while multiple candidates remain. `SG_KEEP_RECORDS` preserves write-once exclusions. `SG_WORKING_ONLY` delivers each exclusion to the working switch one tick later and leaves the record sites untouched. This saves visits and loses the independent record. Persistent recovery always keeps records.

## Executors

* **NEON** is the default on ARM64. Three pairs of 64-bit lanes cover the field. Shift masks encode the edges, carries cross word and vector boundaries, and empty ticks skip routing. The clock and occupancy trace still advance. Delayed inputs are pulled from earlier trace entries.
* **Scalar C** pushes copies into future drives when a source fires and scatters one pulse at a time through a neighbor table. This independent execution path is the default on other hosts.
* **OpenCL** requires an explicit GPU selection. The [embedded OpenCL C 1.2 kernel](src/route.cl.h) uses twelve 32-bit limbs per plane. A work item runs a complete clock, including the feedback loop. Recovery uses one work item per call to `sg_execute`. Query dispatches carry up to 128 independent polarities for 64 byte questions. The host validates each returned drive and local arrival, then the common audit checks protection and state changes. `sg_cl_profile` accumulates device event start-to-end time. It excludes loading, compilation, transfers and the host checks. The kernel reads its buffers as little-endian words: a big-endian host or device reports `SG_UNAVAILABLE`.
* **AIE model** runs the measured Devonn coefficients in C. The two input planes and three nonzero spatial taps have 512 local contexts. The model tabulates the quantized filters and applies them to each 120 × 90 input. The placement leaves a blank gap between grids. When the next tick has no scheduled input, adjacent sites can take two steps per frame. Otherwise the host consumes only first departures and inserts the next drives. Oversized layouts use separate site positions and one tick per frame. The host transports state between frames.
* **AIE device** is a library-only, explicitly attached `sg_submit` transport. `sg_devonn_submit` uses a caller-provided local one-frame client and a finite frame budget. It sends the request ID, input planes, mixtures and filters to `devonn network`. It requires a matching ID, build, completion, release, exact payload size and successful child exit. The runtime checks the returned loop-66 channels. The stock client depends on a specific Motorola build. It can wait indefinitely if both completion waits fail; the interface has no verified cancellation. No default command launches it. Tests use a C peer and saved hardware payloads. There has been no new physical validation of this runtime on the handset.

An explicitly requested backend never silently falls back. A missing OpenCL driver or unattached AIE transport gives an error.

### Many runs at once

`sg_execute_lanes` runs up to 128 independent runs of one program in a single pass. Each run has its own starting switches and may receive its own extra pulses. Each ends with the error code that `sg_execute` gives the same run: an invalid start, an occupied injection, a protected visit or an undrained circuit. A call returns the verdicts, the final switches and the pulses at chosen sites and ticks. It returns no trace and no counters, and it does not add to a history log.

The input pulses and the output taps occupy separate arrays. An empty array uses no storage. `final` may be `NULL` or the same array as `initial`. Both backends reject partial overlap of the two state arrays or any overlap of inputs and taps with `SG_INVALID` before they write a result.

On NEON [the kernel](src/lanes.c) holds one 128-bit vector per site, one bit per run. A vectorized bit-matrix transpose turns the starting planes into that form and the final switches back. Each tick visits only the sites where some run has a pulse, and delivers only the links whose source fired in some run. The scalar backend calls `sg_execute` once per run on a copy of the program and serves as the independent path: [the test](tests/lanes.c) compares both against one run at a time. OpenCL and the AIE routes report `SG_UNAVAILABLE`. One run alone is faster through `sg_execute`. [Measurements and rejected variants](journal/native_lanes.md).

### Many ticks of one run

The full checkout includes an [experimental executor](experiments/native/temporal.h) with one bit per tick. It compiles a fixed schedule into windows of up to 64 ticks and splits them where a delayed copy must return to a site already processed. It can return the final switches, the history of every site, or both. `time_unpack` converts that history to ordinary `sg_step` records. The experiment links against `parts.a` and runs outside the public backend and history interfaces. [Derivation, checks and measurements](journal/native_temporal.md).

### One tick of the alignment circuit

The [wavefront experiment](experiments/native/wavefront.h) fixes the geometry, the two entry codes and the one-tick delay of the 16 copies. It accepts 17 templates, a common starting value and a packed query. There is no backend selection. Three requests have different execution paths:

* `wf_flags` computes the final 17 acceptance bits from tabulated merger counts and one population count. It produces no trace.
* `wf_step` returns one ordinary `sg_step` at a tick from 0 through 199. It uses the query, templates and starting value to reconstruct the earlier disagreement totals and the recent pulse timings. It needs no saved trace. `pending` contains local departures at their destination sites; scheduled copies enter through the next tick's drives.
* `wf_clock_trace` runs a separate sequential implementation with one 16-bit word per strip. It writes all 200 steps. The [benchmark](experiments/native/wavefront_test.c) calls the common audit on complete traces. The experimental calls themselves neither run that audit nor record a log.

`make wavefront` checks the results against the scalar runtime. The [example](USAGE.md#inspect-an-alignment-tick) shows how to call the experiment. For general programs and earlier protected visits, use `sg_execute` with the original schedule.

### Counting without running

A site that takes n pulses sends half of them each way, and the odd one where its switch points, whatever order they come in. So [`sg_count`](src/count.c) passes each site once for all the pulses that wait there. The time does not depend on how many there are. A wire that leads back leaves some for another sweep, and `SG_LIMIT` is the answer when 2^20 sweeps do not finish or a total passes 64 bits. [The test](tests/count.c) compares it with pulses sent one at a time, through the runtime and through a few lines of its own.

It gives what a run gives when no two pulses meet, and only that: nothing of when a pulse came or which went where, no check of a timetable, no trace and no entry in a history log. [What the counts are good for](journal/native_odds.md).

On a bare rectangle, `sg_count` can supply a starting field for a shorter `sg_execute` run. Label each launch by `tick − x − y`, which stays fixed along a path. With at most one launch per label below a cutoff `c`, count those launches by port and pass the totals to `sg_count`. Start the remaining launches from the returned field, subtracting `c` from their ticks. On a `w × h` rectangle, shortened tick `k` agrees with original tick `c+k` for `k ≥ w+h−2`, even if the later pulses merge. The shortened program must still drain. [Proof, limitations and checks on all 768 supported rectangle sizes](journal/native_wavefront.md#the-cut-that-works-on-a-bare-rectangle).

### Reading a bare grid after a run

Two calculations in the full research checkout use the settled switches. The [counter calculation](journal/native_counters.md) gives the independent moduli for the rectangle. For example, on 6 × 64 the six 64-bit counter values are weighted sums of switches. The six words of `sg_plane` pack consecutive physical sites; extracting the counters requires that change of coordinates.

The [merger decoder](journal/native_mergers.md) needs the initial switches, the final switches and the accepted input totals at each port of a bare grid. For `sg_execute` take `trace[ticks-1].bits` only on `SG_OK`; for `sg_execute_lanes` use the requested `final` plane of a successful lane, including that lane's extra inputs in the totals. An internal merger is a legal update. An occupied injection (`SG_COLLISION`) makes the run unusable. `sg_count` alone cannot supply the observed final field of a run with mergers.

If each site merged at most once, the decoded map and visit counts are exact. At most one pulse per distinct boundary port across the frame guarantees the bound. In that case a [second decoder](journal/native_possibility_reflect.md#1-remove-the-input-log) can also infer which ports fired from the two switch fields alone. With repeated mergers at a site even an empty decoded map can hide losses. The calculation does not establish tick-level safety, so the runtime's trace audit and protection checks remain necessary.

### Reading the installed field

The full reader uses two 11-tick probes per byte: the requested pins and their complement. Launching twice restores each working switch. Its first north departure is the sampled eligibility signal. Each 2 × 2 parent merges eligible children by OR. The two root taps encode `2 × exists_one + exists_zero`: `0` reject, `1` no, `2` yes, `3` defer. Only the installed working switches cross into query scratch space.

For answer-only service NEON specializes this tree to two bytewise intersection tests across 16 requests at once. It returns the same root codes and does not emit intermediate fields or claim simulated reader visits. Scalar, OpenCL and the AIE routes execute the reader clock. Comparing their query times with the NEON specialization measures two different implementations of the same answer contract.

Use `sg_probe` for a 22-tick instrumented query on any executor, including NEON. It runs both polarities on a private copy of the 356-site installation and returns all three planes at every tick. Every site preceding the new reader and all eight exclusion records are explicitly protected. The persistent session remains unchanged.

## File boundary

`SGS1` is 76 bytes: magic, four bytes for order/round count/status/logical candidates, twelve packed triplets, three physical reports, one reserved zero, six little-endian 64-bit switch words and a little-endian CRC-32. The loader rejects a length, version, checksum, evidence or field mismatch. It validates without executing previous lessons. CRC detects accidental changes; it provides no authentication or rollback protection.

A writer holds `flock` on a sibling `.lock` file. It writes a new file with the suffix `.tmp.sg` in the same directory, flushes it, renames it into place and flushes the directory. If a writer is killed before the rename, that file stays until the next update replaces it. Readers see a complete old or new file. Success means the new state reached storage under its name. If the directory cannot be flushed, the writer puts the previous file back, or removes a new one, and returns `SG_IO`. When the disk fails that too, the new state stays. `SG_IO` therefore acknowledges nothing, but does not mean that nothing landed, and submitting the same rounds again could count them twice; a doubled bad round can install the wrong pin. Give the position instead, the rounds the session held before (`at` in `sg_update`, `--at` in `sg`): a repeat of an update that landed is refused with `SG_STALE`. A new state file is private to its owner. An update keeps the permission bits of the file it replaces, unless the new file has another owner or group: then it is private again. Other attributes, such as access control lists, are not kept. Use a trusted local directory with cooperating writers. Keep persistent sessions outside the build directory, which `make clean` removes.

See the [verification record](journal/native_turbo.md) for coverage, measurements and reproduction commands.

## What it stands on

`sg` contains its own SHA-256, number and date formatting, argument parsing, memory copying and page allocation. What remains comes from the operating system:

| Needed for | Calls |
|---|---|
| Files | `open` `close` `read` `write` `pread` `pwrite` `fstat` `fsync` `fchmod` `ftruncate` `flock` `fcntl` `rename` `unlink` |
| Memory and time | `mmap` `mprotect` `munmap` `clock_gettime` |
| Stack protection, error number | Supplied by the system and the compiler |
| Reporting output lost to a closed pipe, `sg` only | `signal` |
| `--backend opencl` only | `dlopen` `dlsym` `dlclose`, then the GPU driver |

`make test` compares this list with what the code of `sg` asks for. The C library's startup file may add calls of its own, such as `abort` on Linux for ARM64. The AIE device transport, which is in the library but not in `sg`, also starts a process and talks to it over a pair of sockets, one for each direction.

Each call the library makes goes through a table in [system.h](src/system.h): `sg_os`, or `sg_client` for those that only the device transport makes. The library never changes them. [A test](tests/fail.c) replaces their entries to make each call of an operation fail, be interrupted or transfer half, in turn. Each time the operation must succeed or report an error, leak no descriptor, mapping or GPU object, and leave the state file as it was or as requested. If an append left its entry in the log, a repeat at the same position must return `SG_STALE`. Otherwise the repeat must succeed.

Durability assumes the filesystem and device honor successful file and directory flushes. Darwin requires `F_FULLFSYNC`: plain `fsync` can leave writes in the drive's volatile cache. An unsupported or failed full flush therefore returns `SG_IO`, including `ENOTSUP`, `ENOTTY` and `EINVAL`. Other systems use `fsync`. The library retries interrupted `F_FULLFSYNC` and `flock` calls.

macOS refuses to start a program that does not load `libSystem`, and only that library is a stable way into its kernel. `sg` therefore loads it and uses nothing else from it. Linux has a stable kernel interface. There `make standalone` adds [its own entry point and calls](src/linux.c) and links nothing: the file runs where no C library is installed. It loads at a fixed address, unlike the normal build. A GPU driver needs the C library it was built with, so `--backend opencl` reports `backend unavailable`.

SHA-256 uses the ARMv8 instructions when the compiler targets a processor that has them, as it does by default on a Mac. A generic ARM64 build uses the portable version; add `-march=armv8-a+crypto` to `CFLAGS` for the faster one. On Linux that made `replay` 13 times faster. Both give the same digests.

`sg_map` takes pages from the kernel and rounds the requested size up to a multiple of 64 bytes. The next page is inaccessible even in a normal build. An overrun within the last block can touch up to 63 bytes of padding without a fault. Release unmaps the pages; a stale access faults while the address remains unmapped. [The page test](tests/system.c) probes both sides of the guard boundary. Opening a runtime or creating a custom program reserves its pages once. After that only an OpenCL query and an AIE device frame reserve more, for their buffers.

Results are written when the buffer fills and at the end, always before any message on standard error. If they cannot be written, `sg` returns 1, or 3 with a message saying so when `observe`, `record`, `renew` or `adopt` had saved a change. While it runs, `sg` ignores `SIGPIPE`, so that a pipe its reader closed is reported like any other lost output instead of ending the program. The library never changes how signals are handled.

## History

A log keeps every observation instead of only the latest state. `SGL1` is a sequence of 136-byte entries with no file header. [history.c](src/history.c) appends them and never rewrites a completed one.

| Bytes | Content |
|---|---|
| 0–13 | Magic, order, rounds so far, rounds added, status, candidates, three reports, executor, zero |
| 14–19 | The added rounds, 12 bits each in a 16-bit word |
| 20–39 | Epoch, entry number, clock in nanoseconds since 1970 |
| 40–71 | SHA-256 of every compiled circuit that ran: geometry, drives, protections and links |
| 72–103 | SHA-256 of all three planes at every tick |
| 104–135 | SHA-256 of the preceding entry's hash and bytes 0–103 |

The machine is deterministic, so the inputs are the history. Order and raw rounds reproduce the field without running a circuit. Running the entry again reproduces every tick, on any executor, and must match both digests. An epoch is one session with its own one-bad-round budget. `renew` starts the next epoch on a blank field, including after a conflict or an unfinished session. The earlier evidence stays in the chain. This clears the field from the host; the cellular rule does not erase its own records.

### The witness

A hash chain cannot show that its own end is missing. Every log therefore has a witness: a 240-byte file naming the one head the log may have. It is part of every operation:

1. An append checks the current head. If the witness is pending, the new writer flushes the log first. The last writer may have added a complete entry or truncated the log to withdraw one. The new writer also flushes the latest witness record before overwriting the other slot.
2. It writes the current and the intended head to the witness, then flushes the witness and the directories containing the two files. An interrupted `adopt` or a recent copy can leave visible names that have never reached storage.
3. It appends the entry and flushes the log.
4. It marks the intended head as current, flushes the witness again, then reports success.

Ordinary reads require the witnessed head. A shortened, extended or replaced log is refused with `SG_WITNESS` or `SG_CORRUPT`, and so is a log whose witness is missing. An edited entry is refused by every read that covers it, as described below. Between steps 2 and 4 the log may hold either named head. The previous head may be followed by a fragment of the new entry. The fragment may be a whole entry long if its bytes do not hash as one: a file system that lengthens a file before the data arrives can leave zeros there. The next append proceeds from the last complete matching entry.

If step 4 writes any bytes, the entry stays. Even a short write can complete the record: the unwritten bytes may already match. If the new record fails its checksum, the durable intent still accepts the entry. A short write or failed final flush returns `SG_IO`; retrying at the same position returns `SG_STALE`. If the write transferred nothing, the writer tries to withdraw the entry.

Records alternate between two checksummed slots. Step 1 protects the latest record against a torn write during the next append, including after a failed final flush. A witness whose very first record was never completed counts as absent. Once it contains a valid record the file must be exactly 240 bytes. A shorter file with a valid record, or any longer file, is refused as `SG_CORRUPT` and left intact. [The recovery tests](journal/native_turbo.md#successive-writers) cover both witness locations.

**The location of the witness decides what it proves.** The default is `LOG.head` beside the log. That exposes accidents, partial restores and changes to either file alone. Someone who can write both can replace both with a consistent pair. Set the environment variable `SG_WITNESS` to a directory they cannot write, such as another account, a mounted share or removable storage, and the same commands keep every witness there. Only the CLI reads that variable; the library takes the location in `sg_log.witness`. Logs sharing that directory need distinct names. A missing directory is an error; nothing falls back to the default. An empty `SG_WITNESS` counts as not set. Log and witness must be different files, else the error is `SG_INVALID`. `adopt` creates a witness for a log that has none, as it then stands. It never replaces one.

`sg_log_load`, `status`, `ask` and an append read the current epoch and the witness, at most four entries at any history length. Older damage does not change their answer and is left to `verify`: an append continues a log whose older entries `verify` refuses. An earlier state is checked through every later entry up to the witnessed head. `verify` checks every entry, decision and link. It runs no circuit. `replay` also runs every entry again on the chosen executor: `SG_MISMATCH` means the same circuit gave another trace. An entry recorded by a build that compiles a different circuit is counted as `foreign`, not refused, since the witness vouches for it. Its ticks need the original build.

What this does not establish:

* **Truth.** Evidence that was wrong when recorded is recorded faithfully. That is what the one-bad-round rule is for.
* **Origin.** Anyone able to run an append against both files can add an entry. Sign a head hash, or submit it to a timestamp authority, to add identity or trusted time. Such statements cover the hash, so they belong outside the log. `verify LOG HASH` requires a hash kept by other means and accepts a copy that arrived without its witness; entries after that hash are then not vouched for.
* **Time.** The clock field is whatever the local clock claimed. Entry numbers give the order. `verify` counts backward steps.
* **Physical execution.** A trace digest can be computed by any executor. It detects disagreement, not whether a particular device ran.

A writer holds `flock` on the log throughout. Flushes are those of the state file. `adopt` flushes the log before declaring its witness. Use existing, durable parent directories for both files. An append or adoption must flush both parent directories. Darwin can open them for search alone (`O_SEARCH`); Linux requires read access to flush them. Failure to open or flush either directory returns `SG_IO`.

Unrecognized content in either file is refused and left untouched. A failed append tries to remove a log it created if the log is still empty. An interruption, or a new log that could not be examined or locked, can leave an empty one; reads refuse it as `SG_CORRUPT` and the next append uses it. If a writer dies before replying, or reports `SG_IO`, its entry may still have landed. Append at a position, the entries the log held (`at` in `sg_log_append`, `--at` in `sg`), and a repeat of one that landed is refused with `SG_STALE`. The [verification record](journal/native_turbo.md#history-log) lists the mutations, interruptions, [simulated power cuts](journal/native_turbo.md#closing-the-test-gaps) and timings that were tested.

## Attribution

Spacio Ghosto is a native C implementation derived from the cellular computing studies in [Moltar `090bebb`](https://github.com/anjaustin/moltar/tree/090bebbf3a407e14bad2e50ebe7cebebf98599da) by Tripp Josserand-Austin and the Moltar contributors. This source kit includes the [Moltar Research License](LICENSE). The original studies supply the clock designs, formal models, one-frame Devonn client and recorded observations. The common native program, executors, authorization logic, file formats, history log, CLI and C verification harness are the standalone implementation.
