import Game.Levels.Divisibility.L02dvd_zero

World "Divisibility"
Level 3
Title "dvd_mul_right"

TheoremTab "∣"

namespace MyNat

/-- `dvd_mul_right a b` is a proof that `a ∣ a * b`. -/
TheoremDoc MyNat.dvd_mul_right as "dvd_mul_right" in "∣"


Introduction
"
A number divides any multiple of itself.

Try without `norm_num`.
"

Statement dvd_mul_right (a b : ℕ) : a ∣ a * b := by
  use b
  Hint "This goal is true by definition."
  rfl

Conclusion "
We will often need this one later.
"
