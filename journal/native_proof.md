# The reasons, proved: the corner, the undo, the counter, order, timing, the wire that forgets, the clock's block

**Statements, model and decision rules, written 23 December 2026 before any of them was proved.** Results follow in a later section; this section is not edited after the proofs.

## Where this starts

Five entries give reasons that were argued and then measured, on grids of the sizes run:

* [Deliberate forgetting](native_reset.md): the bit of the north-east corner never matters, so no grid has a full reset. "The three arguments are arguments... none is proved here."
* [What a bare grid does](native_grid.md): every pulse can be undone; order does not matter; a column counts; timing is free until two pulses meet. "Not proved here, only found to hold in every case."
* [Running the machine backwards](native_reverse.md): the inverse is the forward rule with every bit complemented; a wire forgets exactly when it closes a loop. "Nothing is proved."
* [One adder, three ways](three_adders.md): a column adds, a site holding the complement of a bit.
* [A clock, and a regulator](native_regulator.md): what a running clock gives off stays inside its own closed set.

This entry turns those reasons into theorems for grids of any size, checked by Lean.

## What counts

A statement below is **Proved** when `lean experiments/native/<file>.lean` (Lean 4.23.0, the version in `lean-toolchain`, `import Std` only) accepts the file with no error, no `sorry`, no `axiom` declared in the file, and no `native_decide`; and `#print axioms` of the theorem names nothing beyond Lean's own `propext`, `Quot.sound` and `Classical.choice`. A case checked by `decide` at one size is a sanity check and is not counted.

Mathlib was looked for and is not on this machine; neither was Lean. Lean 4.23.0 was fetched from its release page into the scratch directory. Every proof is self-contained.

## Exploration, declared

Before this text was written: the definitions and the statements below were written as two Lean files with every proof left as `sorry`, and Lean was run on them to see that the statements are well formed. It reported 24 uses of `sorry` and no error. Those two files are kept in the scratch directory, SHA-256 `370b6d6ddef409da0c90437bf7b2a69c3c6885279eb27816b9c2d970786db1bb` (grid) and `5dc4bd3fcb0d3f5318c684280848c27bcd40f68253ee0d984adc717af9eb16f9` (corner). The arguments were worked through on paper. No proof was written or checked, and no case was run.

One statement was changed while it was being written, before the freeze: the two about marked pulses first allowed a wire of delay 0, and with that a mark can appear from nothing. They now ask that every wire has a delay of at least 1, as every link of the runtime has.

## The models

**All sites together, any shape** (the corner and the clock). Sites are any type. The shape is two functions: for a site, the site a pulse arrives from when it comes from the south, and from the west, or none. A w by h grid is one such shape; several grids in one program are another. On each tick every active site flips, and a site is active on the next tick if a pulse is routed to it by the rule or put in from outside. Two pulses arriving together are one. What is put in from outside (drives, links, wires) is any function of the tick and of which sites were active on which earlier ticks. It cannot read a bit. A refusal is a pulse put on a site a routed pulse is arriving at; the model does not stop there, it says on which ticks it happens.

**One pulse, bare grid** (the undo, the counter, order). `go` follows one pulse from a site to the edge, flipping as it goes. `pulse w h b x y` is the state after; `exit` is where it left. The pulse may start at any site, not only a port.

**Counts** (order, timing, wires). `visits m b x y` is how many pulses site (x, y) sees when m pulses are put in at each site and the grid starts in state b: what is put in there, plus the share of what the site to the south saw that went north, plus the share of what the site to the west saw that went east. A site that saw k pulses sent them north and east in turn. `batch` is the state that leaves: each bit turned once for each pulse seen.

**All sites together, a grid** (timing). A run is any three sequences, of bits, active sites and pulses put in, that satisfy the rule tick by tick.

**A wire by its count** (the wire that forgets). In a run that comes to rest with no two pulses arriving together, a wire that fired k times put k pulses in at its destination, and k is the number of pulses its source saw. Statement 5 is about every k that satisfies that, not about a run. The step from a run with a wire to its count is statement 4T together with counting the wire's deliveries, and that counting is **not** among the statements here.

## The statements

Each is given in words and then as Lean. *Firm* means I expect to prove it as written. *Tentative* means I think it true and am not sure I can prove it in the time.

**1. No full reset.** In any shape, with anything put in from outside, let c be a site that routes to no site (in a w by h grid, the north-east corner; `grid_corner`). Take two starting states that differ at most at c. Then on every tick: the same sites are active, in the whole history; every other site holds the same bit; and the two bits at c differ exactly if they differed at the start. So the same ticks are refused and the same ticks have a meeting (`corner_same_refusals`), and two states that differ only at c are never brought together (`never_brought_together`, `no_full_reset`). *Firm.*

