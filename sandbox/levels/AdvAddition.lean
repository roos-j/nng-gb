import Algorithm
namespace MyNat
theorem add_right_cancel (a b n : MyNat) : a + n = b + n → a = b := by
  induction n with d hd
  · intro h
    repeat rw [add_zero] at h
    exact h
  intro h
  repeat rw [add_succ] at h
  apply succ_inj at h
  apply hd at h
  exact h
theorem add_left_cancel (a b n : MyNat) : n + a = n + b → a = b := by
  repeat rw [add_comm n]
  exact add_right_cancel a b n
theorem add_left_eq_self (x y : MyNat) : x + y = y → x = 0 := by
  nth_rewrite 2 [← zero_add y]
  exact add_right_cancel x 0 y
theorem add_right_eq_self (x y : MyNat) : x + y = x → y = 0 := by
  rw [add_comm]
  exact add_left_eq_self y x
theorem add_right_eq_zero (a b : MyNat) : a + b = 0 → a = 0 := by
  cases b with d
  · intro h
    rw [add_zero] at h
    exact h
  intro h
  rw [add_succ] at h
  apply succ_ne_zero at h
  cases h
theorem add_left_eq_zero (a b : MyNat) : a + b = 0 → b = 0 := by
  rw [add_comm]
  exact add_right_eq_zero b a
theorem add_eq_zero (a b : MyNat) (h : a + b = 0) : a = 0 ∧ b = 0 := by
  constructor
  · apply add_right_eq_zero at h
    exact h
  apply add_left_eq_zero at h
  exact h
end MyNat
