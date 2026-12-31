# Diagnosing events from Spacio Ghosto’s existing switch state

30 December 2026 · Local checkout `2f5d90d` (`2f5d90d8e26a107cd5ea0dbe130560d44f220cf5e3d5c4534a5197615ff0ccd9`, 28 December). All repository links are relative to this note; line numbers are at that revision. The implementation credits Tripp Josserand-Austin and the Moltar contributors, [Moltar `090bebb`](https://github.com/anjaustin/moltar/tree/090bebbf3a407e14bad2e50ebe7cebebf98599da). See [RUNTIME.md:200–202](../../RUNTIME.md#L200-L202) and [LICENSE:81–88](../../LICENSE#L81-L88).

## 1. Which histories can a settled grid distinguish? Can it recognize invalid frames?

### Takeaway

For a fixed known start and accepted per-port totals, the complete settled field distinguishes exactly the **maps of merger sites** if each site merged at most once. Enforcing at most one launch per boundary site across the frame also lets the observer infer the input mask. Neither reading certifies its own premises. [Merger proof](../../journal/native_mergers.md#L54-L97) · [Input-mask proof](../../journal/native_possibility_reflect.md#L11-L23) · [Counterexample](../../experiments/native/out-mergers.txt#L1-L5)

### Cited Findings

- **Model.** One fixed, bare, open rectangle, site `s=x+Wy` from the southwest; no wires, feedback, switch edits or pulses in flight at either snapshot. Any known initial bit pattern works. A visit routes north on 0, east on 1, then flips the switch. The next tick handles the destination. East and north exits discard the pulse. Two internal neighbors sending to one destination on the same tick are ORed into **one** visit, losing one pulse there. This is specified behavior. Declaring a merger a fault needs an application rule. [journal/native_mergers.md:11–22](../../journal/native_mergers.md#L11-L22) · [src/cpu.c:9–38](../../src/cpu.c#L9-L38) · [reports/What a switch grid remembers.md:110–116](../../reports/What%20a%20switch%20grid%20remembers.md#L110-L116)
- **Admissible observations.** Use a consistent start, a drained end, geometry and counts of **accepted** external drives by destination on the south row or west column, counting the southwest corner once. A grand total generally fails. A duplicate site/tick reservation returns `SG_COLLISION` at build time; an injection over pending traffic returns `SG_COLLISION` at execution. Check both. Discard all failed runs, including `SG_PENDING` for incomplete drain. Extra drives in a successful lane count too. [src/program.c:76–105,131–138](../../src/program.c#L76-L138) · [src/cpu.c:19–28,69–84](../../src/cpu.c#L19-L84) · [RUNTIME.md:105–111](../../RUNTIME.md#L105-L111)
- **Hand proof.** Sweep south to north, west to east. With old/new bits `b,b'`, compute `A=I+E_west+N_south`, `m=(A mod 2) XOR b XOR b'`, `V=A−m`, `E=floor((V+b)/2)`, `N=V−E`. A flip gives visit parity. When each actual loss count is 0 or 1 this identifies it, so the two successor counts are exact by induction. The sweep gives all visits and exit totals too, in `O(WH)` work and `O(W)` scratch counts with sufficient precision. Conversely, given true losses, the same forward equations force the end. For fixed start and input vector, legal schedules within the bound have the same end **iff** their merger maps agree. [journal/native_mergers.md:54–87,131–137](../../journal/native_mergers.md#L54-L87) · [Equivalence](../../journal/native_mergers.md#L131-L137)
- **Two distinct sufficient rules.** With counts supplied, one drive per noncorner port and even **two** at the southwest corner on separate ticks suffice: each site receives at most two arrivals and sends at most one to either successor. This is a frame-wide restriction. With at most **one at every port** including the corner, one can drop the input log altogether: on the two input edges internal mergers are impossible, so `changed XOR parity(internal arrivals)` gives the drive bit; inside, the same expression gives the loss. The two input edges alone recover which ports fired. For a fixed start and this binary rule, complete end fields distinguish exactly the pairs `(fired mask, merger map)`. [journal/native_mergers.md:89–97](../../journal/native_mergers.md#L89-L97) · [journal/native_possibility_reflect.md:11–23](../../journal/native_possibility_reflect.md#L11-L23) · [experiments/native/possibility.c:53–74](../../experiments/native/possibility.c#L53-L74)
- **Aliases even with perfect readings.** On 2×2 start word 4, let A drive site 1 (mask 2), B site 2 (mask 4), and both be 6. `[6]` ends at 10 with a merger at site 3. `[2,4]` and `[4,2]` both end at 2 with none: order is gone. End words 10 and 2 differ only in bit 3. Hiding that bit erases this distinction; a one-bit read error can convert one legal observation into the other. On a blank 2×2, corner twice versus both neighboring ports once leaves 14 in both cases, so binary input inference cannot be extended to the two-corner-drive rule. [2×2 controls](../../experiments/native/mergers.c#L87-L115) · [Recorded words](../../experiments/native/out-mergers.txt#L1-L5) · [Input ambiguity](../../experiments/native/possibility.c#L168-L176)
- **Repeated mergers can defeat even “did any occur?”** Same start 4, A and B three times each: `[6,6,6,0]` loses two at site 3 (ticks 1 and 3), `[2,6,6,4]` loses none. Both are legal, drain to 2 and decode empty. Even knowing the totals cannot tell whether the actual one-loss bound held. An independent exit count distinguishes these two (4 vs 6). In general the reading identifies the **reduced** map: replace pairs of losses by one each north and east, recursively, and drop carries outside. Equal reduced maps are necessary and sufficient for equal ends at fixed start and totals. Local parity alone misses propagated carries. [journal/native_mergers.md:99–129](../../journal/native_mergers.md#L99-L129) · [Raw controls](../../experiments/native/out-mergers.txt#L4-L5) · [Carry tests](../../journal/native_redteam.md#L71-L82)
- **Timing is conditional.** `t−x−y` is invariant along a route; equal labels are necessary for meeting. On a prepared 2×3 start 16, one launch each at sites 1 and 4 produces word 42 precisely when the latter is one tick later, otherwise 10. I reran the report’s Python check over 36 launch pairs. Presence, preparation and path isolation matter. A larger prepared strip can encode 191 possible launch times with a known strobe; advancing an event early can also change a later channel. [Six-switch example and command](../../reports/What%20a%20switch%20grid%20remembers.md#L26-L71) · [Strip construction](../../journal/native_possibility_reflect.md#L25-L66) · [Recorded controls](../../experiments/native/out-possibility.txt#L5-L9)

### Inferences

- A requested fact is recoverable exactly when it is constant across all admissible histories with the same available observations. Apply this test again after hiding switches or dropping the initial field. For example, changing the 2×2 start from 4 to 12 flips only the terminal bit; staggered launches then also end at 10. One cannot assume an unknown start can be erased by ordinary drive sequences: Lean’s `no_full_reset` preserves the distinction between two such starts when the injector sees only earlier activity. [2×2 example](../../journal/native_mergers.md#L24-L52) · [Model](../../journal/native_proof.md#L29-L47) · [ProofCorner.lean:208–212](../../experiments/native/ProofCorner.lean#L208-L212)
- Enforce an admissible schedule independently, observe actual acceptance and drain, and preserve a separate invalid/overflow indication. Negative inferred visits or an impossible interior loss can reject some inconsistent inputs; the experiments use assertions. Conservation using exits *calculated by the same sweep* offers no independent check. The alias above defeats any universal validity check based on these observations alone. [recover](../../experiments/native/mergers.c#L17-L39) · [decode](../../experiments/native/possibility.c#L59-L74) · [Limits](../../journal/native_mergers.md#L85-L97)

### Gaps

- No general guarantee here for hidden edits, clock skew, arbitrary feedback, missed inputs, wrong initialization or corrupted readout. A proposed host machine needs its own event definition, admissibility proof and controls for faults that can mimic a legal end. [Scope](../../journal/native_mergers.md#L11-L22) · [Audit limits](../../journal/native_redteam.md#L49-L56)

## 2. What is available, how strong is the evidence, and how does sparse tick inspection differ?

### Takeaway

The public C runtime supplies observations and status. Both merger decoders and the specialized tick calculation are checkout experiments. A tick jump computes an expected state from original inputs; it cannot establish what faulty hardware actually did. [include/sg.h:8–110](../../include/sg.h#L8-L110) · [RUNTIME.md:75–111](../../RUNTIME.md#L75-L111)

### Cited Findings

- **Public boundary.** `make exports` verified 34 functions in `libsg.a`, matching `sg.h` v0.2.0. Native widths 1, 2, 3, 6; at most 384 sites, 640 ticks and 2,048 wires. `sg_execute` requires space for every `sg_step` (`active`, post-flip `bits`, `pending`); take `trace[ticks-1].bits` only after `SG_OK`. `sg_execute_lanes` accepts up to 128 runs, optional taps and final fields; check both call result and each `status`. Failed lanes return zero fields, so zero by itself is ambiguous. NEON works across lanes; scalar internally runs `sg_execute` per lane. Preserve the start if writing final over initial. [Makefile:95–100](../../Makefile#L95-L100) · [Header](../../include/sg.h#L20-L95) · [Builders](../../src/program.c#L63-L105) · [Scalar lanes](../../src/lanes.c#L16-L35) · [NEON and call checks](../../src/lanes.c#L201-L268)
- `sg_count` computes a loss-free batch from counts, ignoring the program’s timed drives and links; it cannot observe actual meetings. `sg_record` protects a write-once site. `sg_log_replay` reexecutes the learning session’s recorded inputs. Neither is a general merger logger. `recover` and `decode` are `static` in separate C experiments. The distribution kit excludes these experiment sources. [Header](../../include/sg.h#L97-L110) · [src/count.c:9–59](../../src/count.c#L9-L59) · [RUNTIME.md:31–37,155–168](../../RUNTIME.md#L155-L168) · [mergers.c:17–39](../../experiments/native/mergers.c#L17-L39) · [possibility.c:53–74](../../experiments/native/possibility.c#L53-L74) · [Makefile:230–240](../../Makefile#L230-L240)
- **Evidence levels.** Lean `timing_free` assumes separate arrivals and rest. The merger and binary-input inductions are mathematical hand proofs; the C programs have differential tests. I reproduced both scalar and NEON transcripts byte for byte. The two-pulse census uses a separate tick simulator, all 24 supported shapes with ≤12 sites, all starts, ordered ports and delays through `W+H` excluding duplicate simultaneous drives: 18,480,820 cases, 130,812 refused, 18,306,620 clean, 43,388 mergers. It compares each location and visit count. The binary decoder’s 2×2, 2×3, 3×3 census gives 405,824 accepted, 135,872 refused and 90,848 mergers, checking input, loss, visit and both departure arrays. Exploratory runs; two backends use the same cases. [Lean statement](../../experiments/native/ProofGrid.lean#L933-L944) · [Scope](../../journal/native_mergers.md#L139-L163) · [Raw results](../../experiments/native/out-mergers.txt#L1-L16) · [Binary judge](../../experiments/native/possibility.c#L76-L114) · [Census](../../journal/native_possibility_turbo.md#L25-L40) · [Raw results](../../experiments/native/out-possibility.txt#L1-L22)
- **Invalidity checks.** On the scalar public API I confirmed: blank 2×2, drive `(tick,site)=(0,0)` twice → second builder call `SG_COLLISION`; a one-tick execution of the single drive → `SG_PENDING`; in four ticks add `(1,2)` → execution `SG_COLLISION`, but `(2,2)` instead → `SG_OK`, end 9. The common internal audit checks flips, freezes, record reuse and final drain. The adversarial tests passed it with a wrong intermediate pending bit and with another query’s consistent trace having an identical last step. Independent comparison caught both. [src/program.c:190–240](../../src/program.c#L190-L240) · [src/cpu.c:19–36](../../src/cpu.c#L19-L36) · [redteam.c:290–319](../../experiments/native/redteam.c#L290-L319) · [out-redteam.txt:5–6](../../experiments/native/out-redteam.txt#L5-L6)
- **Sparse tick requests.** `wf_step(plan,query,tick,out)` reconstructs all three planes at any tick 0–199 of **17 specific 2×8 strips**, with 64-bit query, compiled templates, common bias, three-slot encoding and fixed copy delays. Earlier disagreements count; up to three recent pairs per strip suffice, while the delayed bank can require four positions for a shared contiguous window. The implementation uses four. No earlier-tick audit. `wf_flags` only yields the final mask. I reproduced the checks: 204,800 out-of-order snapshots vs scalar, 8,217,600 structured full steps vs an independent clock. The single-strip induction exhausts model transitions; compiled-code checks sample inputs. [Report](../../reports/Skipping%20ticks%20in%20a%20switch%20grid.md#L7-L35) · [wavefront.h:4–61](../../experiments/native/wavefront.h#L4-L61) · [wavefront.c:191–265](../../experiments/native/wavefront.c#L191-L265) · [Induction](../../journal/native_redteam.md#L9-L47) · [Checks](../../experiments/native/out-wavefront.txt#L1-L10) · [Independent checks](../../experiments/native/out-redteam.txt#L3-L6)
- **Existing timings, recomputed from archived rounds.** On one Apple M4 thread, prepared random tick: stopping-clock median divided by jump median **15.901, 14.067, 15.073** in three runs, 48/48 jump wins. Tick zero or full rebuild for one random request: 0/48. At 16 requests per query jumps won 46/48; at 64, 17/48 against saving then reading the run. For prepared final flags a conventional Hamming table won 47/48. These are CPU throughput comparisons on the alignment circuit, with no unrequested-tick audit. I reran the reduction, not the timers. [Methods/results](../../journal/native_redteam.md#L84-L168) · [Log A](../../experiments/native/out-redteam-bench.txt) · [B](../../experiments/native/out-redteam-bench-1.txt) · [C](../../experiments/native/out-redteam-bench-2.txt) · [Reducer](../../experiments/native/redteam.py#L177-L194)
- **General cut is weaker.** For a bare grid, settle old labels `t−x−y < c`, then replay later launches shifted by `−c`. All three planes agree from original tick `c+W+H−2`. One launch per old label suffices to use `sg_count`; otherwise old losses need accounting and may require simulation. Of 1,792 tested cuts, omitting losses gave 1,291 wrong fields. [Derivation](../../journal/native_wavefront.md#L21-L41) · [Controls](../../experiments/native/out-redteam.txt#L8-L10)

#### Reproducing the archive checks

From the checkout root on ARM64, with assertions enabled (here Apple Clang 21.0.0, Python 3.9.6). This extracts the independent Python block in §3 from this note, builds in a fresh temporary archive, compares the four transcripts and recomputes archived timing summaries. On other CPUs run just `scalar` for the two C experiments and compare with the first half of each transcript; the wavefront host description can also change. [Original commands](../../journal/native_redteam.md#L179-L218) · [Make targets](../../Makefile#L180-L199)

```sh
set -eu
d=$(mktemp -d "${TMPDIR%/}/opencode/sg-check.XXXXXXXX")
git archive 2f5d90d | tar -xf - -C "$d"
f='research_notes/Diagnosing events from switch state/local_evidence.md'
awk '/^```python$/{p=1;next} p && /^```$/{exit} p' "$f" > "$d/check_maps.py"
(
  cd "$d"
  export TMPDIR="$PWD" CLANG_MODULE_CACHE_PATH="$PWD/modules"
  make -j4 exports wavefront redteam
  for t in mergers possibility; do
    cc -std=c11 -O2 -Wall -Wextra -Werror -Iinclude "experiments/native/$t.c" \
      build/libsg.a -ldl -lpthread -o "build/$t"
    "build/$t" scalar > "build/$t.txt"
    "build/$t" neon >> "build/$t.txt"
    cmp "build/$t.txt" "experiments/native/out-$t.txt"
  done
  build/wavefront check > build/wavefront.txt
  build/redteam > build/redteam.txt
  python3 -B -S experiments/native/redteam.py >> build/redteam.txt
  cmp build/wavefront.txt experiments/native/out-wavefront.txt
  cmp build/redteam.txt experiments/native/out-redteam.txt
  python3 -B -S experiments/native/redteam.py timings \
    experiments/native/out-redteam-bench.txt experiments/native/out-redteam-bench-1.txt \
    experiments/native/out-redteam-bench-2.txt
  python3 -B -S check_maps.py
)
```

### Inferences

- An application using only a successful lane’s start and end could add an offline decoder today. Preserving every tick, protecting earlier accesses, recognizing invalid traffic and detecting departures from the intended physical schedule are separate requirements. A computed tick provides a useful reference for comparison with an independent observation. [RUNTIME.md:75–111](../../RUNTIME.md#L75-L111) · [Audit controls](../../journal/native_redteam.md#L49-L56)

### Gaps

- I did not rerun Lean or synthesize hardware. The published Lean checks concern their stated models. There is no tested generic `wf_step` for arbitrary programs or measured merger-diagnosis speed, energy or area advantage in these experiments. [Scope of verification](../../journal/native_redteam.md#L170-L177) · [Merger study](../../journal/native_mergers.md#L5-L9)

## 3. How small is a fair direct detector’s answer, and when could reuse matter?

### Takeaway

For the **exact set of distinct merger destinations per valid frame**, I serialized and round-tripped lists averaging **2.17595 B** and **1.29663 B** on two existing 6×64 workloads. Two full switch fields are **96 B**, with no additional mask needed under the binary rule. If both fields already survive for operational reasons, the extra input payload for decoding can be **zero**. The same small list can carry either method’s answer. [Independent measurement](#independent-measurement) · [Field layout](../../include/sg.h#L20-L23) · [Binary rule](../../journal/native_possibility_reflect.md#L11-L23)

### Cited Findings

#### Independent measurement

I implemented a separate Python clock with two shifted integer masks. AND detects coincident destinations **before** OR; the secondary sweep sees only the initial and end words. Every recovered input mask and sorted list matched the clock. The list serializer and its inverse ran on every sampled frame. No timestamps, identities, individual visit counts or exits are requested in this comparison. The C experiments’ aggregate totals agree. [Clock and encoder below](#reproducible-python) · [mergers.c:150–198](../../experiments/native/mergers.c#L150-L198) · [possibility.c:45–51,150–167](../../experiments/native/possibility.c#L45-L51) · [Mask generator](../../experiments/native/possibility.c#L150-L167)

| Measured per-frame distribution | A: all 69 ports at tick 0 | B: sampled subset at tick 0 |
|---|---:|---:|
| Frames; native ticks including drain | 100,000; 70 | 4,096; 69 |
| Frames with `k` distinct sites, `k=0,1,2,3,4,5` | 15,847 / 53,265 / 28,367 / 2,488 / 33 / 0 | 2,969 / 1,040 / 86 / 1 / 0 / 0 |
| Total sites summed over frames; mean `k` | 117,595; 1.17595 | 1,215; 0.296631 |
| Different site IDs seen over whole sample | 59 | 39 |
| Five most frequent IDs, with frame counts | 7:24,842; 14:10,954; 21:6,526; 13:6,378; 8:6,327 | 7:266; 14:110; 21:76; 20:63; 13:60 |
| Frames by maximum same-tick hits, `0,1,2,3` | 15,847 / 82,393 / 1,749 / 11 | 2,969 / 1,124 / 3 / 0 |
| Packed list bytes, all frames | 217,595 | 5,311 |

Sources: [independent code](#reproducible-python); original A histogram [out-mergers.txt:6–8](../../experiments/native/out-mergers.txt#L6-L8); original B total only [out-possibility.txt:1–5](../../experiments/native/out-possibility.txt#L1-L5). Both are deterministic synthetic samples with different start generators; no field deployment frequencies follow. Python stops at drain, equivalent to appending idle ticks. A’s 1,760 frames with two or more hits on one tick require simultaneous capture or buffering for a lossless direct list.

**A real worst case missed by both samples.** Tick-zero launches give at most five matching label pairs: `(i,0)` and `(0,i)` for `i=1…5`. Each pair can meet at most once. I set the initial bit to 1 exactly where `x<y` and drove all ports at tick 0. This gives **five** hits, IDs `7,14,21,28,35`, at ticks 1–5. The Python control below verifies the map; I also checked both `sg_execute` backends by counting duplicate next destinations from `trace[t].active` and the pre-flip direction, and matched each end with `sg_execute_lanes`. A four-entry buffer sized to the sample maximum would drop a legal event. The five-event limit is specific to this simultaneous traffic. [Label argument](../../journal/native_mergers.md#L161-L177) · [Independent control](#reproducible-python) · [Trace counting method](../../experiments/native/possibility.c#L78-L114)

#### Payload accounting

One byte = eight bits. Rows below are byte-aligned **per valid frame**, means over the measured histograms, rounded to five decimals where needed. They represent data retained or delivered to an offline observer able to answer the same site-set question. Only the packed list was actually serialized here. Other rows follow from field sizes, counts and the specified encodings. [Measured distributions](#independent-measurement) · [C data layout](../../include/sg.h#L20-L38) · [Boundary logic](../../journal/native_possibility_reflect.md#L11-L21)

| Representation or new data needed by observer | A, B/frame | B, B/frame | Calculation / conditions |
|---|---:|---:|---|
| Direct sticky bitmap, one bit for every site | 48 | 48 | 384 bits; `seen |= east_arrivals & north_arrivals` each tick |
| Direct bitmap, only sites with both predecessors | 40 | 40 | `(6−1)(64−1)=315` bits, round up; input edges cannot have an internal merger |
| No-event flag + full bitmap only on positive frames | 41.39344 | 14.20703 | 1 B when empty, 49 B otherwise; `1+48·P(k>0)` |
| No-event flag + 315-bit bitmap only on positives | 33.81967 | 11.73071 | Pack flag with map, 1 or 40 B |
| Simple sparse list | 3.35190 | 1.59326 | 1-byte count + `k` 16-bit IDs, no struct padding; 11 B at five |
| Packed sparse list, round-tripped | 2.17595 | 1.29663 | `ceil((3+9k)/8)=1+k` B for `k=0…5`; 6 B at five. Before byte rounding: 13.58355 / 5.66968 bits on average |
| Complete start + end + explicit binary inputs | 105 | 105 | `48+48+ceil(69/8)`; redundant here, shown to price a separately retained mask |
| Complete start + end; fixed or inferred inputs | 96 | 96 | A mask is fixed, B mask is recoverable |
| One field already available, other captured | 48 | 48 | Add 9 B if separately carrying the binary mask |
| Both fields already available | 0 | 0 | Additional decoder inputs only; add 9 B if separately carrying the binary mask |

- A **standalone no-event flag** costs one bit (one byte independently rounded) and suffices for the yes/no question only. One can retain such a flag by OR-reducing the direct hits. The conditional rows preserve the site answer. With start and inputs already available, the known-input sweep could also omit the end’s input edges, deriving them forward, leaving 315 bits (40 B) if selective reading is possible. Consecutive unedited frames can share an end as the next start: `48(F+1)` B for `F` complete frames before inputs. The samples use independently drawn starts. [Sweep](../../journal/native_mergers.md#L54-L87) · [Input edges](../../journal/native_possibility_reflect.md#L11-L21) · [Samples](#independent-measurement)
- **ABI check.** On this build `sizeof(sg_plane)=48`, `sizeof(sg_step)=144`, `sizeof(sg_error)=4`; the 70-step trace uses 10,080 B, the 69-step trace 9,936 B. These traces answer much more. The first experiment actually supplies the entire trace; its `recover` takes three expanded byte arrays of 384 entries each, stores two more 384-byte arrays in `counts` and uses `unsigned north[6]`. A 9-byte mask and the packed list are design options, separate from that C layout. [Header](../../include/sg.h#L20-L38) · [Lane size check](../../src/lanes.c#L10) · [Checker arrays](../../experiments/native/mergers.c#L14-L38) · [Actual call](../../experiments/native/mergers.c#L158-L191) · [Report comparison](../../reports/What%20a%20switch%20grid%20remembers.md#L112-L116)
- **Scope of the accounting.** Common framing, frame IDs, status, geometry, integrity checks, alignment to a machine word, scratch, acquisition, clocks, readback, reset and packing work are excluded. For a separate validity bit, add one bit per frame before rounding, or one byte if separate; counts 6/7 could be reserved for error codes here. For wider traffic rederive the bound, count width and overflow behavior. Even one binary drive per port **staggered** lacks the five-pair argument. The direct sticky map continues to identify sites with any hit even if a site repeats. [Schedule limit](../../journal/native_mergers.md#L175-L177) · [Repeated-loss control](../../experiments/native/out-mergers.txt#L4-L5)

#### Reproducible Python

Run with `python3 -B -S check_maps.py` as in [the archive commands](#reproducing-the-archive-checks). Output order: histogram of `k`, histogram of peak hits in a tick, total hits, unique IDs, top five `(ID,count)` pairs, serialized bytes, then the separate five-site control. Seed order follows [A](../../experiments/native/mergers.c#L150-L180) and [B](../../experiments/native/possibility.c#L150-L167). This code is independent of the two C clocks.

```python
from collections import Counter
S = range(384)
P = [i for i in S if i < 6 or i % 6 == 0]
E = sum(1 << i for i in S if i % 6 != 5)
U = (1 << 64) - 1

def draw(x):
    while True:
        x ^= (x << 13) & U
        x ^= x >> 7
        x ^= (x << 17) & U
        yield x

def clock(b, a):
    ids, peak = [], 0
    while a:
        e, n = (a & b & E) << 1, ((a & ~b) << 6) & ((1 << 384) - 1)
        b, a, h = b ^ a, e | n, e & n
        old = len(ids)
        while h:
            ids.append((h & -h).bit_length() - 1)
            h &= h - 1
        peak = max(peak, len(ids) - old)
    assert len(ids) == len(set(ids)) <= 5
    return b, sorted(ids), peak

def infer(b, end):
    north, ports, ids = [0]*6, 0, []
    for i in S:
        x = i % 6
        a = north[x] + (east if x else 0)
        p = (((b ^ end) >> i) ^ a) & 1
        if i < 6 or not x:
            ports |= p << i
            a += p
        elif p:
            assert a == 2
            ids.append(i)
            a -= 1
        east = (a + ((b >> i) & 1)) // 2
        north[x] = a - east
    return ports, ids

def sample(full, seed, frames):
    r = draw(seed)
    hist, sites, bursts = Counter(), Counter(), Counter()
    size = 0
    for _ in range(frames):
        b = (sum((next(r) >> 63) << i for i in S) if full else
             sum(next(r) << (64*j) for j in range(6)))
        a = sum(1 << i for i in P if full or next(r) & 1)
        end, ids, peak = clock(b, a)
        assert infer(b, end) == (a, ids)
        k = len(ids)
        hist[k] += 1
        bursts[peak] += 1
        sites.update(ids)
        word = k | sum(i << (3+9*j) for j, i in enumerate(ids))
        buf = word.to_bytes((3+9*k+7)//8, "little")
        size += len(buf)
        w = int.from_bytes(buf, "little")
        assert ids == [(w >> (3+9*j)) & 511 for j in range(w & 7)]
    print(hist, bursts, sum(sites.values()), len(sites), sites.most_common(5), size)

sample(True, 0x9e3779b97f4a7c15, 100000)
sample(False, 0x9136ac58ef0247bd, 4096)
b = sum(1 << i for i in S if i % 6 < i // 6)
a = sum(1 << i for i in P)
end, ids, peak = clock(b, a)
assert infer(b, end) == (a, ids)
print(ids, peak)
```

#### Prior hardware and licensing evidence

- The prior Yosys/ABC SkyWater 130 nm study tested **pulse distribution**, including a rival with the same exit shares and per-site indication requirement. At 16×16 the grid versus one-hot counter had 16,413 vs 9,976 µm² cell area and 119 vs 389 ps combinational path estimates. Recomputing minima across the five sizes and three rates in the clock-gating records gives **1.41–6.06×** grid energy per pulse vs best matched rival. These are netlist estimates omitting wiring, leakage, glitches and internal power; no merger diagnostic circuit was compared. [Design and exclusions](../../journal/native_gates.md#L11-L34) · [Raw area/delay](../../experiments/native/out-gates.txt#L29-L35) · [Energy method](../../journal/native_awake.md#L22-L50) · [Raw records](../../experiments/native/out-awake.txt#L1-L70)
- The **Moltar Research License** permits stated research uses with attribution and conditions. Commercial use, explicitly including for-profit R&D and commercial advantage, requires **explicit written permission** from the copyright holder. Derivative and distribution conditions apply, no patent license is granted, and the listed contact is Tripp Josserand-Austin, `iam@anjaustin.com`. [LICENSE:11–43](../../LICENSE#L11-L43) · [Contact and attribution](../../LICENSE#L63-L88)

### Inferences

- **Compare incremental work on the same host.** Give direct detection access to the two destination streams just before OR. Implement sticky bits first, then a lossless sparse encoder with simultaneous-hit handling. If a trace is already available, direct counting from active sites and pre-flip bits also needs zero extra acquisition. If exact timed drives and the start are already retained, replay predicts the nominal map; for these two schedules timing is fixed. Replay alone cannot witness an unexpected physical event. Give either method identical final serialization. [Trace judge](../../experiments/native/possibility.c#L76-L114) · [Scalar route](../../src/cpu.c#L19-L36) · [Measured bursts](#independent-measurement)
- The strongest case is an existing router whose trusted endpoints are already readable, while intercepting simultaneous internal arrivals would add costly taps or buffering. Count extra ports, latches, routing fan-out, storage, traffic, stall and reset cycles, worst-case service time, energy and any lost throughput from enforcing the launch rule. Check misses, false alarms and invalid-frame handling against an independently instrumented clock before pricing savings. If the customer needs visits and exits too, give the direct map the same start and counts and run the forward sweep. [Forward equations](../../journal/native_mergers.md#L54-L87) · [Proposed comparison](../../reports/What%20a%20switch%20grid%20remembers.md#L138-L148)

### Gaps

- The measurements establish payloads on two specified schedules. They leave acquisition cost, achieved compression on real workloads, physical observability, allowable frame restrictions and incremental detector versus decoder cost open. The repository license should be reviewed before any commercial use of the materials; this note makes no determination about rights in independently developed implementations. [Merger study limits](../../journal/native_mergers.md#L5-L9) · [License](../../LICENSE#L18-L43)
