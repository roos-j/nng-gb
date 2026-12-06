import Game.Levels.Prime.L03prime_two_le

World "Prime"
Level 4
Title "Not prime"

TheoremTab "prime"

namespace MyNat

/-- `dvd_of_not_prime n` is a proof that if `2 ≤ n` and `n` is not prime then `n` has a divisor `a` with `2 ≤ a` and `succ a ≤ n`. -/
TheoremDoc MyNat.dvd_of_not_prime as "dvd_of_not_prime" in "prime"


Introduction
"
If `n ≥ 2` is not prime then `n` has a divisor strictly between `1` and `n`.

This is pure logic once you unfold the definition of `prime`, and
`tauto` knows the definition.
"

Statement dvd_of_not_prime (n : ℕ) (h1 : 2 ≤ n) (h2 : ¬ prime n) : ∃ a, a ∣ n ∧ 2 ≤ a ∧ succ a ≤ n := by
  Hint "`tauto` can do this."
  tauto

Conclusion "
`tauto` reasons *classically*: it knows that `¬ ¬ P` implies `P`. That is
what made this work.
"
