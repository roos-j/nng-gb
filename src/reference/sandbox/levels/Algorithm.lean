import Implication
namespace MyNat
theorem add_left_comm (a b c : MyNat) : a + (b + c) = b + (a + c) := by
  rw [← add_assoc]
  rw [add_comm a b]
  rw [add_assoc]
  rfl
theorem algorithm_2 (a b c d : MyNat) : a + b + (c + d) = a + c + d + b := by
  repeat rw [add_assoc]
  rw [add_left_comm b c]
  rw [add_comm b d]
  rfl
theorem algorithm_3 (a b c d e f g h : MyNat) : (d + f) + (h + (a + c)) + (g + e + b) = a + b + c + d + e + f + g + h := by
  simp [add_left_comm, add_comm]
theorem algorithm_4 (a b c d e f g h : MyNat) : (d + f) + (h + (a + c)) + (g + e + b) = a + b + c + d + e + f + g + h := by
  simp_add
theorem algorithm_5 (a b : MyNat) (h : succ a = succ b) : a = b := by
  rw [← pred_succ a]
  rw [h]
  rw [pred_succ]
  rfl
theorem succ_ne_zero (a : MyNat) : succ a ≠ 0 := by
  intro h
  rw [← is_zero_succ a]
  rw [h]
  rw [is_zero_zero]
  trivial
theorem succ_ne_succ (m n : MyNat) (h : m ≠ n) : succ m ≠ succ n := by
  contrapose h
  exact succ_inj m n h
theorem algorithm_8 : (20 : MyNat) + 20 = 40 := by
  decide
theorem algorithm_9 : (2 : MyNat) + 2 ≠ 5 := by
  decide
end MyNat
