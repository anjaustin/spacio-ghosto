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

macro "ifs" : tactic =>
  `(tactic| ((repeat' split) <;> first | rfl | (exfalso; omega) | simp_all))

def upd (b : Bits) (x y : Nat) (v : Bool) : Bits :=
  fun i j => if i = x ∧ j = y then v else b i j

theorem flip_eq_upd (c : Bits) (x y : Nat) : flip c x y = upd c x y (!c x y) := by
  funext i j
  by_cases hh : i = x ∧ j = y
  · obtain ⟨rfl, rfl⟩ := hh
    simp [upd, flip]
  · simp [upd, flip, hh]

theorem upd_comp_flip (b : Bits) (x y : Nat) :
    upd (comp (flip b x y)) x y (!b x y) = comp b := by
  funext i j
  by_cases hh : i = x ∧ j = y
  · obtain ⟨rfl, rfl⟩ := hh
    simp [upd, comp]
  · simp [upd, comp, flip, hh]

theorem flip_upd (b : Bits) (x y p q : Nat) (v : Bool) (hpq : p < x ∨ q < y) :
    flip (upd b p q v) x y = upd (flip b x y) p q v := by
  funext i j
  by_cases h1 : i = x ∧ j = y
  · have h2 : ¬(i = p ∧ j = q) := by omega
    obtain ⟨rfl, rfl⟩ := h1
    simp [flip, upd, h2]
  · by_cases h2 : i = p ∧ j = q
    · obtain ⟨rfl, rfl⟩ := h2
      simp [flip, upd, h1]
    · simp [flip, upd, h1, h2]

theorem go_out (w h f : Nat) (b : Bits) (x y : Nat) (out : ¬(x < w ∧ y < h)) :
    go w h f b x y = b := by
  cases f <;> simp [go, out]

theorem leave_out (w h f : Nat) (b : Bits) (x y : Nat) (out : ¬(x < w ∧ y < h)) :
    leave w h f b x y = (x, y) := by
  cases f <;> simp [leave, out]

-- A pulse never turns back: a site to the west or south of it is out of reach.
theorem go_upd (w h : Nat) : ∀ (f : Nat) (b : Bits) (x y p q : Nat) (v : Bool),
    (p < x ∨ q < y) → go w h f (upd b p q v) x y = upd (go w h f b x y) p q v := by
  intro f
  induction f with
  | zero =>
    intros
    rfl
  | succ f ih =>
    intro b x y p q v hpq
    have e : upd b p q v x y = b x y := by
      unfold upd
      rw [if_neg]
      omega
    simp only [go]
    rw [e, flip_upd b x y p q v hpq]
    split
    · split
      · exact ih _ _ _ _ _ _ (by omega)
      · exact ih _ _ _ _ _ _ (by omega)
    · rfl

theorem leave_upd (w h : Nat) : ∀ (f : Nat) (b : Bits) (x y p q : Nat) (v : Bool),
    (p < x ∨ q < y) → leave w h f (upd b p q v) x y = leave w h f b x y := by
  intro f
  induction f with
  | zero =>
    intros
    rfl
  | succ f ih =>
    intro b x y p q v hpq
    have e : upd b p q v x y = b x y := by
      unfold upd
      rw [if_neg]
      omega
    simp only [leave]
    rw [e, flip_upd b x y p q v hpq]
    split
    · split
      · exact ih _ _ _ _ _ _ (by omega)
      · exact ih _ _ _ _ _ _ (by omega)
    · rfl

theorem go_frame (w h f : Nat) (b : Bits) (x y p q : Nat) (hpq : p < x ∨ q < y) :
    go w h f b x y p q = b p q := by
  have e : upd b p q (b p q) = b := by
    funext i j
    by_cases hh : i = p ∧ j = q
    · obtain ⟨rfl, rfl⟩ := hh
      simp [upd]
    · simp [upd, hh]
  have k := go_upd w h f b x y p q (b p q) hpq
  rw [e] at k
  rw [k]
  simp [upd]

theorem go_outside (w h : Nat) : ∀ (f : Nat) (b : Bits) (x y p q : Nat),
    ¬(p < w ∧ q < h) → go w h f b x y p q = b p q := by
  intro f
  induction f with
  | zero =>
    intros
    rfl
  | succ f ih =>
    intro b x y p q out
    simp only [go]
    split
    · have e : flip b x y p q = b p q := by
        unfold flip
        rw [if_neg]
        omega
      split
      · rw [ih _ _ _ _ _ out, e]
      · rw [ih _ _ _ _ _ out, e]
    · rfl

-- One step of the undo: the pulse meets what it met before.
theorem undo_step (w h f : Nat) (b : Bits) (x y nx ny : Nat) (hn : x < nx ∨ y < ny)
    (ihR : go w h f (comp (go w h f (flip b x y) nx ny)) nx ny = comp (flip b x y)) :
    go w h f (flip (comp (go w h f (flip b x y) nx ny)) x y) nx ny = comp b := by
  have r : go w h f (flip b x y) nx ny x y = flip b x y x y :=
    go_frame w h f _ _ _ _ _ hn
  rw [flip_eq_upd (comp (go w h f (flip b x y) nx ny)) x y, go_upd w h f _ _ _ _ _ _ hn, ihR]
  have e : (!comp (go w h f (flip b x y) nx ny) x y) = !b x y := by
    simp [comp, r, flip]
  rw [e]
  exact upd_comp_flip b x y

theorem go_undo (w h : Nat) : ∀ (f : Nat) (b : Bits) (x y : Nat), (w - x) + (h - y) ≤ f →
    go w h f (comp (go w h f b x y)) x y = comp b := by
  intro f
  induction f with
  | zero =>
    intros
    rfl
  | succ f ih =>
    intro b x y hf
    by_cases hin : x < w ∧ y < h
    · cases hv : b x y with
      | true =>
        have e1 : go w h (f+1) b x y = go w h f (flip b x y) (x+1) y := by
          simp [go, hin, hv]
        have r : go w h f (flip b x y) (x+1) y x y = flip b x y x y :=
          go_frame w h f _ _ _ _ _ (by omega)
        have e2 : go w h (f+1) (comp (go w h f (flip b x y) (x+1) y)) x y =
            go w h f (flip (comp (go w h f (flip b x y) (x+1) y)) x y) (x+1) y := by
          simp [go, hin, comp, r, flip, hv]
        rw [e1, e2]
        exact undo_step w h f b x y (x+1) y (by omega) (ih _ _ _ (by omega))
      | false =>
        have e1 : go w h (f+1) b x y = go w h f (flip b x y) x (y+1) := by
          simp [go, hin, hv]
        have r : go w h f (flip b x y) x (y+1) x y = flip b x y x y :=
          go_frame w h f _ _ _ _ _ (by omega)
        have e2 : go w h (f+1) (comp (go w h f (flip b x y) x (y+1))) x y =
            go w h f (flip (comp (go w h f (flip b x y) x (y+1))) x y) x (y+1) := by
          simp [go, hin, comp, r, flip, hv]
        rw [e1, e2]
        exact undo_step w h f b x y x (y+1) (by omega) (ih _ _ _ (by omega))
    · simp [go, hin]

theorem comp_comp (b : Bits) : comp (comp b) = b := by
  funext i j
  simp [comp]

/- STATEMENT 2 -/
theorem undo (w h : Nat) (b : Bits) (x y : Nat) :
    pulse w h (comp (pulse w h b x y)) x y = comp b := by
  exact go_undo w h (w+h) b x y (by omega)

theorem leave_undo (w h : Nat) : ∀ (f : Nat) (b : Bits) (x y : Nat),
    leave w h f (comp (go w h f b x y)) x y = leave w h f b x y := by
  intro f
  induction f with
  | zero =>
    intros
    rfl
  | succ f ih =>
    intro b x y
    by_cases hin : x < w ∧ y < h
    · cases hv : b x y with
      | true =>
        have r : go w h f (flip b x y) (x+1) y x y = flip b x y x y :=
          go_frame w h f _ _ _ _ _ (by omega)
        have e1 : go w h (f+1) b x y = go w h f (flip b x y) (x+1) y := by
          simp [go, hin, hv]
        have e2 : leave w h (f+1) (comp (go w h f (flip b x y) (x+1) y)) x y =
            leave w h f (flip (comp (go w h f (flip b x y) (x+1) y)) x y) (x+1) y := by
          simp [leave, hin, comp, r, flip, hv]
        have e3 : leave w h (f+1) b x y = leave w h f (flip b x y) (x+1) y := by
          simp [leave, hin, hv]
        rw [e1, e2, e3, flip_eq_upd (comp (go w h f (flip b x y) (x+1) y)) x y,
          leave_upd w h f _ _ _ _ _ _ (by omega), ih]
      | false =>
        have r : go w h f (flip b x y) x (y+1) x y = flip b x y x y :=
          go_frame w h f _ _ _ _ _ (by omega)
        have e1 : go w h (f+1) b x y = go w h f (flip b x y) x (y+1) := by
          simp [go, hin, hv]
        have e2 : leave w h (f+1) (comp (go w h f (flip b x y) x (y+1))) x y =
            leave w h f (flip (comp (go w h f (flip b x y) x (y+1))) x y) x (y+1) := by
          simp [leave, hin, comp, r, flip, hv]
        have e3 : leave w h (f+1) b x y = leave w h f (flip b x y) x (y+1) := by
          simp [leave, hin, hv]
        rw [e1, e2, e3, flip_eq_upd (comp (go w h f (flip b x y) x (y+1))) x y,
          leave_upd w h f _ _ _ _ _ _ (by omega), ih]
    · simp [leave, hin]

theorem undo_exit (w h : Nat) (b : Bits) (x y : Nat) :
    exit w h (comp (pulse w h b x y)) x y = exit w h b x y := by
  exact leave_undo w h (w+h) b x y

theorem pulse_inverse (w h : Nat) (b : Bits) (x y : Nat) :
    comp (pulse w h (comp (pulse w h b x y)) x y) = b ∧
    pulse w h (comp (pulse w h (comp b) x y)) x y = b := by
  constructor
  · rw [undo, comp_comp]
  · have k := undo w h (comp b) x y
    rw [comp_comp] at k
    exact k

theorem pulse_one_to_one (w h x y : Nat) :
    (∀ b c, pulse w h b x y = pulse w h c x y → b = c) ∧
    (∀ c, ∃ b, pulse w h b x y = c) := by
  constructor
  · intro b c e
    have k := (pulse_inverse w h b x y).1
    rw [e, (pulse_inverse w h c x y).1] at k
    exact k.symm
  · intro c
    exact ⟨comp (pulse w h (comp c) x y), (pulse_inverse w h c x y).2⟩

theorem val_lt (n : Nat) (b : Bits) : val n b < 2^n := by
  induction n with
  | zero => simp [val]
  | succ n ih =>
    have p := Nat.pow_succ 2 n
    simp only [val]
    split <;> omega

theorem val_congr (n : Nat) (b c : Bits) (same : ∀ k, k < n → b 0 k = c 0 k) :
    val n b = val n c := by
  induction n with
  | zero => rfl
  | succ n ih =>
    simp only [val]
    rw [ih (fun k hk => same k (by omega)), same n (by omega)]

theorem val_flip (n i : Nat) (b : Bits) (hi : i < n) :
    val n (flip b 0 i) + (if b 0 i then 0 else 2^i) = val n b + (if b 0 i then 2^i else 0) := by
  induction n with
  | zero => omega
  | succ n ih =>
    simp only [val]
    by_cases e : i = n
    · subst e
      have k : val i (flip b 0 i) = val i b := by
        apply val_congr
        intro k hk
        unfold flip
        rw [if_neg]
        omega
      have t : flip b 0 i 0 i = !b 0 i := by simp [flip]
      rw [k, t]
      cases b 0 i <;> simp
    · have t : flip b 0 i 0 n = b 0 n := by
        unfold flip
        rw [if_neg]
        omega
      have k := ih (by omega)
      rw [t]
      omega

theorem go_adds (n : Nat) : ∀ (f : Nat) (b : Bits) (i : Nat), i ≤ n → (n - i) + 1 ≤ f →
    val n (go 1 n f b 0 i) = (val n b + 2^i) % 2^n := by
  intro f
  induction f with
  | zero =>
    intros
    omega
  | succ f ih =>
    intro b i hi hf
    by_cases e : i = n
    · subst e
      rw [go_out 1 i (f+1) b 0 i (by omega), Nat.add_mod_right, Nat.mod_eq_of_lt (val_lt i b)]
    · have k := val_flip n i b (by omega)
      have lt := val_lt n (flip b 0 i)
      have p := Nat.pow_succ 2 i
      cases hv : b 0 i with
      | true =>
        have e1 : go 1 n (f+1) b 0 i = flip b 0 i := by
          simp only [go]
          rw [if_pos (by omega), hv, if_pos rfl, go_out 1 n f _ 1 i (by omega)]
        rw [hv] at k
        simp at k
        rw [e1, k, Nat.mod_eq_of_lt (by omega)]
      | false =>
        have e1 : go 1 n (f+1) b 0 i = go 1 n f (flip b 0 i) 0 (i+1) := by
          simp only [go]
          rw [if_pos (by omega), hv]
          rfl
        rw [hv] at k
        simp at k
        rw [e1, ih _ _ (by omega) (by omega)]
        have q : val n (flip b 0 i) + 2^(i+1) = val n b + 2^i := by omega
        rw [q]

/- STATEMENT 3 -/
theorem column_adds (n i : Nat) (b : Bits) (hi : i < n) :
    val n (pulse 1 n b 0 i) = (val n b + 2^i) % 2^n := by
  exact go_adds n (1+n) b i (by omega) (by omega)

theorem val_determines (n : Nat) (b c : Bits) (same : val n b = val n c) :
    ∀ k, k < n → b 0 k = c 0 k := by
  induction n with
  | zero =>
    intro k hk
    omega
  | succ n ih =>
    simp only [val] at same
    have l1 := val_lt n b
    have l2 := val_lt n c
    have hb : b 0 n = c 0 n ∧ val n b = val n c := by
      cases h1 : b 0 n <;> cases h2 : c 0 n <;> simp [h1, h2] at same <;>
        first | exact ⟨rfl, same⟩ | (exfalso; omega)
    intro k hk
    by_cases e : k = n
    · subst e
      exact hb.1
    · exact ih hb.2 k (by omega)

theorem go_finds (n : Nat) : ∀ (f : Nat) (b : Bits) (i j : Nat), i ≤ j → j < n → j - i + 1 ≤ f →
    b 0 j = true → (∀ k, i ≤ k → k < j → b 0 k = false) →
    leave 1 n f b 0 i = (1, j) ∧
    go 1 n f b 0 i = fun x k => if x = 0 ∧ i ≤ k ∧ k ≤ j then !b x k else b x k := by
  intro f
  induction f with
  | zero =>
    intros
    omega
  | succ f ih =>
    intro b i j hij hj hf set clear
    by_cases e : i = j
    · subst e
      constructor
      · simp only [leave]
        rw [if_pos (by omega), set, if_pos rfl, leave_out 1 n f _ 1 i (by omega)]
      · simp only [go]
        rw [if_pos (by omega), set, if_pos rfl, go_out 1 n f _ 1 i (by omega)]
        funext x k
        simp only [flip]
        ifs
    · have hv : b 0 i = false := clear i (Nat.le_refl i) (by omega)
      have s1 : flip b 0 i 0 j = true := by
        unfold flip
        rw [if_neg (by omega)]
        exact set
      have c1 : ∀ k, i + 1 ≤ k → k < j → flip b 0 i 0 k = false := by
        intro k h1 h2
        unfold flip
        rw [if_neg (by omega)]
        exact clear k (by omega) h2
      obtain ⟨l, g⟩ := ih (flip b 0 i) (i+1) j (by omega) hj (by omega) s1 c1
      constructor
      · simp only [leave]
        rw [if_pos (by omega), hv]
        exact l
      · simp only [go]
        rw [if_pos (by omega), hv]
        show go 1 n f (flip b 0 i) 0 (i+1) = _
        rw [g]
        funext x k
        simp only [flip]
        ifs

theorem go_finds_none (n : Nat) : ∀ (f : Nat) (b : Bits) (i : Nat), i ≤ n → n - i + 1 ≤ f →
    (∀ k, i ≤ k → k < n → b 0 k = false) →
    leave 1 n f b 0 i = (0, n) ∧
    go 1 n f b 0 i = fun x k => if x = 0 ∧ i ≤ k ∧ k < n then !b x k else b x k := by
  intro f
  induction f with
  | zero =>
    intros
    omega
  | succ f ih =>
    intro b i hi hf clear
    by_cases e : i = n
    · subst e
      constructor
      · rw [leave_out 1 i (f+1) b 0 i (by omega)]
      · rw [go_out 1 i (f+1) b 0 i (by omega)]
        funext x k
        ifs
    · have hv : b 0 i = false := clear i (Nat.le_refl i) (by omega)
      have c1 : ∀ k, i + 1 ≤ k → k < n → flip b 0 i 0 k = false := by
        intro k h1 h2
        unfold flip
        rw [if_neg (by omega)]
        exact clear k (by omega) h2
      obtain ⟨l, g⟩ := ih (flip b 0 i) (i+1) (by omega) (by omega) c1
      constructor
      · simp only [leave]
        rw [if_pos (by omega), hv]
        exact l
      · simp only [go]
        rw [if_pos (by omega), hv]
        show go 1 n f (flip b 0 i) 0 (i+1) = _
        rw [g]
        funext x k
        simp only [flip]
        ifs

theorem column_finds (n i j : Nat) (b : Bits) (hij : i ≤ j) (hj : j < n)
    (set : b 0 j = true) (clear : ∀ k, i ≤ k → k < j → b 0 k = false) :
    exit 1 n b 0 i = (1, j) ∧
    pulse 1 n b 0 i = fun x k => if x = 0 ∧ i ≤ k ∧ k ≤ j then !b x k else b x k := by
  exact go_finds n (1+n) b i j hij hj (by omega) set clear

theorem column_finds_none (n i : Nat) (b : Bits) (hi : i ≤ n)
    (clear : ∀ k, i ≤ k → k < n → b 0 k = false) :
    exit 1 n b 0 i = (0, n) ∧
    pulse 1 n b 0 i = fun x k => if x = 0 ∧ i ≤ k ∧ k < n then !b x k else b x k := by
  exact go_finds_none n (1+n) b i hi (by omega) clear

theorem diag (P : Nat → Nat → Prop)
    (step : ∀ x y, (∀ x' y', x' + y' < x + y → P x' y') → P x y) : ∀ x y, P x y := by
  have all : ∀ n x y, x + y < n → P x y := by
    intro n
    induction n with
    | zero =>
      intros
      omega
    | succ n ih =>
      intro x y hxy
      exact step x y (fun x' y' lt => ih x' y' (by omega))
  intro x y
  exact all (x + y + 1) x y (by omega)

theorem visits_eq (m : Load) (b : Bits) (x y : Nat) :
    visits m b x y =
      m x y + (if 0 < y then north (visits m b x (y-1)) (b x (y-1)) else 0)
            + (if 0 < x then east (visits m b (x-1) y) (b (x-1) y) else 0) := by
  rw [visits]

theorem north_zero (v : Bool) : north 0 v = 0 := by
  cases v <;> rfl

theorem east_zero (v : Bool) : east 0 v = 0 := by
  cases v <;> rfl

theorem odd_add (a b : Nat) : odd (a + b) = (odd a ^^ odd b) := by
  unfold odd
  rcases Nat.mod_two_eq_zero_or_one a with ha | ha <;>
    rcases Nat.mod_two_eq_zero_or_one b with hb | hb <;>
    simp [Nat.add_mod, ha, hb]

theorem north_add (k k' : Nat) (v : Bool) :
    north (k + k') v = north k v + north k' (v ^^ odd k) := by
  unfold odd
  rcases Nat.mod_two_eq_zero_or_one k with hk | hk <;> cases v <;>
    simp [north, hk] <;> omega

theorem east_add (k k' : Nat) (v : Bool) :
    east (k + k') v = east k v + east k' (v ^^ odd k) := by
  unfold odd
  rcases Nat.mod_two_eq_zero_or_one k with hk | hk <;> cases v <;>
    simp [east, hk] <;> omega

-- A site sees nothing if nothing is put in at or west and at or south of it.
theorem visits_zero (m : Load) (b : Bits) : ∀ x y,
    (∀ i j, i ≤ x → j ≤ y → m i j = 0) → visits m b x y = 0 := by
  refine diag (fun x y => (∀ i j, i ≤ x → j ≤ y → m i j = 0) → visits m b x y = 0) ?_
  intro x y ih hm
  have eN : (if 0 < y then north (visits m b x (y-1)) (b x (y-1)) else 0) = 0 := by
    split
    · rw [ih x (y-1) (by omega) (fun i j hi hj => hm i j hi (by omega)), north_zero]
    · rfl
  have eE : (if 0 < x then east (visits m b (x-1) y) (b (x-1) y) else 0) = 0 := by
    split
    · rw [ih (x-1) y (by omega) (fun i j hi hj => hm i j (by omega) hj), east_zero]
    · rfl
  rw [visits_eq, eN, eE, hm x y (Nat.le_refl x) (Nat.le_refl y)]

-- What a site sees depends only on what is at or west and at or south of it.
theorem visits_congr (m m' : Load) (b b' : Bits) : ∀ x y,
    (∀ i j, i ≤ x → j ≤ y → m i j = m' i j) → (∀ i j, i ≤ x → j ≤ y → b i j = b' i j) →
    visits m b x y = visits m' b' x y := by
  refine diag (fun x y => (∀ i j, i ≤ x → j ≤ y → m i j = m' i j) →
    (∀ i j, i ≤ x → j ≤ y → b i j = b' i j) → visits m b x y = visits m' b' x y) ?_
  intro x y ih hm hb
  have eN : (if 0 < y then north (visits m b x (y-1)) (b x (y-1)) else 0) =
      (if 0 < y then north (visits m' b' x (y-1)) (b' x (y-1)) else 0) := by
    split
    · rw [ih x (y-1) (by omega) (fun i j hi hj => hm i j hi (by omega))
        (fun i j hi hj => hb i j hi (by omega)), hb x (y-1) (Nat.le_refl x) (by omega)]
    · rfl
  have eE : (if 0 < x then east (visits m b (x-1) y) (b (x-1) y) else 0) =
      (if 0 < x then east (visits m' b' (x-1) y) (b' (x-1) y) else 0) := by
    split
    · rw [ih (x-1) y (by omega) (fun i j hi hj => hm i j (by omega) hj)
        (fun i j hi hj => hb i j (by omega) hj), hb (x-1) y (by omega) (Nat.le_refl y)]
    · rfl
  rw [visits_eq m b, visits_eq m' b', eN, eE, hm x y (Nat.le_refl x) (Nat.le_refl y)]

-- The state after a load, in the quarter plane.
def after (m : Load) (b : Bits) : Bits := fun x y => b x y ^^ odd (visits m b x y)

-- Pulses seen add up: the second load meets the state the first one left.
theorem visits_add (m m' : Load) (b : Bits) : ∀ x y,
    visits (fun i j => m i j + m' i j) b x y = visits m b x y + visits m' (after m b) x y := by
  refine diag (fun x y => visits (fun i j => m i j + m' i j) b x y =
    visits m b x y + visits m' (after m b) x y) ?_
  intro x y ih
  have eN : (if 0 < y then north (visits (fun i j => m i j + m' i j) b x (y-1)) (b x (y-1)) else 0) =
      (if 0 < y then north (visits m b x (y-1)) (b x (y-1)) else 0) +
      (if 0 < y then north (visits m' (after m b) x (y-1)) (after m b x (y-1)) else 0) := by
    split
    · rw [ih x (y-1) (by omega), north_add]
      rfl
    · rfl
  have eE : (if 0 < x then east (visits (fun i j => m i j + m' i j) b (x-1) y) (b (x-1) y) else 0) =
      (if 0 < x then east (visits m b (x-1) y) (b (x-1) y) else 0) +
      (if 0 < x then east (visits m' (after m b) (x-1) y) (after m b (x-1) y) else 0) := by
    split
    · rw [ih (x-1) y (by omega), east_add]
      rfl
    · rfl
  rw [visits_eq (fun i j => m i j + m' i j) b x y, visits_eq m b x y,
    visits_eq m' (after m b) x y, eN, eE]
  show m x y + m' x y + _ + _ = _
  omega

theorem batch_in (w h : Nat) (m : Load) (b : Bits) (x y : Nat) (hin : x < w ∧ y < h) :
    batch w h m b x y = (b x y ^^ odd (visits m b x y)) := by
  unfold batch
  rw [if_pos hin]

theorem batch_out (w h : Nat) (m : Load) (b : Bits) (x y : Nat) (out : ¬(x < w ∧ y < h)) :
    batch w h m b x y = b x y := by
  unfold batch
  rw [if_neg out]

-- One pulse at (x, y) is the site itself and then one pulse at the next site.
theorem visits_unit (B : Bits) (x y nx ny : Nat)
    (hn : (nx = x + 1 ∧ ny = y ∧ B x y = true) ∨ (nx = x ∧ ny = y + 1 ∧ B x y = false)) :
    ∀ i j, visits (unit x y) B i j = unit x y i j + visits (unit nx ny) (flip B x y) i j := by
  have hn' : (nx = x + 1 ∧ ny = y) ∨ (nx = x ∧ ny = y + 1) := by
    rcases hn with ⟨a, b, _⟩ | ⟨a, b, _⟩
    · exact Or.inl ⟨a, b⟩
    · exact Or.inr ⟨a, b⟩
  have hz : visits (unit nx ny) (flip B x y) x y = 0 := by
    apply visits_zero
    intro i j hi hj
    unfold unit
    rw [if_neg]
    omega
  refine diag (fun i j => visits (unit x y) B i j =
    unit x y i j + visits (unit nx ny) (flip B x y) i j) ?_
  intro i j ih
  have eN : (if 0 < j then north (visits (unit x y) B i (j-1)) (B i (j-1)) else 0) =
      (if i = x ∧ j = y + 1 ∧ B x y = false then 1 else 0) +
      (if 0 < j then north (visits (unit nx ny) (flip B x y) i (j-1)) (flip B x y i (j-1)) else 0) := by
    by_cases hj : 0 < j
    · rw [if_pos hj, if_pos hj, ih i (j-1) (by omega)]
      by_cases hp : i = x ∧ j - 1 = y
      · have hj' : j = y + 1 := by omega
        rw [hp.1, hp.2, hz]
        cases hv : B x y <;> simp [north, unit, flip, hv, hj']
      · have hu : unit x y i (j-1) = 0 := by
          unfold unit
          rw [if_neg hp]
        have hf : flip B x y i (j-1) = B i (j-1) := by
          unfold flip
          rw [if_neg hp]
        have hi : ¬(i = x ∧ j = y + 1 ∧ B x y = false) := by
          intro k
          have k2 := k.2.1
          exact hp ⟨k.1, by omega⟩
        rw [hu, hf, if_neg hi]
        simp
    · have hi : ¬(i = x ∧ j = y + 1 ∧ B x y = false) := by
        intro k
        have k2 := k.2.1
        omega
      rw [if_neg hj, if_neg hj, if_neg hi]
  have eE : (if 0 < i then east (visits (unit x y) B (i-1) j) (B (i-1) j) else 0) =
      (if i = x + 1 ∧ j = y ∧ B x y = true then 1 else 0) +
      (if 0 < i then east (visits (unit nx ny) (flip B x y) (i-1) j) (flip B x y (i-1) j) else 0) := by
    by_cases hi0 : 0 < i
    · rw [if_pos hi0, if_pos hi0, ih (i-1) j (by omega)]
      by_cases hp : i - 1 = x ∧ j = y
      · have hi' : i = x + 1 := by omega
        rw [hp.1, hp.2, hz]
        cases hv : B x y <;> simp [east, unit, flip, hv, hi']
      · have hu : unit x y (i-1) j = 0 := by
          unfold unit
          rw [if_neg hp]
        have hf : flip B x y (i-1) j = B (i-1) j := by
          unfold flip
          rw [if_neg hp]
        have hi : ¬(i = x + 1 ∧ j = y ∧ B x y = true) := by
          intro k
          have k1 := k.1
          exact hp ⟨by omega, k.2.1⟩
        rw [hu, hf, if_neg hi]
        simp
    · have hi : ¬(i = x + 1 ∧ j = y ∧ B x y = true) := by
        intro k
        have k1 := k.1
        omega
      rw [if_neg hi0, if_neg hi0, if_neg hi]
  have eU : unit nx ny i j =
      (if i = x ∧ j = y + 1 ∧ B x y = false then 1 else 0) +
      (if i = x + 1 ∧ j = y ∧ B x y = true then 1 else 0) := by
    unfold unit
    rcases hn with ⟨a, b, c⟩ | ⟨a, b, c⟩
    · subst a
      subst b
      rw [c]
      simp
    · subst a
      subst b
      rw [c]
      simp
  rw [visits_eq (unit x y) B i j, visits_eq (unit nx ny) (flip B x y) i j, eN, eE, eU]
  omega

theorem odd_zero : odd 0 = false := rfl
theorem odd_one : odd 1 = true := rfl

theorem batch_far (w h : Nat) (b : Bits) (x y : Nat) (out : ¬(x < w ∧ y < h)) :
    batch w h (unit x y) b = b := by
  funext i j
  by_cases hin : i < w ∧ j < h
  · rw [batch_in w h _ b i j hin, visits_zero]
    · simp [odd_zero]
    · intro p q hp hq
      unfold unit
      rw [if_neg]
      omega
  · rw [batch_out w h _ b i j hin]

theorem go_batch (w h : Nat) : ∀ (f : Nat) (b : Bits) (x y : Nat), (w - x) + (h - y) ≤ f →
    go w h f b x y = batch w h (unit x y) b := by
  intro f
  induction f with
  | zero =>
    intro b x y hf
    rw [batch_far w h b x y (by omega)]
    rfl
  | succ f ih =>
    intro b x y hf
    by_cases hin : x < w ∧ y < h
    · have step : ∀ nx ny, (nx = x + 1 ∧ ny = y ∧ b x y = true) ∨ (nx = x ∧ ny = y + 1 ∧ b x y = false) →
          go w h f (flip b x y) nx ny = batch w h (unit nx ny) (flip b x y) →
          go w h f (flip b x y) nx ny = batch w h (unit x y) b := by
        intro nx ny hn g
        have hz : visits (unit nx ny) (flip b x y) x y = 0 := by
          apply visits_zero
          intro i j hi hj
          unfold unit
          rw [if_neg]
          have hn' : (nx = x + 1 ∧ ny = y) ∨ (nx = x ∧ ny = y + 1) := by
            rcases hn with ⟨a, b, _⟩ | ⟨a, b, _⟩
            · exact Or.inl ⟨a, b⟩
            · exact Or.inr ⟨a, b⟩
          omega
        rw [g]
        funext i j
        by_cases hij : i < w ∧ j < h
        · rw [batch_in w h _ _ i j hij, batch_in w h _ _ i j hij, visits_unit b x y nx ny hn i j,
            odd_add]
          by_cases hp : i = x ∧ j = y
          · obtain ⟨rfl, rfl⟩ := hp
            rw [hz]
            simp [unit, flip, odd_zero, odd_one]
          · have hu : unit x y i j = 0 := by
              unfold unit
              rw [if_neg hp]
            have hf' : flip b x y i j = b i j := by
              unfold flip
              rw [if_neg hp]
            rw [hu, hf']
            simp [odd_zero]
        · rw [batch_out w h _ _ i j hij, batch_out w h _ _ i j hij]
          unfold flip
          rw [if_neg]
          omega
      cases hv : b x y with
      | true =>
        have e1 : go w h (f+1) b x y = go w h f (flip b x y) (x+1) y := by
          simp [go, hin, hv]
        rw [e1]
        exact step (x+1) y (Or.inl ⟨rfl, rfl, hv⟩) (ih _ _ _ (by omega))
      | false =>
        have e1 : go w h (f+1) b x y = go w h f (flip b x y) x (y+1) := by
          simp [go, hin, hv]
        rw [e1]
        exact step x (y+1) (Or.inr ⟨rfl, rfl, hv⟩) (ih _ _ _ (by omega))
    · rw [go_out w h (f+1) b x y hin, batch_far w h b x y hin]

/- STATEMENT 4 -/
theorem pulse_is_batch (w h : Nat) (b : Bits) (x y : Nat) :
    pulse w h b x y = batch w h (unit x y) b := by
  exact go_batch w h (w+h) b x y (by omega)

theorem batch_add (w h : Nat) (m m' : Load) (b : Bits) :
    batch w h m' (batch w h m b) = batch w h (fun x y => m x y + m' x y) b := by
  funext x y
  by_cases hin : x < w ∧ y < h
  · have hc : visits m' (batch w h m b) x y = visits m' (after m b) x y := by
      apply visits_congr
      · intros
        rfl
      · intro i j hi hj
        exact batch_in w h m b i j (by omega)
    rw [batch_in w h _ _ x y hin, batch_in w h _ _ x y hin, batch_in w h _ _ x y hin, hc,
      visits_add, odd_add, Bool.xor_assoc]
  · rw [batch_out w h _ _ x y hin, batch_out w h _ _ x y hin, batch_out w h _ _ x y hin]

theorem order (w h : Nat) (b : Bits) (x y x' y' : Nat) :
    pulse w h (pulse w h b x y) x' y' = pulse w h (pulse w h b x' y') x y := by
  have e : (fun i j => unit x y i j + unit x' y' i j) = (fun i j => unit x' y' i j + unit x y i j) := by
    funext i j
    exact Nat.add_comm _ _
  rw [pulse_is_batch w h (pulse w h b x y) x' y', pulse_is_batch w h b x y, batch_add,
    pulse_is_batch w h (pulse w h b x' y') x y, pulse_is_batch w h b x' y', batch_add, e]

theorem toNat_or3 (a b c : Bool) (ap : apart a b c = true) :
    (a || b || c).toNat = a.toNat + b.toNat + c.toNat := by
  revert ap
  cases a <;> cases b <;> cases c <;> decide

theorem odd_toNat (a : Bool) : odd a.toNat = a := by
  cases a <;> rfl

theorem north_step (k : Nat) (a v : Bool) :
    north (k + a.toNat) v = north k v + (a && !(v ^^ odd k)).toNat := by
  rw [north_add]
  generalize (v ^^ odd k) = u
  cases a <;> cases u <;> rfl

theorem east_step (k : Nat) (a v : Bool) :
    east (k + a.toNat) v = east k v + (a && (v ^^ odd k)).toNat := by
  rw [east_add]
  generalize (v ^^ odd k) = u
  cases a <;> cases u <;> rfl

-- A bit has turned once for each pulse its site has seen.
theorem seen_bits (w h : Nat) (bits act inj : Nat → Bits) (run : IsRun w h bits act inj) :
    ∀ t x y, bits t x y = (bits 0 x y ^^ odd (count (fun τ => act τ x y) t)) := by
  intro t x y
  induction t with
  | zero => simp [count, odd_zero]
  | succ t ih =>
    rw [run.flips t x y, ih]
    show _ = (bits 0 x y ^^ odd (count (fun τ => act τ x y) t + (act t x y).toNat))
    rw [odd_add, odd_toNat, Bool.xor_assoc]

-- While no two arrive together, each arrival is counted once.
theorem seen_step (w h : Nat) (bits act inj : Nat → Bits) (T : Nat)
    (run : IsRun w h bits act inj)
    (never : ∀ t x y, t < T → x < w → y < h →
      apart (south w h (bits t) (act t) x y) (west w h (bits t) (act t) x y)
        (inj (t+1) x y) = true) :
    ∀ t, t ≤ T → ∀ x y, x < w → y < h →
      count (fun τ => act τ x y) (t+1) = count (fun τ => inj τ x y) (t+1)
        + (if 0 < y then north (count (fun τ => act τ x (y-1)) t) (bits 0 x (y-1)) else 0)
        + (if 0 < x then east (count (fun τ => act τ (x-1) y) t) (bits 0 (x-1) y) else 0) := by
  intro t
  induction t with
  | zero =>
    intro _ x y hx hy
    simp [count, run.first x y, north_zero, east_zero]
  | succ t ih =>
    intro ht x y hx hy
    have i := ih (by omega) x y hx hy
    have ap := never t x y (by omega) hx hy
    have eN : (if 0 < y then north (count (fun τ => act τ x (y-1)) (t+1)) (bits 0 x (y-1)) else 0) =
        (if 0 < y then north (count (fun τ => act τ x (y-1)) t) (bits 0 x (y-1)) else 0) +
        (south w h (bits t) (act t) x y).toNat := by
      by_cases h0 : 0 < y
      · have d : decide (x < w ∧ 0 < y ∧ y < h) = true := decide_eq_true ⟨hx, h0, hy⟩
        rw [if_pos h0, if_pos h0]
        show north (count (fun τ => act τ x (y-1)) t + (act t x (y-1)).toNat) _ = _
        rw [north_step, ← seen_bits w h bits act inj run t x (y-1)]
        unfold south
        rw [d, Bool.true_and]
      · have d : decide (x < w ∧ 0 < y ∧ y < h) = false :=
          decide_eq_false (fun k => h0 k.2.1)
        rw [if_neg h0, if_neg h0]
        unfold south
        rw [d]
        rfl
    have eE : (if 0 < x then east (count (fun τ => act τ (x-1) y) (t+1)) (bits 0 (x-1) y) else 0) =
        (if 0 < x then east (count (fun τ => act τ (x-1) y) t) (bits 0 (x-1) y) else 0) +
        (west w h (bits t) (act t) x y).toNat := by
      by_cases h0 : 0 < x
      · have d : decide (0 < x ∧ x < w ∧ y < h) = true := decide_eq_true ⟨h0, hx, hy⟩
        rw [if_pos h0, if_pos h0]
        show east (count (fun τ => act τ (x-1) y) t + (act t (x-1) y).toNat) _ = _
        rw [east_step, ← seen_bits w h bits act inj run t (x-1) y]
        unfold west
        rw [d, Bool.true_and]
      · have d : decide (0 < x ∧ x < w ∧ y < h) = false :=
          decide_eq_false (fun k => h0 k.1)
        rw [if_neg h0, if_neg h0]
        unfold west
        rw [d]
        rfl
    have c1 : count (fun τ => act τ x y) (t+1+1) =
        count (fun τ => act τ x y) (t+1) + (act (t+1) x y).toNat := rfl
    have c2 : count (fun τ => inj τ x y) (t+1+1) =
        count (fun τ => inj τ x y) (t+1) + (inj (t+1) x y).toNat := rfl
    rw [c1, c2, eN, eE, run.moves t x y, toNat_or3 _ _ _ ap, i]
    omega

-- At rest, what each site has seen is what the count says.
theorem seen_is_visits (w h : Nat) (bits act inj : Nat → Bits) (T : Nat)
    (run : IsRun w h bits act inj)
    (never : ∀ t x y, t < T → x < w → y < h →
      apart (south w h (bits t) (act t) x y) (west w h (bits t) (act t) x y)
        (inj (t+1) x y) = true)
    (rest : ∀ x y, x < w → y < h → act T x y = false) :
    ∀ x y, x < w → y < h → count (fun τ => act τ x y) T =
      visits (fun i j => count (fun t => inj t i j) (T+1)) (bits 0) x y := by
  refine diag (fun x y => x < w → y < h → count (fun τ => act τ x y) T =
    visits (fun i j => count (fun t => inj t i j) (T+1)) (bits 0) x y) ?_
  intro x y ih hx hy
  have s := seen_step w h bits act inj T run never T (Nat.le_refl T) x y hx hy
  have c1 : count (fun τ => act τ x y) (T+1) =
      count (fun τ => act τ x y) T + (act T x y).toNat := rfl
  have z : (false).toNat = 0 := rfl
  rw [c1, rest x y hx hy, z, Nat.add_zero] at s
  have eN : (if 0 < y then north (count (fun τ => act τ x (y-1)) T) (bits 0 x (y-1)) else 0) =
      (if 0 < y then north (visits (fun i j => count (fun t => inj t i j) (T+1)) (bits 0) x (y-1))
        (bits 0 x (y-1)) else 0) := by
    split
    · rw [ih x (y-1) (by omega) hx (by omega)]
    · rfl
  have eE : (if 0 < x then east (count (fun τ => act τ (x-1) y) T) (bits 0 (x-1) y) else 0) =
      (if 0 < x then east (visits (fun i j => count (fun t => inj t i j) (T+1)) (bits 0) (x-1) y)
        (bits 0 (x-1) y) else 0) := by
    split
    · rw [ih (x-1) y (by omega) (by omega) hy]
    · rfl
  rw [visits_eq, ← eN, ← eE]
  exact s

/- STATEMENT 4T -/
theorem timing_free (w h : Nat) (bits act inj : Nat → Bits) (T : Nat)
    (run : IsRun w h bits act inj)
    (never : ∀ t x y, t < T → x < w → y < h →
      apart (south w h (bits t) (act t) x y) (west w h (bits t) (act t) x y)
        (inj (t+1) x y) = true)
    (rest : ∀ x y, x < w → y < h → act T x y = false) :
    ∀ x y, x < w → y < h →
      bits T x y = batch w h (fun i j => count (fun t => inj t i j) (T+1)) (bits 0) x y := by
  intro x y hx hy
  rw [batch_in w h _ _ x y ⟨hx, hy⟩, ← seen_is_visits w h bits act inj T run never rest x y hx hy]
  exact seen_bits w h bits act inj run T x y

theorem south_true (w h : Nat) (b a : Bits) (x y : Nat) (k : south w h b a x y = true) :
    (x < w ∧ 0 < y ∧ y < h) ∧ a x (y-1) = true ∧ b x (y-1) = false := by
  unfold south at k
  simp only [Bool.and_eq_true, decide_eq_true_eq, Bool.not_eq_true'] at k
  exact ⟨k.1.1, k.1.2, k.2⟩

theorem west_true (w h : Nat) (b a : Bits) (x y : Nat) (k : west w h b a x y = true) :
    (0 < x ∧ x < w ∧ y < h) ∧ a (x-1) y = true ∧ b (x-1) y = true := by
  unfold west at k
  simp only [Bool.and_eq_true, decide_eq_true_eq] at k
  exact ⟨k.1.1, k.1.2, k.2⟩

-- One pulse put in: one site at most is active, a step further each tick.
theorem one_at_a_time (w h : Nat) (bits act inj : Nat → Bits) (px py : Nat)
    (run : IsRun w h bits act inj) (inside : px < w ∧ py < h)
    (one : ∀ t x y, inj t x y = decide (t = 0 ∧ x = px ∧ y = py)) : ∀ t,
    (∀ x y, act t x y = true → x < w ∧ y < h ∧ x + y = px + py + t) ∧
    (∀ x y x' y', act t x y = true → act t x' y' = true → x = x' ∧ y = y') := by
  intro t
  induction t with
  | zero =>
    constructor
    · intro x y ha
      rw [run.first, one, decide_eq_true_eq] at ha
      omega
    · intro x y x' y' ha ha'
      rw [run.first, one, decide_eq_true_eq] at ha ha'
      omega
  | succ t ih =>
    obtain ⟨i1, i2⟩ := ih
    have src : ∀ x y, act (t+1) x y = true →
        south w h (bits t) (act t) x y = true ∨ west w h (bits t) (act t) x y = true := by
      intro x y ha
      have j : inj (t+1) x y = false := by
        rw [one]
        exact decide_eq_false (by omega)
      rw [run.moves t x y, j, Bool.or_false, Bool.or_eq_true] at ha
      exact ha
    constructor
    · intro x y ha
      rcases src x y ha with k | k
      · obtain ⟨g, a, _⟩ := south_true w h _ _ x y k
        have p := i1 x (y-1) a
        omega
      · obtain ⟨g, a, _⟩ := west_true w h _ _ x y k
        have p := i1 (x-1) y a
        omega
    · intro x y x' y' ha ha'
      rcases src x y ha with k | k <;> rcases src x' y' ha' with k' | k'
      · obtain ⟨g, a, _⟩ := south_true w h _ _ x y k
        obtain ⟨g', a', _⟩ := south_true w h _ _ x' y' k'
        have p := i2 _ _ _ _ a a'
        omega
      · obtain ⟨g, a, v⟩ := south_true w h _ _ x y k
        obtain ⟨g', a', v'⟩ := west_true w h _ _ x' y' k'
        have p := i2 _ _ _ _ a a'
        rw [p.1, p.2, v'] at v
        cases v
      · obtain ⟨g, a, v⟩ := west_true w h _ _ x y k
        obtain ⟨g', a', v'⟩ := south_true w h _ _ x' y' k'
        have p := i2 _ _ _ _ a a'
        rw [p.1, p.2, v'] at v
        cases v
      · obtain ⟨g, a, _⟩ := west_true w h _ _ x y k
        obtain ⟨g', a', _⟩ := west_true w h _ _ x' y' k'
        have p := i2 _ _ _ _ a a'
        omega

theorem count_one (c : Prop) [Decidable c] : ∀ n,
    count (fun t => decide (t = 0 ∧ c)) (n+1) = if c then 1 else 0 := by
  intro n
  induction n with
  | zero =>
    by_cases hc : c <;> simp [count, hc]
  | succ n ih =>
    have e : count (fun t => decide (t = 0 ∧ c)) (n+1+1) =
        count (fun t => decide (t = 0 ∧ c)) (n+1) + (decide (n+1 = 0 ∧ c)).toNat := rfl
    have z : decide (n+1 = 0 ∧ c) = false := decide_eq_false (by omega)
    rw [e, ih, z]
    rfl

theorem one_pulse (w h : Nat) (bits act inj : Nat → Bits) (px py : Nat)
    (run : IsRun w h bits act inj) (inside : px < w ∧ py < h)
    (one : ∀ t x y, inj t x y = decide (t = 0 ∧ x = px ∧ y = py)) :
    ∀ x y, x < w → y < h → bits (w+h) x y = pulse w h (bits 0) px py x y := by
  have inv := one_at_a_time w h bits act inj px py run inside one
  have rest : ∀ x y, x < w → y < h → act (w+h) x y = false := by
    intro x y hx hy
    cases ha : act (w+h) x y with
    | false => rfl
    | true =>
      have p := (inv (w+h)).1 x y ha
      omega
  have never : ∀ t x y, t < w+h → x < w → y < h →
      apart (south w h (bits t) (act t) x y) (west w h (bits t) (act t) x y)
        (inj (t+1) x y) = true := by
    intro t x y _ hx hy
    have j : inj (t+1) x y = false := by
      rw [one]
      exact decide_eq_false (by omega)
    have nb : ¬(south w h (bits t) (act t) x y = true ∧ west w h (bits t) (act t) x y = true) := by
      intro k
      obtain ⟨g, a, _⟩ := south_true w h _ _ x y k.1
      obtain ⟨g', a', _⟩ := west_true w h _ _ x y k.2
      have p := (inv t).2 _ _ _ _ a a'
      omega
    rw [j]
    revert nb
    generalize south w h (bits t) (act t) x y = a
    generalize west w h (bits t) (act t) x y = b
    cases a <;> cases b <;> simp [apart]
  have load : (fun i j => count (fun t => inj t i j) (w+h+1)) = unit px py := by
    funext i j
    have e : (fun t => inj t i j) = (fun t => decide (t = 0 ∧ (i = px ∧ j = py))) := by
      funext t
      rw [one]
    rw [e, count_one]
    rfl
  intro x y hx hy
  rw [timing_free w h bits act inj (w+h) run never rest x y hx hy, load, ← pulse_is_batch]

/- STATEMENT 5 -/
-- A wire from (xs, ys) to (xd, yd), one pulse put in at (xi, yi). In a run
-- that comes to rest with no two pulses arriving together the wire has
-- fired k times, where k is the number of pulses its source saw.
def wireLoad (xi yi xd yd k : Nat) : Load :=
  fun x y => unit xi yi x y + k * unit xd yd x y

-- One pulse passes a site once at most.
theorem visits_unit_le (i j : Nat) : ∀ (k x y : Nat) (B : Bits),
    i + j < x + y + k → visits (unit x y) B i j ≤ 1 := by
  intro k
  induction k with
  | zero =>
    intro x y B hk
    rw [visits_zero]
    · omega
    · intro p q hp hq
      unfold unit
      rw [if_neg]
      omega
  | succ k ih =>
    intro x y B hk
    have step : ∀ nx ny, nx + ny = x + y + 1 →
        (nx = x + 1 ∧ ny = y ∧ B x y = true) ∨ (nx = x ∧ ny = y + 1 ∧ B x y = false) →
        visits (unit x y) B i j ≤ 1 := by
      intro nx ny hs hn
      rw [visits_unit B x y nx ny hn i j]
      have p := ih nx ny (flip B x y) (by omega)
      by_cases hp : i = x ∧ j = y
      · have hz : visits (unit nx ny) (flip B x y) i j = 0 := by
          apply visits_zero
          intro p q hp' hq'
          unfold unit
          rw [if_neg]
          omega
        rw [hz]
        unfold unit
        split <;> omega
      · have hu : unit x y i j = 0 := by
          unfold unit
          rw [if_neg hp]
        omega
    cases hv : B x y with
    | true => exact step (x+1) y (by omega) (Or.inl ⟨rfl, rfl, hv⟩)
    | false => exact step x (y+1) (by omega) (Or.inr ⟨rfl, rfl, hv⟩)

-- The undoing pulse passes a site exactly if the pulse did.
theorem back_parity (w h : Nat) (b : Bits) (xi yi xs ys : Nat) (inside : xs < w ∧ ys < h) :
    odd (visits (unit xi yi) (comp (pulse w h b xi yi)) xs ys) =
      odd (visits (unit xi yi) b xs ys) := by
  have h1 := congrFun (congrFun (pulse_is_batch w h b xi yi) xs) ys
  rw [batch_in w h _ _ xs ys inside] at h1
  have h2 := congrFun (congrFun (pulse_is_batch w h (comp (pulse w h b xi yi)) xi yi) xs) ys
  rw [undo, batch_in w h _ _ xs ys inside] at h2
  simp only [comp] at h2
  rw [h1] at h2
  revert h2
  generalize odd (visits (unit xi yi) (comp (pulse w h b xi yi)) xs ys) = p
  generalize odd (visits (unit xi yi) b xs ys) = q
  cases b xs ys <;> cases p <;> cases q <;> simp

theorem batch_none (w h : Nat) (xd yd : Nat) (B : Bits) :
    batch w h (fun x y => 0 * unit xd yd x y) B = B := by
  funext i j
  by_cases hin : i < w ∧ j < h
  · rw [batch_in w h _ _ i j hin, visits_zero]
    · simp [odd_zero]
    · intro p q _ _
      exact Nat.zero_mul _
  · rw [batch_out w h _ _ i j hin]

theorem batch_once (w h : Nat) (xd yd : Nat) (B : Bits) :
    batch w h (fun x y => 1 * unit xd yd x y) B = pulse w h B xd yd := by
  have e : (fun x y => 1 * unit xd yd x y) = unit xd yd := by
    funext x y
    exact Nat.one_mul _
  rw [e, pulse_is_batch]

-- The wire's pulses, k of them, go in after the first pulse has passed.
theorem wire_split (w h xi yi xd yd k : Nat) (b : Bits) :
    batch w h (wireLoad xi yi xd yd k) b =
      batch w h (fun x y => k * unit xd yd x y) (pulse w h b xi yi) := by
  rw [pulse_is_batch, batch_add]
  rfl

-- They change nothing that is not at or east and at or north of the destination.
theorem wire_frame (w h xd yd k : Nat) (B : Bits) (i j : Nat) (off : ¬(xd ≤ i ∧ yd ≤ j)) :
    batch w h (fun x y => k * unit xd yd x y) B i j = B i j := by
  by_cases hin : i < w ∧ j < h
  · rw [batch_in w h _ _ i j hin, visits_zero]
    · simp [odd_zero]
    · intro p q hp hq
      have hu : unit xd yd p q = 0 := by
        unfold unit
        rw [if_neg]
        omega
      show k * unit xd yd p q = 0
      rw [hu]
      rfl
  · rw [batch_out w h _ _ i j hin]

theorem wire_count (xi yi xs ys xd yd k : Nat) (b : Bits) (noLoop : ¬(xd ≤ xs ∧ yd ≤ ys)) :
    visits (wireLoad xi yi xd yd k) b xs ys = visits (unit xi yi) b xs ys := by
  apply visits_congr
  · intro i j hi hj
    have hu : unit xd yd i j = 0 := by
      unfold unit
      rw [if_neg]
      omega
    show unit xi yi i j + k * unit xd yd i j = unit xi yi i j
    rw [hu]
    rfl
  · intros
    rfl

theorem wire_keeps (w h xi yi xs ys xd yd : Nat) (inside : xs < w ∧ ys < h)
    (noLoop : ¬ (xd ≤ xs ∧ yd ≤ ys)) (b c : Bits) (kb kc : Nat)
    (fb : kb = visits (wireLoad xi yi xd yd kb) b xs ys)
    (fc : kc = visits (wireLoad xi yi xd yd kc) c xs ys)
    (same : batch w h (wireLoad xi yi xd yd kb) b = batch w h (wireLoad xi yi xd yd kc) c) :
    b = c := by
  rw [wire_count xi yi xs ys xd yd kb b noLoop] at fb
  rw [wire_count xi yi xs ys xd yd kc c noLoop] at fc
  have lb : kb ≤ 1 := by
    rw [fb]
    exact visits_unit_le xs ys (xs + ys + 1) xi yi b (by omega)
  have lc : kc ≤ 1 := by
    rw [fc]
    exact visits_unit_le xs ys (xs + ys + 1) xi yi c (by omega)
  rw [wire_split, wire_split] at same
  have agree : ∀ i j, i ≤ xs → j ≤ ys →
      comp (pulse w h b xi yi) i j = comp (pulse w h c xi yi) i j := by
    intro i j hi hj
    have off : ¬(xd ≤ i ∧ yd ≤ j) := by omega
    have e := congrFun (congrFun same i) j
    rw [wire_frame w h xd yd kb _ i j off, wire_frame w h xd yd kc _ i j off] at e
    show (!pulse w h b xi yi i j) = !pulse w h c xi yi i j
    rw [e]
  have par : odd kb = odd kc := by
    rw [fb, fc, ← back_parity w h b xi yi xs ys inside, ← back_parity w h c xi yi xs ys inside,
      visits_congr (unit xi yi) (unit xi yi) _ _ xs ys (fun _ _ _ _ => rfl) agree]
  have e : kb = kc := by
    unfold odd at par
    have hb : kb = 0 ∨ kb = 1 := by omega
    have hc : kc = 0 ∨ kc = 1 := by omega
    rcases hb with k | k <;> rcases hc with k' | k'
    · rw [k, k']
    · rw [k, k'] at par
      simp at par
    · rw [k, k'] at par
      simp at par
    · rw [k, k']
  have mid : pulse w h b xi yi = pulse w h c xi yi := by
    rw [e] at same
    have hc : kc = 0 ∨ kc = 1 := by omega
    rcases hc with k | k
    · rw [k, batch_none, batch_none] at same
      exact same
    · rw [k, batch_once, batch_once] at same
      exact (pulse_one_to_one w h xd yd).1 _ _ same
  exact (pulse_one_to_one w h xi yi).1 _ _ mid

-- Every site from d up holds 1: the pulse turns d and leaves. The wire never fires.
theorem column_set (n d : Nat) (hd : d < n) : ∀ y,
    visits (wireLoad 0 d 0 d 0) (fun x k => decide (x = 0 ∧ d ≤ k ∧ k < n)) 0 y =
      if y = d then 1 else 0 := by
  intro y
  induction y with
  | zero =>
    rw [visits_eq, if_neg (by omega), if_neg (by omega)]
    simp [wireLoad, unit]
  | succ y ih =>
    rw [visits_eq, if_pos (by omega), if_neg (by omega), Nat.add_sub_cancel, ih]
    by_cases e : y = d
    · subst e
      simp [wireLoad, unit, north, hd]
    · have e' : ¬(y + 1 = d) ∨ y + 1 = d := by omega
      rcases e' with e' | e' <;> simp [wireLoad, unit, north_zero, e, e']

-- Every site holds 0: the pulse runs off the top, the wire fires once, and
-- the second pulse turns d back and leaves.
theorem column_clear (d : Nat) : ∀ y,
    visits (wireLoad 0 d 0 d 1) (fun _ _ => false) 0 y =
      if y < d then 0 else if y = d then 2 else 1 := by
  intro y
  induction y with
  | zero =>
    rw [visits_eq, if_neg (by omega), if_neg (by omega)]
    by_cases e : 0 = d
    · subst e
      simp [wireLoad, unit]
    · have l : 0 < d := by omega
      simp [wireLoad, unit, e, l]
  | succ y ih =>
    rw [visits_eq, if_pos (by omega), if_neg (by omega), Nat.add_sub_cancel, ih]
    by_cases l : y < d
    · by_cases e : y + 1 = d
      · subst e
        simp [wireLoad, unit, north]
      · have l' : y + 1 < d := by omega
        simp [wireLoad, unit, north, l, l', e]
    · by_cases e : y = d
      · subst e
        simp [wireLoad, unit, north]
      · have n1 : ¬(y + 1 < d) := by omega
        have n2 : ¬(y + 1 = d) := by omega
        simp [wireLoad, unit, north, l, e, n1, n2]

theorem wire_forgets_column (n d s : Nat) (hds : d < s) (hs : s < n) :
    ∃ b c : Bits, ∃ kb kc : Nat, b 0 d ≠ c 0 d ∧
      kb = visits (wireLoad 0 d 0 d kb) b 0 s ∧
      kc = visits (wireLoad 0 d 0 d kc) c 0 s ∧
      batch 1 n (wireLoad 0 d 0 d kb) b = batch 1 n (wireLoad 0 d 0 d kc) c := by
  have hd : d < n := by omega
  refine ⟨fun x k => decide (x = 0 ∧ d ≤ k ∧ k < n), fun _ _ => false, 0, 1, ?_, ?_, ?_, ?_⟩
  · simp [hd]
  · rw [column_set n d hd s, if_neg (by omega)]
  · rw [column_clear d s, if_neg (by omega), if_neg (by omega)]
  · funext x y
    by_cases hin : x < 1 ∧ y < n
    · have x0 : x = 0 := by omega
      subst x0
      rw [batch_in 1 n _ _ 0 y hin, batch_in 1 n _ _ 0 y hin, column_set n d hd y,
        column_clear d y]
      by_cases l : y < d
      · have e : ¬(y = d) := by omega
        have g : ¬(d ≤ y) := by omega
        simp [l, e, g, odd_zero]
      · by_cases e : y = d
        · subst e
          simp [hd, odd]
        · have g : d ≤ y := by omega
          simp [l, e, g, hin.2, odd]
    · rw [batch_out 1 n _ _ x y hin, batch_out 1 n _ _ x y hin]
      apply decide_eq_false
      omega

/- ADDITIONS, made after the statements above were frozen and proved. -/

theorem count_quiet (p : Nat → Bool) (n : Nat) : ∀ m, n ≤ m →
    (∀ t, n ≤ t → t < m → p t = false) → count p m = count p n := by
  intro m
  induction m with
  | zero =>
    intro hn _
    have e : n = 0 := by omega
    rw [e]
  | succ m ih =>
    intro hn q
    by_cases e : n = m + 1
    · rw [e]
    · have c : count p (m+1) = count p m + (p m).toNat := rfl
      rw [c, q m (by omega) (by omega), ih (by omega) (fun t h1 h2 => q t h1 (by omega))]
      rfl

theorem count_wire (c d : Prop) [Decidable c] [Decidable d] (L : Nat) (pos : 0 < L)
    (a : Nat → Bool) : ∀ n,
    count (fun t => decide (t = 0 ∧ c) || (decide (d ∧ L ≤ t) && a (t - L))) (n+1) =
      (if c then 1 else 0) + (if d then count a (n + 1 - L) else 0) := by
  intro n
  induction n with
  | zero =>
    have z : 0 + 1 - L = 0 := by omega
    have f : decide (d ∧ L ≤ 0) = false := decide_eq_false (by omega)
    rw [z]
    show (0 + (decide (0 = 0 ∧ c) || (decide (d ∧ L ≤ 0) && a (0 - L))).toNat) = _
    rw [f]
    by_cases hc : c <;> by_cases hd : d <;> simp [hc, hd, count]
  | succ n ih =>
    have e : count (fun t => decide (t = 0 ∧ c) || (decide (d ∧ L ≤ t) && a (t - L))) (n+1+1) =
        count (fun t => decide (t = 0 ∧ c) || (decide (d ∧ L ≤ t) && a (t - L))) (n+1) +
        (decide (n+1 = 0 ∧ c) || (decide (d ∧ L ≤ n+1) && a (n+1-L))).toNat := rfl
    have z : decide (n+1 = 0 ∧ c) = false := decide_eq_false (by omega)
    rw [e, ih, z, Bool.false_or]
    by_cases hd : d
    · by_cases hl : L ≤ n + 1
      · have s : n + 1 + 1 - L = (n + 1 - L) + 1 := by omega
        have t : decide (d ∧ L ≤ n+1) = true := decide_eq_true ⟨hd, hl⟩
        rw [s, t, if_pos hd, if_pos hd, Bool.true_and]
        show _ = _ + (count a (n+1-L) + (a (n+1-L)).toNat)
        omega
      · have s : n + 1 + 1 - L = 0 := by omega
        have s' : n + 1 - L = 0 := by omega
        have t : decide (d ∧ L ≤ n+1) = false := decide_eq_false (fun k => hl k.2)
        rw [s, s', t]
        rfl
    · have t : decide (d ∧ L ≤ n+1) = false := decide_eq_false (fun k => hd k.1)
      rw [t, if_neg hd, if_neg hd]
      rfl

-- From a run to its count. One pulse put in at (xi, yi) on tick 0, and a
-- standing wire of delay L from (xs, ys) to (xd, yd). If no two pulses
-- arrive together up to tick T, nothing is active on tick T and the source
-- was not active in the last L ticks, then the state on tick T is the batch
-- of the pulse and k pulses at the destination, and k is what the source saw.
theorem wire_run (w h : Nat) (bits act inj : Nat → Bits) (T L xi yi xs ys xd yd : Nat)
    (run : IsRun w h bits act inj) (pos : 0 < L) (inside : xs < w ∧ ys < h)
    (wire : ∀ t x y, inj t x y =
      (decide (t = 0 ∧ x = xi ∧ y = yi) ||
        (decide ((x = xd ∧ y = yd) ∧ L ≤ t) && act (t - L) xs ys)))
    (never : ∀ t x y, t < T → x < w → y < h →
      apart (south w h (bits t) (act t) x y) (west w h (bits t) (act t) x y)
        (inj (t+1) x y) = true)
    (rest : ∀ x y, x < w → y < h → act T x y = false)
    (quiet : ∀ t, T < t + L → t < T → act t xs ys = false) :
    ∃ k, k = visits (wireLoad xi yi xd yd k) (bits 0) xs ys ∧
      ∀ x y, x < w → y < h → bits T x y = batch w h (wireLoad xi yi xd yd k) (bits 0) x y := by
  have load : (fun i j => count (fun t => inj t i j) (T+1)) =
      wireLoad xi yi xd yd (count (fun t => act t xs ys) (T + 1 - L)) := by
    funext i j
    have e : (fun t => inj t i j) = (fun t => decide (t = 0 ∧ (i = xi ∧ j = yi)) ||
        (decide ((i = xd ∧ j = yd) ∧ L ≤ t) && (fun t => act t xs ys) (t - L))) := by
      funext t
      rw [wire]
    have cw := count_wire (i = xi ∧ j = yi) (i = xd ∧ j = yd) L pos (fun t => act t xs ys) T
    rw [e]
    refine cw.trans ?_
    unfold wireLoad unit
    by_cases hd : i = xd ∧ j = yd <;> simp [hd]
  have kq : count (fun t => act t xs ys) T = count (fun t => act t xs ys) (T + 1 - L) :=
    count_quiet _ (T + 1 - L) T (by omega) (fun t h1 h2 => quiet t (by omega) h2)
  refine ⟨count (fun t => act t xs ys) (T + 1 - L), ?_, ?_⟩
  · rw [← load, ← kq]
    exact seen_is_visits w h bits act inj T run never rest xs ys inside.1 inside.2
  · intro x y hx hy
    rw [← load]
    exact timing_free w h bits act inj T run never rest x y hx hy


/- WHEN A WIRE FORGETS. Statements frozen in journal/native_forget.md. -/

-- The count a run takes: the least k that is what the source saw.
def Fires (xi yi xs ys xd yd : Nat) (b : Bits) (k : Nat) : Prop :=
  k = visits (wireLoad xi yi xd yd k) b xs ys ∧
    ∀ j, j < k → j ≠ visits (wireLoad xi yi xd yd j) b xs ys

-- A pulse sees only the bits at or east and at or north of where it goes in.
theorem visits_ahead (p q : Nat) (B B' : Bits)
    (same : ∀ i j, p ≤ i → q ≤ j → B i j = B' i j) :
    ∀ x y, visits (unit p q) B x y = visits (unit p q) B' x y := by
  have none : ∀ (C : Bits) x y, ¬(p ≤ x ∧ q ≤ y) → visits (unit p q) C x y = 0 := by
    intro C x y off
    apply visits_zero
    intro i j hi hj
    unfold unit
    rw [if_neg]
    omega
  refine diag (fun x y => visits (unit p q) B x y = visits (unit p q) B' x y) ?_
  intro x y ih
  have eN : (if 0 < y then north (visits (unit p q) B x (y-1)) (B x (y-1)) else 0) =
      (if 0 < y then north (visits (unit p q) B' x (y-1)) (B' x (y-1)) else 0) := by
    split
    · by_cases on : p ≤ x ∧ q ≤ y - 1
      · rw [ih x (y-1) (by omega), same x (y-1) on.1 on.2]
      · rw [none B _ _ on, none B' _ _ on, north_zero, north_zero]
    · rfl
  have eE : (if 0 < x then east (visits (unit p q) B (x-1) y) (B (x-1) y) else 0) =
      (if 0 < x then east (visits (unit p q) B' (x-1) y) (B' (x-1) y) else 0) := by
    split
    · by_cases on : p ≤ x - 1 ∧ q ≤ y
      · rw [ih (x-1) y (by omega), same (x-1) y on.1 on.2]
      · rw [none B _ _ on, none B' _ _ on, east_zero, east_zero]
    · rfl
  rw [visits_eq _ B, visits_eq _ B', eN, eE]

theorem unit_off (p q x y : Nat) (B : Bits) (off : ¬(p ≤ x ∧ q ≤ y)) :
    visits (unit p q) B x y = 0 := by
  apply visits_zero
  intro i j hi hj
  unfold unit
  rw [if_neg]
  omega

theorem flip_other (B : Bits) (x y i j : Nat) (h : ¬(i = x ∧ j = y)) : flip B x y i j = B i j := by
  unfold flip
  rw [if_neg h]

theorem step_north (B : Bits) (x y i j : Nat) (v : B x y = false) (other : ¬(i = x ∧ j = y)) :
    visits (unit x y) B i j = visits (unit x (y+1)) B i j := by
  rw [visits_unit B x y x (y+1) (Or.inr ⟨rfl, rfl, v⟩) i j]
  have u : unit x y i j = 0 := by
    unfold unit
    rw [if_neg other]
  rw [u, Nat.zero_add]
  exact visits_ahead x (y+1) _ _ (fun a c _ hc => flip_other B x y a c (by omega)) i j

theorem step_east (B : Bits) (x y i j : Nat) (v : B x y = true) (other : ¬(i = x ∧ j = y)) :
    visits (unit x y) B i j = visits (unit (x+1) y) B i j := by
  rw [visits_unit B x y (x+1) y (Or.inl ⟨rfl, rfl, v⟩) i j]
  have u : unit x y i j = 0 := by
    unfold unit
    rw [if_neg other]
  rw [u, Nat.zero_add]
  exact visits_ahead (x+1) y _ _ (fun a c ha _ => flip_other B x y a c (by omega)) i j

theorem visits_here (B : Bits) (x y : Nat) : visits (unit x y) B x y = 1 := by
  have u : unit x y x y = 1 := by
    unfold unit
    rw [if_pos ⟨rfl, rfl⟩]
  cases v : B x y with
  | true =>
    rw [visits_unit B x y (x+1) y (Or.inl ⟨rfl, rfl, v⟩) x y, u, unit_off _ _ _ _ _ (by omega)]
  | false =>
    rw [visits_unit B x y x (y+1) (Or.inr ⟨rfl, rfl, v⟩) x y, u, unit_off _ _ _ _ _ (by omega)]

theorem north_run (B : Bits) (x i j : Nat) : ∀ n y,
    (∀ t, y ≤ t → t < y + n → B x t = false) →
    (∀ t, y ≤ t → t < y + n → ¬(i = x ∧ j = t)) →
    visits (unit x y) B i j = visits (unit x (y+n)) B i j := by
  intro n
  induction n with
  | zero =>
    intros
    rfl
  | succ n ih =>
    intro y v o
    rw [step_north B x y i j (v y (by omega) (by omega)) (o y (by omega) (by omega)),
      ih (y+1) (fun t h1 h2 => v t (by omega) (by omega)) (fun t h1 h2 => o t (by omega) (by omega))]
    have e : y + 1 + n = y + (n + 1) := by omega
    rw [e]

theorem east_run (B : Bits) (y i j : Nat) : ∀ n x,
    (∀ t, x ≤ t → t < x + n → B t y = true) →
    (∀ t, x ≤ t → t < x + n → ¬(i = t ∧ j = y)) →
    visits (unit x y) B i j = visits (unit (x+n) y) B i j := by
  intro n
  induction n with
  | zero =>
    intros
    rfl
  | succ n ih =>
    intro x v o
    rw [step_east B x y i j (v x (by omega) (by omega)) (o x (by omega) (by omega)),
      ih (x+1) (fun t h1 h2 => v t (by omega) (by omega)) (fun t h1 h2 => o t (by omega) (by omega))]
    have e : x + 1 + n = x + (n + 1) := by omega
    rw [e]

-- East along a row, then north up a column, to (mx, my). Nothing of it is (i, j).
theorem corner_run (B : Bits) (x y mx my i j : Nat) (hx : x ≤ mx) (hy : y ≤ my)
    (row : ∀ t, x ≤ t → t < mx → B t y = true) (col : ∀ t, y ≤ t → t < my → B mx t = false)
    (oi : mx ≤ i) (oj : my ≤ j) :
    visits (unit x y) B i j = visits (unit mx my) B i j := by
  have e1 := east_run B y i j (mx - x) x (fun t h1 h2 => row t h1 (by omega)) (fun t _ h2 => by omega)
  have e2 := north_run B mx i j (my - y) y (fun t h1 h2 => col t h1 (by omega)) (fun t _ h2 => by omega)
  have a : x + (mx - x) = mx := by omega
  have b : y + (my - y) = my := by omega
  rw [a] at e1
  rw [b] at e2
  rw [e1, e2]

theorem reach (B : Bits) (x y i j : Nat) (hx : x ≤ i) (hy : y ≤ j)
    (row : ∀ t, x ≤ t → t < i → B t y = true) (col : ∀ t, y ≤ t → t < j → B i t = false) :
    visits (unit x y) B i j = 1 := by
  rw [corner_run B x y i j i j hx hy row col (Nat.le_refl i) (Nat.le_refl j), visits_here]

theorem miss_north (B : Bits) (x y i j : Nat) (hx : x < i)
    (col : ∀ t, y ≤ t → t ≤ j → B x t = false) : visits (unit x y) B i j = 0 := by
  by_cases hy : y ≤ j
  · rw [north_run B x i j (j + 1 - y) y (fun t h1 h2 => col t h1 (by omega)) (fun t _ _ => by omega)]
    exact unit_off _ _ _ _ _ (by omega)
  · exact unit_off _ _ _ _ _ (by omega)

theorem miss_east (B : Bits) (x y j : Nat) (v : B x y = true) (hj : j ≠ y) :
    visits (unit x y) B x j = 0 := by
  rw [step_east B x y x j v (by omega)]
  exact unit_off _ _ _ _ _ (by omega)

theorem pulse_bit (w h : Nat) (b : Bits) (x y i j : Nat) (hin : i < w ∧ j < h) :
    pulse w h b x y i j = (b i j ^^ odd (visits (unit x y) b i j)) := by
  rw [pulse_is_batch, batch_in w h _ _ i j hin]

theorem unit_le (B : Bits) (x y i j : Nat) : visits (unit x y) B i j ≤ 1 :=
  visits_unit_le i j (i + j + 1) x y B (by omega)

-- The state before the undoing pulse, seen from the front.
theorem back (w h : Nat) (b : Bits) (x y i j : Nat) (hin : i < w ∧ j < h) :
    visits (unit x y) (comp (pulse w h b x y)) i j = visits (unit x y) b i j := by
  have p := back_parity w h b x y i j hin
  have a := unit_le (comp (pulse w h b x y)) x y i j
  have c := unit_le b x y i j
  unfold odd at p
  have a' : visits (unit x y) (comp (pulse w h b x y)) i j = 0 ∨
    visits (unit x y) (comp (pulse w h b x y)) i j = 1 := by omega
  have c' : visits (unit x y) b i j = 0 ∨ visits (unit x y) b i j = 1 := by omega
  rcases a' with a' | a' <;> rcases c' with c' | c' <;> rw [a', c'] at p ⊢ <;> simp at p

theorem count_first (w h xi yi xd yd k i j : Nat) (b : Bits) (hin : i < w ∧ j < h) :
    visits (wireLoad xi yi xd yd k) b i j =
      visits (unit xi yi) b i j + visits (fun x y => k * unit xd yd x y) (pulse w h b xi yi) i j := by
  have e : visits (fun x y => k * unit xd yd x y) (pulse w h b xi yi) i j =
      visits (fun x y => k * unit xd yd x y) (after (unit xi yi) b) i j := by
    apply visits_congr
    · intros
      rfl
    · intro p q hp hq
      exact pulse_bit w h b xi yi p q (by omega)
  rw [e]
  exact visits_add (unit xi yi) (fun x y => k * unit xd yd x y) b i j

theorem count_none (xd yd i j : Nat) (B : Bits) : visits (fun x y => 0 * unit xd yd x y) B i j = 0 := by
  apply visits_zero
  intros
  exact Nat.zero_mul _

theorem count_next (w h xd yd k i j : Nat) (B : Bits) (hin : i < w ∧ j < h) :
    visits (fun x y => (k+1) * unit xd yd x y) B i j =
      visits (unit xd yd) B i j + visits (fun x y => k * unit xd yd x y) (pulse w h B xd yd) i j := by
  have e : (fun x y => (k+1) * unit xd yd x y) = wireLoad xd yd xd yd k := by
    funext x y
    show (k+1) * unit xd yd x y = unit xd yd x y + k * unit xd yd x y
    rw [Nat.succ_mul, Nat.add_comm]
  rw [e]
  exact count_first w h xd yd xd yd k i j B hin

theorem end_next (w h xd yd k : Nat) (B : Bits) :
    batch w h (fun x y => (k+1) * unit xd yd x y) B =
      batch w h (fun x y => k * unit xd yd x y) (pulse w h B xd yd) := by
  have e : (fun x y => (k+1) * unit xd yd x y) = wireLoad xd yd xd yd k := by
    funext x y
    show (k+1) * unit xd yd x y = unit xd yd x y + k * unit xd yd x y
    rw [Nat.succ_mul, Nat.add_comm]
  rw [e]
  exact wire_split w h xd yd xd yd k B

theorem count_here (w h x y : Nat) (hin : x < w ∧ y < h) : ∀ k B,
    visits (fun p q => k * unit x y p q) B x y = k := by
  intro k
  induction k with
  | zero =>
    intro B
    exact count_none x y x y B
  | succ k ih =>
    intro B
    rw [count_next w h x y k x y B hin, visits_here, ih]
    omega

theorem comp_pulse (w h : Nat) (c : Bits) (x y : Nat) :
    pulse w h (comp (pulse w h c x y)) x y = comp c := undo w h c x y

def Forgets (w h xi yi xs ys xd yd : Nat) : Prop :=
  ∃ b c : Bits, ∃ kb kc : Nat, b ≠ c ∧
    Fires xi yi xs ys xd yd b kb ∧ Fires xi yi xs ys xd yd c kc ∧
    batch w h (wireLoad xi yi xd yd kb) b = batch w h (wireLoad xi yi xd yd kc) c

/- STATEMENT 3 -/
-- The pulse goes in where the wire delivers and passes the source: one step
-- later the same run, so the same end.
theorem one_step (w h xs ys xd yd k : Nat) (inside : xs < w ∧ ys < h) (b : Bits)
    (pass : visits (unit xd yd) b xs ys = 1)
    (f : Fires xd yd xs ys xd yd (pulse w h b xd yd) k) :
    Fires xd yd xs ys xd yd b (k+1) ∧
      batch w h (wireLoad xd yd xd yd (k+1)) b =
        batch w h (wireLoad xd yd xd yd k) (pulse w h b xd yd) := by
  have e : ∀ n, (fun x y => (n+1) * unit xd yd x y) = wireLoad xd yd xd yd n := by
    intro n
    funext x y
    show (n+1) * unit xd yd x y = unit xd yd x y + n * unit xd yd x y
    rw [Nat.succ_mul, Nat.add_comm]
  have c : ∀ n, visits (wireLoad xd yd xd yd (n+1)) b xs ys =
      1 + visits (wireLoad xd yd xd yd n) (pulse w h b xd yd) xs ys := by
    intro n
    rw [count_first w h xd yd xd yd (n+1) xs ys b inside, pass, e]
  refine ⟨⟨?_, ?_⟩, ?_⟩
  · rw [c, ← f.1]
    omega
  · intro j hj
    cases j with
    | zero =>
      rw [count_first w h xd yd xd yd 0 xs ys b inside, pass]
      omega
    | succ j =>
      rw [c]
      have q := f.2 j (by omega)
      omega
  · rw [wire_split, e]

/- STATEMENT 1 -/
-- The pulse from i misses in one state, and passes once D has gone before.
theorem pair_once (w h xi yi xs ys xd yd : Nat) (inside : xs < w ∧ ys < h) (c : Bits)
    (h1 : visits (unit xi yi) c xs ys = 0)
    (h2 : visits (unit xi yi) (pulse w h c xd yd) xs ys = 1)
    (h3 : visits (unit xd yd) c xs ys = 0) : Forgets w h xi yi xs ys xd yd := by
  have p1 : visits (unit xi yi) (comp (pulse w h (pulse w h c xd yd) xi yi)) xs ys = 1 := by
    rw [back w h _ xi yi xs ys inside, h2]
  have p2 : visits (unit xi yi) (comp (pulse w h c xi yi)) xs ys = 0 := by
    rw [back w h _ xi yi xs ys inside, h1]
  refine ⟨comp (pulse w h (pulse w h c xd yd) xi yi), comp (pulse w h c xi yi), 1, 0, ?_, ⟨?_, ?_⟩,
    ⟨?_, ?_⟩, ?_⟩
  · intro e
    rw [e, p2] at p1
    omega
  · rw [count_first w h _ _ _ _ _ _ _ _ inside, p1, comp_pulse, count_next w h _ _ _ _ _ _ inside,
      back w h _ _ _ _ _ inside, h3, count_none]
  · intro j hj
    have j0 : j = 0 := by omega
    rw [j0, count_first w h _ _ _ _ _ _ _ _ inside, p1]
    omega
  · rw [count_first w h _ _ _ _ _ _ _ _ inside, p2, count_none]
  · intro j hj
    omega
  · rw [wire_split, wire_split, comp_pulse, comp_pulse, batch_once, batch_none, comp_pulse]

-- The pulse from i passes with or without D before it.
theorem pair_twice (w h xi yi xs ys xd yd : Nat) (inside : xs < w ∧ ys < h) (c : Bits)
    (h1 : visits (unit xd yd) c xs ys = 1)
    (h2 : visits (unit xi yi) c xs ys = 1)
    (h3 : visits (unit xi yi) (pulse w h c xd yd) xs ys = 1)
    (h4 : visits (unit xd yd) (comp c) xs ys = 0) : Forgets w h xi yi xs ys xd yd := by
  have p1 : visits (unit xi yi) (comp (pulse w h (pulse w h c xd yd) xi yi)) xs ys = 1 := by
    rw [back w h _ xi yi xs ys inside, h3]
  have p2 : visits (unit xi yi) (comp (pulse w h c xi yi)) xs ys = 1 := by
    rw [back w h _ xi yi xs ys inside, h2]
  have d1 : visits (unit xd yd) (comp (pulse w h c xd yd)) xs ys = 1 := by
    rw [back w h _ xd yd xs ys inside, h1]
  refine ⟨comp (pulse w h (pulse w h c xd yd) xi yi), comp (pulse w h c xi yi), 2, 1, ?_, ⟨?_, ?_⟩,
    ⟨?_, ?_⟩, ?_⟩
  · intro e
    have e' := congrArg (fun z => pulse w h z xi yi) e
    simp only [comp_pulse] at e'
    rw [e', h4] at d1
    omega
  · rw [count_first w h _ _ _ _ _ _ _ _ inside, p1, comp_pulse, count_next w h _ _ _ _ _ _ inside,
      d1, comp_pulse, count_next w h _ _ _ _ _ _ inside, h4, count_none]
  · intro j hj
    have j01 : j = 0 ∨ j = 1 := by omega
    rcases j01 with j0 | j0
    · rw [j0, count_first w h _ _ _ _ _ _ _ _ inside, p1]
      omega
    · rw [j0, count_first w h _ _ _ _ _ _ _ _ inside, p1, comp_pulse,
        count_next w h _ _ _ _ _ _ inside, d1]
      omega
  · rw [count_first w h _ _ _ _ _ _ _ _ inside, p2, comp_pulse, count_next w h _ _ _ _ _ _ inside,
      h4, count_none]
  · intro j hj
    have j0 : j = 0 := by omega
    rw [j0, count_first w h _ _ _ _ _ _ _ _ inside, p2]
    omega
  · rw [wire_split, wire_split, comp_pulse, comp_pulse, end_next, comp_pulse]

theorem loop_forgets (w h xi yi xs ys xd yd : Nat) (inside : xs < w ∧ ys < h)
    (hd : xd ≤ xs ∧ yd ≤ ys) (ne : ¬(xd = xs ∧ yd = ys)) (hi : xi ≤ xs ∧ yi ≤ ys) :
    Forgets w h xi yi xs ys xd yd := by
  -- where the ways from i and from d come together
  obtain ⟨mx, hmx⟩ : ∃ mx, mx = max xi xd := ⟨_, rfl⟩
  obtain ⟨my, hmy⟩ : ∃ my, my = max yi yd := ⟨_, rfl⟩
  have a1 : xi ≤ mx := by omega
  have a2 : xd ≤ mx := by omega
  have a3 : yi ≤ my := by omega
  have a4 : yd ≤ my := by omega
  have a5 : mx ≤ xs := by omega
  have a6 : my ≤ ys := by omega
  -- the way from i touches nothing that a pulse from d passes before that
  have clearRow : ∀ (C : Bits) t, xi ≤ t → t < mx → visits (unit xd yd) C t yi = 0 := by
    intro C t h1 h2
    exact unit_off _ _ _ _ _ (by omega)
  have clearCol : ∀ (C : Bits) t, yi ≤ t → t < my → visits (unit xd yd) C mx t = 0 := by
    intro C t h1 h2
    exact unit_off _ _ _ _ _ (by omega)
  by_cases hm : mx = xs ∧ my = ys
  · obtain ⟨m1, m2⟩ := hm
    subst m1
    subst m2
    let c : Bits := fun x _ => decide (x < mx)
    have row : ∀ y t, t < mx → c t y = true := fun y t ht => decide_eq_true ht
    have col : ∀ t, c mx t = false := fun t => decide_eq_false (by omega)
    apply pair_twice w h xi yi mx my xd yd inside c
    · exact reach c xd yd mx my a2 a4 (fun t _ h2 => row yd t h2) (fun t _ _ => col t)
    · exact reach c xi yi mx my a1 a3 (fun t _ h2 => row yi t h2) (fun t _ _ => col t)
    · apply reach _ xi yi mx my a1 a3
      · intro t h1 h2
        rw [pulse_bit w h c xd yd t yi (by omega), clearRow c t h1 h2, row yi t h2]
        rfl
      · intro t h1 h2
        rw [pulse_bit w h c xd yd mx t (by omega), clearCol c t h1 h2, col t]
        rfl
    · by_cases x0 : xd < mx
      · apply miss_north _ _ _ _ _ x0
        intro t _ _
        show (!c xd t) = false
        rw [row t xd x0]
        rfl
      · have x1 : xd = mx := by omega
        rw [x1]
        apply miss_east
        · show (!c mx yd) = true
          rw [col yd]
          rfl
        · omega
  · let c : Bits := fun x y => decide ((x < xs ∧ x ≠ mx) ∨ (x = xs ∧ x = mx ∧ y = my))
    have row : ∀ y t, t < mx → c t y = true := fun y t ht => decide_eq_true (by omega)
    have col : ∀ t, t ≠ my → c mx t = false := fun t ht => decide_eq_false (by omega)
    have toM : ∀ x y i j, x ≤ mx → y ≤ my → mx ≤ i → my ≤ j →
        visits (unit x y) c i j = visits (unit mx my) c i j := by
      intro x y i j h1 h2 h3 h4
      exact corner_run c x y mx my i j h1 h2 (fun t _ h => row y t h) (fun t _ h => col t (by omega)) h3 h4
    have atM : visits (unit xd yd) c mx my = 1 := by
      rw [toM xd yd mx my a2 a4 (Nat.le_refl _) (Nat.le_refl _), visits_here]
    -- after D the pulse from i still comes to m
    have toM' : visits (unit xi yi) (pulse w h c xd yd) xs ys =
        visits (unit mx my) (pulse w h c xd yd) xs ys := by
      apply corner_run _ _ _ _ _ _ _ a1 a3 _ _ a5 a6
      · intro t h1 h2
        rw [pulse_bit w h c xd yd t yi (by omega), clearRow c t h1 h2, row yi t h2]
        rfl
      · intro t h1 h2
        rw [pulse_bit w h c xd yd mx t (by omega), clearCol c t h1 h2, col t (by omega)]
        rfl
    by_cases x0 : mx < xs
    · have cm : ∀ t, c mx t = false := fun t => decide_eq_false (by omega)
      have off : ∀ i j, mx < i → visits (unit mx my) c i j = 0 := fun i j hij =>
        miss_north c mx my i j hij (fun t _ _ => cm t)
      apply pair_once w h xi yi xs ys xd yd inside c
      · rw [toM xi yi xs ys a1 a3 a5 a6]
        exact off xs ys x0
      · rw [toM']
        apply reach _ mx my xs ys a5 a6
        · intro t h1 h2
          rw [pulse_bit w h c xd yd t my (by omega)]
          by_cases tm : t = mx
          · rw [tm, atM, cm my]
            rfl
          · have ct : c t my = true := decide_eq_true (by omega)
            rw [toM xd yd t my a2 a4 h1 (Nat.le_refl _), off t my (by omega), ct]
            rfl
        · intro t h1 h2
          have ct : c xs t = false := decide_eq_false (by omega)
          rw [pulse_bit w h c xd yd xs t (by omega), toM xd yd xs t a2 a4 a5 h1, off xs t x0, ct]
          rfl
      · rw [toM xd yd xs ys a2 a4 a5 a6]
        exact off xs ys x0
    · have x1 : mx = xs := by omega
      have cm : c mx my = true := decide_eq_true (by omega)
      have off : ∀ j, j ≠ my → visits (unit mx my) c mx j = 0 := fun j hj => miss_east c mx my j cm hj
      apply pair_once w h xi yi xs ys xd yd inside c
      · rw [toM xi yi xs ys a1 a3 a5 a6, ← x1]
        exact off ys (by omega)
      · rw [toM']
        apply reach _ mx my xs ys a5 a6
        · intro t h1 h2
          omega
        · intro t h1 h2
          rw [← x1, pulse_bit w h c xd yd mx t (by omega)]
          by_cases tm : t = my
          · rw [tm, atM, cm]
            rfl
          · rw [toM xd yd mx t a2 a4 (Nat.le_refl _) h1, off t tm, col t tm]
            rfl
      · rw [toM xd yd xs ys a2 a4 a5 a6, ← x1]
        exact off ys (by omega)

theorem silent (w h xi yi xs ys xd yd k : Nat) (inside : xs < w ∧ ys < h) (b : Bits)
    (f : Fires xi yi xs ys xd yd b k) (z : visits (unit xi yi) b xs ys = 0) : k = 0 := by
  by_cases k0 : k = 0
  · exact k0
  · exfalso
    apply f.2 0 (by omega)
    rw [count_first w h _ _ _ _ _ _ _ _ inside, z, count_none]

theorem forgets_iff (w h xi yi xs ys xd yd : Nat) (inside : xs < w ∧ ys < h) :
    Forgets w h xi yi xs ys xd yd ↔
      (xd ≤ xs ∧ yd ≤ ys) ∧ ¬(xd = xs ∧ yd = ys) ∧ (xi ≤ xs ∧ yi ≤ ys) := by
  constructor
  · intro ⟨b, c, kb, kc, ne, fb, fc, same⟩
    have both0 : kb = 0 → kc = 0 → False := by
      intro e e'
      rw [e, e', wire_split, wire_split, batch_none, batch_none] at same
      exact ne ((pulse_one_to_one w h xi yi).1 _ _ same)
    by_cases loop : xd ≤ xs ∧ yd ≤ ys
    · refine ⟨loop, ?_, ?_⟩
      · intro self
        have z : ∀ b k, Fires xi yi xs ys xd yd b k → k = 0 := by
          intro b k f
          apply silent w h xi yi xs ys xd yd k inside b f
          have p := f.1
          rw [count_first w h _ _ _ _ _ _ _ _ inside, self.1, self.2,
            count_here w h xs ys inside] at p
          omega
        exact both0 (z b kb fb) (z c kc fc)
      · by_cases hi : xi ≤ xs ∧ yi ≤ ys
        · exact hi
        · exact (both0 (silent w h xi yi xs ys xd yd kb inside b fb (unit_off _ _ _ _ _ hi))
            (silent w h xi yi xs ys xd yd kc inside c fc (unit_off _ _ _ _ _ hi))).elim
    · exact (ne (wire_keeps w h xi yi xs ys xd yd inside loop b c kb kc fb.1 fc.1 same)).elim
  · intro ⟨hd, ne, hi⟩
    exact loop_forgets w h xi yi xs ys xd yd inside hd ne hi

/- STATEMENT 2 -/
theorem north_mono (k k' : Nat) (v : Bool) (h : k ≤ k') : north k v ≤ north k' v := by
  cases v <;> simp [north] <;> omega

theorem east_mono (k k' : Nat) (v : Bool) (h : k ≤ k') : east k v ≤ east k' v := by
  cases v <;> simp [east] <;> omega

theorem visits_mono (m m' : Load) (b : Bits) (le : ∀ i j, m i j ≤ m' i j) : ∀ x y,
    visits m b x y ≤ visits m' b x y := by
  refine diag (fun x y => visits m b x y ≤ visits m' b x y) ?_
  intro x y ih
  have eN : (if 0 < y then north (visits m b x (y-1)) (b x (y-1)) else 0) ≤
      (if 0 < y then north (visits m' b x (y-1)) (b x (y-1)) else 0) := by
    split
    · exact north_mono _ _ _ (ih x (y-1) (by omega))
    · exact Nat.le_refl 0
  have eE : (if 0 < x then east (visits m b (x-1) y) (b (x-1) y) else 0) ≤
      (if 0 < x then east (visits m' b (x-1) y) (b (x-1) y) else 0) := by
    split
    · exact east_mono _ _ _ (ih (x-1) y (by omega))
    · exact Nat.le_refl 0
  have p := le x y
  rw [visits_eq m, visits_eq m']
  omega

theorem count_mono (a : Nat → Bool) (n : Nat) : ∀ m, n ≤ m → count a n ≤ count a m := by
  intro m
  induction m with
  | zero =>
    intro h
    have e : n = 0 := by omega
    rw [e]
    exact Nat.le_refl _
  | succ m ih =>
    intro h
    have c : count a (m+1) = count a m + (a m).toNat := rfl
    by_cases e : n = m + 1
    · rw [e]
      exact Nat.le_refl _
    · have p := ih (by omega)
      omega

theorem count_reach (a : Nat → Bool) (j : Nat) : ∀ n, j < count a n →
    ∃ t, t < n ∧ count a (t+1) = j + 1 ∧ count a t = j := by
  intro n
  induction n with
  | zero =>
    intro h
    exact (Nat.not_lt_zero j h).elim
  | succ n ih =>
    intro h
    have c : count a (n+1) = count a n + (a n).toNat := rfl
    have u : (a n).toNat ≤ 1 := by cases a n <;> decide
    by_cases l : j < count a n
    · obtain ⟨t, h1, h2, h3⟩ := ih l
      exact ⟨t, by omega, h2, h3⟩
    · exact ⟨n, by omega, by omega, by omega⟩

-- At any tick a site has seen no more than what is put in by then would show it.
theorem seen_le (w h : Nat) (bits act inj : Nat → Bits) (T : Nat)
    (run : IsRun w h bits act inj)
    (never : ∀ t x y, t < T → x < w → y < h →
      apart (south w h (bits t) (act t) x y) (west w h (bits t) (act t) x y)
        (inj (t+1) x y) = true) (t : Nat) (ht : t ≤ T) :
    ∀ x y, x < w → y < h → count (fun τ => act τ x y) (t+1) ≤
      visits (fun i j => count (fun τ => inj τ i j) (t+1)) (bits 0) x y := by
  refine diag (fun x y => x < w → y < h → count (fun τ => act τ x y) (t+1) ≤
    visits (fun i j => count (fun τ => inj τ i j) (t+1)) (bits 0) x y) ?_
  intro x y ih hx hy
  have s := seen_step w h bits act inj T run never t ht x y hx hy
  have eN : (if 0 < y then north (count (fun τ => act τ x (y-1)) t) (bits 0 x (y-1)) else 0) ≤
      (if 0 < y then north (visits (fun i j => count (fun τ => inj τ i j) (t+1)) (bits 0) x (y-1))
        (bits 0 x (y-1)) else 0) := by
    split
    · exact north_mono _ _ _ (Nat.le_trans (count_mono _ t (t+1) (by omega))
        (ih x (y-1) (by omega) hx (by omega)))
    · exact Nat.le_refl 0
  have eE : (if 0 < x then east (count (fun τ => act τ (x-1) y) t) (bits 0 (x-1) y) else 0) ≤
      (if 0 < x then east (visits (fun i j => count (fun τ => inj τ i j) (t+1)) (bits 0) (x-1) y)
        (bits 0 (x-1) y) else 0) := by
    split
    · exact east_mono _ _ _ (Nat.le_trans (count_mono _ t (t+1) (by omega))
        (ih (x-1) y (by omega) (by omega) hy))
    · exact Nat.le_refl 0
  rw [visits_eq]
  omega

-- As wire_run, and the count is the least there is.
theorem wire_run_least (w h : Nat) (bits act inj : Nat → Bits) (T L xi yi xs ys xd yd : Nat)
    (run : IsRun w h bits act inj) (pos : 0 < L) (inside : xs < w ∧ ys < h)
    (wire : ∀ t x y, inj t x y =
      (decide (t = 0 ∧ x = xi ∧ y = yi) ||
        (decide ((x = xd ∧ y = yd) ∧ L ≤ t) && act (t - L) xs ys)))
    (never : ∀ t x y, t < T → x < w → y < h →
      apart (south w h (bits t) (act t) x y) (west w h (bits t) (act t) x y)
        (inj (t+1) x y) = true)
    (rest : ∀ x y, x < w → y < h → act T x y = false)
    (quiet : ∀ t, T < t + L → t < T → act t xs ys = false) :
    ∃ k, Fires xi yi xs ys xd yd (bits 0) k ∧
      ∀ x y, x < w → y < h → bits T x y = batch w h (wireLoad xi yi xd yd k) (bits 0) x y := by
  have load : ∀ n, (fun i j => count (fun t => inj t i j) (n+1)) =
      wireLoad xi yi xd yd (count (fun t => act t xs ys) (n + 1 - L)) := by
    intro n
    funext i j
    have e : (fun t => inj t i j) = (fun t => decide (t = 0 ∧ (i = xi ∧ j = yi)) ||
        (decide ((i = xd ∧ j = yd) ∧ L ≤ t) && (fun t => act t xs ys) (t - L))) := by
      funext t
      rw [wire]
    have cw := count_wire (i = xi ∧ j = yi) (i = xd ∧ j = yd) L pos (fun t => act t xs ys) n
    rw [e]
    refine cw.trans ?_
    unfold wireLoad unit
    by_cases hd : i = xd ∧ j = yd <;> simp [hd]
  have kq : count (fun t => act t xs ys) T = count (fun t => act t xs ys) (T + 1 - L) :=
    count_quiet _ (T + 1 - L) T (by omega) (fun t h1 h2 => quiet t (by omega) h2)
  refine ⟨count (fun t => act t xs ys) (T + 1 - L), ⟨?_, ?_⟩, ?_⟩
  · rw [← load, ← kq]
    exact seen_is_visits w h bits act inj T run never rest xs ys inside.1 inside.2
  · intro j hj self
    obtain ⟨t, h1, h2, h3⟩ := count_reach (fun t => act t xs ys) j T (by omega)
    have s := seen_le w h bits act inj T run never t (by omega) xs ys inside.1 inside.2
    rw [load t, h2] at s
    have d := count_mono (fun t => act t xs ys) (t + 1 - L) t (by omega)
    rw [h3] at d
    have m := visits_mono (wireLoad xi yi xd yd (count (fun t => act t xs ys) (t + 1 - L)))
      (wireLoad xi yi xd yd j) (bits 0)
      (fun a c => Nat.add_le_add_left (Nat.mul_le_mul_right _ d) _) xs ys
    omega
  · intro x y hx hy
    rw [← load]
    exact timing_free w h bits act inj T run never rest x y hx hy

end NativeGrid
