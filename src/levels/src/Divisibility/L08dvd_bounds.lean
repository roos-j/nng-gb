import Game.Levels.Divisibility.L07dvd_one

World "Divisibility"
Level 8
Title "dvd_bounds"

TheoremTab "∣"

namespace MyNat

/-- `dvd_bounds a b` is a proof that if `a ∣ b` and `b ≠ 0` then `1 ≤ a ∧ a ≤ b`. -/
TheoremDoc MyNat.dvd_bounds as "dvd_bounds" in "∣"


Introduction
"
The divisors of a nonzero number lie between `1` and that number.
Note that we really do need `b ≠ 0` here, because every number divides `0`.

The goal is an \"and\", so start with `constructor`.
"

Statement dvd_bounds (a b : ℕ) (h1 : a ∣ b) (h2 : b ≠ 0) : 1 ≤ a ∧ a ≤ b := by
  constructor
  · Hint (hidden := true) "`one_le_of_ne_zero` changes the goal to `{a} ≠ 0`. And if `{a}` was `0`?"
    apply one_le_of_ne_zero
    intro h
    rw [h] at h1
    apply eq_zero_of_zero_dvd at h1
    tauto
  · cases h1 with c hc
    Hint (hidden := true) "Rewrite `{hc}` everywhere, then look for a lemma from Advanced Multiplication World."
    rw [hc] at h2
    rw [hc]
    exact le_mul_right a c h2

Conclusion "
So a number has only finitely many divisors: to know them all, we only have to look at the
numbers from `1` to `b`.

In Lean the second half is called `Nat.le_of_dvd`.
"
