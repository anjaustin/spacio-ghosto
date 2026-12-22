# The cell file: a behaviour and its proof, in bytes

**Predictions and decision rules, written 22 December 2026 before any run.** Results follow in a later section; this section is not edited after the run.

## Where this starts

Two claims were made in conversation and neither is measured. The first: that this architecture compresses compute. The second: that a cell can be shared between systems as a behaviour together with its proof, because a program is a short list, a run is deterministic, and [many runs in one pass](native_lanes.md) make it cheap for a receiver to check a cell on every case it declares.

## Question

How many bytes does a cell take when written to a file? How long does a second process need to check it on every declared case? Which changes to the file does that check refuse?

## Design

**The file.** Binary, little-endian. A structure section: ticks, grids, fixed pulses, conditional pulses (each present when one input bit has one value), links, records, protected ranges, taps and one or more starting states. Then a 32-byte SHA-256 of the outcomes: for every start and every value of the input bits, in order, the status, the tap bits and the final switches. Then a 32-byte SHA-256 of everything before it. The file holds no table of outcomes.

**The check.** A verifier reads the file, checks the file digest, builds the program through the public builders, runs every start with every input value through `sg_execute_lanes`, requires every run to succeed, hashes the outcomes and compares. It accepts or refuses.

**Cells.** Every gate line of `experiments/basis/out-basis-gates.txt` and `out-basis-gates-6-5.txt` (2 input bits, 1 start, 4 cases each). The four-key lesson and the four-key query of [scaling](scaling.md) (2 input bits, 16 starts, 64 cases each). The eight-key query of [nesting](nesting.md) (3 input bits, 256 starts, 2,048 cases).

**Intent.** The maker also checks each cell against what it is for, apart from the file: a gate's tap equals its function and its switches return; a lesson ends in the state the model gives; a query's taps give the stored bit and its switches return.

**Conventional reference.** For each kind of cell, a C function that computes the same thing from the same inputs (two bits for a gate; a state word and a key for a lesson or a query), compiled with `-O2` for arm64. Its size is the bytes of machine code of that function. The packed outcome table is the other reference: cases × (taps + sites) bits.

**Measurements.**

1. Bytes per file, split into structure and digests, beside the machine code bytes and the packed table bytes.
2. Verification time inside the process (median of many repetitions, on NEON and on scalar) and for a whole second process (wall time from start to exit, median).
3. Tampering, for every single bit of every file, at three levels. Level 1: the bit is flipped and nothing else. Level 2: the bit is flipped in the structure and the file digest is recomputed. Level 3: both digests are recomputed, as a forger who runs the cell would.

## Predictions

1. **Bytes.** Every gate file is at most 200 bytes, and every file is under 1,024 bytes. *Weak.*
2. **Against machine code.** Every cell file is at least 5 times larger than the machine code of its reference function. So measured in bytes this is not compression of compute. *Firm.*
3. **Against the table.** Only the eight-key query's file is smaller than its packed outcome table. *Weak.*
4. **Time in process.** Under 50 microseconds for every gate and under 200 microseconds for the eight-key query, on NEON. *Weak.*
5. **Time as a process.** A median under 10 milliseconds for every file. *Weak.*
6. **Level 1.** Every flipped bit of every file is refused. *Firm.*
7. **Level 2.** At least 95% are refused. The accepted ones leave every outcome unchanged; most of them are in the tick count or in parts that no declared case uses. *Weak.*
8. **Level 3.** Between 20% and 80% are accepted. So a file that checks is self-consistent, and that alone does not show it is the cell the receiver wanted. *Weak.*

## Decision rules

* "A behaviour and its proof" stands, in the sense tested, if prediction 6 holds without exception, every file accepted at level 2 has the same outcomes as the original, and in-process verification of every file takes under one millisecond.
* It is limited by whatever level 3 shows: the fraction accepted there is the fraction of single-bit forgeries that only an outside reference (an expected table, or a digest obtained from a trusted place) can refuse.
* "Compression of compute" fails in the sense tested if prediction 2 holds.