What the statement does not say: the pulse at the corner leaves north in one run and east in the other. Nothing in the machine reads which.

**2. Every pulse can be undone, and the undo is the rule itself.** In a bare grid of any size, at any site: a pulse into the complement of the state after gives the complement of the state before (`undo`); so the pulse is one-to-one and onto, and its inverse is complement, pulse, complement (`pulse_inverse`, `pulse_one_to_one`). *Firm.* The undoing pulse leaves by the same exit (`undo_exit`). *Tentative.*

**3. A column is a counter.** Read a column of n sites as a number, a site holding 0 at height k worth 2^k. A pulse at site i adds 2^i modulo 2^n (`column_adds`). The number fixes the column (`val_determines`). The pulse leaves east at the first site at or above i that holds 1, flipping every site from i to there (`column_finds`); if there is none it leaves off the top, flipping every site from i up (`column_finds_none`). *Firm.*

**4. Order does not matter.** In a bare grid of any size, at any two sites, two pulses one after the other leave the same state in either order (`order`). The way there: one pulse is a batch of one (`pulse_is_batch`), and a batch after a batch is the batch of the two loads added (`batch_add`), so any sequence of pulses leaves a state that depends only on how many went in where. *Firm* for columns; *Tentative* for every grid. The exits are not in the statement.

**4T. Timing is free until two pulses meet.** In a grid of any size with all sites moving together and any pulses put in on any ticks: if up to tick T no site is reached on one tick by two of a pulse from the south, a pulse from the west and a pulse put in, and on tick T nothing is active, then the state is the batch of what was put in (`timing_free`). And one pulse put in at any site of a bare grid, all sites moving together, has left after w + h ticks, with the state `pulse` gives (`one_pulse`): the one-pulse model and the all-together model agree. *Tentative.*

**5. The wire that forgets**, by its count. *Keeps:* in a grid of any size, if the wire's destination is not both at or west of and at or south of its source, then two states that end as one state after one pulse into the same site were one state (`wire_keeps`). *Tentative.* *Forgets, columns:* in a column, for every wire from a site s down to a lower site d, two different states and their counts are given that end as one state after one pulse into d (`wire_forgets_column`). *Firm.* Not stated: that a wire forgets in every grid when it closes a loop; that the counts given are the ones a run takes.

**6. The regulator's block.** With any standing wires and any intake: the set of sites that are visited again and again (on some tick after every tick) is closed: it contains the north and east neighbours of its sites and the destinations of wires from its sites (`kept_closed`). A marked pulse, one that descends by the rule or by a wire from pulses marked at the start, never leaves a closed set it started in, whatever the bits and whatever the intake (`marks_stay`). A site wired to itself with delay P, once active, is active on every multiple of P and so is in that set (`clock_beats`). Together: take the set kept by the idle run; in any other run of the same machine, with any intake and any bits, no pulse that descends from pulses marked inside that set is ever outside it (`clock_cannot_gate`). *Firm.*

The entry's own wording was "from tick 64 on" and "active on some tick from 64 on" in a program of 640 ticks. Read exactly, that set need not be closed: a site first reached on the last tick has neighbours never reached. The statement proved is the one for a run without end.

### The corner and the clock, as Lean

