import Game.Levels.Divisibility.L08dvd_bounds

World "Divisibility"
Level 9
Title "dvd_antisymm"

TheoremTab "∣"

namespace MyNat

/-- `dvd_antisymm a b` is a proof that if `a ∣ b` and `b ∣ a` then `a = b`. -/
TheoremDoc MyNat.dvd_antisymm as "dvd_antisymm" in "∣"


Introduction
"
If `a ∣ b` and `b ∣ a` then `a = b`. This is like `le_antisymm`
from ≤ World, but harder.

The idea: `b = a * c` and `a = b * d` give `a = a * (c * d)`. If `a = 0`
then `b = 0` too. Otherwise `c * d = 1`, so `c = 1`, so `b = a`.
"

Statement dvd_antisymm (a b : ℕ) (h1 : a ∣ b) (h2 : b ∣ a) : a = b := by
  cases h1 with c hc
  cases h2 with d hd
  Hint (hidden := true) "Get `hd` into the form `a = a * (c * d)` with `rw [hc, mul_assoc] at hd`."
  rw [hc, mul_assoc] at hd
  Hint "Now split into the cases `a = 0` and `a = succ e` with `cases a with e`."
  cases a with e
  · rw [zero_mul] at hc
    rw [hc]
    rfl
  · Hint "Get `hd` into a form where `mul_right_eq_self` applies."
    symm at hd
    Hint (hidden := true) "`apply mul_right_eq_self at hd`. You will get a second goal: the hypothesis that the number is not zero."
    apply mul_right_eq_self at hd
    · apply mul_right_eq_one at hd
      rw [hd, mul_one] at hc
      symm
      exact hc
    · Hint (hidden := true) "`symm` turns this into `0 ≠ succ e`."
      symm
      exact zero_ne_succ e

Conclusion "
Divisibility is a partial order: it is reflexive, transitive and antisymmetric.
"
