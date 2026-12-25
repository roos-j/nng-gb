import Game.Levels.LessOrEqual.L12lt_succ_self

World "LessOrEqual"
Level 13
Title "lt_or_eq_of_le"

TheoremTab "≤"

namespace MyNat

/-- `lt_or_eq_of_le a b` is a proof that if `a ≤ b` then `a < b ∨ a = b`. -/
TheoremDoc MyNat.lt_or_eq_of_le as "lt_or_eq_of_le" in "≤"


Introduction
"
\"Less than or equal\" is what `≤` is called. Time to prove that it deserves the name.
"

Statement lt_or_eq_of_le (a b : ℕ) (h : a ≤ b) : a < b ∨ a = b := by
  Hint "`{b}` is `{a}` plus something: `cases {h} with c hc`."
  cases h with c hc
  Hint (hidden := true) "Is `{c}` zero or not? `cases {c} with d`."
  cases c with d
  · right
    rw [add_zero] at hc
    symm
    exact hc
  · left
    Hint (hidden := true) "`use {d}`"
    use d
    rw [hc, add_succ, succ_add]
    rfl

Conclusion "
Nice!

The next step in the development of order theory is to develop
the theory of the interplay between `≤` and multiplication.
If you've already done Multiplication World, you're now ready for
Advanced Multiplication World. Click on \"Home\" to access it.
"
