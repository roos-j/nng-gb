"""Writes Divisibility World and Prime World in NNG4 level format."""
import os
BASE = '/home/claude/ext/nng4/src/Game/Levels'

def level(world, n, fname, title, tab, docs, intro, stmt, proof, concl, prev, extra=''):
    imp = f'import Game.Levels.{world}.{prev}' if prev else 'import Game.Levels.AdvMultiplication'
    s = f'''{imp}

World "{world}"
Level {n}
Title "{title}"

TheoremTab "{tab}"

namespace MyNat
{extra}
{docs}

Introduction
"
{intro.strip()}
"

Statement {stmt} := by
{proof.rstrip()}

Conclusion "
{concl.strip()}
"
'''
    return s

def thmdoc(name, text, tab):
    return f'/-- {text} -/\nTheoremDoc MyNat.{name} as "{name}" in "{tab}"\n'

def write_world(world, title, intro, levels, prev_world):
    os.makedirs(f'{BASE}/{world}', exist_ok=True)
    prev = None
    files = []
    for i, L in enumerate(levels, 1):
        fname = f'L{i:02d}{L["name"]}'
        s = level(world, i, fname, L['title'], L['tab'], L['docs'], L['intro'], L['stmt'], L['proof'],
                  L['concl'], prev, L.get('extra', ''))
        if prev is None:
            s = s.replace('import Game.Levels.AdvMultiplication', f'import Game.Levels.{prev_world}')
        open(f'{BASE}/{world}/{fname}.lean', 'w').write(s)
        prev = fname; files.append(fname)
    w = '\n'.join(f'import Game.Levels.{world}.{f}' for f in files)
    w += f'\n\nWorld "{world}"\nTitle "{title}"\n\nIntroduction\n"\n{intro.strip()}\n"\n'
    open(f'{BASE}/{world}.lean', 'w').write(w)

# ======================================================================= Divisibility World
D = []
D.append(dict(name='dvd_refl', title='dvd_refl', tab='∣', extra='''
/--
`a ∣ b` is *notation* for `∃ c, b = a * c`. Read it as "`a` divides `b`".

The symbol is not the ordinary vertical bar: on a computer keyboard it is typed as `\\dvd`.

If your goal is `a ∣ b` you can make progress with `use`, and if you have a hypothesis
`h : a ∣ b` you can take it apart with `cases h with c hc`, which gives you `hc : b = a * c`.
-/
DefinitionDoc Dvd as "∣"

/-- `a ∣ b` means `∃ c, b = a * c` (like `≤`, a definition behind notation). -/
def dvd (a b : ℕ) : Prop := ∃ c, b = a * c

instance : Dvd MyNat := ⟨MyNat.dvd⟩

theorem dvd_iff_exists_mul (a b : ℕ) : a ∣ b ↔ ∃ c, b = a * c := Iff.rfl

NewDefinition Dvd
''',
    docs=thmdoc('dvd_refl', '`dvd_refl a` is a proof that `a ∣ a`.', '∣'),
    intro='''
Welcome to Divisibility World! Here we learn what it means for one number
to divide another.

`a ∣ b` is *notation* for `∃ c, b = a * c`. So it works just like `≤`
from ≤ World: to prove `a ∣ b` you `use` the quotient, and to take
apart a hypothesis `h : a ∣ b` you write `cases h with c hc`.

Let's start by showing that every number divides itself.
''',
    stmt='dvd_refl (a : ℕ) : a ∣ a',
    proof='''  Hint "The goal is `∃ c, {a} = {a} * c` in disguise. Which `c` works? Try `use 1`."
  use 1
  Hint "Now it's just algebra."
  rw [mul_one]
  rfl''',
    concl='Every number divides itself, because `a = a * 1`.'))

D.append(dict(name='one_dvd', title='one_dvd', tab='∣',
    docs=thmdoc('one_dvd', '`one_dvd a` is a proof that `1 ∣ a`.', '∣'),
    intro='One divides every number.',
    stmt='one_dvd (a : ℕ) : 1 ∣ a',
    proof='''  Hint (hidden := true) "What do you need to multiply `1` by to get `{a}`?"
  use a
  rw [one_mul]
  rfl''',
    concl='The quotient here is `a` itself.'))