```lean
/- No full reset, and the regulator's block. Lean 4.23.0, Std only.

   The rule: a site holds one bit. A pulse at a site holding 0 goes north,
   holding 1 goes east; the bit flips. All sites move together, one step a
   tick. Pulses arriving at one site on one tick are one pulse.

   Sites are any type. The shape is given by two functions: the site a
   pulse comes from when it arrives from the south, and from the west.
   A w by h grid is one such shape (grid, below); several grids in one
   program are another. -/
import Std

namespace NativeCorner

abbrev Plane (S : Type) := S → Bool

structure Fabric (S : Type) where
  fromSouth : S → Option S
  fromWest : S → Option S

-- A pulse arrives at s by the rule: from the south if that site held 0,
-- from the west if that site held 1.
def routed {S : Type} (F : Fabric S) (bits active : Plane S) (s : S) : Bool :=
  (match F.fromSouth s with
    | some r => active r && !bits r
    | none => false) ||
  (match F.fromWest s with
    | some r => active r && bits r
    | none => false)

-- hist is the plane of active sites of every tick so far, newest first.
structure State (S : Type) where
  bits : Plane S
  active : Plane S
  hist : List (Plane S)

-- Everything put in from outside the rule: drives, links, wires. It may
-- depend on the tick (the length of hist) and on which sites were active
-- on which earlier tick. It cannot see a bit.
abbrev Inject (S : Type) := List (Plane S) → Plane S

def start {S : Type} (inj : Inject S) (b : Plane S) : State S :=
  ⟨b, inj [], [inj []]⟩

def step {S : Type} (F : Fabric S) (inj : Inject S) (z : State S) : State S :=
  let a : Plane S := fun s => routed F z.bits z.active s || inj z.hist s
  ⟨fun s => z.bits s ^^ z.active s, a, a :: z.hist⟩

def run {S : Type} (F : Fabric S) (inj : Inject S) (b : Plane S) : Nat → State S
  | 0 => start inj b
  | t+1 => step F inj (run F inj b t)

-- A pulse put on a site that a routed pulse is arriving at: the runtime
-- refuses the program on this tick.
def refused {S : Type} (F : Fabric S) (inj : Inject S) (z : State S) : Prop :=
  ∃ s, routed F z.bits z.active s = true ∧ inj z.hist s = true

-- Two routed pulses arriving at one site.
def meeting {S : Type} (F : Fabric S) (z : State S) : Prop :=
  ∃ s r r', F.fromSouth s = some r ∧ F.fromWest s = some r' ∧
    (z.active r && !z.bits r) = true ∧ (z.active r' && z.bits r') = true

-- A site from which no pulse is routed to any site.
def Corner {S : Type} (F : Fabric S) (c : S) : Prop :=
  ∀ s, F.fromSouth s ≠ some c ∧ F.fromWest s ≠ some c

/- STATEMENT 1 -/
theorem corner_never_matters {S : Type} (F : Fabric S) (inj : Inject S) (c : S)
    (corner : Corner F c) (b b' : Plane S) (same : ∀ s, s ≠ c → b s = b' s) (t : Nat) :
    (run F inj b t).active = (run F inj b' t).active ∧
    (run F inj b t).hist = (run F inj b' t).hist ∧
    (∀ s, s ≠ c → (run F inj b t).bits s = (run F inj b' t).bits s) ∧
    ((run F inj b t).bits c ^^ (run F inj b' t).bits c) = (b c ^^ b' c)

theorem corner_same_refusals {S : Type} (F : Fabric S) (inj : Inject S) (c : S)
    (corner : Corner F c) (b b' : Plane S) (same : ∀ s, s ≠ c → b s = b' s) (t : Nat) :
    (refused F inj (run F inj b t) ↔ refused F inj (run F inj b' t)) ∧
    (meeting F (run F inj b t) ↔ meeting F (run F inj b' t))

theorem never_brought_together {S : Type} (F : Fabric S) (inj : Inject S) (c : S)
    (corner : Corner F c) (b b' : Plane S) (same : ∀ s, s ≠ c → b s = b' s)
    (differ : b c ≠ b' c) (t : Nat) :
    (run F inj b t).bits ≠ (run F inj b' t).bits

-- The w by h grid. Site (x, y): x counts east, y counts north.
def grid (w h : Nat) : Fabric (Nat × Nat) where
  fromSouth := fun s => if s.1 < w ∧ 0 < s.2 ∧ s.2 < h then some (s.1, s.2 - 1) else none
  fromWest := fun s => if 0 < s.1 ∧ s.1 < w ∧ s.2 < h then some (s.1 - 1, s.2) else none

theorem grid_corner (w h : Nat) : Corner (grid w h) (w - 1, h - 1)

theorem no_full_reset (w h : Nat) (inj : Inject (Nat × Nat)) (b b' : Plane (Nat × Nat))
    (same : ∀ s, s ≠ (w - 1, h - 1) → b s = b' s)
    (differ : b (w - 1, h - 1) ≠ b' (w - 1, h - 1)) (t : Nat) :
    (run (grid w h) inj b t).bits ≠ (run (grid w h) inj b' t).bits

/- The regulator's block. A run is given by what it satisfies, with
   standing wires and marks: a marked pulse is one that descends from a
   marked pulse, by the rule or by a wire. -/

structure Wire (S : Type) where
  src : S
  dst : S
  delay : Nat

def wired {S : Type} [DecidableEq S] (ws : List (Wire S)) (a : Nat → Plane S)
    (t : Nat) (s : S) : Bool :=
  ws.any fun w => decide (w.dst = s) && decide (w.delay ≤ t) && a (t - w.delay) w.src

structure IsRun {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S) : Prop where
  flips : ∀ t s, bits (t+1) s = (bits t s ^^ act t s)
  moves : ∀ t s, act (t+1) s =
    (routed F (bits t) (act t) s || wired ws act (t+1) s || intake (t+1) s)
  marks : ∀ t s, mark (t+1) s = (routed F (bits t) (mark t) s || wired ws mark (t+1) s)

structure Closed {S : Type} (F : Fabric S) (ws : List (Wire S)) (K : S → Prop) : Prop where
  north : ∀ s r, F.fromSouth s = some r → K r → K s
  east : ∀ s r, F.fromWest s = some r → K r → K s
  wire : ∀ w, w ∈ ws → K w.src → K w.dst

-- Visited again and again: on some tick after any tick.
def Kept {S : Type} (act : Nat → Plane S) (s : S) : Prop :=
  ∀ T, ∃ t, T ≤ t ∧ act t s = true

/- STATEMENT 6 -/
theorem kept_closed {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) : Closed F ws (Kept act)

theorem marks_stay {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (late : ∀ w, w ∈ ws → 0 < w.delay)
    (K : S → Prop) (closed : Closed F ws K)
    (first : ∀ s, mark 0 s = true → K s) (t : Nat) (s : S) :
    mark t s = true → K s

theorem clock_beats {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (c : S) (P : Nat) (pos : 0 < P)
    (self : (⟨c, c, P⟩ : Wire S) ∈ ws) (started : act 0 c = true) :
    (∀ k, act (k * P) c = true) ∧ Kept act c

-- Two runs of one machine: idle, and with any intake and any bits.
theorem clock_cannot_gate {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (idle : Nat → Plane S) (bits₀ act₀ mark₀ : Nat → Plane S)
    (r₀ : IsRun F ws idle bits₀ act₀ mark₀)
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (late : ∀ w, w ∈ ws → 0 < w.delay)
    (first : ∀ s, mark 0 s = true → Kept act₀ s) (t : Nat) (s : S) :
    mark t s = true → Kept act₀ s

end NativeCorner
```

