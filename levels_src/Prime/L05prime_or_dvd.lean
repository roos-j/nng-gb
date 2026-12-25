import Game.Levels.Prime.L04not_prime_mul

World "Prime"
Level 5
Title "Prime or composite"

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

/-- `prime_or_dvd n` is a proof that if `2 ≤ n` then `n` is prime or has a divisor `a` with `1 < a` and `a < n`. -/
TheoremDoc MyNat.prime_or_dvd as "prime_or_dvd" in "prime"


Introduction
"
A number from `2` on is prime, or it is *composite*: something strictly between `1` and the number divides it.
There is nothing else.

Here is a new tactic for \"either or\", `by_cases`. Every statement is true or false, and `by_cases h : P` splits
the proof into these two cases.

Either there is such a divisor, or there is none. In the second case show that `n` is prime. This is a long proof, but a
straight one: every divisor `a` satisfies `1 ≤ a` and `a ≤ n`. When both are strict, `a` lies in between, and there is
nothing in between. When one of them is an equality, `a` is `1` or `n`.
"

Statement prime_or_dvd (n : ℕ) (h1 : 2 ≤ n) : prime n ∨ ∃ a, a ∣ n ∧ 1 < a ∧ a < n := by
  Hint "Start with `by_cases h : ∃ a, a ∣ {n} ∧ 1 < a ∧ a < {n}`. You can copy that from the goal."
  by_cases h : ∃ a, a ∣ n ∧ 1 < a ∧ a < n
  · right
    exact h
  · left
    constructor
    · exact h1
    · intro a
      intro ha
      Hint "Which numbers can divide `{n}`? `dvd_bounds` knows: `have hh : 1 ≤ {a} ∧ {a} ≤ {n}`."
      have hh : 1 ≤ a ∧ a ≤ n
      · Hint (hidden := true) "`apply dvd_bounds a {n} {ha}` leaves `{n} ≠ 0`."
        apply dvd_bounds a n ha
        intro h0
        rw [h0] at h1
        apply le_zero at h1
        tauto
      cases hh with h4 h3
      Hint "`lt_or_eq_of_le` makes two cases of a `≤`. Use it at `{h4}` and at `{h3}`."
      apply lt_or_eq_of_le at h3
      apply lt_or_eq_of_le at h4
      cases h3 with h3 h3
      · Hint "Now `{a} < {n}`. But `{h}` says that nothing lies strictly between `1` and `{n}`: `have h5 : ¬ 1 < {a}`."
        have h5 : ¬ 1 < a
        · intro h6
          Hint (hidden := true) "`apply {h}`"
          apply h
          use a
          tauto
        cases h4 with h4 h4
        · tauto
        · tauto
      · tauto

Conclusion "
Prime or composite: you have just shown that there is no third kind.
"