D.append(dict(name='dvd_zero', title='dvd_zero', tab='∣',
    docs=thmdoc('dvd_zero', '`dvd_zero a` is a proof that `a ∣ 0`.', '∣'),
    intro='''
Every number divides zero. This surprises some people:
`0 ∣ 0` is true!
''',
    stmt='dvd_zero (a : ℕ) : a ∣ 0',
    proof='''  Hint (hidden := true) "`use 0`."
  use 0
  rw [mul_zero]
  rfl''',
    concl='''
Note that `a ∣ b` does not mean "`b` divided by `a`". It is a *proposition*,
not a number: it is either true or false.
'''))

D.append(dict(name='dvd_mul_right', title='dvd_mul_right', tab='∣',
    docs=thmdoc('dvd_mul_right', '`dvd_mul_right a b` is a proof that `a ∣ a * b`.', '∣'),
    intro='A number divides any multiple of itself.',
    stmt='dvd_mul_right (a b : ℕ) : a ∣ a * b',
    proof='''  use b
  Hint "This goal is true by definition."
  rfl''',
    concl='We will often need this one later.'))

D.append(dict(name='dvd_trans', title='dvd_trans', tab='∣',
    docs=thmdoc('dvd_trans', '`dvd_trans a b c` is a proof that if `a ∣ b` and `b ∣ c` then `a ∣ c`.', '∣'),
    intro='''
Divisibility is transitive: if `a ∣ b` and `b ∣ c` then `a ∣ c`.

Start by taking both hypotheses apart with `cases`.
''',
    stmt='dvd_trans (a b c : ℕ) (h1 : a ∣ b) (h2 : b ∣ c) : a ∣ c',
    proof='''  Hint "Start with `cases h1 with d hd`."
  cases h1 with d hd
  cases h2 with e he
  Hint "Now `c = a * (d * e)`. So `use d * e`."
  use d * e
  Hint (hidden := true) "`rw` with `he`, then `hd`, then `mul_assoc`."
  rw [he, hd, mul_assoc]
  rfl''',
    concl='''
If `b = a * d` and `c = b * e` then `c = a * (d * e)`.
'''))

D.append(dict(name='dvd_add', title='dvd_add', tab='∣',
    docs=thmdoc('dvd_add', '`dvd_add a b c` is a proof that if `a ∣ b` and `a ∣ c` then `a ∣ b + c`.', '∣'),
    intro='If `a` divides two numbers then it divides their sum.',
    stmt='dvd_add (a b c : ℕ) (h1 : a ∣ b) (h2 : a ∣ c) : a ∣ b + c',
    proof='''  cases h1 with d hd
  cases h2 with e he
  Hint (hidden := true) "The quotient is `d + e`."
  use d + e
  rw [hd, he, mul_add]
  rfl''',
    concl='The distributive law `mul_add` did the work.'))

D.append(dict(name='dvd_one', title='dvd_one', tab='∣',
    docs=thmdoc('dvd_one', '`dvd_one a` is a proof that if `a ∣ 1` then `a = 1`.', '∣'),
    intro='''
The only number which divides `1` is `1`. Advanced Multiplication
World did all the hard work for us.
''',
    stmt='dvd_one (a : ℕ) (h : a ∣ 1) : a = 1',
    proof='''  cases h with c hc
  Hint (hidden := true) "Flip `hc` with `symm` and then use `mul_right_eq_one`."
  symm at hc
  apply mul_right_eq_one at hc
  exact hc''',
    concl='This fact will be crucial in the Temple of Primes.'))

D.append(dict(name='le_of_dvd', title='le_of_dvd', tab='∣',
    docs=thmdoc('le_of_dvd', '`le_of_dvd a b` is a proof that if `a ∣ b` and `b ≠ 0` then `a ≤ b`.', '∣'),
    intro='''
A divisor of a nonzero number is at most that number.
Note that we really do need `b ≠ 0` here, because every number divides `0`.
''',
    stmt='le_of_dvd (a b : ℕ) (h1 : a ∣ b) (h2 : b ≠ 0) : a ≤ b',
    proof='''  cases h1 with c hc
  Hint (hidden := true) "Rewrite `hc` everywhere, then look for a lemma from Advanced Multiplication World."
  rw [hc] at h2
  rw [hc]
  exact le_mul_right a c h2''',
    concl='`le_mul_right` from Advanced Multiplication World was exactly what we needed.'))

