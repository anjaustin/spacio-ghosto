# Using Spacio Ghosto

Run `make all` from the project root or an extracted native source kit. The outputs are `build/sg` and `build/libsg.a`. The public interface is [include/sg.h](include/sg.h). The [runtime guide](RUNTIME.md) describes the clock, fault premise, storage and backends.

## Build and verify

The host build uses Clang or GCC, Make, `ar` and the system headers. The source is C99 with their builtins; the default flags select C11, which measured 2% faster. No package has to be installed. `make` builds and runs the demo. An ARM64 build selects NEON by default. A change of compiler or flags rebuilds everything. To keep both builds, name another directory, for example `make BUILD=build/debug CFLAGS='-O0 -g' all`. `make clean` removes the directory `BUILD` names, `build` by default, and refuses one that `make` did not create.

| Command | Dependencies and scope |
|---|---|
| `make test` | A check that `libsg.a` exports the functions of the header and nothing else, and that `sg` asks the system for [the calls listed](RUNTIME.md#what-it-stands-on) and nothing else, [every argument the interface refuses](tests/api.c) through the header alone, [the functions that replace the C library](tests/system.c), compared with the one on this host, then native tests, [wrong results, each of which must be refused](tests/refuse.c), [each call to the system failing, interrupted or cut short in turn](tests/fail.c), [each call between the library's modules failing in turn](tests/inside.c), [many runs in one pass, each compared with the same run alone](tests/lanes.c), [history log tests](tests/history.c), [a power cut or failure at every disk operation](tests/crash.c), [every command, option and exit code](tests/cli.c) and C peers, intact and faulty, for the AIE stream protocol. No hardware client runs. |
| `make check` | Tests, then the demo and the archived replay. The captures are read by [a decoder in this repository](tests/xz.h). Run from the directory containing `research/`. |
| `make gpu` | A GPU with a usable OpenCL driver and OpenCL C 1.2 compiler. Runs local dispatches. |
| `make sanitize` | A compiler and runtimes supporting AddressSanitizer and UndefinedBehaviorSanitizer. |
| `make header-check` | A C++ compiler. Builds and runs [a C++ program](tests/header.cpp) against the header and `libsg.a`. |
| `make bench` | ARM64 NEON. Prints paired monotonic-clock observations; `make -s bench` suppresses build command lines. |
| `make evidence` | Python 3 and the full repository, not the native kit. Compares the net tool with [its witness](experiments/native/witness.py) and runs the tests and verifiers of the published research. |
| `make proofs` | Lean 4.23.0 with `Std`. Set `LEAN` to the executable path if needed. `make proofs-check` also needs Python 3 and the full repository. |
| `make standalone` | Linux on ARM64 or x86-64. Produces `build/sg-standalone`, a static file that links no library. It has every command and executor except OpenCL. Cross-compile with `CC=x86_64-linux-gnu-gcc`. `make standalone-check` also runs the history and command tests with it. |
| `make android` | Android NDK. Set `ANDROID_CC` to `aarch64-linux-android34-clang`. Produces `build/sg-android` and `build/devonn` without deployment. |
| `make dist` | `tar` with gzip support. Produces `build/spacio-ghosto-native.tar.gz`. Extract it into a fresh directory and run `make check` inside `spacio-ghosto-native/`. |

The native kit omits the historical scripts. It contains the exact captures consumed by [the C replay](tests/replay.c). The [verification record](journal/native_turbo.md) specifies what each comparison covers.

## Command reference

```text
build/sg [--backend neon|scalar|opencl|aie-model] [--order low|high] [--at N] COMMAND

demo
observe FILE ROUND [ROUND [ROUND]]
status FILE
ask FILE BYTE [BYTE ...]
ask FILE all
record LOG ROUND [ROUND [ROUND]]
renew LOG ROUND [ROUND [ROUND]]
history LOG
verify LOG [HASH]
replay LOG [HASH]
adopt LOG
```

Omitting the command runs `demo`. Paths are local files. Use a private, writable directory and a new `.sgs` filename per source. `observe` creates it on the first successful update. Later observations must use the same order. The saved order controls reads. A session holds at most three rounds, including previous calls. `--at N` selects log entry N for `status` and `ask`, counting from 0. For `observe`, `record` and `renew` it is a condition: the file must hold exactly N rounds or entries, else nothing changes and the error is `SG_STALE`. Use it to repeat a command whose outcome is unknown. A repeat of one that landed is refused, so its rounds are never counted twice; a doubled bad round can install the wrong pin. The other commands take no position and refuse `--at`.

### Encode a round

Pin 0 is the least significant bit. Apply each test byte and record the one-bit output three times. Concatenate the four triplets in presentation order with no spaces. There is no target pin argument.

| Lesson | `--order low` (default) | `--order high` | Example observations from pin 0 |
|---|---|---|---|
| 1 | `0xAA` | `0xF0` | `000` |
| 2 | `0xCC` | `0xCC` | `000` |
| 3 | `0xF0` | `0xAA` | `000` |
| 4 | `0x69` | `0x69` | `111` |

For pin 0 that gives `000000000111`. In the C API, store each triplet in the low three bits of one byte, first sample in bit 0. For example, the text `100` packs to 1 and `011` packs to 6. The circuit votes on every triplet. A correct round requires all four majorities to match the fixed source; one entire round may be arbitrary.

### Interpret the result

`candidates` is a logical pin mask. `0x09` means pin 0 or 3. After a single round all eight pins are still possible because that round could be corrupt.

| Status | `ask` | What to do |
|---|---|---|
| `hold` | `defer` for every byte | Collect another round from the same source. |
| `ready` | `0` or `1` | Use the installed pin. Further observations are refused. |
| `conflict` | `reject` for every byte | The reports violate the one-fault premise. Preserve the file and investigate before starting a new session. |

Two valid, matching reports authorize immediately. One valid report and one impossible report also authorize under the same premise. Two different valid reports need a third. Supplying three rounds together always runs the full recovery clock. A decision cannot retract an answer issued by a separate trusted learner.

`ask` accepts 1–256 decimal bytes or bytes with a lowercase `0x` prefix, each from 0 through 255. `all` enumerates the 256 byte values. Each output line is `decimal_input result`. A completed `hold` or `conflict` query exits successfully. Exit code 2 indicates an invalid command or input. Other execution failures return 1, including results that could not be written. Exit code 3 means that `observe`, `record`, `renew` or `adopt` saved its change but could not write its report: `status` or `verify` shows the result. Repeat a change only with `--at`. Inspect the status or answer text before acting on a successful command.

```sh
build/sg observe build/first.sgs 111111000111 000000000111
build/sg ask build/first.sgs 0xAA
build/sg observe build/first.sgs 000000000111
build/sg ask build/first.sgs 0xAA 0x69
```

The first query prints `170 defer`. After recovery the last two lines are `170 0` and `105 1`. Run the example once per fresh path. The sibling `.lock` file coordinates writers; leave it in place. The suffix `.tmp.sg` is reserved for the file an update is writing. An update keeps the file's permissions. Keep valuable state outside `build/` because `make clean` deletes that directory.

### Keep the whole history

`record` works like `observe` but appends to a log. `renew` starts a new epoch in the same log, for a new source or after a conflict. `status` and `ask` read a log at its head, or after any earlier entry with `--at`.

```sh
build/sg record build/example.sgl 111111000111
build/sg record build/example.sgl 000000000111 000000000111
build/sg renew build/example.sgl 111111000111 111111000111
build/sg history build/example.sgl
build/sg ask build/example.sgl 8              # 8 1, the second source is pin 3
build/sg --at 1 ask build/example.sgl 8       # 8 0, the first was pin 0
build/sg verify build/example.sgl
build/sg --backend scalar replay build/example.sgl
```

Every append also saves the expected head in `LOG.head`, and every command above checks it. A shortened, extended or replaced log is refused. `status`, `ask`, `record` and `renew` read only the current epoch; `history`, `verify` and `replay` check every entry, so `verify` is what finds an older edit. Move, copy or rename the two files together. `verify` checks the entire history without running a circuit; `replay` also runs every entry again on the chosen executor.

The default catches accidents and changes to one file. To catch someone who can write both, keep the heads where they cannot write:

```sh
export SG_WITNESS=/path/to/another/trust/domain
```

All commands then use that existing directory, one `NAME.head` per log. An empty value counts as not set. To move an existing log's protection there, run `verify` first, move its `.head` file there, then set the variable. A log written before witnesses existed needs `adopt` once. [What the witness does and does not establish](RUNTIME.md#the-witness).

## Call the C library

Save this example as `build/client.c` after `make all`. It uses the in-memory session and deliberately submits a disagreement before the correcting round. The `sg_answer` codes differ from the printed bit values: `SG_NO` is 1 and `SG_YES` is 2.

```c
#include "sg.h"
#include <stdio.h>

int main(void) {
    sg_runtime *rt = NULL;
    sg_session s;
    sg_round input[] = {{{7,7,0,7}}, {{0,0,0,7}}, {{0,0,0,7}}};
    uint8_t x[] = {0xaa, 0x69}, y[2];
#ifdef __aarch64__
    sg_error rc = sg_open(&rt, SG_NEON);
#else
    sg_error rc = sg_open(&rt, SG_SCALAR);
#endif
    sg_start(&s, SG_LOW_FIRST);
    if (!rc) rc = sg_observe(rt, &s, input, 2, NULL);
    if (!rc && s.status != SG_HOLD) rc = SG_MISMATCH;
    if (!rc) rc = sg_observe(rt, &s, input+2, 1, NULL);
    if (!rc && s.status != SG_READY) rc = SG_MISMATCH;
    if (!rc) rc = sg_query(rt, &s, x, y, 2);
    if (!rc && (y[0] != SG_NO || y[1] != SG_YES)) rc = SG_MISMATCH;
    if (!rc) printf("%d %d\n", y[0] == SG_YES, y[1] == SG_YES);
    else fprintf(stderr, "%s\n", sg_error_text(rc));
    sg_close(rt);
    return rc != SG_OK;
}
```

```sh
cc -std=c11 -O3 -Iinclude build/client.c build/libsg.a -ldl -o build/client
build/client
```

The result is `0 1`. For durable sessions, call `sg_update` with the path, a position and the new rounds, then `sg_load` in a later process. Treat the session as read-only between API calls. Use `sg_probe` with a `sg_step[SG_PROBE_TICKS]` buffer and an `sg_stats` object to record the complete 22-tick reader. The returned `sg_answer` describes the question; the function return value describes execution success.

To keep every observation, name a log instead. This fragment continues the example before `sg_close`:

```c
    sg_log log = {.path = "build/client.sgl"}; /* witness: build/client.sgl.head */
    sg_log_info info;
    sg_entry entry;
    if (!rc) rc = sg_log_append(rt, &log, SG_LOG_HEAD, SG_LOW_FIRST, true, input, 3, NULL, NULL, &entry, NULL);
    if (!rc) rc = sg_log_load(&log, SG_LOG_HEAD, &entry);
    if (!rc) rc = sg_log_verify(NULL, &log, NULL, NULL, NULL, &info);
    if (!rc && (!info.witnessed || entry.state.status != SG_READY)) rc = SG_MISMATCH;
```

Set `.witness` to a full file path to keep the head elsewhere. It must not name the log itself. `entry.state` is an ordinary session for `sg_query`. The third argument of `sg_log_append` is the position, `SG_LOG_HEAD` for any; the fifth starts a new epoch. Pass an `sg_clock` to record the time. `sg_log_replay` recovers every tick of an entry, and `sg_log_verify` with a runtime runs all of them again. The [header](include/sg.h) states each contract.

For a custom clock, `sg_program_new`, `sg_grid`, `sg_drive`, `sg_wire`, `sg_record` and `sg_freeze` build a program and `sg_execute` runs it once with a full trace. The same program can be run again as it is; to build another, `sg_program_reset` empties it and is quicker than a new one. To run the same program from many starting states, or with pulses that differ between runs, call `sg_execute_lanes` with up to `SG_LANES` starts. Its return value covers the call. Each run reports its own code in `status`, and a failed run has no bit in a tap and zeros in `final`. Inputs must be sorted by tick, then site, and taps by tick. [How it runs](RUNTIME.md#many-runs-at-once).

When only the totals matter, `sg_count` gives the pulses each site sees and the switches after, for any number of pulses at once. It takes the grids of a program and a list of standing wires, and no runtime. Build the program once and keep it. It is right for any timetable in which no two pulses arrive together, and it does not check yours. [How it works](RUNTIME.md#counting-without-running).

`libsg.a` expects `memcpy`, `memmove`, `memset` and `memcmp` from the program that contains it, as every C compiler does, and [kernel calls](RUNTIME.md#what-it-stands-on) from the system. It exports the functions of the header and no other name, so it cannot collide with the program's own. The header compiles as C++ with C linkage, and `SG_VERSION_MAJOR`, `SG_VERSION_MINOR` and `SG_VERSION_PATCH` give its version, 0.2.0.

### Failure handling

* `SG_SEALED`: the session already has a terminal result. Preserve it. Use a new path for a different source, or `renew` in a log.
* `SG_CORRUPT`: the saved length, checksum, evidence or reconstructed field failed validation. Restore a known-good copy. `observe` refuses to replace a damaged file. For a log, `verify` prints how many entries passed before the damage. An empty log, which an interrupted first append can leave, also counts as damaged; the next append uses it.
* `SG_WITNESS`: the log is not the one its witness names, or the witness is missing. Nothing was changed. Check that the environment variable of the same name points to the right directory, then restore the matching pair. Use `adopt` only for a log that never had a witness and that you trust as it stands.
* `SG_FOREIGN`: this build compiles a different circuit from the one recorded. `verify` still applies. Reproducing the ticks needs the original build.
* `SG_STALE`: the file does not hold the rounds or entries given as the position. Nothing was changed. After an unclear failure this means that the earlier attempt landed, unless another writer moved the file on; `status` shows where it is.
* `SG_IO`: check the directory, file access and space. A session path must refer to a regular file. Updates require permission to create a sibling temporary file and lock. An update or append that reports `SG_IO` may still have landed: repeat it with a position.
* `SG_UNAVAILABLE` or `SG_DEVICE_ERROR`: the requested executor could not run. There is no automatic fallback. A validated saved session can be opened using an explicit alternative backend.
* `SG_COLLISION`, `SG_FROZEN`, `SG_PENDING` or `SG_MISMATCH`: discard the outputs. For custom clocks check the injection times, delayed destinations, protections and final drain. `SG_LIMIT` can also indicate an exhausted frame budget.

`aie-model` is a local CPU calculation. The physical Devonn adapter is accessible only by an explicit library attachment. The original client can wait indefinitely on unconfirmed hardware completion. No physical launch is part of these instructions.
