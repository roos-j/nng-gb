import Game.Levels.AdvMultiplication.L10mul_left_cancel

World "AdvMultiplication"
Level 11
Title "mul_le_left_cancel"

TheoremTab "≤"

namespace MyNat

/-- `mul_le_left_cancel a b c` is a proof that if `a ≠ 0` and `a * b ≤ a * c` then `b ≤ c`. -/
TheoremDoc MyNat.mul_le_left_cancel as "mul_le_left_cancel" in "≤"


Introduction
"
If `a ≠ 0` you can cancel it in `a * b = a * c`. You can do the same with `≤`,
and the last level will help you.
"

Statement mul_le_left_cancel (a b c : ℕ) (ha : a ≠ 0) (h : a * b ≤ a * c) : b ≤ c := by
  Hint "Either `{b} ≤ {c}` or `{c} ≤ {b}`: `have k := le_total {b} {c}`."
  have k := le_total b c
  cases k with k k
  · exact k
  · Hint "In this case the two products are less than or equal to each other. So they are equal."
    Hint (hidden := true) "`apply mul_le_mul_right {c} {b} {a} at {k}`"
    apply mul_le_mul_right c b a at k
    rw [mul_comm c a, mul_comm b a] at k
    Hint (hidden := true) "`have h2 := le_antisymm ({a} * {b}) ({a} * {c}) {h} {k}`"
    have h2 := le_antisymm (a * b) (a * c) h k
    apply mul_left_cancel a b c ha at h2
    rw [h2]
    exact le_refl c

Conclusion "
In Lean's library this theorem is called `le_of_mul_le_mul_left`.

We now have all the tools necessary to set up the basic theory of divisibility of naturals.
"