D.append(dict(name='dvd_antisymm', title='dvd_antisymm', tab='∣',
    docs=thmdoc('dvd_antisymm', '`dvd_antisymm a b` is a proof that if `a ∣ b` and `b ∣ a` then `a = b`.', '∣'),
    intro='''
If `a ∣ b` and `b ∣ a` then `a = b`. This is like `le_antisymm`
from ≤ World, but harder.

The idea: `b = a * c` and `a = b * d` give `a = a * (c * d)`. If `a = 0`
then `b = 0` too. Otherwise `c * d = 1`, so `c = 1`, so `b = a`.
''',
    stmt='dvd_antisymm (a b : ℕ) (h1 : a ∣ b) (h2 : b ∣ a) : a = b',
    proof='''  cases h1 with c hc
  cases h2 with d hd
  Hint (hidden := true) "Get `hd` into the form `a = a * (c * d)` with `rw [hc, mul_assoc] at hd`."
  rw [hc, mul_assoc] at hd
  Hint "Now split into the cases `a = 0` and `a = succ e` with `cases a with e`."
  cases a with e
  · rw [zero_mul] at hc
    rw [hc]
    rfl
  · Hint "Get `hd` into a form where `mul_right_eq_self` applies."
    symm at hd
    Hint (hidden := true) "`apply mul_right_eq_self at hd`. You will get a second goal: the hypothesis that the number is not zero."
    apply mul_right_eq_self at hd
    · apply mul_right_eq_one at hd
      rw [hd, mul_one] at hc
      symm
      exact hc
    · Hint (hidden := true) "`symm` turns this into `0 ≠ succ e`."
      symm
      exact zero_ne_succ e''',
    concl='''
Divisibility is a partial order: it is reflexive, transitive and antisymmetric.
'''))

D.append(dict(name='dvd_add_right', title='dvd_add_right', tab='∣',
    docs=thmdoc('dvd_add_right', '`dvd_add_right a b c` is a proof that if `a ∣ b` and `a ∣ b + c` then `a ∣ c`.', '∣'),
    intro='''
The boss level of Divisibility World: if `a ∣ b` and `a ∣ b + c`
then `a ∣ c`.

This would be easy with subtraction, but there is no subtraction in this game!
After unpacking you have `a * d + c = a * e`. Compare `d` and `e` with `le_total`:
either `e = d + k`, and then `c = a * k`; or `d = e + k`, and then `c` must be zero.
''',
    stmt='dvd_add_right (a b c : ℕ) (h1 : a ∣ b) (h2 : a ∣ b + c) : a ∣ c',
    proof='''  cases h1 with d hd
  cases h2 with e he
  rw [hd] at he
  Hint "Now `have h3 := le_total d e` and split it into two cases."
  have h3 := le_total d e
  cases h3 with h3 h3
  · cases h3 with k hk
    Hint (hidden := true) "`rw [hk, mul_add] at he` and then cancel."
    rw [hk, mul_add] at he
    apply add_left_cancel at he
    use k
    exact he
  · cases h3 with k hk
    Hint (hidden := true) "`rw [hk, mul_add, add_assoc] at he` and then use the lemmas from Advanced Addition World."
    rw [hk, mul_add, add_assoc] at he
    apply add_right_eq_self at he
    apply add_left_eq_zero at he
    use 0
    rw [he, mul_zero]
    rfl''',
    concl='''
Congratulations! This lemma is the key to Euclid's proof that there are
infinitely many primes, which awaits you in the Temple of Primes.
'''))

write_world('Divisibility', 'Divisibility World', '''
In this world we define what it means for one number to divide another,
and prove the basic facts about divisibility.

`a ∣ b` (read "`a` divides `b`") means `∃ c, b = a * c`.
The symbol is a tall thin bar, not the letter `l`.
''', D, 'AdvMultiplication')

# ======================================================================= Prime World
P = []
P.append(dict(name='fact_ne_zero', title='Factorials', tab='!', extra='''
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
''',
    docs=thmdoc('fact_ne_zero', '`fact_ne_zero n` is a proof that `n ! ≠ 0`.', '!'),
    intro='''
Welcome to the Temple of Primes! The goal here is Euclid's theorem:
there are infinitely many prime numbers.

Euclid's idea uses the number `n ! + 1`, where `n !` (the *factorial*
of `n`) is `1 * 2 * ... * n`. In this game factorial is defined by recursion,
just like addition:

* `fact_zero : 0 ! = 1`
* `fact_succ n : (succ n)! = succ n * n !`

Warm up by proving that a factorial is never zero.
''',
    stmt='fact_ne_zero (n : ℕ) : n ! ≠ 0',
    proof='''  Hint "Induction on `n`."
  induction n with d hd
  · rw [fact_zero]
    exact one_ne_zero
  · rw [fact_succ]
    Hint (hidden := true) "`apply mul_ne_zero` leaves two goals."
    apply mul_ne_zero
    · Hint (hidden := true) "`symm` turns `≠` around."
      symm
      exact zero_ne_succ d
    · exact hd''',
    concl='A product of nonzero numbers is nonzero.'))

