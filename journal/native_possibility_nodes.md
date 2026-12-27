# What else can the switches do? — Constraints

**26 December 2026 · NODES · [Brief](native_possibility_raw.md) · [Derivations](native_possibility_reflect.md)**

Partition the possibilities by the information the observer wants to keep. The same two schedules can be equivalent for one job and distinguishable for another.

| # | Observation or decision | Consequence for an experiment |
|---:|---|---|
| 1 | A switch records the parity of visits. | An unchanged switch admits both zero and two visits. Which neighbours can resolve that ambiguity? |
| 2 | South and west sites each have at most one internal predecessor. Only those sites accept drives. | The input boundary differs from the interior. Can the observer dispense with input counters? |
| 3 | A drive over a pending arrival is refused. Two simultaneous internal arrivals merge. | A failed run has no result. A successful run may have lost pulses. Count them separately. |
| 4 | A pulse advances one diagonal per tick. | A known reference can turn a relative time into a place. Without a reference a common time shift is invisible. |
| 5 | The first arrival at a switch pointing north continues north. The second turns east. | Several comparisons may share a reference. An early event can replace it and affect later rows. |
| 6 | The weight of a lost pulse depends on its location. | Spreading losses preserves locations. Concentrating them may preserve a statistic with fewer bits. |
| 7 | The input counts themselves add to the field. | A data-dependent number of launches can contaminate a statistic. A fixed count costs bandwidth. |
| 8 | Switches that route one symbol also route the next. | Separate the bits that must return after each symbol from those intended to accumulate. Test a second use. |
| 9 | A comparison can be hidden in the encoder. | Require independent encoders: the schedule on one side must be computable without seeing the other operand. |
| 10 | A program admits 384 sites, 640 ticks and 2,048 scheduled links. | Test expansion with one actual source. A copy that could fire reserves a slot even when it stays quiet. |
| 11 | The observer might read one bit, an edge, the whole field or a trace. | A timed tap, a settled value and a host calculation have different costs. Name the minimum readout for each result. |
| 12 | Hardware area, energy and elapsed time are separate from correctness. | Compare functions with a latch, timer, population count or ordinary correlator. A faster implementation requires a separate measurement. |

**Tensions.** Recording every meeting (1–3, 6) conflicts with accumulating many at one place (6–8). Sharing a reference saves drives but creates a dependence between rows (4–5). More parallel comparisons make the input interface harder to implement (9–10). A smaller answer need not make acquisition cheaper (11–12).
