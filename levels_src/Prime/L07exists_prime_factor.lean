import Game.Levels.Prime.L06factor_of_dvd

World "Prime"
Level 7
Title "Strong induction"

TheoremTab "prime"

namespace MyNat

/--
## Summary

`strong_induction n with n ih` proves a goal about `n` assuming it already
holds for every *smaller* number.

## Details

After `strong_induction n with n ih` the goal is unchanged, and you get a new
hypothesis `ih : ∀ m, succ m ≤ n → P m` (`succ m ≤ n` means `m < n`).
Hypotheses that mention `n` become premises of `ih`, so for a goal with
`h : 2 ≤ n` you get `ih : ∀ m, succ m ≤ n → 2 ≤ m → P m`.

There is no base case: for small `n` the hypothesis `ih` is simply useless.
-/
TacticDoc strong_induction

/-- Strong induction: to prove `P n` you may assume `P m` for every `m < n`. -/
theorem strong_rec {P : ℕ → Prop} (h : ∀ n, (∀ m, succ m ≤ n → P m) → P n) (n : ℕ) : P n := by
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
    `(tactic| (induction $n:ident using MyNat.strong_rec; rename_i $m:ident $ih:ident))

NewTactic strong_induction

/-- `exists_prime_factor n` is a proof that if `2 ≤ n` then `n` has a prime factor. -/
TheoremDoc MyNat.exists_prime_factor as "exists_prime_factor" in "prime"


Introduction
"
Every number `n ≥ 2` has a prime factor. If `n` is prime we are done;
if not, it has a smaller divisor `a ≥ 2`, and *its* prime factor works.

Plain induction on `n` doesn't help, because `a` is not `n - 1`.
We need to assume the result for *every* number smaller than `n`.
That is what the new tactic `strong_induction` does.
Start with `strong_induction n with n ih`.
"

Statement exists_prime_factor (n : ℕ) (h : 2 ≤ n) : ∃ p, prime p ∧ p ∣ n := by
  Hint "Start with `strong_induction n with n ih`."
  strong_induction n with n ih
  Hint "`ih` says every smaller number at least `2` has a prime factor. Now `by_cases hp : prime n`."
  by_cases hp : prime n
  · use n
    have h3 := dvd_refl n
    tauto
  · Hint (hidden := true) "`apply dvd_of_not_prime n h at hp`."
    apply dvd_of_not_prime n h at hp
    cases hp with a ha
    cases ha with h3 h4
    cases h4 with h4 h5
    Hint "`a` is smaller than `{n}`, so `ih` applies to it: `apply ih a h5 at h4`."
    apply ih a h5 at h4
    exact factor_of_dvd a n h3 h4

Conclusion "
In this game `strong_induction` is a built-in tactic, but you could have done
without it: induct on a bound `b ≥ n`, generalizing `n`.
"