P.append(dict(name='dvd_fact', title='dvd_fact', tab='!',
    docs=thmdoc('dvd_fact', '`dvd_fact a n` is a proof that if `1 ≤ a` and `a ≤ n` then `a ∣ n !`.', '!'),
    intro='''
Every number from `1` to `n` divides `n !`. Induct on `n`.

In the inductive step you know `a ≤ succ d`. Take it apart with
`cases`: either `a = succ d`, or `a ≤ d` and the inductive hypothesis applies.
''',
    stmt='dvd_fact (a n : ℕ) (h1 : 1 ≤ a) (h2 : a ≤ n) : a ∣ n !',
    proof='''  induction n with d hd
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
        exact dvd_mul_right (d !) (succ d)''',
    concl='''
So `n !` is divisible by `1`, `2`, ..., `n`. Euclid's trick: `n ! + 1` is
divisible by *none* of them except `1`.
'''))

P.append(dict(name='prime_two_le', title='Prime numbers', tab='prime', extra='''
/--
`prime p` means `2 ≤ p ∧ ¬ ∃ a, a ∣ p ∧ 2 ≤ a ∧ succ a ≤ p`:
`p` is at least `2`, and no number between `2` and `p - 1` divides `p`.

Here `¬ P` means `P → False`.

Take a hypothesis `hp : prime p` apart with `cases hp with h1 h2`.
`tauto` knows this definition.
-/
DefinitionDoc prime as "prime"

/-- `prime p`: `p ≥ 2` and nothing between `2` and `p - 1` divides `p`. Reducible, so that `tauto` sees through it,
as the game's `tauto` does. -/
abbrev prime (p : ℕ) : Prop := 2 ≤ p ∧ ¬ ∃ a, a ∣ p ∧ 2 ≤ a ∧ succ a ≤ p

NewDefinition prime
''',
    docs=thmdoc('prime_two_le', '`prime_two_le p` is a proof that if `prime p` then `2 ≤ p`.', 'prime'),
    intro='''
Here is the definition of a prime number in this game:

`prime p` means `2 ≤ p ∧ ¬ ∃ a, a ∣ p ∧ 2 ≤ a ∧ succ a ≤ p`.

In words: `p` is at least `2`, and there is no divisor `a` of `p`
with `2 ≤ a < p`. (`¬ P` means `P → False`.)

A hypothesis `hp : prime p` is an "and", so you can split it in two
with `cases hp with h1 h2`.
''',
    stmt='prime_two_le (p : ℕ) (hp : prime p) : 2 ≤ p',
    proof='''  Hint "Start with `cases hp with h1 h2`."
  cases hp with h1 h2
  exact h1''',
    concl='Every prime is at least `2`.'))

P.append(dict(name='dvd_of_not_prime', title='Not prime', tab='prime',
    docs=thmdoc('dvd_of_not_prime', '`dvd_of_not_prime n` is a proof that if `2 ≤ n` and `n` is not prime then `n` has a divisor `a` with `2 ≤ a` and `succ a ≤ n`.', 'prime'),
    intro='''
If `n ≥ 2` is not prime then `n` has a divisor strictly between `1` and `n`.

This is pure logic once you unfold the definition of `prime`, and
`tauto` knows the definition.
''',
    stmt='dvd_of_not_prime (n : ℕ) (h1 : 2 ≤ n) (h2 : ¬ prime n) : ∃ a, a ∣ n ∧ 2 ≤ a ∧ succ a ≤ n',
    proof='''  Hint "`tauto` can do this."
  tauto''',
    concl='''
`tauto` reasons *classically*: it knows that `¬ ¬ P` implies `P`. That is
what made this work.
'''))

