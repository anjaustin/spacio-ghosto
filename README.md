# Spacio Ghosto!

A cellular computer built from switches and pulses. A pulse travels north or east according to the switch it encounters, then flips that switch. All sites update together. Two arriving pulses merge into one. The switch directions persist between inputs.

**[Native execution path](RUNTIME.md) · [C API](include/sg.h) · [Verification record](journal/native_turbo.md)**

## Run it

From this directory, with a C11 compiler and Make:

```sh
make
```

The [native demo](src/main.c) uses NEON on ARM64. Other hosts use the scalar C reference. `make all` builds `build/sg` and `build/libsg.a` without running them. The compiler, executable, tests, benchmark and capture readers have no Python dependency.

The demo cycles a nine-switch machine, tests all 256 queries after each trusted lesson, then runs a separate fault-tolerant session. That session withholds answers through a disagreement, installs the corrected pin and checks all 256 answers.

## Learn, restart and ask

The task is to identify which one of eight input pins an output copies. A round contains three raw observations for each of four test bytes, in order `AA CC F0 69`. Supply the twelve bits directly. Use a fresh file for a new source:

```sh
build/sg observe build/example.sgs 111111000111
build/sg observe build/example.sgs 000000000111
build/sg ask build/example.sgs 0 1          # both deferred
build/sg observe build/example.sgs 000000000111
build/sg status build/example.sgs          # ready, pin 0
build/sg ask build/example.sgs 0 1 2 255    # answers 0, 1, 0, 1
```

Each command is a new process. `observe` commits one to three rounds atomically. `ask` reads the installed field without modifying it. A ready or contradictory session is sealed. `--order high` selects `F0 CC AA 69` for every observation in a session. `--backend scalar`, `--backend neon`, `--backend opencl` and `--backend aie-model` select an executor explicitly. Put options before the command.

## Original studies

| Question | Implementation | Evidence |
|---|---|---|
| How does the field select an operation? | [Grid and frames](research/ca_routing/fabric.py) · [Timed connections](research/ca_routing/learn.py) | [Routing and memory](reports/Computing%20with%20cellular%20routing.md) |
| How does it learn from observations? | [Eight-pin fixture](research/ca_applications/fixture.py) · [Applications](research/ca_applications/README.md) | [Experiments and limits](journal/ca_applications_synth.md) |
| What work disappears after learning? | [Tick engine and protection checks](research/ca_work/circuit.py) · [Cost experiments](research/ca_work/costs.py) | [Activity study](reports/Learning%20and%20computational%20activity.md) · [Red-team corrections](journal/ca_redteam_synth.md) |
| Can an incorrect conclusion be corrected? | [Recovery](research/ca_work/recovery.py) · [Fault injections](research/ca_redteam/attack.py) | [Counterexamples](journal/ca_redteam_turbo.md) · [Proofs](research/ca_redteam/Audit.lean) |
| Which parts ran on hardware? | [MediaTek AIE reference](research/aie_file_input/README.md) · [Cellular AIE and PowerVR replays](research/ca_routing/README.md) | [Hardware record](journal/ca_physical_synth.md) |

The recovery guarantee assumes one fixed hidden pin, reliable wiring and at most one bad observation round. Matching final states alone cannot establish that a record stayed frozen. Logical visits, elapsed time and energy are separate measurements; the archived timings do not establish energy savings.

## Verification

```sh
make test       # exhaustive native tests, process restarts and AIE model
make replay     # Moto CPU preflights, PowerVR traces and paired AIE tensors; needs xz
make check      # demo, test and replay
make sanitize   # repeat check with address and undefined-behavior sanitizers
make gpu        # explicit local OpenCL GPU tests, requires an available GPU
make bench      # paired ARM64 timing observations
make proofs     # run the original Lean sources directly, with Lean 4.23.0
make dist       # independent native source archive under build/
```

Use `make proofs LEAN=/path/to/lean` if Lean is outside `PATH`. These are proofs about the published models. The C implementation is checked by differential and exhaustive tests. The native targets do not run the historical proof-mutation harnesses. No Make target submits a job to a phone. `make android ANDROID_CC=/path/to/aarch64-linux-android34-clang` cross-compiles the executable and the original one-frame client.

The [activity](research/ca_work/README.md) and [red-team](research/ca_redteam/README.md) verifiers check exact source and capture digests. Keep new experiments and build outputs outside the pinned research directories. The red-team check also covers the original activity report and its five journal entries.

## Origin and license

Extracted from [Moltar `090bebb`](https://github.com/anjaustin/moltar/tree/090bebbf3a407e14bad2e50ebe7cebebf98599da), by Tripp Josserand-Austin and the Moltar contributors, under the [Moltar Research License](LICENSE). The imported research code, proofs and recorded results retain their original paths and bytes. The standalone runtime lives in `include/` and `src/`, with native experiments in `tests/`. The [driver note](research_notes/MediaTek%20AIE%20on%20Moto%20G%20Power/motorola_driver.md) names the original firmware inputs without linking to private files. Firmware, vendor binaries and Android Platform-Tools are excluded.
