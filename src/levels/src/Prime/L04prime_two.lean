import Game.Levels.Prime.L03eq_of_prime_dvd

World "Prime"
Level 4
Title "Two is prime"

TheoremTab "prime"

namespace MyNat

/-- `prime_two` is a proof that `2` is prime. -/
TheoremDoc MyNat.prime_two as "prime_two" in "prime"


Introduction
"
Now let's prove that a number *is* prime. `2`, for example.

It has to be shown that *every* `a` which divides `2` is `1` or `2`. For most of them that is easy, for they
are too big.

Try without `norm_num`.
"

Statement prime_two : prime 2 := by
  Hint "`constructor` splits the definition in two."
  constructor
  · exact le_refl 2
  · intro a
    intro ha
    Hint "How big can a divisor of `2` be? Divisibility World has a lemma for that: `dvd_bounds`."
    Hint (hidden := true) "`dvd_bounds` needs to know that `2 ≠ 0`. Start with `have h2 : 2 ≠ 0`."
    have h2 : 2 ≠ 0
    · tauto
    Hint (hidden := true) "`have k := dvd_bounds {a} 2 {ha} {h2}`"
    have k := dvd_bounds a 2 ha h2
    cases k with k1 k2
    Hint "Which numbers are at most `2`? There was a lemma for that in ≤ World."
    Hint (hidden := true) "`apply le_two at {k2}`"
    apply le_two at k2
    cases k2 with k2 k2
    · rw [k2] at ha
      Hint (hidden := true) "What does `0` divide? `apply eq_zero_of_zero_dvd at {ha}`."
      apply eq_zero_of_zero_dvd at ha
      tauto
    · exact k2

Conclusion "
Two is the only even prime number. Which makes it the oddest of them all.
"
