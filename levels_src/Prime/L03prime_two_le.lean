import Game.Levels.Prime.L02dvd_fact

World "Prime"
Level 3
Title "Prime numbers"

TheoremTab "prime"

namespace MyNat

/--
`prime p` means `2 ≤ p ∧ ¬ ∃ a, a ∣ p ∧ 2 ≤ a ∧ succ a ≤ p`:
`p` is at least `2`, and no number between `2` and `p - 1` divides `p`.

Here `¬ P` means `P → False`.

Take a hypothesis `hp : prime p` apart with `cases hp with h1 h2`.
`tauto` knows this definition.
-/
DefinitionDoc prime as "prime"

/-- `prime p`: `p ≥ 2` and nothing between `2` and `p - 1` divides `p`. Reducible, so that `tauto` sees through it,
as the game's `tauto` does. -/
abbrev prime (p : ℕ) : Prop := 2 ≤ p ∧ ¬ ∃ a, a ∣ p ∧ 2 ≤ a ∧ succ a ≤ p

NewDefinition prime

/-- `prime_two_le p` is a proof that if `prime p` then `2 ≤ p`. -/
TheoremDoc MyNat.prime_two_le as "prime_two_le" in "prime"


Introduction
"
Here is the definition of a prime number in this game:

`prime p` means `2 ≤ p ∧ ¬ ∃ a, a ∣ p ∧ 2 ≤ a ∧ succ a ≤ p`.

In words: `p` is at least `2`, and there is no divisor `a` of `p`
with `2 ≤ a < p`. (`¬ P` means `P → False`.)

A hypothesis `hp : prime p` is an "and", so you can split it in two
with `cases hp with h1 h2`.
"

Statement prime_two_le (p : ℕ) (hp : prime p) : 2 ≤ p := by
  Hint "Start with `cases hp with h1 h2`."
  cases hp with h1 h2
  exact h1

Conclusion "
Every prime is at least `2`.
"
