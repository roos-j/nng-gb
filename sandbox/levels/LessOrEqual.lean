import AdvAddition
namespace MyNat
theorem le_refl (x : MyNat) : x ≤ x := by
  use 0
  rw [add_zero]
  rfl
theorem zero_le (x : MyNat) : 0 ≤ x := by
  use x
  rw [zero_add]
  rfl
theorem le_succ_self (x : MyNat) : x ≤ succ x := by
  use 1
  exact succ_eq_add_one x
theorem le_trans (x y z : MyNat) (hxy : x ≤ y) (hyz : y ≤ z) : x ≤ z := by
  cases hxy with a ha
  cases hyz with b hb
  use a + b
  rw [hb, ha]
  exact add_assoc x a b
theorem le_zero (x : MyNat) (hx : x ≤ 0) : x = 0 := by
  cases hx with y hy
  symm at hy
  apply add_right_eq_zero at hy
  exact hy
theorem le_antisymm (x y : MyNat) (hxy : x ≤ y) (hyx : y ≤ x) : x = y := by
  cases hxy with a ha
  cases hyx with b hb
  rw [ha]
  rw [ha, add_assoc] at hb
  symm at hb
  apply add_right_eq_self at hb
  apply add_right_eq_zero at hb
  rw [hb, add_zero]
  rfl
theorem lessOrEqual_7 (x y : MyNat) (h : x = 7 ∨ y = 42) : y = 42 ∨ x = 7 := by
  cases h with hx hy
  · right
    exact hx
  left
  exact hy
theorem le_total (x y : MyNat) : x ≤ y ∨ y ≤ x := by
  induction y with d hd
  · right
    exact zero_le x
  cases hd with h1 h2
  · left
    cases h1 with e h1
    rw [h1]
    use e + 1
    rw [succ_eq_add_one, add_assoc]
    rfl
  cases h2 with e he
  cases e with a
  · rw [he]
    left
    rw [add_zero]
    use 1
    exact succ_eq_add_one d
  right
  use a
  rw [add_succ] at he
  rw [succ_add]
  exact he
theorem le_of_succ_le_succ (x y : MyNat) (hx : succ x ≤ succ y) : x ≤ y := by
  cases hx with d hd
  use d
  rw [succ_add] at hd
  apply succ_inj at hd
  exact hd
theorem le_one (x : MyNat) (hx : x ≤ 1) : x = 0 ∨ x = 1 := by
  cases x with y
  · left
    rfl
  rw [one_eq_succ_zero] at hx ⊢
  apply le_of_succ_le_succ at hx
  apply le_zero at hx
  rw [hx]
  right
  rfl
theorem le_two (x : MyNat) (hx : x ≤ 2) : x = 0 ∨ x = 1 ∨ x = 2 := by
  cases x with y
  · left
    rfl
  cases y with z
  · right
    left
    rw [one_eq_succ_zero]
    rfl
  rw [two_eq_succ_one, one_eq_succ_zero] at hx ⊢
  apply le_of_succ_le_succ at hx
  apply le_of_succ_le_succ at hx
  apply le_zero at hx
  rw [hx]
  right
  right
  rfl
theorem lt_succ_self (a : MyNat) : a < succ a := by
  exact le_refl (succ a)
theorem lt_or_eq_of_le (a b : MyNat) (h : a ≤ b) : a < b ∨ a = b := by
  cases h with c hc
  cases c with d
  · right
    rw [add_zero] at hc
    symm
    exact hc
  left
  use d
  rw [hc, add_succ, succ_add]
  rfl
end MyNat
