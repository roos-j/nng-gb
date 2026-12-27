import Game.Levels.AdvMultiplication.L08mul_eq_zero

World "AdvMultiplication"
Level 9
Title "mul_right_eq_self"

TheoremTab "*"

namespace MyNat

/-- `mul_right_eq_self a b` is a proof that if `a ≠ 0` and `a * b = a` then `b = 1`. -/
TheoremDoc MyNat.mul_right_eq_self as "mul_right_eq_self" in "*"


Introduction
"
The lemma proved in this level will be helpful
in Divisibility World.
"

Statement mul_right_eq_self (a b : ℕ) (ha : a ≠ 0) (h : a * b = a) : b = 1 := by
  Hint (hidden := true) "Split into cases `b = 0` and `b = succ d` with `cases b with d`."
  cases b with d
  · rw [mul_zero] at h
    symm at h
    tauto
  · Hint (hidden := true) "Start with `rw [mul_succ] at h`. Then `add_left_eq_self` and `mul_eq_zero` will help you."
    rw [mul_succ] at h
    apply add_left_eq_self at h
    apply mul_eq_zero at h
    cases h with h1 h2
    · tauto
    · rw [h2]
      rw [one_eq_succ_zero]
      rfl

Conclusion "

"
