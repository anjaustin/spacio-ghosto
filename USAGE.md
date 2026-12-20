# Using Spacio Ghosto

Run `make all` from the project root or an extracted native source kit. The outputs are `build/sg` and `build/libsg.a`. The public interface is [include/sg.h](include/sg.h). The [runtime guide](RUNTIME.md) describes the clock, fault premise, storage and backends.

## Build and verify

The host build uses a C11 compiler with Clang or GCC builtins, Make, `ar`, POSIX process and file APIs, `flock` and a dynamic loader. `make` builds and runs the demo. An ARM64 build selects NEON by default. Change `BUILD` when switching compiler or flags, for example `make BUILD=build/debug CFLAGS='-O0 -g' all`.

| Command | Dependencies and scope |
|---|---|
| `make test` | Native tests and a C peer for the AIE stream protocol. No hardware client runs. |
| `make check` | Demo, tests and archived replay. Install the `xz` command for replay. Run from the directory containing `research/`. |
| `make gpu` | A GPU with a usable OpenCL driver and OpenCL C 1.2 compiler. Runs local dispatches. |
| `make sanitize` | A compiler and runtimes supporting AddressSanitizer and UndefinedBehaviorSanitizer. |
| `make bench` | ARM64 NEON. Prints paired monotonic-clock observations; `make -s bench` suppresses build command lines. |
| `make proofs` | Lean 4.23.0 with `Std`. Set `LEAN` to the executable path if needed. |
| `make android` | Android NDK. Set `ANDROID_CC` to `aarch64-linux-android34-clang`. Produces `build/sg-android` and `build/devonn` without deployment. |
| `make dist` | `tar` with gzip support. Produces `build/spacio-ghosto-native.tar.gz`. Extract it into a fresh directory and run `make check` inside `spacio-ghosto-native/`. |

The native kit omits the historical scripts. It contains the exact captures consumed by [the C replay](tests/replay.c). The [verification record](journal/native_turbo.md) specifies what each comparison covers.

## Command reference

```text
build/sg [--backend neon|scalar|opencl|aie-model] [--order low|high] COMMAND

demo
observe FILE ROUND [ROUND [ROUND]]
status FILE
ask FILE BYTE [BYTE ...]
ask FILE all
```

Omitting the command runs `demo`. Paths are local files. Use a private, writable directory and a new `.sgs` filename per source. `observe` creates it on the first successful update. Later observations must use the same order. The saved order controls reads. A session holds at most three rounds, including previous calls.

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

`ask` accepts 1–256 decimal bytes or bytes with a lowercase `0x` prefix, each from 0 through 255. `all` enumerates the 256 byte values. Each output line is `decimal_input result`. A completed `hold` or `conflict` query exits successfully. Exit code 2 indicates an invalid command or input. Other execution failures return 1. Inspect the status or answer text before acting on a successful command.

```sh
build/sg observe build/first.sgs 111111000111 000000000111
build/sg ask build/first.sgs 0xAA
build/sg observe build/first.sgs 000000000111
build/sg ask build/first.sgs 0xAA 0x69
```

The first query prints `170 defer`. After recovery the last two lines are `170 0` and `105 1`. Run the example once per fresh path. The sibling `.lock` file coordinates writers; leave it in place. Keep valuable state outside `build/` because `make clean` deletes that directory.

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

The result is `0 1`. For durable sessions, call `sg_update` with the path and new rounds, then `sg_load` in a later process. Treat the session as read-only between API calls. Use `sg_probe` with a `sg_step[SG_PROBE_TICKS]` buffer and an `sg_stats` object to record the complete 22-tick reader. The returned `sg_answer` describes the question; the function return value describes execution success.

### Failure handling

* `SG_SEALED`: the session already has a terminal result. Preserve it. Use a new path for a different source.
* `SG_CORRUPT`: the saved length, checksum, evidence or reconstructed field failed validation. Restore a known-good copy. `observe` refuses to replace a damaged file.
* `SG_IO`: check the directory, file access and space. A session path must refer to a regular file. Updates require permission to create a sibling temporary file and lock.
* `SG_UNAVAILABLE` or `SG_DEVICE_ERROR`: the requested executor could not run. There is no automatic fallback. A validated saved session can be opened using an explicit alternative backend.
* `SG_COLLISION`, `SG_FROZEN`, `SG_PENDING` or `SG_MISMATCH`: discard the outputs. For custom clocks check the injection times, delayed destinations, protections and final drain. `SG_LIMIT` can also indicate an exhausted frame budget.

`aie-model` is a local CPU calculation. The physical Devonn adapter is accessible only by an explicit library attachment. The original client can wait indefinitely on unconfirmed hardware completion. No physical launch is part of these instructions.