### The bare grid, as Lean

```lean
/- What a bare grid does, for any size. Lean 4.23.0, Std only.

   The rule: a site holds one bit. A pulse at a site holding 0 goes north,
   holding 1 goes east; the bit flips. Off the north or east edge it leaves.

   Site (x, y) of a w by h grid: x counts east from 0, y counts north from 0.
   A state gives a bit to every pair of numbers; only x < w, y < h is the grid. -/
import Std

namespace NativeGrid

abbrev Bits := Nat → Nat → Bool
abbrev Load := Nat → Nat → Nat

def flip (b : Bits) (x y : Nat) : Bits :=
  fun i j => if i = x ∧ j = y then !b i j else b i j

def comp (b : Bits) : Bits := fun i j => !b i j

-- One pulse followed to the edge. The first number is fuel: w + h is enough.
def go (w h : Nat) : Nat → Bits → Nat → Nat → Bits
  | 0, b, _, _ => b
  | f+1, b, x, y =>
    if x < w ∧ y < h then
      if b x y then go w h f (flip b x y) (x+1) y else go w h f (flip b x y) x (y+1)
    else b

-- Where it leaves: (w, y) is east out of row y, (x, h) north out of column x.
def leave (w h : Nat) : Nat → Bits → Nat → Nat → Nat × Nat
  | 0, _, x, y => (x, y)
  | f+1, b, x, y =>
    if x < w ∧ y < h then
      if b x y then leave w h f (flip b x y) (x+1) y else leave w h f (flip b x y) x (y+1)
    else (x, y)

def pulse (w h : Nat) (b : Bits) (x y : Nat) : Bits := go w h (w+h) b x y
def exit (w h : Nat) (b : Bits) (x y : Nat) : Nat × Nat := leave w h (w+h) b x y

-- A column of n sites read as a number: a site holding 0 at height k is 2^k.
def val : Nat → Bits → Nat
  | 0, _ => 0
  | n+1, b => val n b + (if b 0 n then 0 else 2^n)

-- Of k pulses at a site that started holding v, how many go north, east.
def north (k : Nat) (v : Bool) : Nat := if v then k / 2 else (k + 1) / 2
def east (k : Nat) (v : Bool) : Nat := if v then (k + 1) / 2 else k / 2

-- How many pulses each site sees when m x y pulses are put in at (x, y),
-- in a quarter plane with no edge. Inside a grid the edge changes nothing.
def visits (m : Load) (b : Bits) (x y : Nat) : Nat :=
  m x y + (if 0 < y then north (visits m b x (y-1)) (b x (y-1)) else 0)
        + (if 0 < x then east (visits m b (x-1) y) (b (x-1) y) else 0)
termination_by x + y
decreasing_by all_goals omega

def odd (k : Nat) : Bool := k % 2 == 1

-- The state after a load of pulses, whatever their order or timing.
def batch (w h : Nat) (m : Load) (b : Bits) : Bits :=
  fun x y => if x < w ∧ y < h then b x y ^^ odd (visits m b x y) else b x y

def unit (x y : Nat) : Load := fun i j => if i = x ∧ j = y then 1 else 0

-- All sites move together. A run is given by what it satisfies.
def south (w h : Nat) (bits act : Bits) (x y : Nat) : Bool :=
  decide (x < w ∧ 0 < y ∧ y < h) && act x (y-1) && !bits x (y-1)
def west (w h : Nat) (bits act : Bits) (x y : Nat) : Bool :=
  decide (0 < x ∧ x < w ∧ y < h) && act (x-1) y && bits (x-1) y

structure IsRun (w h : Nat) (bits act inj : Nat → Bits) : Prop where
  first : ∀ x y, act 0 x y = inj 0 x y
  flips : ∀ t x y, bits (t+1) x y = (bits t x y ^^ act t x y)
  moves : ∀ t x y, act (t+1) x y =
    (south w h (bits t) (act t) x y || west w h (bits t) (act t) x y || inj (t+1) x y)

-- No two of: a pulse from the south, one from the west, one put in.
def apart (a b c : Bool) : Bool := !(a && b) && !(a && c) && !(b && c)

-- How many of the ticks before t.
def count (p : Nat → Bool) : Nat → Nat
  | 0 => 0
  | t+1 => count p t + (p t).toNat

/- STATEMENT 2 -/
theorem undo (w h : Nat) (b : Bits) (x y : Nat) :
    pulse w h (comp (pulse w h b x y)) x y = comp b

theorem undo_exit (w h : Nat) (b : Bits) (x y : Nat) :
    exit w h (comp (pulse w h b x y)) x y = exit w h b x y

theorem pulse_inverse (w h : Nat) (b : Bits) (x y : Nat) :
    comp (pulse w h (comp (pulse w h b x y)) x y) = b ∧
    pulse w h (comp (pulse w h (comp b) x y)) x y = b

theorem pulse_one_to_one (w h x y : Nat) :
    (∀ b c, pulse w h b x y = pulse w h c x y → b = c) ∧
    (∀ c, ∃ b, pulse w h b x y = c)

/- STATEMENT 3 -/
theorem column_adds (n i : Nat) (b : Bits) (hi : i < n) :
    val n (pulse 1 n b 0 i) = (val n b + 2^i) % 2^n

theorem val_determines (n : Nat) (b c : Bits) (same : val n b = val n c) :
    ∀ k, k < n → b 0 k = c 0 k

theorem column_finds (n i j : Nat) (b : Bits) (hij : i ≤ j) (hj : j < n)
    (set : b 0 j = true) (clear : ∀ k, i ≤ k → k < j → b 0 k = false) :
    exit 1 n b 0 i = (1, j) ∧
    pulse 1 n b 0 i = fun x k => if x = 0 ∧ i ≤ k ∧ k ≤ j then !b x k else b x k

theorem column_finds_none (n i : Nat) (b : Bits) (hi : i ≤ n)
    (clear : ∀ k, i ≤ k → k < n → b 0 k = false) :
    exit 1 n b 0 i = (0, n) ∧
    pulse 1 n b 0 i = fun x k => if x = 0 ∧ i ≤ k ∧ k < n then !b x k else b x k

/- STATEMENT 4 -/
theorem pulse_is_batch (w h : Nat) (b : Bits) (x y : Nat) :
    pulse w h b x y = batch w h (unit x y) b

theorem batch_add (w h : Nat) (m m' : Load) (b : Bits) :
    batch w h m' (batch w h m b) = batch w h (fun x y => m x y + m' x y) b

theorem order (w h : Nat) (b : Bits) (x y x' y' : Nat) :
    pulse w h (pulse w h b x y) x' y' = pulse w h (pulse w h b x' y') x y

/- STATEMENT 4T -/
theorem timing_free (w h : Nat) (bits act inj : Nat → Bits) (T : Nat)
    (run : IsRun w h bits act inj)
    (never : ∀ t x y, t < T → x < w → y < h →
      apart (south w h (bits t) (act t) x y) (west w h (bits t) (act t) x y)
        (inj (t+1) x y) = true)
    (rest : ∀ x y, x < w → y < h → act T x y = false) :
    ∀ x y, x < w → y < h →
      bits T x y = batch w h (fun i j => count (fun t => inj t i j) (T+1)) (bits 0) x y

theorem one_pulse (w h : Nat) (bits act inj : Nat → Bits) (px py : Nat)
    (run : IsRun w h bits act inj) (inside : px < w ∧ py < h)
    (one : ∀ t x y, inj t x y = decide (t = 0 ∧ x = px ∧ y = py)) :
    ∀ x y, x < w → y < h → bits (w+h) x y = pulse w h (bits 0) px py x y

/- STATEMENT 5 -/
-- A wire from (xs, ys) to (xd, yd), one pulse put in at (xi, yi). In a run
-- that comes to rest with no two pulses arriving together the wire has
-- fired k times, where k is the number of pulses its source saw.
def wireLoad (xi yi xd yd k : Nat) : Load :=
  fun x y => unit xi yi x y + k * unit xd yd x y

theorem wire_keeps (w h xi yi xs ys xd yd : Nat) (inside : xs < w ∧ ys < h)
    (noLoop : ¬ (xd ≤ xs ∧ yd ≤ ys)) (b c : Bits) (kb kc : Nat)
    (fb : kb = visits (wireLoad xi yi xd yd kb) b xs ys)
    (fc : kc = visits (wireLoad xi yi xd yd kc) c xs ys)
    (same : batch w h (wireLoad xi yi xd yd kb) b = batch w h (wireLoad xi yi xd yd kc) c) :
    b = c

theorem wire_forgets_column (n d s : Nat) (hds : d < s) (hs : s < n) :
    ∃ b c : Bits, ∃ kb kc : Nat, b 0 d ≠ c 0 d ∧
      kb = visits (wireLoad 0 d 0 d kb) b 0 s ∧
      kc = visits (wireLoad 0 d 0 d kc) c 0 s ∧
      batch 1 n (wireLoad 0 d 0 d kb) b = batch 1 n (wireLoad 0 d 0 d kc) c

end NativeGrid
```

