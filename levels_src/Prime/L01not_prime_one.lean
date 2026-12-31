import Game.Levels.Divisibility

World "Prime"
Level 1
Title "One is not prime"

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

/-- `not_prime_one` is a proof that `1` is not prime. -/
TheoremDoc MyNat.not_prime_one as "not_prime_one" in "prime"


Introduction
"
Welcome to the Temple of Primes! A prime number is a number from `2` on which only `1` and the
number itself divide. In this game:

`prime p` means `2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p`.

Only `1` and the number itself divide `1`. All the same it is not a prime number, for it is too small.

You have to prove `¬ prime 1`, that is `prime 1 → False`.

Try without `norm_num`.
"

Statement not_prime_one : ¬ prime 1 := by
  Hint "Assume that `1` is prime: `intro h`."
  intro h
  Hint "`cases {h} with h1 h2` takes the definition apart."
  cases h with h1 h2
  Hint "Can `2 ≤ 1` be true? There was a lemma about `a ≤ 1` in ≤ World."
  Hint (hidden := true) "`apply le_one at {h1}`"
  apply le_one at h1
  tauto

Conclusion "
If `1` were a prime number, numbers would no longer be products of primes in one way only.
"
