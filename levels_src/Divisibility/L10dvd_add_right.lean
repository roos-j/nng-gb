import Game.Levels.Divisibility.L09dvd_antisymm

World "Divisibility"
Level 10
Title "dvd_add_right"

TheoremTab "∣"

namespace MyNat

/-- `dvd_add_right a b c` is a proof that if `a ∣ b` and `a ∣ b + c` then `a ∣ c`. -/
TheoremDoc MyNat.dvd_add_right as "dvd_add_right" in "∣"


Introduction
"
The boss level of Divisibility World: if `a ∣ b` and `a ∣ b + c`
then `a ∣ c`.

This would be easy with subtraction, but there is no subtraction in this game!
After unpacking you have `a * d + c = a * e`. Compare `d` and `e` with `le_total`:
either `e = d + k`, and then `c = a * k`; or `d = e + k`, and then `c` must be zero.
"

Statement dvd_add_right (a b c : ℕ) (h1 : a ∣ b) (h2 : a ∣ b + c) : a ∣ c := by
  cases h1 with d hd
  cases h2 with e he
  rw [hd] at he
  Hint "Now `have h3 := le_total d e` and split it into two cases."
  have h3 := le_total d e
  cases h3 with h3 h3
  · cases h3 with k hk
    Hint (hidden := true) "`rw [hk, mul_add] at he` and then cancel."
    rw [hk, mul_add] at he
    apply add_left_cancel at he
    use k
    exact he
  · cases h3 with k hk
    Hint (hidden := true) "`rw [hk, mul_add, add_assoc] at he` and then use the lemmas from Advanced Addition World."
    rw [hk, mul_add, add_assoc] at he
    apply add_right_eq_self at he
    apply add_left_eq_zero at he
    use 0
    rw [he, mul_zero]
    rfl

Conclusion "
Congratulations! This lemma is the key to Euclid's proof that there are
infinitely many primes, which awaits you in the Temple of Primes.

The last two levels in this world are easier. We will need them in the Temple of Primes, too.
"