## What would change the conclusion

* If statement 1 cannot be proved, the corner argument has a hole, and where is reported.
* If a statement has to be changed to be proved, both versions are recorded as a departure and the first is marked not proved.
* If a statement is found false, the case that breaks it is given.
* A statement left unproved is marked so, with whether anything was found against it.

## Results

*Checked 23 December 2026. The text above is as frozen: SHA-256 `4c0aeb01cfec6a563e319840524f24d1c496371595f68a012805a7a34596f9dd` over its first 23,790 bytes.*

**Every statement in the list is proved as it was written.** None was changed after the freeze. Two things asked for are not in the list and are not proved; they are named under each statement and again under Limits.

Lean 4.23.0 accepts both files with no output: `ProofCorner.lean`, 462 lines and 21 theorems; `ProofGrid.lean`, 1,395 lines and 74 theorems. Neither has a `sorry`, an `axiom` or a `native_decide`. `#print axioms` of the 24 named theorems and the 2 added ones names only `propext`, `Quot.sound` and `Classical.choice`, Lean's own (`out-proof-axioms.txt`). No theorem rests on `decide` over a size: every one is for all w, h, n.

| | Statement | Result | File and theorems |
|---|---|---|---|
| 1 | No full reset: the corner's bit never matters, with any wires and any pulses, in any shape | **Proved**, any shape and any size | `ProofCorner.lean`: `corner_never_matters`, `corner_same_refusals`, `never_brought_together`, `grid_corner`, `no_full_reset` |
| 2 | A pulse into a bare grid is one-to-one and onto; its inverse is complement, pulse, complement; the undoing pulse leaves by the same exit | **Proved**, every grid, every site | `ProofGrid.lean`: `undo`, `pulse_inverse`, `pulse_one_to_one`, `undo_exit` |
| 3 | A column of n sites adds 2^i modulo 2^n; the number fixes the column; the pulse leaves at the first 1 at or above i, or off the top | **Proved**, every n and i | `ProofGrid.lean`: `column_adds`, `val_determines`, `column_finds`, `column_finds_none` |
| 4 | Two pulses one after the other leave the same state in either order | **Proved**, every grid, any two sites: not columns only. The exits are not in the statement | `ProofGrid.lean`: `order`, `pulse_is_batch`, `batch_add` |
| 4T | Timing is free until two pulses meet; one pulse all-together is `pulse` | **Proved**, every grid, any number of pulses on any ticks | `ProofGrid.lean`: `timing_free`, `one_pulse` |
| 5 | A wire that closes no loop keeps one-to-one | **Proved**, every grid, by its count; and for runs by the added `wire_run` | `ProofGrid.lean`: `wire_keeps` |
| 5 | A wire that closes a loop forgets | **Proved for columns only**, by its count: two states and counts that end as one. **Not proved**: other grids; that a run takes those counts | `ProofGrid.lean`: `wire_forgets_column` |
| 6 | The regulator's block | **Proved** for a run without end, any shape, any wires of delay at least 1, any intake. The entry's wording over 640 ticks is not a theorem as written | `ProofCorner.lean`: `kept_closed`, `marks_stay`, `clock_beats`, `clock_cannot_gate` |

