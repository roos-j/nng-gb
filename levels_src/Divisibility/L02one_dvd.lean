import Game.Levels.Divisibility.L01dvd_refl

World "Divisibility"
Level 2
Title "one_dvd"

TheoremTab "∣"

namespace MyNat

/-- `one_dvd a` is a proof that `1 ∣ a`. -/
TheoremDoc MyNat.one_dvd as "one_dvd" in "∣"


Introduction
"
One divides every number.
"

Statement one_dvd (a : ℕ) : 1 ∣ a := by
  Hint (hidden := true) "What do you need to multiply `1` by to get `{a}`?"
  use a
  rw [one_mul]
  rfl

Conclusion "
The quotient here is `a` itself.
"