---

SHA-256 of everything above this line, taken before the first run: `6ce2ed6058fffbfb28ce9c22b3402463ed929ea99dafc809c8d784d9057b07c3`.

# Results

22 December 2026. Apple M4, macOS 26.7.3, Apple Clang 21.0.0. [The tool](../experiments/cellfile/cell.c) is built with `cc -std=c11 -O2 -Iinclude -Isrc experiments/cellfile/cell.c build/parts.a -ldl -lpthread`, and [the script](../experiments/cellfile/measure.py) runs every measurement. Outputs are beside them. The first run is the one reported.

## The cells

Nineteen files, 4,384 bytes in all: sixteen gates from the two lists (some functions appear in both), the four-key lesson, the four-key query and the eight-key query. Every declared case matched its intent when the files were made: 64 of 64 gate cases, 64 of 64 lesson cases, 64 of 64 four-key query cases and 2,048 of 2,048 eight-key query cases.

## Bytes

| Cell | Sites | Links | Cases | File | Structure | Reference machine code | Packed table |
|---|---:|---:|---:|---:|---:|---:|---:|
| 0 | 1 | 0 | 4 | 87 | 23 | 8 | 1 |
| 1 | 1 | 0 | 4 | 95 | 31 | 8 | 1 |
| a | 1 | 0 | 4 | 99 | 35 | 4 | 1 |
| b | 1 | 0 | 4 | 99 | 35 | 8 | 1 |
| NOT a, NOT b (one link) | 2 | 1 | 4 | 109 | 45 | 12 | 1.5 |
| NOT a, NOT b (no link) | 2 | 0 | 4 | 117 | 53 | 12 | 1.5 |
| AND, OR | 2 | 0 | 4 | 123 | 59 | 8 | 1.5 |
| a AND NOT b, b AND NOT a | 2 | 0 | 4 | 123 | 59 | 12 | 1.5 |
| Four-key lesson | 18 | 28 | 64 | 420 | 356 | 28 | 144 |
| Four-key query | 18 | 24 | 64 | 396 | 332 | 16 | 160 |
| Eight-key query | 36 | 48 | 2,048 | 1,864 | 1,800 | 16 | 10,240 |

All sizes are bytes. Every file carries 64 bytes of digests. The reference functions gave the truth tables of the gates lists and matched the memory model on 2,048 of 2,048 cases. In the eight-key query, 1,280 of the 1,800 structure bytes are the 256 starting states.

## Time

In-process verification, the median of nine repetitions: read, both digests, build, every case, compare.

| | NEON | Scalar |
|---|---:|---:|
| Gates, 4 cases | 5.2 to 7.0 µs | 10.8 to 14.2 µs |
| Four-key lesson, 64 cases | 7.0 µs | 34.7 µs |
| Four-key query, 64 cases | 6.8 µs | 34.5 µs |
| Eight-key query, 2,048 cases | 47.7 µs | 1,002.8 µs |

Building the program takes 4.0 to 5.5 µs of each verification and is most of the time for the small cells. Running the eight-key query's 2,048 cases and hashing their outcomes takes 39.3 µs on NEON, 19 ns a case.

As a separate process started from Python, 301 runs each: medians of 1,901 to 2,059 µs across the nineteen files, against 1,567 µs for `/usr/bin/true` started the same way.

## Tampering

**Level 1, a flipped bit.** All 35,072 bits of the nineteen files: 35,072 refused, every one at the file digest.

**Level 2, a flipped bit in the structure with the file digest restored.** 25,344 bits: 24,951 refused and 393 accepted.

| Refused at | |
|---|---:|
| Reading the structure | 4,489 |
| Building the program | 8,898 |
| A run that fails | 336 |
| The outcome digest | 11,228 |