## What each proof is

**1. The corner.** One induction over ticks. A pulse arrives at a site only from the site to its south or its west, and the corner is neither for any site. So the corner's bit is never read when the next tick's active sites are worked out. What is put in from outside reads only which sites were active, and those are the same in both runs by the induction. The two corner bits are turned on the same ticks, so they stay different. The proof never uses that the shape is a rectangle: any site with nothing to its north and nothing to its east is such a corner, in any program of any number of grids. `grid_corner` shows the north-east corner of a w by h grid is one.

**2. The undo.** A pulse never turns back, so a site it has left is out of its reach (`go_upd`). After the pulse, complement everything: the sites on its path hold what they held before it, and every other site holds the opposite. The second pulse therefore meets, site by site, what the first met, takes the same path and leaves by the same exit (`leave_undo`). It flips the path again, and the whole is the complement of the start. Induction on the length of the path.

**3. The counter.** A pulse at site i that finds 1 clears it: the number gains 2^i and nothing else moves. One that finds 0 sets it and goes to site i + 1: the number loses 2^i and gains 2^(i+1). Off the top, 2^n is nothing modulo 2^n. Induction up the column.

**4. Order.** The proof goes through counts, and gives more than was asked. `visits` says how many pulses each site sees from a load of pulses. One pulse at a site is that site once, and then one pulse at the next site in the state with that site flipped (`visits_unit`); so following a pulse and counting agree (`go_batch`). Counts add: of k + k' pulses at a site, the second k' are shared out as from the bit the first k left (`north_add`, `east_add`), so a load after a load is the sum of the loads (`visits_add`, `batch_add`). Sums do not care about order. **The state after any sequence of pulses depends only on how many went in where**, in a grid of any size.

