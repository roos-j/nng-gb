import Multiplication
import LessOrEqual
namespace MyNat
theorem mul_le_mul_right (a b t : MyNat) (h : a ≤ b) : a * t ≤ b * t := by
  cases h with d hd
  use d * t
  rw [hd, add_mul]
  rfl
theorem mul_left_ne_zero (a b : MyNat) (h : a * b ≠ 0) : b ≠ 0 := by
  intro hb
  apply h
  rw [hb, mul_zero]
  rfl
theorem eq_succ_of_ne_zero (a : MyNat) (ha : a ≠ 0) : ∃ n, a = succ n := by
  cases a with d
  · tauto
  use d
  rfl
theorem one_le_of_ne_zero (a : MyNat) (ha : a ≠ 0) : 1 ≤ a := by
  apply eq_succ_of_ne_zero at ha
  cases ha with n hn
  use n
  rw [hn, succ_eq_add_one, add_comm]
  rfl
theorem le_mul_right (a b : MyNat) (h : a * b ≠ 0) : a ≤ a * b := by
  apply mul_left_ne_zero at h
  apply one_le_of_ne_zero at h
  apply mul_le_mul_right 1 b a at h
  rw [one_mul, mul_comm] at h
  exact h
theorem mul_right_eq_one (x y : MyNat) (h : x * y = 1) : x = 1 := by
  have h2 : x * y ≠ 0 := by
    rw [h]
    exact one_ne_zero
  apply le_mul_right at h2
  rw [h] at h2
  apply le_one at h2
  cases h2 with h0 h1
  · rw [h0, zero_mul] at h
    tauto
  exact h1
theorem mul_ne_zero (a b : MyNat) (ha : a ≠ 0) (hb : b ≠ 0) : a * b ≠ 0 := by
  apply eq_succ_of_ne_zero at ha
  apply eq_succ_of_ne_zero at hb
  cases ha with c hc
  cases hb with d hd
  rw [hc, hd]
  rw [mul_succ, add_succ]
  symm
  apply zero_ne_succ
theorem mul_eq_zero (a b : MyNat) (h : a * b = 0) : a = 0 ∨ b = 0 := by
  have h2 := mul_ne_zero a b
  tauto
theorem mul_left_cancel (a b c : MyNat) (ha : a ≠ 0) (h : a * b = a * c) : b = c := by
  induction b with d hd generalizing c
  · rw [mul_zero] at h
    symm at h
    apply mul_eq_zero at h
    cases h with h1 h2
    · tauto
    rw [h2]
    rfl
  cases c with e
  · rw [mul_succ, mul_zero] at h
    apply add_left_eq_zero at h
    tauto
  rw [mul_succ, mul_succ] at h
  apply add_right_cancel at h
  apply hd at h
  rw [h]
  rfl
theorem mul_right_eq_self (a b : MyNat) (ha : a ≠ 0) (h : a * b = a) : b = 1 := by
  nth_rewrite 2 [← mul_one a] at h
  exact mul_left_cancel a b 1 ha h
end MyNat
