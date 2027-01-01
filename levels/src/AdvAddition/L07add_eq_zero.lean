import Game.Levels.AdvAddition.L06add_left_eq_zero

World "AdvAddition"
Level 7
Title "add_eq_zero"

TheoremTab "+"

namespace MyNat

/--
## Summary

`constructor` splits a goal `P ∧ Q` ("`P` and `Q`") into two goals, `P` and `Q`.

If you *have* a hypothesis `h : P ∧ Q`, take it apart with `cases h with h1 h2`.
-/
TacticDoc constructor

NewTactic constructor

/-- `add_eq_zero a b` is a proof that if `a + b = 0` then `a = 0 ∧ b = 0`. -/
TheoremDoc MyNat.add_eq_zero as "add_eq_zero" in "+"


Introduction
"
Let's put the last two levels together: if `a + b = 0` then `a = 0` *and* `b = 0`.

`P ∧ Q` means \"`P` and `Q`\". To prove it you have to prove both. The new tactic
`constructor` makes two goals of it.
"

Statement add_eq_zero (a b : ℕ) (h : a + b = 0) : a = 0 ∧ b = 0 := by
  Hint "Start with `constructor`."
  constructor
  · Hint (hidden := true) "`apply add_right_eq_zero at {h}`"
    apply add_right_eq_zero at h
    exact h
  · Hint (hidden := true) "And now the other one: `add_left_eq_zero`."
    apply add_left_eq_zero at h
    exact h

Conclusion "
That's the end of Advanced Addition World! You'll need these theorems
for the next world, `≤` World. Click on \"Home\" to access it.
"
