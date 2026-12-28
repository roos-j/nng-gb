import Game.Levels.Divisibility

World "Prime"
Level 1
Title "Not prime"

TheoremTab "prime"

namespace MyNat

/--
`prime p` means `2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p`:
`p` is at least `2`, and nothing divides it except `1` and `p` itself.

* If you have `hp : prime p`, take it apart with `cases hp with h1 h2`.
* If `prime p` is your goal, split it with `constructor`.

(In Lean with Mathlib this is the theorem `Nat.prime_def`.)
-/
DefinitionDoc prime as "prime"

/-- `prime p`: `p` is at least `2` and its only divisors are `1` and `p`. -/
def prime (p : ℕ) : Prop := 2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p

NewDefinition prime

/--
## Summary

`specialize h x` puts a value into a hypothesis that speaks about *every* number: if `h : ∀ a, P a`,
then after `specialize h 3` it says `h : P 3`.

If `h : P → Q` and `hp : P`, then `specialize h hp` turns it into `h : Q`. Several inputs can be given at once:
`specialize h 3 hp`.

The old `h` is gone. If you still need it, use `have h2 := h 3` instead.

## Example

If `h : ∀ a, a ∣ p → a = 1 ∨ a = p` and `h3 : 3 ∣ p`, then `specialize h 3 h3`
changes `h` to `3 = 1 ∨ 3 = p`.
-/
TacticDoc specialize

NewTactic specialize



Introduction
"
Welcome to the Temple of Primes! A prime number is a number from `2` on which only `1` and the
number itself divide. In this game:

`prime p` means `2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p`.

A famous mathematician was once asked for an example of a prime number. He took `57`.
Show him that it is not one.

You have to prove `¬ prime 57`, that is `prime 57 → False`. So start with `intro h`.

There is a new tactic: `specialize`. The definition gives you a fact about *every* number `a`. If you have
`h2 : ∀ a, a ∣ 57 → a = 1 ∨ a = 57` and `h3 : 3 ∣ 57`, then `specialize h2 3 h3` puts the number and the proof in: `h2` becomes `3 = 1 ∨ 3 = 57`.

Try without `norm_num`.
"

Statement : ¬ prime 57 := by
  Hint "Assume that `57` is prime: `intro h`."
  intro h
  Hint "`cases {h} with h1 h2` takes the definition apart."
  cases h with h1 h2
  Hint "`{h2}` says that every divisor of `57` is `1` or `57`. So you only need one divisor for which this is wrong. Prove with `have` that it divides `57`."
  Hint (hidden := true) "`have h3 : 3 ∣ 57`"
  have h3 : 3 ∣ 57
  · Hint (hidden := true) "`57 = 3 * 19`. You can write `19` as `9 + 9 + 1`."
    use 9 + 9 + 1
    Hint (hidden := true) "`decide` can calculate."
    decide
  Hint (hidden := true) "`specialize {h2} 3 {h3}`"
  specialize h2 3 h3
  tauto

Conclusion "
`57 = 3 * 19`. It has been called a prime ever since, but only as a joke.
"
