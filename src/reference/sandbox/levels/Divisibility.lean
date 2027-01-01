import AdvMultiplication
namespace MyNat
theorem dvd_refl (a : MyNat) : a ∣ a := by
  use 1
  rw [mul_one]
  rfl
theorem dvd_zero (a : MyNat) : a ∣ 0 := by
  use 0
  rw [mul_zero]
  rfl
theorem dvd_mul_right (a b : MyNat) : a ∣ a * b := by
  use b
  rfl
theorem eq_zero_of_zero_dvd (a : MyNat) (h : 0 ∣ a) : a = 0 := by
  cases h with c hc
  rw [zero_mul] at hc
  exact hc
theorem dvd_trans (a b c : MyNat) (h1 : a ∣ b) (h2 : b ∣ c) : a ∣ c := by
  cases h1 with d hd
  cases h2 with e he
  use d * e
  rw [he, hd, mul_assoc]
  rfl
theorem dvd_add (a b c : MyNat) (h1 : a ∣ b) (h2 : a ∣ c) : a ∣ b + c := by
  cases h1 with d hd
  cases h2 with e he
  use d + e
  rw [hd, he, mul_add]
  rfl
theorem dvd_one (a : MyNat) (h : a ∣ 1) : a = 1 := by
  cases h with c hc
  symm at hc
  apply mul_right_eq_one at hc
  exact hc
theorem dvd_bounds (a b : MyNat) (h1 : a ∣ b) (h2 : b ≠ 0) : 1 ≤ a ∧ a ≤ b := by
  constructor
  · apply one_le_of_ne_zero
    intro h
    rw [h] at h1
    apply eq_zero_of_zero_dvd at h1
    tauto
  cases h1 with c hc
  rw [hc] at h2
  rw [hc]
  exact le_mul_right a c h2
theorem dvd_antisymm (a b : MyNat) (h1 : a ∣ b) (h2 : b ∣ a) : a = b := by
  cases h1 with c hc
  cases h2 with d hd
  rw [hc, mul_assoc] at hd
  cases a with e
  · rw [zero_mul] at hc
    rw [hc]
    rfl
  symm at hd
  apply mul_right_eq_self at hd
  · apply mul_right_eq_one at hd
    rw [hd, mul_one] at hc
    symm
    exact hc
  symm
  exact zero_ne_succ e
theorem dvd_add_right (a b c : MyNat) (h1 : a ∣ b) (h2 : a ∣ b + c) : a ∣ c := by
  cases h1 with d hd
  cases h2 with e he
  rw [hd] at he
  have h3 := le_total d e
  cases h3 with h3 h3
  · cases h3 with k hk
    rw [hk, mul_add] at he
    apply add_left_cancel at he
    use k
    exact he
  cases h3 with k hk
  rw [hk, mul_add, add_assoc] at he
  apply add_right_eq_self at he
  apply add_left_eq_zero at he
  use 0
  rw [he, mul_zero]
  rfl
theorem fact_ne_zero (n : MyNat) : fact n ≠ 0 := by
  induction n with d hd
  · rw [fact_zero]
    exact one_ne_zero
  rw [fact_succ]
  apply mul_ne_zero
  · symm
    exact zero_ne_succ d
  exact hd
theorem dvd_fact (a n : MyNat) (h1 : 1 ≤ a) (h2 : a ≤ n) : a ∣ fact n := by
  induction n with d hd
  · apply le_zero at h2
    rw [h2] at h1
    apply le_zero at h1
    tauto
  rw [fact_succ]
  cases h2 with c hc
  cases c with k
  · rw [add_zero] at hc
    rw [hc]
    exact dvd_mul_right a (fact d)
  rw [add_succ] at hc
  apply succ_inj at hc
  apply dvd_trans a (fact d) _
  · apply hd
    use k
    exact hc
  rw [mul_comm]
  exact dvd_mul_right (fact d) (succ d)
end MyNat
