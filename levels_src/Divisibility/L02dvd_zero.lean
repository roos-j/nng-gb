import Game.Levels.Divisibility.L01dvd_refl

World "Divisibility"
Level 2
Title "dvd_zero"

TheoremTab "∣"

namespace MyNat

/-- `dvd_zero a` is a proof that `a ∣ 0`. -/
TheoremDoc MyNat.dvd_zero as "dvd_zero" in "∣"


Introduction
"
Every number divides zero. This surprises some people:
`0 ∣ 0` is true!

Try without `norm_num`.
"

Statement dvd_zero (a : ℕ) : a ∣ 0 := by
  Hint (hidden := true) "`use 0`."
  use 0
  rw [mul_zero]
  rfl

Conclusion "
Note that `a ∣ b` does not mean \"`b` divided by `a`\". It is a *proposition*,
not a number: it is either true or false.
"
