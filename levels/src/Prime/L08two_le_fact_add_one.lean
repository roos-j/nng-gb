import Game.Levels.Prime.L07exists_prime_factor

World "Prime"
Level 8
Title "The number after n !"

TheoremTab "prime"

namespace MyNat

/-- `two_le_fact_add_one n` is a proof that `2 ≤ n ! + 1`. -/
TheoremDoc MyNat.two_le_fact_add_one as "two_le_fact_add_one" in "prime"


Introduction
"
This level prepares for the final boss. The number `n ! + 1` will be important there, and we will have
to know that it is at least `2`.

(Remember `n !` from Divisibility World?)
"

Statement two_le_fact_add_one (n : ℕ) : 2 ≤ n ! + 1 := by
  Hint "A factorial is never zero, so it is at least `1`."
  Hint (hidden := true) "`have h1 := fact_ne_zero n`"
  have h1 := fact_ne_zero n
  apply one_le_of_ne_zero at h1
  Hint "What does `1 ≤ n !` mean? `cases {h1} with c hc`."
  cases h1 with c hc
  use c
  Hint (hidden := true) "`rw [hc, add_right_comm, ← succ_eq_add_one, ← two_eq_succ_one]`"
  rw [hc, add_right_comm, ← succ_eq_add_one, ← two_eq_succ_one]
  rfl

Conclusion "
Now you have everything that you need for the final boss.
"
