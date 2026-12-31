import Game.Levels.Prime.L01not_prime_one

World "Prime"
Level 2
Title "Not prime"

TheoremTab "prime"

namespace MyNat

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
A famous mathematician was once asked for an example of a prime number. He took `57`.
Show him that it is not one.

To calculate with numbers you need the `decide` tactic. It is taught in Algorithm World.

There is a new tactic: `specialize`. The definition gives you a fact about *every* number `a`. If you have
`h2 : ∀ a, a ∣ 10 → a = 1 ∨ a = 10` and `h3 : 5 ∣ 10`, then `specialize h2 5 h3` puts the number and the proof in: `h2` becomes `5 = 1 ∨ 5 = 10`.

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
