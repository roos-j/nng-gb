import Game.Levels.Prime.L02not_prime_57

World "Prime"
Level 3
Title "Two primes"

TheoremTab "prime"

namespace MyNat

/-- `eq_of_prime_dvd p q` is a proof that if `p` and `q` are prime and `p ∣ q` then `p = q`. -/
TheoremDoc MyNat.eq_of_prime_dvd as "eq_of_prime_dvd" in "prime"


Introduction
"
Can one prime number divide another? No, unless they are the same.
"

Statement eq_of_prime_dvd (p q : ℕ) (hp : prime p) (hq : prime q) (h : p ∣ q) : p = q := by
  Hint "What do we know about the divisors of `{q}`? `cases {hq} with h1 h2`."
  cases hq with h1 h2
  Hint (hidden := true) "`apply {h2} at {h}`"
  apply h2 at h
  cases h with h h
  · Hint "`{p} = 1` is impossible, since `{p}` is prime."
    rw [h] at hp
    Hint (hidden := true) "`apply not_prime_one at {hp}`"
    apply not_prime_one at hp
    tauto
  · exact h

Conclusion "
Every prime number stands alone.
"
