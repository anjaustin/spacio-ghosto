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
theorem routed_congr {S : Type} (F : Fabric S) (c : S) (corner : Corner F c)
    (b b' a : Plane S) (same : ∀ s, s ≠ c → b s = b' s) (s : S) :
    routed F b a s = routed F b' a s := by
  unfold routed
  have hs := (corner s).1
  have hw := (corner s).2
  cases h1 : F.fromSouth s with
  | none =>
    cases h2 : F.fromWest s with
    | none => rfl
    | some r' =>
      have n' : r' ≠ c := by
        intro e
        subst e
        exact hw h2
      simp [same r' n']
  | some r =>
    have n : r ≠ c := by
      intro e
      subst e
      exact hs h1
    cases h2 : F.fromWest s with
    | none => simp [same r n]
    | some r' =>
      have n' : r' ≠ c := by
        intro e
        subst e
        exact hw h2
      simp [same r n, same r' n']

theorem xor_cancel (p q a : Bool) : ((p ^^ a) ^^ (q ^^ a)) = (p ^^ q) := by
  cases p <;> cases q <;> cases a <;> rfl

theorem corner_never_matters {S : Type} (F : Fabric S) (inj : Inject S) (c : S)
    (corner : Corner F c) (b b' : Plane S) (same : ∀ s, s ≠ c → b s = b' s) (t : Nat) :
    (run F inj b t).active = (run F inj b' t).active ∧
    (run F inj b t).hist = (run F inj b' t).hist ∧
    (∀ s, s ≠ c → (run F inj b t).bits s = (run F inj b' t).bits s) ∧
    ((run F inj b t).bits c ^^ (run F inj b' t).bits c) = (b c ^^ b' c) := by
  induction t with
  | zero => exact ⟨rfl, rfl, same, rfl⟩
  | succ t ih =>
    obtain ⟨ha, hh, hb, hc⟩ := ih
    have hr : ∀ s, routed F (run F inj b t).bits (run F inj b t).active s =
        routed F (run F inj b' t).bits (run F inj b' t).active s := by
      intro s
      rw [ha]
      exact routed_congr F c corner _ _ _ hb s
    have hact : (run F inj b (t+1)).active = (run F inj b' (t+1)).active := by
      funext s
      show (routed F _ _ s || inj _ s) = (routed F _ _ s || inj _ s)
      rw [hr s, hh]
    refine ⟨hact, ?_, ?_, ?_⟩
    · show (run F inj b (t+1)).active :: (run F inj b t).hist =
        (run F inj b' (t+1)).active :: (run F inj b' t).hist
      rw [hact, hh]
    · intro s hs
      show ((run F inj b t).bits s ^^ (run F inj b t).active s) =
        ((run F inj b' t).bits s ^^ (run F inj b' t).active s)
      rw [hb s hs, ha]
    · show (((run F inj b t).bits c ^^ (run F inj b t).active c) ^^
        ((run F inj b' t).bits c ^^ (run F inj b' t).active c)) = (b c ^^ b' c)
      rw [ha, ← hc]
      exact xor_cancel _ _ _

theorem refused_of {S : Type} (F : Fabric S) (inj : Inject S) (c : S) (corner : Corner F c)
    (z z' : State S) (ha : z.active = z'.active) (hh : z.hist = z'.hist)
    (hb : ∀ s, s ≠ c → z.bits s = z'.bits s) : refused F inj z → refused F inj z' := by
  rintro ⟨s, h1, h2⟩
  refine ⟨s, ?_, ?_⟩
  · rw [← ha, ← routed_congr F c corner _ _ _ hb s]
    exact h1
  · rw [← hh]
    exact h2

theorem meeting_of {S : Type} (F : Fabric S) (c : S) (corner : Corner F c)
    (z z' : State S) (ha : z.active = z'.active)
    (hb : ∀ s, s ≠ c → z.bits s = z'.bits s) : meeting F z → meeting F z' := by
  rintro ⟨s, r, r', h1, h2, h3, h4⟩
  have n : r ≠ c := by
    intro e
    subst e
    exact (corner s).1 h1
  have n' : r' ≠ c := by
    intro e
    subst e
    exact (corner s).2 h2
  refine ⟨s, r, r', h1, h2, ?_, ?_⟩
  · rw [← ha, ← hb r n]
    exact h3
  · rw [← ha, ← hb r' n']
    exact h4

theorem corner_same_refusals {S : Type} (F : Fabric S) (inj : Inject S) (c : S)
    (corner : Corner F c) (b b' : Plane S) (same : ∀ s, s ≠ c → b s = b' s) (t : Nat) :
    (refused F inj (run F inj b t) ↔ refused F inj (run F inj b' t)) ∧
    (meeting F (run F inj b t) ↔ meeting F (run F inj b' t)) := by
  obtain ⟨ha, hh, hb, _⟩ := corner_never_matters F inj c corner b b' same t
  have hb' : ∀ s, s ≠ c → (run F inj b' t).bits s = (run F inj b t).bits s :=
    fun s hs => (hb s hs).symm
  exact ⟨⟨refused_of F inj c corner _ _ ha hh hb, refused_of F inj c corner _ _ ha.symm hh.symm hb'⟩,
    ⟨meeting_of F c corner _ _ ha hb, meeting_of F c corner _ _ ha.symm hb'⟩⟩

theorem never_brought_together {S : Type} (F : Fabric S) (inj : Inject S) (c : S)
    (corner : Corner F c) (b b' : Plane S) (same : ∀ s, s ≠ c → b s = b' s)
    (differ : b c ≠ b' c) (t : Nat) :
    (run F inj b t).bits ≠ (run F inj b' t).bits := by
  intro h
  have hc := (corner_never_matters F inj c corner b b' same t).2.2.2
  rw [h] at hc
  apply differ
  revert hc
  cases b c <;> cases b' c <;> simp

-- The w by h grid. Site (x, y): x counts east, y counts north.
def grid (w h : Nat) : Fabric (Nat × Nat) where
  fromSouth := fun s => if s.1 < w ∧ 0 < s.2 ∧ s.2 < h then some (s.1, s.2 - 1) else none
  fromWest := fun s => if 0 < s.1 ∧ s.1 < w ∧ s.2 < h then some (s.1 - 1, s.2) else none

theorem grid_corner (w h : Nat) : Corner (grid w h) (w - 1, h - 1) := by
  intro s
  obtain ⟨x, y⟩ := s
  constructor
  · simp only [grid]
    split
    · intro e
      injection e with e
      injection e with e1 e2
      omega
    · intro e
      cases e
  · simp only [grid]
    split
    · intro e
      injection e with e
      injection e with e1 e2
      omega
    · intro e
      cases e

theorem no_full_reset (w h : Nat) (inj : Inject (Nat × Nat)) (b b' : Plane (Nat × Nat))
    (same : ∀ s, s ≠ (w - 1, h - 1) → b s = b' s)
    (differ : b (w - 1, h - 1) ≠ b' (w - 1, h - 1)) (t : Nat) :
    (run (grid w h) inj b t).bits ≠ (run (grid w h) inj b' t).bits := by
  exact never_brought_together (grid w h) inj (w - 1, h - 1) (grid_corner w h) b b' same differ t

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
theorem routed_of_south {S : Type} (F : Fabric S) (b a : Plane S) (s r : S)
    (h : F.fromSouth s = some r) (ha : a r = true) (hb : b r = false) :
    routed F b a s = true := by
  simp [routed, h, ha, hb]

theorem routed_of_west {S : Type} (F : Fabric S) (b a : Plane S) (s r : S)
    (h : F.fromWest s = some r) (ha : a r = true) (hb : b r = true) :
    routed F b a s = true := by
  simp [routed, h, ha, hb]

theorem routed_true {S : Type} (F : Fabric S) (b a : Plane S) (s : S)
    (h : routed F b a s = true) :
    (∃ r, F.fromSouth s = some r ∧ a r = true) ∨ (∃ r, F.fromWest s = some r ∧ a r = true) := by
  unfold routed at h
  cases h1 : F.fromSouth s with
  | none =>
    cases h2 : F.fromWest s with
    | none => simp [h1, h2] at h
    | some r' =>
      simp [h1, h2] at h
      exact Or.inr ⟨r', rfl, h.1⟩
  | some r =>
    cases h2 : F.fromWest s with
    | none =>
      simp [h1, h2] at h
      exact Or.inl ⟨r, rfl, h.1⟩
    | some r' =>
      simp [h1, h2] at h
      cases h with
      | inl h => exact Or.inl ⟨r, rfl, h.1⟩
      | inr h => exact Or.inr ⟨r', rfl, h.1⟩

theorem wire_fires {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (w : Wire S) (hw : w ∈ ws) (t : Nat)
    (pos : 0 < t + w.delay) (ha : act t w.src = true) : act (t + w.delay) w.dst = true := by
  have hm := r.moves (t + w.delay - 1) w.dst
  have e : t + w.delay - 1 + 1 = t + w.delay := by omega
  rw [e] at hm
  have fired : wired ws act (t + w.delay) w.dst = true := by
    unfold wired
    rw [List.any_eq_true]
    exact ⟨w, hw, by simp [ha]⟩
  rw [hm, fired]
  simp

-- Between two visits a bit stays; each visit turns it. So a site visited
-- again and again is visited again and again holding 0, and holding 1.
theorem next_visit {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (q : S) (v : Bool) (gap : Nat) :
    ∀ t, bits t q = v → (∃ t', t ≤ t' ∧ t' ≤ t + gap ∧ act t' q = true) →
      ∃ t', t ≤ t' ∧ act t' q = true ∧ bits t' q = v := by
  induction gap with
  | zero =>
    intro t hb ⟨t', h1, h2, h3⟩
    have e : t' = t := by omega
    subst e
    exact ⟨t', Nat.le_refl _, h3, hb⟩
  | succ gap ih =>
    intro t hb ⟨t', h1, h2, h3⟩
    cases ha : act t q with
    | true => exact ⟨t, Nat.le_refl _, ha, hb⟩
    | false =>
      have ne : t' ≠ t := by
        intro e
        subst e
        rw [ha] at h3
        cases h3
      have hb' : bits (t+1) q = v := by
        rw [r.flips t q, ha, hb]
        cases v <;> rfl
      obtain ⟨t'', k1, k2, k3⟩ := ih (t+1) hb' ⟨t', by omega, by omega, h3⟩
      exact ⟨t'', by omega, k2, k3⟩

theorem kept_with {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (q : S) (kq : Kept act q) (v : Bool) (T : Nat) :
    ∃ t, T ≤ t ∧ act t q = true ∧ bits t q = v := by
  obtain ⟨t1, h1, a1⟩ := kq T
  cases hv : (bits t1 q == v) with
  | true => exact ⟨t1, h1, a1, by simpa using hv⟩
  | false =>
    have hb' : bits (t1+1) q = v := by
      rw [r.flips t1 q, a1]
      revert hv
      cases bits t1 q <;> cases v <;> simp
    obtain ⟨t2, h2, a2⟩ := kq (t1+1)
    obtain ⟨t3, k1, k2, k3⟩ := next_visit F ws intake bits act mark r q v (t2 - (t1+1)) (t1+1) hb'
      ⟨t2, h2, by omega, a2⟩
    exact ⟨t3, by omega, k2, k3⟩

theorem kept_closed {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) : Closed F ws (Kept act) := by
  refine ⟨?_, ?_, ?_⟩
  · intro s q hq kq T
    obtain ⟨t, ht, ha, hb⟩ := kept_with F ws intake bits act mark r q kq false T
    exact ⟨t+1, by omega, by
      rw [r.moves t s, routed_of_south F _ _ s q hq ha hb]
      rfl⟩
  · intro s q hq kq T
    obtain ⟨t, ht, ha, hb⟩ := kept_with F ws intake bits act mark r q kq true T
    exact ⟨t+1, by omega, by
      rw [r.moves t s, routed_of_west F _ _ s q hq ha hb]
      rfl⟩
  · intro w hw kq T
    obtain ⟨t, ht, ha⟩ := kq (T+1)
    exact ⟨t + w.delay, by omega, wire_fires F ws intake bits act mark r w hw t (by omega) ha⟩

theorem marks_stay {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (late : ∀ w, w ∈ ws → 0 < w.delay)
    (K : S → Prop) (closed : Closed F ws K)
    (first : ∀ s, mark 0 s = true → K s) (t : Nat) (s : S) :
    mark t s = true → K s := by
  have key : ∀ n t, t ≤ n → ∀ s, mark t s = true → K s := by
    intro n
    induction n with
    | zero =>
      intro t ht s hm
      have e : t = 0 := by omega
      subst e
      exact first s hm
    | succ n ih =>
      intro t ht s hm
      cases t with
      | zero => exact first s hm
      | succ t =>
        rw [r.marks t s, Bool.or_eq_true] at hm
        cases hm with
        | inl h =>
          cases routed_true F _ _ s h with
          | inl h =>
            obtain ⟨q, hq, hm⟩ := h
            exact closed.north s q hq (ih t (by omega) q hm)
          | inr h =>
            obtain ⟨q, hq, hm⟩ := h
            exact closed.east s q hq (ih t (by omega) q hm)
        | inr h =>
          unfold wired at h
          rw [List.any_eq_true] at h
          obtain ⟨w, hw, hc⟩ := h
          simp only [Bool.and_eq_true, decide_eq_true_eq] at hc
          obtain ⟨⟨e, _⟩, hsrc⟩ := hc
          subst e
          have pos := late w hw
          exact closed.wire w hw (ih (t + 1 - w.delay) (by omega) _ hsrc)
  exact key t t (Nat.le_refl t) s

theorem clock_beats {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (c : S) (P : Nat) (pos : 0 < P)
    (self : (⟨c, c, P⟩ : Wire S) ∈ ws) (started : act 0 c = true) :
    (∀ k, act (k * P) c = true) ∧ Kept act c := by
  have beats : ∀ k, act (k * P) c = true := by
    intro k
    induction k with
    | zero =>
      rw [Nat.zero_mul]
      exact started
    | succ k ih =>
      rw [Nat.succ_mul]
      exact wire_fires F ws intake bits act mark r ⟨c, c, P⟩ self (k * P) (by simp; omega) ih
  exact ⟨beats, fun T => ⟨T * P, Nat.le_mul_of_pos_right T pos, beats T⟩⟩

-- Two runs of one machine: idle, and with any intake and any bits.
theorem clock_cannot_gate {S : Type} [DecidableEq S] (F : Fabric S) (ws : List (Wire S))
    (idle : Nat → Plane S) (bits₀ act₀ mark₀ : Nat → Plane S)
    (r₀ : IsRun F ws idle bits₀ act₀ mark₀)
    (intake : Nat → Plane S) (bits act mark : Nat → Plane S)
    (r : IsRun F ws intake bits act mark) (late : ∀ w, w ∈ ws → 0 < w.delay)
    (first : ∀ s, mark 0 s = true → Kept act₀ s) (t : Nat) (s : S) :
    mark t s = true → Kept act₀ s := by
  exact marks_stay F ws intake bits act mark r late (Kept act₀)
    (kept_closed F ws idle bits₀ act₀ mark₀ r₀) first t s

/- ADDITION, made after the statements above were frozen and proved: on a
   grid the run above obeys, tick by tick, the equations that
   ProofGrid.lean takes as its meaning of a run (IsRun there). -/
theorem grid_routed (w h : Nat) (bits act : Plane (Nat × Nat)) (x y : Nat) :
    routed (grid w h) bits act (x, y) =
      ((decide (x < w ∧ 0 < y ∧ y < h) && act (x, y-1) && !bits (x, y-1)) ||
       (decide (0 < x ∧ x < w ∧ y < h) && act (x-1, y) && bits (x-1, y))) := by
  have fs : (grid w h).fromSouth (x, y) =
      if x < w ∧ 0 < y ∧ y < h then some (x, y-1) else none := rfl
  have fw : (grid w h).fromWest (x, y) =
      if 0 < x ∧ x < w ∧ y < h then some (x-1, y) else none := rfl
  unfold routed
  rw [fs, fw]
  by_cases h1 : x < w ∧ 0 < y ∧ y < h
  · rw [if_pos h1, decide_eq_true h1]
    by_cases h2 : 0 < x ∧ x < w ∧ y < h
    · rw [if_pos h2, decide_eq_true h2]
      simp
    · rw [if_neg h2, decide_eq_false h2]
      simp
  · rw [if_neg h1, decide_eq_false h1]
    by_cases h2 : 0 < x ∧ x < w ∧ y < h
    · rw [if_pos h2, decide_eq_true h2]
      simp
    · rw [if_neg h2, decide_eq_false h2]
      simp

theorem grid_rule (w h : Nat) (inj : Inject (Nat × Nat)) (b : Plane (Nat × Nat)) (t x y : Nat) :
    (run (grid w h) inj b (t+1)).bits (x, y) =
      ((run (grid w h) inj b t).bits (x, y) ^^ (run (grid w h) inj b t).active (x, y)) ∧
    (run (grid w h) inj b (t+1)).active (x, y) =
      ((decide (x < w ∧ 0 < y ∧ y < h) && (run (grid w h) inj b t).active (x, y-1)
          && !(run (grid w h) inj b t).bits (x, y-1)) ||
       (decide (0 < x ∧ x < w ∧ y < h) && (run (grid w h) inj b t).active (x-1, y)
          && (run (grid w h) inj b t).bits (x-1, y)) ||
       inj (run (grid w h) inj b t).hist (x, y)) := by
  constructor
  · rfl
  · rw [← grid_routed]
    rfl

end NativeCorner
