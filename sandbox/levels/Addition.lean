import Tutorial
namespace MyNat
theorem zero_add (n : MyNat) : 0 + n = n := by
  induction n with d hd
  · rw [add_zero]
    rfl
  rw [add_succ]
  rw [hd]
  rfl
theorem succ_add (a b : MyNat) : succ a + b = succ (a + b) := by
  induction b with d hd
  · rw [add_zero]
    rw [add_zero]
    rfl
  rw [add_succ, add_succ, hd]
  rfl
theorem add_comm (a b : MyNat) : a + b = b + a := by
  induction b with d hd
  · rw [add_zero, zero_add]
    rfl
  rw [add_succ, succ_add, hd]
  rfl
theorem add_assoc (a b c : MyNat) : a + b + c = a + (b + c) := by
  induction c with d hd
  · rw [add_zero, add_zero]
    rfl
  rw [add_succ, add_succ, hd, add_succ]
  rfl
theorem add_right_comm (a b c : MyNat) : a + b + c = a + c + b := by
  rw [add_assoc]
  rw [add_comm b, add_assoc]
  rfl
end MyNat
