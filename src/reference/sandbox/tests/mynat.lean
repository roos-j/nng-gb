import Addition
open MyNat
example : (2 : MyNat) + 2 = 4 := rfl
example (a b c : MyNat) : a + (b + 0) + c = a + b + c := by
  rw [add_zero]
  rfl
example (x y : MyNat) (h : x + 1 = y + 1) : x = y := by
  rw [← succ_eq_add_one, ← succ_eq_add_one] at h
  exact succ_inj x y h
example (a : MyNat) : a ≤ a + 1 := by
  exists 1
example (p q : Prop) (h : p ∨ q) : q ∨ p := by
  cases h with
  | inl hp => right; exact hp
  | inr hq => left; exact hq
theorem two_le : ∃ x : MyNat, x + 2 = 5 := ⟨3, rfl⟩
#check two_le
#reduce (3 : MyNat) * 2
