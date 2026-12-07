import Game.Levels.Divisibility

World "Prime"
Level 1
Title "Factorials"

TheoremTab "!"

namespace MyNat

/--
`n !` is the factorial of `n`, the product `1 * 2 * ... * n`.

It is defined by recursion: `0 ! = 1` and `(succ n)! = succ n * n !`.
-/
DefinitionDoc factorial as "!"

/-- the factorial, by recursion like addition -/
def factorial : ℕ → ℕ
  | zero => 1
  | succ n => succ n * factorial n

notation:10000 n "!" => factorial n

theorem fact_zero : (0 : ℕ) ! = 1 := rfl
theorem fact_succ (n : ℕ) : (succ n) ! = succ n * n ! := rfl

NewDefinition factorial

/-- `fact_zero` is a proof that `0 ! = 1`. -/
TheoremDoc MyNat.fact_zero as "fact_zero" in "!"

/-- `fact_succ n` is a proof that `(succ n)! = succ n * n !`. -/
TheoremDoc MyNat.fact_succ as "fact_succ" in "!"

NewTheorem MyNat.fact_zero MyNat.fact_succ

/-- `fact_ne_zero n` is a proof that `n ! ≠ 0`. -/
TheoremDoc MyNat.fact_ne_zero as "fact_ne_zero" in "!"


Introduction
"
Welcome to the Temple of Primes! The goal here is Euclid's theorem:
there are infinitely many prime numbers.

Euclid's idea uses the number `n ! + 1`, where `n !` (the *factorial*
of `n`) is `1 * 2 * ... * n`. In this game factorial is defined by recursion,
just like addition:

* `fact_zero : 0 ! = 1`
* `fact_succ n : (succ n)! = succ n * n !`

Warm up by proving that a factorial is never zero.
"

Statement fact_ne_zero (n : ℕ) : n ! ≠ 0 := by
  Hint "Induction on `n`."
  induction n with d hd
  · rw [fact_zero]
    exact one_ne_zero
  · rw [fact_succ]
    Hint (hidden := true) "`apply mul_ne_zero` leaves two goals."
    apply mul_ne_zero
    · Hint (hidden := true) "`symm` turns `≠` around."
      symm
      exact zero_ne_succ d
    · exact hd

Conclusion "
A product of nonzero numbers is nonzero.
"
