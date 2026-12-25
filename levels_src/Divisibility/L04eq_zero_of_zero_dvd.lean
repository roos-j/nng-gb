import Game.Levels.Divisibility.L03dvd_mul_right

World "Divisibility"
Level 4
Title "eq_zero_of_zero_dvd"

TheoremTab "∣"

namespace MyNat

/-- `eq_zero_of_zero_dvd a` is a proof that if `0 ∣ a` then `a = 0`. -/
TheoremDoc MyNat.eq_zero_of_zero_dvd as "eq_zero_of_zero_dvd" in "∣"


Introduction
"
Everything divides zero. What does zero divide? Only itself.

This time you *have* a proof `h : 0 ∣ a`. Take it apart with `cases h with c hc`.
"

Statement eq_zero_of_zero_dvd (a : ℕ) (h : 0 ∣ a) : a = 0 := by
  Hint "`cases h with c hc` gives you the quotient."
  cases h with c hc
  rw [zero_mul] at hc
  exact hc

Conclusion "
`a ∣ 0` is always true, `0 ∣ a` almost never.
"