P.append(dict(name='prime_two', title='by_cases', tab='prime', extra='''
/--
## Summary

`by_cases h : P` splits the proof into two cases: one where you have `h : P`
and one where you have `h : ¬ P`.

## Example

If you are trying to prove something about `n` and it would help to know
whether `n` is prime, `by_cases h : prime n` gives you two goals, one with
`h : prime n` and one with `h : ¬ prime n`.
-/
TacticDoc by_cases

NewTactic by_cases
''',
    docs=thmdoc('prime_two', '`prime_two` is a proof that `2` is prime.', 'prime'),
    intro='''
Let's prove that `2` is prime. Here is a new tactic, `by_cases`.
Every proposition is either true or false, and `by_cases h : P` splits
the proof into the two cases.

Try `by_cases h : prime 2`. The first case is easy. In the second case
`dvd_of_not_prime` gives you a divisor `a` with `2 ≤ a` and `succ a ≤ 2`,
which is impossible.
''',
    stmt='prime_two : prime 2',
    proof='''  Hint "Start with `by_cases h : prime 2`."
  by_cases h : prime 2
  · exact h
  · Hint (hidden := true) "`apply dvd_of_not_prime 2 (le_refl 2) at h`."
    apply dvd_of_not_prime 2 (le_refl 2) at h
    cases h with a ha
    cases ha with h1 h2
    cases h2 with h2 h3
    Hint (hidden := true) "`le_of_succ_le_succ` turns `succ a ≤ 2` into `a ≤ 1`."
    apply le_of_succ_le_succ at h3
    have h4 := le_trans 2 a 1 h2 h3
    Hint "`2 ≤ 1` is false, and `tauto` knows it."
    tauto''',
    concl='''
That was a proof by contradiction: we assumed `2` is not prime and derived
something false.
'''))

P.append(dict(name='factor_of_dvd', title='factor_of_dvd', tab='prime',
    docs=thmdoc('factor_of_dvd', '`factor_of_dvd a n` is a proof that if `a ∣ n` and `a` has a prime factor then `n` has a prime factor.', 'prime'),
    intro='''
If `a ∣ n` and `p` is a prime factor of `a`, then `p` is a prime factor of `n`.

When the goal is an "and" and you have proofs of both halves as
hypotheses, `tauto` will finish.
''',
    stmt='factor_of_dvd (a n : ℕ) (h1 : a ∣ n) (h2 : ∃ p, prime p ∧ p ∣ a) : ∃ p, prime p ∧ p ∣ n',
    proof='''  cases h2 with p hp
  cases hp with hp h3
  use p
  Hint (hidden := true) "Make a proof of `{p} ∣ {n}` with `have h4 := dvd_trans p a n h3 h1`."
  have h4 := dvd_trans p a n h3 h1
  tauto''',
    concl='A divisor of a divisor is a divisor.'))

