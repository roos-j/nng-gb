import Addition
namespace MyNat
theorem implication_1 (x y z : MyNat) (h1 : x + y = 7) (h2 : 3 * x + z = 42) : x + y = 7 := by
  exact h1
theorem implication_2 (x y : MyNat) (h : 0 + x = 0 + y + 2) : x = y + 2 := by
  repeat rw [zero_add] at h
  exact h
theorem implication_3 (x y : MyNat) (h1 : x = 7) (h2 : x = 7 → y = 42) : y = 42 := by
  apply h2 at h1
  exact h1
theorem implication_4 (x : MyNat) (h : x + 1 = 4) : x = 3 := by
  rw [four_eq_succ_three] at h
  rw [← succ_eq_add_one] at h
  apply succ_inj at h
  exact h
theorem implication_5 (x : MyNat) (h : x + 1 = 4) : x = 3 := by
  apply succ_inj
  rw [succ_eq_add_one]
  rw [← four_eq_succ_three]
  exact h
theorem implication_6 (x : MyNat) : x = 7 → x = 7 := by
  intro h
  exact h
theorem implication_7 (x y : MyNat) : x + 1 = y + 1 → x = y := by
  intro h
  repeat rw [← succ_eq_add_one] at h
  apply succ_inj at h
  exact h
theorem implication_8 (x y : MyNat) (h1 : x = y) (h2 : x ≠ y) : False := by
  apply h2 at h1
  exact h1
theorem zero_ne_one : (0 : MyNat) ≠ 1 := by
  intro h
  rw [one_eq_succ_zero] at h
  apply zero_ne_succ at h
  exact h
theorem one_ne_zero : (1 : MyNat) ≠ 0 := by
  symm
  exact zero_ne_one
theorem implication_11 : succ (succ 0) + succ (succ 0) ≠ succ (succ (succ (succ (succ 0)))) := by
  intro h
  repeat rw [add_succ] at h
  rw [add_zero] at h
  repeat apply succ_inj at h
  apply zero_ne_succ at h
  exact h
end MyNat
