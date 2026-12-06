import Game.Levels.Prime.L04dvd_of_not_prime

World "Prime"
Level 5
Title "by_cases"

TheoremTab "prime"

namespace MyNat

/--
## Summary

`by_cases h : P` splits the proof into two cases: one where you have `h : P`
and one where you have `h : ¬ P`.

## Example

If you are trying to prove something about `n` and it would help to know
whether `n` is prime, `by_cases h : prime n` gives you two goals, one with
`h : prime n` and one with `h : ¬ prime n`.
-/
TacticDoc by_cases

NewTactic by_cases

/-- `prime_two` is a proof that `2` is prime. -/
TheoremDoc MyNat.prime_two as "prime_two" in "prime"


Introduction
"
Let's prove that `2` is prime. Here is a new tactic, `by_cases`.
Every proposition is either true or false, and `by_cases h : P` splits
the proof into the two cases.

Try `by_cases h : prime 2`. The first case is easy. In the second case
`dvd_of_not_prime` gives you a divisor `a` with `2 ≤ a` and `succ a ≤ 2`,
which is impossible.
"

Statement prime_two : prime 2 := by
  Hint "Start with `by_cases h : prime 2`."
  by_cases h : prime 2
  · exact h
  · Hint (hidden := true) "`apply dvd_of_not_prime 2 (le_refl 2) at h`."
    apply dvd_of_not_prime 2 (le_refl 2) at h
    cases h with a ha
    cases ha with h1 h2
    cases h2 with h2 h3
    Hint (hidden := true) "`le_of_succ_le_succ` turns `succ a ≤ 2` into `a ≤ 1`."
    apply le_of_succ_le_succ at h3
    have h4 := le_trans 2 a 1 h2 h3
    Hint "`2 ≤ 1` is false, and `tauto` knows it."
    tauto

Conclusion "
That was a proof by contradiction: we assumed `2` is not prime and derived
something false.
"