P.append(dict(name='exists_prime_factor', title='Strong induction', tab='prime', extra='''
/--
## Summary

`strong_induction n with n ih` proves a goal about `n` assuming it already
holds for every *smaller* number.

## Details

After `strong_induction n with n ih` the goal is unchanged, and you get a new
hypothesis `ih : ∀ m, succ m ≤ n → P m` (`succ m ≤ n` means `m < n`).
Hypotheses that mention `n` become premises of `ih`, so for a goal with
`h : 2 ≤ n` you get `ih : ∀ m, succ m ≤ n → 2 ≤ m → P m`.

There is no base case: for small `n` the hypothesis `ih` is simply useless.
-/
TacticDoc strong_induction

/-- Strong induction: to prove `P n` you may assume `P m` for every `m < n`. -/
theorem strong_rec {P : ℕ → Prop} (h : ∀ n, (∀ m, succ m ≤ n → P m) → P n) (n : ℕ) : P n := by
  have key : ∀ b m, succ m ≤ b → P m := by
    intro b
    induction b with
    | zero =>
      intro m hm
      exact absurd (le_zero _ hm) (succ_ne_zero m)
    | succ b ih =>
      intro m hm
      apply h
      intro k hk
      exact ih k (le_trans _ _ _ hk (le_of_succ_le_succ _ _ hm))
  exact h n (key n)

/-- `strong_induction n with m ih`: like `induction n using strong_rec`; hypotheses that mention `n` are
generalized by `induction` and become premises of `ih`. -/
syntax "strong_induction " ident " with " ident ident : tactic
macro_rules
  | `(tactic| strong_induction $n with $m $ih) =>
    `(tactic| (induction $n:ident using MyNat.strong_rec; rename_i $m:ident $ih:ident))

NewTactic strong_induction
''',
    docs=thmdoc('exists_prime_factor', '`exists_prime_factor n` is a proof that if `2 ≤ n` then `n` has a prime factor.', 'prime'),
    intro='''
Every number `n ≥ 2` has a prime factor. If `n` is prime we are done;
if not, it has a smaller divisor `a ≥ 2`, and *its* prime factor works.

Plain induction on `n` doesn't help, because `a` is not `n - 1`.
We need to assume the result for *every* number smaller than `n`.
That is what the new tactic `strong_induction` does.
Start with `strong_induction n with n ih`.
''',
    stmt='exists_prime_factor (n : ℕ) (h : 2 ≤ n) : ∃ p, prime p ∧ p ∣ n',
    proof='''  Hint "Start with `strong_induction n with n ih`."
  strong_induction n with n ih
  Hint "`ih` says every smaller number at least `2` has a prime factor. Now `by_cases hp : prime n`."
  by_cases hp : prime n
  · use n
    have h3 := dvd_refl n
    tauto
  · Hint (hidden := true) "`apply dvd_of_not_prime n h at hp`."
    apply dvd_of_not_prime n h at hp
    cases hp with a ha
    cases ha with h3 h4
    cases h4 with h4 h5
    Hint "`a` is smaller than `{n}`, so `ih` applies to it: `apply ih a h5 at h4`."
    apply ih a h5 at h4
    exact factor_of_dvd a n h3 h4''',
    concl='''
In this game `strong_induction` is a built-in tactic, but you could have done
without it: induct on a bound `b ≥ n`, generalizing `n`.
'''))

P.append(dict(name='infinite_primes', title="Euclid's theorem", tab='prime',
    docs=thmdoc('infinite_primes', '`infinite_primes n` is a proof that there is a prime `p` with `n ≤ p`.', 'prime'),
    intro='''
The final boss: Euclid's theorem. For every `n` there is a prime `p ≥ n`.

Euclid's proof: let `p` be a prime factor of `n ! + 1`. If `p ≤ n`
then `p ∣ n !` by `dvd_fact`, so `p ∣ 1` by `dvd_add_right`, so `p = 1`,
which is not prime. So `n ≤ p`.

First you will need `2 ≤ n ! + 1`.
''',
    stmt='infinite_primes (n : ℕ) : ∃ p, n ≤ p ∧ prime p',
    proof='''  Hint "Start with `have h1 := fact_ne_zero n`."
  have h1 := fact_ne_zero n
  apply one_le_of_ne_zero at h1
  cases h1 with c hc
  Hint "Now `have h2 : 2 ≤ n ! + 1`."
  have h2 : 2 ≤ n ! + 1
  · use c
    Hint (hidden := true) "`rw [hc, add_right_comm, ← succ_eq_add_one, ← two_eq_succ_one]`"
    rw [hc, add_right_comm, ← succ_eq_add_one, ← two_eq_succ_one]
    rfl
  Hint "Get a prime factor of `n ! + 1`."
  apply exists_prime_factor at h2
  cases h2 with p hp
  cases hp with hp h3
  use p
  Hint "Is `n ≤ p`? Use `by_cases`."
  by_cases h4 : n ≤ p
  · tauto
  · have h5 := le_total n p
    cases h5 with h5 h5
    · tauto
    · Hint "Now `p ≤ n`. Show that `p ∣ 1`."
      have h6 := prime_two_le p hp
      Hint (hidden := true) "`apply le_trans 1 2 p (le_succ_self 1) at h6` gives `1 ≤ p`."
      apply le_trans 1 2 p (le_succ_self 1) at h6
      apply dvd_fact p n h6 at h5
      apply dvd_add_right p (n !) 1 h5 at h3
      apply dvd_one at h3
      rw [h3] at hp
      Hint "`1` is not prime."
      tauto''',
    concl='''
Congratulations! You have proved Euclid's theorem, one of the oldest and
most beautiful results in mathematics, from the axioms of the natural numbers.

Everything you used (addition, multiplication, `≤`, divisibility, factorials, primes)
was built from `0` and `succ` in this game.
'''))

write_world('Prime', 'Temple of Primes', '''
In the Temple of Primes we prove Euclid's theorem: there are infinitely many primes.
''', P, 'Divisibility')
print('ok')
