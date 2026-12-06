import Game.Levels.Divisibility.L04dvd_mul_right

World "Divisibility"
Level 5
Title "dvd_trans"

TheoremTab "∣"

namespace MyNat

/-- `dvd_trans a b c` is a proof that if `a ∣ b` and `b ∣ c` then `a ∣ c`. -/
TheoremDoc MyNat.dvd_trans as "dvd_trans" in "∣"


Introduction
"
Divisibility is transitive: if `a ∣ b` and `b ∣ c` then `a ∣ c`.

Start by taking both hypotheses apart with `cases`.
"

Statement dvd_trans (a b c : ℕ) (h1 : a ∣ b) (h2 : b ∣ c) : a ∣ c := by
  Hint "Start with `cases h1 with d hd`."
  cases h1 with d hd
  cases h2 with e he
  Hint "Now `c = a * (d * e)`. So `use d * e`."
  use d * e
  Hint (hidden := true) "`rw` with `he`, then `hd`, then `mul_assoc`."
  rw [he, hd, mul_assoc]
  rfl

Conclusion "
If `b = a * d` and `c = b * e` then `c = a * (d * e)`.
"
