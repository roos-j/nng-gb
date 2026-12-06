import Game.Levels.Divisibility.L05dvd_trans

World "Divisibility"
Level 6
Title "dvd_add"

TheoremTab "∣"

namespace MyNat

/-- `dvd_add a b c` is a proof that if `a ∣ b` and `a ∣ c` then `a ∣ b + c`. -/
TheoremDoc MyNat.dvd_add as "dvd_add" in "∣"


Introduction
"
If `a` divides two numbers then it divides their sum.
"

Statement dvd_add (a b c : ℕ) (h1 : a ∣ b) (h2 : a ∣ c) : a ∣ b + c := by
  cases h1 with d hd
  cases h2 with e he
  Hint (hidden := true) "The quotient is `d + e`."
  use d + e
  rw [hd, he, mul_add]
  rfl

Conclusion "
The distributive law `mul_add` did the work.
"
