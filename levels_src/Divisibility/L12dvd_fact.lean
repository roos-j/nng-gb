import Game.Levels.Divisibility.L11fact_ne_zero

World "Divisibility"
Level 12
Title "dvd_fact"

TheoremTab "!"

namespace MyNat

/-- `dvd_fact a n` is a proof that if `1 ≤ a` and `a ≤ n` then `a ∣ n !`. -/
TheoremDoc MyNat.dvd_fact as "dvd_fact" in "!"


Introduction
"
Every number from `1` to `n` divides `n !`. Induct on `n`.

In the inductive step you know `a ≤ succ d`. Take it apart with
`cases`: either `a = succ d`, or `a ≤ d` and the inductive hypothesis applies.
"

Statement dvd_fact (a n : ℕ) (h1 : 1 ≤ a) (h2 : a ≤ n) : a ∣ n ! := by
  induction n with d hd
  · Hint (hidden := true) "`h2` says `a ≤ 0`, so `a = 0`, contradicting `h1`."
    apply le_zero at h2
    rw [h2] at h1
    apply le_zero at h1
    tauto
  · rw [fact_succ]
    Hint "`cases h2 with c hc` and then `cases c with k`."
    cases h2 with c hc
    cases c with k
    · rw [add_zero] at hc
      rw [hc]
      exact dvd_mul_right a (d !)
    · rw [add_succ] at hc
      apply succ_inj at hc
      Hint "`apply dvd_trans a (d !) _` splits the goal into `a ∣ d !` and `d ! ∣ succ d * d !`."
      apply dvd_trans a (d !) _
      · apply hd
        use k
        exact hc
      · rw [mul_comm]
        exact dvd_mul_right (d !) (succ d)

Conclusion "
So `n !` is divisible by `1`, `2`, ..., `n`. Remember it: in the Temple of Primes
we will look at the number right after it, `n ! + 1`.

You have finished Divisibility World.
"
