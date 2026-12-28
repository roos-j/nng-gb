import Game
namespace MyNat
theorem tutorial_1 (x q : MyNat) : 7 * x + q = 7 * x + q := by
  rfl
theorem tutorial_2 (x y : MyNat) (h : y = x + 7) : 2 * y = 2 * (x + 7) := by
  rw [h]
  rfl
theorem tutorial_3 : 2 = succ (succ 0) := by
  rw [two_eq_succ_one]
  rw [one_eq_succ_zero]
  rfl
theorem tutorial_4 : 2 = succ (succ 0) := by
  rw [← one_eq_succ_zero]
  rw [← two_eq_succ_one]
  rfl
theorem tutorial_5 (a b c : MyNat) : a + (b + 0) + (c + 0) = a + b + c := by
  rw [add_zero]
  rw [add_zero]
  rfl
theorem tutorial_6 (a b c : MyNat) : a + (b + 0) + (c + 0) = a + b + c := by
  rw [add_zero c]
  rw [add_zero]
  rfl
theorem succ_eq_add_one (n : MyNat) : succ n = n + 1 := by
  rw [one_eq_succ_zero]
  rw [add_succ]
  rw [add_zero]
  rfl
theorem tutorial_8 : (2 : MyNat) + 2 = 4 := by
  nth_rewrite 2 [two_eq_succ_one]
  rw [add_succ]
  rw [one_eq_succ_zero]
  rw [add_succ, add_zero]
  rw [← three_eq_succ_two]
  rw [← four_eq_succ_three]
  rfl
end MyNat
