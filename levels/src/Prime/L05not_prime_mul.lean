import Game.Levels.Prime.L04prime_two

World "Prime"
Level 5
Title "Products"

TheoremTab "prime"

namespace MyNat

/-- `not_prime_mul a b` is a proof that if `a ≠ 1` and `b ≠ 1` then `a * b` is not prime. -/
TheoremDoc MyNat.not_prime_mul as "not_prime_mul" in "prime"


Introduction
"
`57 = 3 * 19` is not prime. In general, a product is never a prime number, unless one of its factors is `1`.
"

Statement not_prime_mul (a b : ℕ) (ha : a ≠ 1) (hb : b ≠ 1) : ¬ prime (a * b) := by
  intro h
  cases h with h1 h2
  Hint "`{a}` divides `{a} * {b}`, by `dvd_mul_right`. What does `{h2}` say about it?"
  Hint (hidden := true) "`have h3 := {h2} {a} (dvd_mul_right {a} {b})`"
  have h3 := h2 a (dvd_mul_right a b)
  cases h3 with h3 h3
  · tauto
  · Hint "Remember the last lemma of Advanced Multiplication World."
    symm at h3
    apply mul_right_eq_self at h3
    · tauto
    · Hint "Can `{a}` be `0`? Then the product is, too."
      intro h4
      rw [h4, zero_mul] at h1
      apply le_zero at h1
      tauto

Conclusion "
In Lean this is `Nat.not_prime_mul`.
"
