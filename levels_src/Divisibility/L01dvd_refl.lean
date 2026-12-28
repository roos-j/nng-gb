import Game.Levels.AdvMultiplication

World "Divisibility"
Level 1
Title "dvd_refl"

TheoremTab "∣"

namespace MyNat

/--
`a ∣ b` is *notation* for `∃ c, b = a * c`. Read it as "`a` divides `b`".

The symbol is not the ordinary vertical bar: on a computer keyboard it is typed as `\dvd`.

If your goal is `a ∣ b` you can make progress with `use`, and if you have a hypothesis
`h : a ∣ b` you can take it apart with `cases h with c hc`, which gives you `hc : b = a * c`.
-/
DefinitionDoc Dvd as "∣"

/-- `a ∣ b` means `∃ c, b = a * c` (like `≤`, a definition behind notation). -/
def dvd (a b : ℕ) : Prop := ∃ c, b = a * c

instance : Dvd MyNat := ⟨MyNat.dvd⟩

theorem dvd_iff_exists_mul (a b : ℕ) : a ∣ b ↔ ∃ c, b = a * c := Iff.rfl

NewDefinition Dvd

/-- `dvd_refl a` is a proof that `a ∣ a`. -/
TheoremDoc MyNat.dvd_refl as "dvd_refl" in "∣"


Introduction
"
Welcome to Divisibility World! Here we learn what it means for one number
to divide another.

`a ∣ b` is *notation* for `∃ c, b = a * c`. So it works just like `≤`
from ≤ World: to prove `a ∣ b` you `use` the quotient, and to take
apart a hypothesis `h : a ∣ b` you write `cases h with c hc`.

Let's start by showing that every number divides itself.

Try without `norm_num`.
"

Statement dvd_refl (a : ℕ) : a ∣ a := by
  Hint "The goal is `∃ c, {a} = {a} * c` in disguise. Which `c` works? Try `use 1`."
  use 1
  Hint "Now it's just algebra."
  rw [mul_one]
  rfl

Conclusion "
Every number divides itself, because `a = a * 1`.
"
