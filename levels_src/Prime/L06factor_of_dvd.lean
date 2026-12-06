import Game.Levels.Prime.L05prime_two

World "Prime"
Level 6
Title "factor_of_dvd"

TheoremTab "prime"

namespace MyNat

/-- `factor_of_dvd a n` is a proof that if `a ∣ n` and `a` has a prime factor then `n` has a prime factor. -/
TheoremDoc MyNat.factor_of_dvd as "factor_of_dvd" in "prime"


Introduction
"
If `a ∣ n` and `p` is a prime factor of `a`, then `p` is a prime factor of `n`.

When the goal is an "and" and you have proofs of both halves as
hypotheses, `tauto` will finish.
"

Statement factor_of_dvd (a n : ℕ) (h1 : a ∣ n) (h2 : ∃ p, prime p ∧ p ∣ a) : ∃ p, prime p ∧ p ∣ n := by
  cases h2 with p hp
  cases hp with hp h3
  use p
  Hint (hidden := true) "Make a proof of `{p} ∣ {n}` with `have h4 := dvd_trans p a n h3 h1`."
  have h4 := dvd_trans p a n h3 h1
  tauto

Conclusion "
A divisor of a divisor is a divisor.
"
