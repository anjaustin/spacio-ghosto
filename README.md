# Spacio Ghosto!

A cellular computer built from switches and pulses. A pulse travels north or east according to the switch it encounters, then flips that switch. All sites update together. Two arriving pulses merge into one. The switch directions persist between inputs.

Each site is a half adder: the flipped switch is the sum and the way east is the carry. So a site sends half of its pulses each way and keeps the odd one as its bit. The grid is a field of them that splits a flow evenly and drops no remainder, as long as no two pulses meet.

**[CLI and C examples](USAGE.md) · [Execution path](RUNTIME.md) · [Public header](include/sg.h) · [Verification record](journal/native_turbo.md) · [What a switch grid remembers](reports/What%20a%20switch%20grid%20remembers.md)**

The native runtime learns which bit of an eight-bit input a fixed output copies. It can keep answering after a restart and recover from one bad calibration round. The underlying circuit API also runs custom grids, timed pulses and feedback connections.

## What the rule does

Proved in Lean for a grid of any size, unless marked as measured. The proofs are about [the model](journal/native_proof.md#the-models) of the rule; the C runtime is tested against it, not proved.

| | |
|---|---|
| **A pulse can be undone** by the same rule: complement every switch, send the pulse again, complement again | [`pulse_inverse`](experiments/native/ProofGrid.lean) |
| **A column of n sites counts.** A pulse at site i adds 2^i, modulo 2^n | [`column_adds`](experiments/native/ProofGrid.lean) |
| **Order and timing do not matter** until two pulses meet | [`order`, `timing_free`](experiments/native/ProofGrid.lean) |
| **No grid can be fully reset.** The bit of its north-east corner never changes what happens anywhere else | [`no_full_reset`](experiments/native/ProofCorner.lean) |
| **A wire forgets exactly when it closes a loop** that the pulse put in can reach. One wire, one pulse | [`forgets_iff`, `wire_run_least`](experiments/native/ProofGrid.lean) |
| **How much it forgets.** Put the pulse in where the wire delivers: a loop of n steps back to the source, a of them east, leaves C(n, a) / 2^n of all states out of reach. *Measured* on every grid of at most 10 sites | [When a wire forgets](journal/native_forget.md) |
| **Counts answer questions about chance.** Send in N pulses, and each site sees what N walkers turning at random would be expected to show, to within a bound that does not depend on N. *Measured* at up to 384 sites and a million pulses: at most 4 counts out. Pulses that meet spoil it | [Working out odds by counting](journal/native_odds.md) |

The rule is a two-state [rotor-router](https://arxiv.org/abs/0801.3306), and the counter and the freedom of order are known there. Walkers that [move in step](https://arxiv.org/abs/1407.3200), and that [become one where they meet](https://doi.org/10.1007/978-3-319-25258-2_31) (Cooper, Radzik, Rivera and Shiraga, 2015), have been studied on undirected graphs. Here the grid is directed and has open edges, and wires can send a pulse back in.

## What a bare grid remembers

**Counts.** When every arrival is preserved, a bare `W × H` rectangle holds `min(W,H)` independent binary counters using all `W × H` bits. At 6 × 64 each south port advances its own 64-bit counter. To add two fields, keep the odd bit at each site and carry one north and one east for each pair of ones. [Counter sizes, proofs and calculator](journal/native_counters.md)

**Meetings.** Given the starting switches, the settled switches and the number of accepted inputs at each port, one pass locates every internal merger if no site merged twice. One pulse per boundary port over the entire frame suffices to guarantee this. On 100,000 starts of a 6 × 64 grid with all 69 ports driven together, the decoder located all 117,595 mergers. Repeated losses at one site can disappear from the reading. [Recovery rule, counterexample and checks](journal/native_mergers.md)

These results have mathematical arguments and executable checks. The [applications report](reports/What%20a%20switch%20grid%20remembers.md) shows a six-switch test for a one-tick delay, what the final field cannot reveal and which comparisons would establish a practical advantage.

**Event recording and comparison.** With at most one pulse per port, the two switch fields also reveal **which ports fired**, even without the input totals. A 2 × 192 strip records one of 191 arrival times. A 2 × 8 counts how many positions in two 64-bit streams satisfy a chosen Boolean condition. [Try the alignment example](journal/native_possibility_synth.md#try-a-noisy-alignment) · [Proofs](journal/native_possibility_reflect.md) · [Checks and CPU comparison](journal/native_possibility_turbo.md)

**Computing a switch's history.** A prefix XOR gives all 64 switch states in a word of arrival times. The [packed-time experiment](journal/native_temporal.md) handles scheduled feedback and reconstructs every tick. For the alignment circuit, one bit per symbol suffices between successive rows. This specialization returned the flags about 12.5× faster than the batched NEON grid on an Apple M4. Direct XOR and population count were still about 16× faster. Run `make temporal` in the full checkout.

**Jumping to a tick.** [Ask for tick 150 first, then tick 7](reports/Skipping%20ticks%20in%20a%20switch%20grid.md). One count per template and at most four nearby symbols recover all 272 switches, active pulses and pending pulses. The [independent checks](journal/native_redteam.md) narrowed this to three pairs per strip. With a prepared plan on the M4, jumping to a random tick was 26.7× faster than stopping a specialized clock there in the [first run](journal/native_wavefront.md), 13.7× in a repeat and 14–16× in three follow-ups. The clock won for tick zero, for all 200 ticks and when building a plan for a single request. [Runnable C example](USAGE.md#inspect-an-alignment-tick)

**Just the final match.** A table of merger counts beat vectorized direct comparisons with reused templates. When [ordinary Hamming distances got a table too](journal/native_redteam.md#give-both-sides-a-table), they won 47 of 48 prepared-bank rounds. With frequent changes to the templates, direct comparisons usually won.

## What it is good for

Each use below was tried against ordinary methods, with predictions committed before the test. Where the grid led, stronger rivals were added. One use came through, and it is narrow.

| Use | Result |
|---|---|
| **An accurate picture of how things spread through a space that changes with every pulse** | **About twice as quick** as the best arithmetic of the same accuracy, on 64 by 64 cells with a wall moving after each pulse. Behind from 4 pulses to a change, and at 256 by 256. The same with [two ways](journal/native_walls.md) out of a cell and with [four](journal/native_four.md) |
| Working out odds | Exact and repeatable, but plain C gets the expected counts [about 9 times as quickly](journal/native_odds.md) |
| Splitting live traffic | [Weighted round-robin](journal/native_split.md) is as good or better, for any weights |
| A circuit | A counter with the same outputs takes [less area](journal/native_gates.md) and [less energy](journal/native_awake.md), by estimates from synthesis. The grid has the shortest paths |
| Routing in a network whose links drop | [Shortest paths](journal/native_network.md) cost at most a fifth as much, messages counted |
| Patrolling a space that is rearranged | Going to the neighbour [visited longest ago](journal/native_cover.md) is better everywhere |

The tests with walls, and the last two, are simulations of the rule: the library has no walls. Those with four ways use a cell of two bits, a known relative of this one. A site knows whether it has seen an odd or an even number of pulses. It does not know where a pulse is going or when the last one came, and that is where it lost.

## Run it

From a checkout, with a C compiler and Make:

```sh
make
```

The [native demo](src/main.c) uses NEON on ARM64. Other supported hosts use the scalar C reference. `make all` builds `build/sg` and `build/libsg.a` without running them. The program brings its own hashing, formatting, memory and page handling. It asks the operating system only for kernel calls, stack protection and, on request, a GPU driver. On Linux `make standalone` builds one file that links no library at all. [What it stands on](RUNTIME.md#what-it-stands-on) lists the rest.

The build uses `ar` for the static library. `make check` runs without Python and reads the archived replay data directly. `make dist` uses Python 3 and `tar` with gzip support to create `build/spacio-ghosto-native.tar.gz`, a standalone source kit with the C runtime, examples, tests, replay data, Lean sources and license. It stages fresh copies on every run. Only `RUNTIME.md` and `USAGE.md` are edited to label references to the full checkout. The journal retains its original bytes and hashes. The kit lists its external journal references at the end of `USAGE.md`.

The demo cycles a nine-switch machine, tests all 256 queries after each trusted lesson, then runs a separate fault-tolerant session. That session withholds answers through a disagreement, installs the corrected pin and checks all 256 answers.

## Learn, restart and ask

A round contains three raw observations for each of four test bytes, in order `AA CC F0 69`. Supply the twelve bits directly. The first round below points to pin 3. The next points to pin 0. The third settles the disagreement. Use a fresh file for a new source:

```sh
build/sg observe build/example.sgs 111111000111
build/sg observe build/example.sgs 000000000111
build/sg ask build/example.sgs 0 1          # both deferred
build/sg observe build/example.sgs 000000000111
build/sg status build/example.sgs          # ready, pin 0
build/sg ask build/example.sgs 0 1 2 255    # answers 0, 1, 0, 1
```

Each command is a new process. `observe` commits one to three rounds atomically. A command can fail after its change landed, and repeating it would then count the same rounds twice: give the position with `--at`, the rounds the file already holds, and a repeat of one that landed is refused. `ask` reads the installed field without modifying it. A ready or contradictory session is sealed. `--order high` selects `F0 CC AA 69` for every observation in a session. `--backend scalar`, `--backend neon`, `--backend opencl` and `--backend aie-model` select an executor explicitly. Put options before the command.

`record` and `renew` keep a hash-chained log of every observation instead. Each append also saves the expected head, and every read refuses a log whose head does not match it. Reads of the current state look at the current epoch only; `verify` checks every entry. `history` lists the entries, `verify` checks them and `replay` runs them again. Any past state or tick can be [reconstructed from the log](RUNTIME.md#history), and a new epoch continues after a session is sealed. See [the commands](USAGE.md#keep-the-whole-history) and [what was tested](journal/native_turbo.md#history-log).

The recovery guarantee assumes one fixed hidden pin, reliable wiring and at most one bad observation round. An output that inverts a pin is outside it and is learned as another pin: the four test bytes give NOT x3 the answers of x4, and pin 4 then answers 128 of the 256 bytes as NOT x3 would. A constant output ends in conflict. The example uses disposable storage under `build/`. Keep real sessions elsewhere: `make clean` removes the entire directory when it bears the `made-by-make` marker.

## Execution and evidence

| Path | What runs | Evidence |
|---|---|---|
| Default ARM64 | NEON switching, audited learning and a specialized batch reader | [Full traces, fault tests and host timings](journal/native_turbo.md) |
| `--backend scalar` | Independent C execution that pushes copies forward | [Reference implementation](src/cpu.c) |
| `--backend opencl` | A GPU work item runs an entire clock with feedback | [New Apple M4 tests](journal/native_turbo.md) · [Historical PowerVR experiments](journal/ca_physical_synth.md) |
| `--backend aie-model` | CPU evaluation of the measured MediaTek coefficients | [Model and frame placement](src/aie.c) · [Paired Moto evidence](research/ca_routing/paired/manifest.json) |

The live AIE transport requires explicit library attachment. The new Android binaries were cross-compiled; the physical Moto results predate this runtime. See [device limits](RUNTIME.md#executors) before considering a hardware run.

## Original studies

| Question | Implementation | Evidence |
|---|---|---|
| How does the field select an operation? | [Grid and frames](research/ca_routing/fabric.py) · [Timed connections](research/ca_routing/learn.py) | [Routing and memory](reports/Computing%20with%20cellular%20routing.md) |
| How does it learn from observations? | [Eight-pin fixture](research/ca_applications/fixture.py) · [Applications](research/ca_applications/README.md) | [Experiments and limits](journal/ca_applications_synth.md) |
| What work disappears after learning? | [Tick engine and protection checks](research/ca_work/circuit.py) · [Cost experiments](research/ca_work/costs.py) | [Activity study](reports/Learning%20and%20computational%20activity.md) · [Red-team corrections](journal/ca_redteam_synth.md) |
| Can an incorrect conclusion be corrected? | [Recovery](research/ca_work/recovery.py) · [Fault injections](research/ca_redteam/attack.py) | [Counterexamples](journal/ca_redteam_turbo.md) · [Proofs](research/ca_redteam/Audit.lean) |
| Which parts ran on hardware? | [MediaTek AIE reference](research/aie_file_input/README.md) · [Cellular AIE and PowerVR replays](research/ca_routing/README.md) | [Hardware record](journal/ca_physical_synth.md) |

Matching final states alone cannot establish that a record stayed frozen. Logical visits, elapsed time and energy are separate measurements; the archived timings do not establish energy savings.

## Verification

```sh
make test       # exports, imports, refused arguments, own library functions, exhaustive native tests, wrong results,
                # every failing system call and internal call, history log, power cuts, every command
make replay     # Moto CPU preflights, PowerVR traces and paired AIE tensors
make check      # test, then demo and replay
make sanitize   # repeat check with address and undefined-behavior sanitizers
make header-check # build a C++ program against the header and library
make gpu        # explicit local OpenCL GPU tests, requires an available GPU
make bench      # paired ARM64 timing observations
make temporal   # full checkout: packed histories and feedback
make wavefront  # full checkout: individual ticks, full alignment traces and match flags
make wavefront-bench # compare the three outputs and the cost of changing templates
make redteam    # independent clocks, loss corrections and counter widths, with Python 3
make redteam-bench # ARM64: Hamming tables, setup costs and repeated tick requests
make evidence   # the net tool against its witness, and the checks of the published research, with Python 3
make arithmetic # independent AIE matrix reference, with Python 3 and NumPy
make proofs     # run the original Lean sources and those of the native experiments directly, with Lean 4.23.0
make proofs-check # every declaration's axioms, the theorem inventory and changed proofs that must fail, with Lean 4.23.0 and Python 3
make dist       # independent native source archive under build/
make standalone # Linux only: build/sg-standalone, one static file without a C library
make standalone-check # Linux only: build it, then run the history and command tests with it
```

Use `make proofs LEAN=/path/to/lean` if Lean is outside `PATH`. Lean warnings fail this target. In the full checkout, `make proofs-check` compares the theorems Lean associates with source locations against the [named inventory](tests/theorems.txt). It rejects new axioms and checks every project declaration, including generated ones, for dependencies outside `propext`, `Quot.sound` and `Classical.choice`. It also runs [positive and negative controls](tests/proof_axioms.py) and the four historical mutation suites. Differential and exhaustive tests check the C implementation.

No Make target submits a job to a phone. `make android ANDROID_CC=/path/to/aarch64-linux-android34-clang` cross-compiles the executable and the original one-frame client.

The [activity](research/ca_work/README.md) and [red-team](research/ca_redteam/README.md) verifiers check exact source and capture digests. Keep new experiments and build outputs outside the pinned research directories. The red-team check also covers the original activity report and its five journal entries.

**Separate mathematics experiment.** [How much data would reveal a misplaced zeta zero?](experiments/xi/README.md) Our tests use [three signs](journal/xi_signs.md), [primes at square indices](journal/xi_signs.md#keeping-only-the-square-indexed-primes) or [one integer per round](journal/xi_integers.md). [Four neighboring readings](journal/xi_locate.md) give a numerical cutoff of 23. A [product of least common multiples](journal/xi_lcm.md) connects that cutoff to a bit budget. We [bounded the accumulated bit errors](journal/xi_budget.md) on a finite range and derived a [short table of signed prime sums](journal/xi_bands.md). We also [checked an existing formal proof locally](journal/xi_proof.md). The experiment is separate from the switch runtime. We have no independent proof of RH.

## Origin and license

Extracted from [Moltar `090bebb`](https://github.com/anjaustin/moltar/tree/090bebbf3a407e14bad2e50ebe7cebebf98599da), by Tripp Josserand-Austin and the Moltar contributors, under the [Moltar Research License](LICENSE). Commercial use requires written permission. The [original hardware work](https://github.com/anjaustin/moltar/commit/1aec399ea7ac83e155ff7a976fb57caf0716939b) and later activity studies remain available in Moltar.

Commit `c1a10c8` preserves the 167 imported files under `research/`. Since then, two routing scripts and three files documenting and checking the [evidence manifest](research/ca_redteam/README.md#offline-reproduction) have changed. The captured data and Lean sources are unchanged. The standalone runtime lives in `include/` and `src/`, its tests in `tests/`, and native experiments in `experiments/native/`. The [driver note](research_notes/MediaTek%20AIE%20on%20Moto%20G%20Power/motorola_driver.md) names the original firmware inputs without linking to private files. Firmware, vendor binaries and Android Platform-Tools are excluded.
