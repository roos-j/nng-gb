import Game.Levels.Prime.L06exists_prime_factor

World "Prime"
Level 7
Title "Euclid's theorem"

TheoremTab "prime"

namespace MyNat

/-- `infinite_primes n` is a proof that there is a prime `p` with `n ≤ p`. -/
TheoremDoc MyNat.infinite_primes as "infinite_primes" in "prime"


Introduction
"
The final boss: Euclid's theorem. There are infinitely many primes: for every `n` there is
a prime `p ≥ n`.

Euclid's proof: let `p` be a prime factor of `n ! + 1`. If `p ≤ n`
then `p ∣ n !` by `dvd_fact`, so `p ∣ 1` by `dvd_add_right`, so `p = 1`,
which is not prime. So `n ≤ p`.

(Remember `n !` from Divisibility World?)

First you will need `2 ≤ n ! + 1`.
"

Statement infinite_primes (n : ℕ) : ∃ p, n ≤ p ∧ prime p := by
  Hint "Start with `have h2 : 2 ≤ n ! + 1`."
  have h2 : 2 ≤ n ! + 1
  · Hint "Use `have h1 := fact_ne_zero n`."
    have h1 := fact_ne_zero n
    apply one_le_of_ne_zero at h1
    cases h1 with c hc
    use c
    Hint (hidden := true) "`rw [hc, add_right_comm, ← succ_eq_add_one, ← two_eq_succ_one]`"
    rw [hc, add_right_comm, ← succ_eq_add_one, ← two_eq_succ_one]
    rfl
  Hint "Get a prime factor of `n ! + 1`."
  apply exists_prime_factor at h2
  cases h2 with p hp
  cases hp with hp h3
  use p
  Hint "Is `n ≤ p`? Use `by_cases`."
  by_cases h4 : n ≤ p
  · tauto
  · have h5 := le_total n p
    cases h5 with h5 h5
    · tauto
    · Hint "Now `p ≤ n`. Show that `p ∣ 1`."
      cases hp with h6 h7
      Hint (hidden := true) "`have h8 := le_trans 1 2 {p} (le_succ_self 1) {h6}` gives `1 ≤ {p}`, which `dvd_fact` needs."
      have h8 := le_trans 1 2 p (le_succ_self 1) h6
      apply dvd_fact p n h8 at h5
      apply dvd_add_right p (n !) 1 h5 at h3
      apply dvd_one at h3
      Hint "`{p} = 1`, but a prime is at least `2`."
      rw [h3] at h6
      apply le_one at h6
      tauto

Conclusion "
Congratulations! You have proved Euclid's theorem, one of the oldest and
most beautiful results in mathematics, from the axioms of the natural numbers.

Everything you used (addition, multiplication, `≤`, divisibility, factorials, primes)
was built from `0` and `succ` in this game.
"
