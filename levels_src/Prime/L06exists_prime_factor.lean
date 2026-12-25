import Game.Levels.Prime.L05prime_or_dvd

World "Prime"
Level 6
Title "Strong induction"

TheoremTab "prime"

namespace MyNat

/--
## Summary

`strong_induction n with n ih` proves a goal about `n` assuming it already
holds for every *smaller* number.

## Details

After `strong_induction n with n ih` the goal is unchanged, and you get a new
hypothesis `ih : ∀ m, m < n → P m`.
Hypotheses that mention `n` become premises of `ih`, so for a goal with
`h : 2 ≤ n` you get `ih : ∀ m, m < n → 2 ≤ m → P m`.

There is no base case: for small `n` the hypothesis `ih` is simply useless.
-/
TacticDoc strong_induction

/-- Strong induction: to prove `P n` you may assume `P m` for every `m < n`. -/
theorem strong_rec {P : ℕ → Prop} (h : ∀ n, (∀ m, m < n → P m) → P n) (n : ℕ) : P n := by
  have key : ∀ b m, succ m ≤ b → P m := by
    intro b
    induction b with
    | zero =>
      intro m hm
      exact absurd (le_zero _ hm) (succ_ne_zero m)
    | succ b ih =>
      intro m hm
      apply h
      intro k hk
      exact ih k (le_trans _ _ _ hk (le_of_succ_le_succ _ _ hm))
  exact h n (key n)

/-- `strong_induction n with m ih`: like `induction n using strong_rec`; hypotheses that mention `n` are
generalized by `induction` and become premises of `ih`. -/
syntax "strong_induction " ident " with " ident ident : tactic
macro_rules
  | `(tactic| strong_induction $n with $m $ih) =>
    `(tactic| induction' $n:ident using MyNat.strong_rec with $m:ident $ih:ident)

NewTactic strong_induction

/-- `exists_prime_factor n` is a proof that if `2 ≤ n` then `n` has a prime factor. -/
TheoremDoc MyNat.exists_prime_factor as "exists_prime_factor" in "prime"


Introduction
"
Every number from `2` on has a prime factor. By the last level it is prime itself, or it
has a smaller divisor `a`; and then a prime factor of `a` will do.

Plain induction on `n` doesn't help, because `a` is not `n - 1`.
We need to assume the result for *every* number smaller than `n`.
That is what the new tactic `strong_induction` does.
Start with `strong_induction n with n ih`.
"

Statement exists_prime_factor (n : ℕ) (h : 2 ≤ n) : ∃ p, prime p ∧ p ∣ n := by
  Hint "Start with `strong_induction n with n ih`."
  strong_induction n with n ih
  Hint "`ih` says that every smaller number from `2` on has a prime factor. Is `{n}` prime itself? `have k := prime_or_dvd {n} {h}`."
  have k := prime_or_dvd n h
  cases k with k k
  · use n
    constructor
    · exact k
    · exact dvd_refl n
  · cases k with a k
    cases k with k1 k2
    cases k2 with k2 k3
    Hint "`{a}` is smaller than `{n}`, so `ih` applies to it: `apply ih {a} {k3} at {k2}`."
    apply ih a k3 at k2
    cases k2 with p k2
    cases k2 with k4 k5
    use p
    constructor
    · exact k4
    · Hint (hidden := true) "A divisor of a divisor is a divisor: `dvd_trans`."
      exact dvd_trans p a n k5 k1

Conclusion "
In this game `strong_induction` is a built-in tactic, but you could have done
without it: induct on a bound `b ≥ n`, generalizing `n`.
"
