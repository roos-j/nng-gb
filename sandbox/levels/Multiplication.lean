import Addition
namespace MyNat
theorem mul_one (m : MyNat) : m * 1 = m := by
  rw [one_eq_succ_zero]
  rw [mul_succ]
  rw [mul_zero]
  rw [zero_add]
  rfl
theorem zero_mul (m : MyNat) : 0 * m = 0 := by
  induction m with d hd
  · rw [mul_zero]
    rfl
  rw [mul_succ]
  rw [hd]
  rw [add_zero]
  rfl
theorem succ_mul (a b : MyNat) : succ a * b = a * b + b := by
  induction b with d hd
  · rw [mul_zero]
    rw [mul_zero]
    rw [add_zero]
    rfl
  rw [mul_succ]
  rw [mul_succ]
  rw [hd]
  rw [add_succ]
  rw [add_succ]
  rw [add_right_comm]
  rfl
theorem mul_comm (a b : MyNat) : a * b = b * a := by
  induction b with d hd
  · rw [zero_mul]
    rw [mul_zero]
    rfl
  rw [succ_mul]
  rw [← hd]
  rw [mul_succ]
  rfl
theorem one_mul (m : MyNat): 1 * m = m := by
  rw [mul_comm, mul_one]
  rfl
theorem two_mul (m : MyNat): 2 * m = m + m := by
  rw [two_eq_succ_one, succ_mul, one_mul]
  rfl
theorem mul_add (a b c : MyNat) : a * (b + c) = a * b + a * c := by
  induction c with d hd
  · rw [add_zero, mul_zero, add_zero]
    rfl
  rw [add_succ, mul_succ, hd, mul_succ, add_assoc]
  rfl
theorem add_mul (a b c : MyNat) : (a + b) * c = a * c + b * c := by
  rw [mul_comm, mul_add]
  repeat rw [mul_comm c]
  rfl
theorem mul_assoc (a b c : MyNat) : (a * b) * c = a * (b * c) := by
  induction c with d hd
  · rw [mul_zero, mul_zero, mul_zero]
    rfl
  rw [mul_succ]
  rw [mul_succ]
  rw [hd]
  rw [mul_add]
  rfl
end MyNat