**4T. Timing.** With all sites moving together, a bit has turned once for each pulse its site has seen (`seen_bits`). A site sends its pulses north and east in turn whenever they come, so how many it has sent each way depends only on how many it has seen. While no two pulses arrive at one site on one tick, every arrival is counted once (`seen_step`). At rest the numbers seen satisfy the equation that defines `visits`, and that equation has one solution (`seen_is_visits`). So the state is the batch of what was put in, whatever the ticks. This is prediction 7 of native_grid.md for any number of pulses, not two, in a grid of any size.

**5. The wire.** *Keeps.* If the destination is not at or west and at or south of the source, nothing put in at the destination reaches the source, so the wire fires as often as the first pulse passes the source: once or not at all (`wire_count`, `visits_unit_le`). The wire's pulses change nothing outside the quarter north and east of the destination (`wire_frame`), and the source and everything the first pulse crossed to reach it lie outside it. Read backwards from the end state, by statement 2, those sites say whether the first pulse passed the source (`back_parity`). So the end state says how often the wire fired; undo that many pulses at the destination, then the first pulse. *Forgets.* In a column with a wire from s down to d: the column holding 1 from d up, and the column holding 0 everywhere, both end holding 0 at d and 1 above it. In the first the pulse clears d and leaves, and the wire does not fire. In the second it runs off the top, the wire fires once, and the second pulse clears d again.

**6. The clock.** A bit stays between visits and turns at each. So a site visited again and again is visited again and again holding 0, and again and again holding 1 (`kept_with`), and each time its pulse goes to the neighbour that bit names: both neighbours are visited again and again. A wire fires on every visit to its source. That is `kept_closed`. A closed set has no way out, by the rule or by a wire, whatever the bits are; so no pulse that descends from pulses inside it is ever outside it (`marks_stay`), and intake changing the bits changes nothing about that.

## What is not proved, and what was found

