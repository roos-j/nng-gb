import Algorithm
open MyNat
theorem t_tauto (p q r : Prop) (h : p ∨ q) (hp : p → r) (hq : q → r) : r := by
  tauto
theorem dn (p : Prop) (h : ¬¬p) : p := by
  tauto
theorem dm (p q : Prop) : ¬(p ∧ q) ↔ ¬p ∨ ¬q := by
  tauto
#print axioms t_tauto
#print axioms dm
#print axioms Classical.em
example (a : MyNat) (h : a = 2 ∨ a = 3) (h2 : ¬a = 2) : 3 = a := by
  tauto
example : (2 : MyNat) ≠ 0 := by
  tauto
theorem calc : (57 : MyNat) = 3 * (9 + 9 + 1) := by
  decide
example : (2 : MyNat) ^ 6 + 1 ≠ succ 65 := by
  decide
#print axioms calc
theorem swap8 (a b c d e f : MyNat) : f + (b + a) + (e + (c + d)) = a + b + (c + d) + e + f := by
  simp_add
example (a b c : MyNat) (h : b + 0 = c) (h2 : a = 0 + c) : a = c ∧ b = c := by
  simp at h
  simp [h, h2]
example (a b : MyNat) (h : a + 0 = b) : b = 0 + a := by
  simp at h ⊢
  symm
  exact h
theorem pred_lt (n : MyNat) (h : n ≠ 0) : ∃ m : MyNat, n = succ m := by
  cases n with d
  · contradiction
  use d
  rfl
theorem le_or (a b : MyNat) (h : a < b) (h2 : ∀ x y : MyNat, x < y → x ≤ y) : a ≤ b ∨ b ≤ a := by
  apply h2 at h
  by_cases k : b ≤ a
  · right
    exact k
  left
  exact h
theorem contra (a b : MyNat) (h : succ a ≠ succ b) : a ≠ b := by
  contrapose h
  rw [h]
  rfl
theorem strong (P : MyNat → Prop) (h : ∀ n : MyNat, (∀ m : MyNat, m < n → P m) → P n) (n : MyNat) : P n := by
  strong_induction n with n ih
  apply h
  exact ih
theorem add4 (a b : MyNat) : a + 0 + 0 + b = a + b := by
  repeat rw [add_zero]
  rfl
theorem gen (a b c : MyNat) : a + b + c = a + (b + c) := by
  induction c with d hd generalizing b
  · repeat rw [add_zero]
    rfl
  repeat rw [add_succ]
  rw [hd]
  rfl
example (p q : Prop) (h : p ∧ (q ∨ False)) : q ∧ p := by
  cases h with h1 h2
  cases h2 with h2 h2
  · constructor
    · exact h2
    exact h1
  exfalso
  exact h2
theorem intros_stop (p : Prop) (h : ¬ p) : ∀ x : MyNat, x = x → ¬ p := by
  intros
  exact h
