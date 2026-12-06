import Game.Levels.Divisibility.L07dvd_one

World "Divisibility"
Level 8
Title "le_of_dvd"

TheoremTab "∣"

namespace MyNat

/-- `le_of_dvd a b` is a proof that if `a ∣ b` and `b ≠ 0` then `a ≤ b`. -/
TheoremDoc MyNat.le_of_dvd as "le_of_dvd" in "∣"


Introduction
"
A divisor of a nonzero number is at most that number.
Note that we really do need `b ≠ 0` here, because every number divides `0`.
"

Statement le_of_dvd (a b : ℕ) (h1 : a ∣ b) (h2 : b ≠ 0) : a ≤ b := by
  cases h1 with c hc
  Hint (hidden := true) "Rewrite `hc` everywhere, then look for a lemma from Advanced Multiplication World."
  rw [hc] at h2
  rw [hc]
  exact le_mul_right a c h2

Conclusion "
`le_mul_right` from Advanced Multiplication World was exactly what we needed.
"