* **A wire that closes a loop forgets, in grids other than columns.** Not stated and not proved. Nothing was found against it.
* **That the counts in `wire_forgets_column` are the ones a run takes.** Not proved. The count equation, k equal to what the source saw, has more than one solution when the wire closes a loop. In a column holding 1 at d and at d + 1, with the wire from d + 1 to d: k = 0 solves it, and so does k = 1, where the wire's pulse would be the cause of its own firing (worked by Lean's `#eval` on `visits` at d = 0 and at d = 3: the source sees 0 for k = 0 and 1 for k = 1). A run takes k = 0. So for a loop the equation alone does not say what happens, and statement 5's second half shows only that the two states have solutions that end as one. Run in the all-together model in Lean, not proved: columns of 2 to 8 sites, every wire from a site down to a lower one, delays 1, 2 and 3, 252 wires; from both states the run came to rest with nothing refused and ended as the count says, in 252 of 252.
* **The regulator's block as the entry worded it.** "Active on some tick from 64 on", in a program of 640 ticks, does not define a closed set in general: a site first reached on the last tick has neighbours not reached. No case of that was looked for in the entry's 15,673 measured sets, all of which were closed. What is proved is the statement for a run that does not end, where "kept" means visited after every tick. Nothing was found against the entry's conclusion.
* **The exits of two pulses in either order.** Not in the statement. The count gives how many pulses leave each edge site, and that is the same in either order by `batch_add`; it was not written as a theorem.

## Departures and additions

* **No statement was changed after the freeze.** A script compared every definition and statement in the two frozen files with the files as proved: 22 pieces of 22 and 16 of 16 are there, letter for letter, in order.
* **Added after the proofs**, and marked as additions in the files:
  * `wire_run` (`ProofGrid.lean`): the step the frozen text said was missing. In the all-together model, one pulse and one standing wire of delay at least 1: if no two pulses arrive together, nothing is active on tick T and the source was not active in the last ticks, the state is the batch of the pulse and k at the destination, with k what the source saw. With `wire_keeps` this makes the first half of statement 5 a statement about runs.
  * `grid_rule` (`ProofCorner.lean`): on a grid, the run of that file obeys tick by tick the equations that `ProofGrid.lean` takes as the meaning of a run. The two files cannot import each other under plain `lean`, so the match of the two sets of equations is by reading, not by Lean.
* **The models against the simulator.** Not asked for and earning nothing as proof. Lean ran its own definitions and the Python simulator ran the same cases (`out-proof-model.txt`, which also holds the scripts). One pulse: 98,514 cases over 21 shapes, every state and port; the same state and the same exit in 98,514. All together, two pulses: 71,344 cases over 6 shapes; 1,652 refused by the model and the same 1,652 refused by the simulator; the same final state in 69,692 of the 69,692 that ran. The first run of the second check was stopped after ten minutes, with no output read, because the script recomputed every tick from the start; the script was mended, not the model.
* **Lean was not on the machine.** The release `lean-4.23.0-darwin_aarch64.zip` was fetched from the Lean project's release page into the scratch directory and run from there. Nothing was installed outside it. Mathlib is not used.
* **Statement 4 was marked firm for columns and tentative for grids.** It is proved for every grid by one proof; no separate column proof was written.
* At the time of this experiment `make proofs` checked `research/ca_*/*.lean` only. It now also checks both native files with warnings treated as errors. `make proofs-check` checks their theorem axioms.

## Limits

* **These are theorems about the models in the two files.** That the models are the machine's rule rests on reading them and on the check against the simulator above. The C runtime is not what was proved.
* In the corner's model a refusal does not stop the run. The theorem says the refusals fall on the same ticks in both runs, so a run that stops at its first refusal stops on the same tick in both, with the same sites active and every bit but the corner's the same.
* What is put in from outside may depend on the tick and on which sites were active earlier. A program whose pulses were chosen by reading the corner's bit from outside is not covered, and could tell the two states apart.
* The pulse at the corner leaves north in one run and east in the other. The theorem is about the grid, not about a reader of its exits.
* Statement 4T asks that no two pulses arrive together and that the run is at rest. It says nothing about a run with a meeting.
* Statement 5 is for one pulse and one wire. Its second half is for columns.
* Statement 6 is for runs without end and wires of delay at least 1.
* A state in `ProofGrid.lean` gives a bit to every pair of numbers; a pulse changes only x < w, y < h. "One-to-one" is on all of it, which is at least as strong as on the grid.

## To check it again

```
lean experiments/native/ProofCorner.lean
lean experiments/native/ProofGrid.lean
```

with Lean 4.23.0. Each prints nothing and exits 0. To see the axioms, append `#print axioms NativeGrid.order` (and the like) to a copy and run it. The check against the simulator is described, with its scripts, in `out-proof-model.txt`.
