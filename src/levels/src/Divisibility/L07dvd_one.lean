import Game.Levels.Divisibility.L06dvd_add

World "Divisibility"
Level 7
Title "dvd_one"

TheoremTab "∣"

namespace MyNat

/-- `dvd_one a` is a proof that if `a ∣ 1` then `a = 1`. -/
TheoremDoc MyNat.dvd_one as "dvd_one" in "∣"


Introduction
"
The only number which divides `1` is `1`. Advanced Multiplication
World did all the hard work for us.
"

Statement dvd_one (a : ℕ) (h : a ∣ 1) : a = 1 := by
  cases h with c hc
  Hint (hidden := true) "Flip `hc` with `symm` and then use `mul_right_eq_one`."
  symm at hc
  apply mul_right_eq_one at hc
  exact hc

Conclusion "
This fact will be crucial in the Temple of Primes.
"
