import Game.Levels.LessOrEqual.L11le_two

World "LessOrEqual"
Level 12
Title "lt_succ_self"

TheoremTab "≤"

namespace MyNat

/--
`a < b` is *notation* for `succ a ≤ b`.

So everything that works with `≤` works with `<`. If your goal is `a < b` then you can `use` a number,
and if `h : a < b` then `cases h with c hc` gives you `hc : b = succ a + c`.
-/
DefinitionDoc LT as "<"

/-- `a < b` means `succ a ≤ b`. -/
def lt (a b : ℕ) : Prop := succ a ≤ b

instance : LT MyNat := ⟨MyNat.lt⟩

NewDefinition LT

/-- `lt_succ_self a` is a proof that `a < succ a`. -/
TheoremDoc MyNat.lt_succ_self as "lt_succ_self" in "≤"


Introduction
"
One symbol is still missing: `<`. We don't need anything new for it, because `a < b` says
that `a + 1` is at most `b`. So in this game `a < b` is *notation* for `succ a ≤ b`.

Prove that every number is smaller than the next one.
"

Statement lt_succ_self (a : ℕ) : a < succ a := by
  Hint "The goal means `succ {a} ≤ succ {a}`."
  Hint (hidden := true) "`exact le_refl (succ {a})`"
  exact le_refl (succ a)

Conclusion "
For Lean, `a < succ a` and `succ a ≤ succ a` are the same statement.
"
