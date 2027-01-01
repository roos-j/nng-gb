import Multiplication
namespace MyNat
theorem zero_pow_zero : (0 : MyNat) ^ 0 = 1 := by
  rw [pow_zero]
  rfl
theorem zero_pow_succ (m : MyNat) : (0 : MyNat) ^ (succ m) = 0 := by
  rw [pow_succ]
  rw [mul_zero]
  rfl
theorem pow_one (a : MyNat) : a ^ 1 = a := by
  rw [one_eq_succ_zero]
  rw [pow_succ]
  rw [pow_zero]
  rw [one_mul]
  rfl
theorem one_pow (m : MyNat) : (1 : MyNat) ^ m = 1 := by
  induction m with t ht
  · rw [pow_zero]
    rfl
  rw [pow_succ]
  rw [ht]
  rw [mul_one]
  rfl
theorem pow_two (a : MyNat) : a ^ 2 = a * a := by
  rw [two_eq_succ_one]
  rw [pow_succ]
  rw [pow_one]
  rfl
theorem pow_add (a m n : MyNat) : a ^ (m + n) = a ^ m * a ^ n := by
  induction n with t ht
  · rw [add_zero, pow_zero, mul_one]
    rfl
  rw [add_succ]
  repeat rw [pow_succ]
  rw [ht, mul_assoc]
  rfl
theorem mul_pow (a b n : MyNat) : (a * b) ^ n = a ^ n * b ^ n := by
  induction n with t Ht
  · repeat rw [pow_zero]
    rw [mul_one]
    rfl
  repeat rw [pow_succ]
  rw [Ht]
  repeat rw [mul_assoc]
  rw [mul_comm a (_ * b), mul_assoc, mul_comm b a]
  rfl
theorem pow_pow (a m n : MyNat) : (a ^ m) ^ n = a ^ (m * n) := by
  induction n with t Ht
  · rw [mul_zero]
    repeat rw [pow_zero]
    rfl
  rw [pow_succ, Ht, mul_succ, pow_add]
  rfl
theorem add_sq (a b : MyNat) : (a + b) ^ 2 = a ^ 2 + b ^ 2 + 2 * a * b := by
  repeat rw [pow_two]
  rw [add_right_comm, mul_add, two_mul]
  repeat rw [add_mul]
  rw [mul_comm b a]
  repeat rw [← add_assoc]
  rfl
theorem power_10 (a b c n : MyNat) : (a + 1) ^ (n + 3) + (b + 1) ^ (n + 3) ≠ (c + 1) ^ (n + 3) := by
  sorry
end MyNat