Of the 393 accepted, 178 are in the tick count, 103 in links, 75 in fixed pulses, 17 in conditional pulses, 14 in taps and 6 in grid sizes. None is in a starting state. [A separate check](../experiments/cellfile/ticks_check.py) confirmed that all 178 header flips are in the tick count: a cell does the same on every case with a different number of ticks, from 4 to 536.

**Level 3, both digests restored.** 25,344 bits: 11,621 accepted. Of those, 11,228 do something different from the original on at least one case and 393 do the same. 9,778 of the accepted are bits of starting states, 1,144 are in links.

## Witnesses

* The tool accepts all nineteen files on NEON and on scalar, and as x86_64 under Rosetta.
* [A second verifier](../experiments/cellfile/verify.py) shares no code with the tool: its own reader, `hashlib` for both digests and `learn.simulate` for every case. It accepted 19 of 19 files over 2,240 cases, so both digests of every file were reproduced by a different implementation of the rule. Both verifiers refused a file with one byte changed.

## Predictions against results

1. **Bytes: half held.** Every gate file is at most 123 bytes. The eight-key query is 1,864 bytes, over the 1,024 predicted, because it lists 256 starting states.
2. **Against machine code: held.** The smallest ratio is 10.9 (the constant 0: 87 bytes against 8) and the largest 116.5 (the eight-key query). Counting the structure alone, the ratios run from 2.9 (the constant 0: 23 bytes against 8) to 112.5 (the eight-key query).
3. **Against the table: held.** Only the eight-key query's file is smaller than its packed table, 1,864 bytes against 10,240.
4. **Time in process: held.** At most 7.0 µs for a gate and 47.7 µs for the eight-key query on NEON.
5. **Time as a process: held.** Medians of at most 2,059 µs, of which 1,567 is starting any process.
6. **Level 1: held.** No flipped bit was accepted.
7. **Level 2: held over all files, 98.4% refused; not for each file.** Four gate files are under 95%: the two constant-0 cells at 90.8% and the two constant-1 cells at 94.4%. The accepted flips left every outcome unchanged, as they must. The claim that most are in the tick count or unused parts is half supported: 178 of 393 are in the tick count, and the rest were not classified.
8. **Level 3: held over all files, 45.9% accepted; not for each file.** It ranges from 5.9% for the OR gate to 68.9% for the eight-key query, and every gate is under 20%.

## Reading

By the decision rules:

* **"A behaviour and its proof" stands, in the sense tested.** No flipped bit passes. Every accepted file at level 2 does what the original does. Verification on NEON takes under 50 µs for every file. On scalar the eight-key query takes 1,002.8 µs, which is over the one millisecond of the rule; the rule did not name a backend.
* **Its limit is measured.** A forger who can run the cell and restore both digests gets 45.9% of single-bit changes accepted, and 96.6% of those accepted change what the cell does. The file proves that the structure and the stated behaviour agree. It does not prove that this is the cell the receiver wanted. That needs something from outside the file: the outcome digest from a trusted place, or the receiver's own table.
* **"Compression of compute" fails, in the sense tested.** A cell file is 11 to 116 times the machine code of a C function that computes the same thing.

What the numbers do support is narrower. The 32-byte outcome digest stands for the whole behaviour on every declared case, and for the eight-key query that replaces a 10,240-byte table. The check is fast enough that a receiver can run every case before accepting: 19 ns a case.

## Limits

* The format is one encoding. Its sizes depend on choices such as two bytes per tick and site and listing every starting state. A generator for the starting states would remove 1,280 bytes from the eight-key query. That was not built.
* The reference functions take the state as a word. They do not include whatever would hold that word, check it or log it, so the comparison is of the function alone.
* Tampering was single bits. Larger changes were not swept, apart from one changed byte.
* The Python verifier does not model records or protected ranges. None of these cells has any.
* Nothing was sent between machines. Both verifiers ran on this one.
