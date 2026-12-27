"""Writes Divisibility World and Prime World in NNG4 level format."""
import os, re
BASE = '/home/claude/ext/nng4/src/Game/Levels'

def esc(t): return re.sub(r'(?<!\\)"', r'\\"', t)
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
{esc(intro.strip())}
"

Statement {stmt} := by
{proof.rstrip()}

Conclusion "
{esc(concl.strip())}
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
        fname = f'L{i:02d}{L.get("fname") or L["name"]}'
        s = level(world, i, fname, L['title'], L['tab'], L['docs'], L['intro'], L['stmt'], L['proof'],
                  L['concl'], prev, L.get('extra', ''))
        if prev is None:
            s = s.replace('import Game.Levels.AdvMultiplication', f'import Game.Levels.{prev_world}')
        open(f'{BASE}/{world}/{fname}.lean', 'w').write(s)
        prev = fname; files.append(fname)
    w = '\n'.join(f'import Game.Levels.{world}.{f}' for f in files)
    w += f'\n\nWorld "{world}"\nTitle "{title}"\n\nIntroduction\n"\n{esc(intro.strip())}\n"\n'
    open(f'{BASE}/{world}.lean', 'w').write(w)

import shutil
for w in ('Divisibility', 'Prime'): shutil.rmtree(f'{BASE}/{w}', ignore_errors=True)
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

D.append(dict(name='eq_zero_of_zero_dvd', title='eq_zero_of_zero_dvd', tab='∣',
    docs=thmdoc('eq_zero_of_zero_dvd', '`eq_zero_of_zero_dvd a` is a proof that if `0 ∣ a` then `a = 0`.', '∣'),
    intro='''
Everything divides zero. What does zero divide? Only itself.

This time you *have* a proof `h : 0 ∣ a`. Take it apart with `cases h with c hc`.
''',
    stmt='eq_zero_of_zero_dvd (a : ℕ) (h : 0 ∣ a) : a = 0',
    proof='''  Hint "`cases h with c hc` gives you the quotient."
  cases h with c hc
  rw [zero_mul] at hc
  exact hc''',
    concl='`a ∣ 0` is always true, `0 ∣ a` almost never.'))

D.append(dict(name='dvd_trans', title='dvd_trans', tab='∣',
    docs=thmdoc('dvd_trans', '`dvd_trans a b c` is a proof that if `a ∣ b` and `b ∣ c` then `a ∣ c`.', '∣'),
    intro='''
Divisibility is transitive: if `a ∣ b` and `b ∣ c` then `a ∣ c`.

Take both hypotheses apart with `cases`.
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

D.append(dict(name='dvd_bounds', title='dvd_bounds', tab='∣',
    docs=thmdoc('dvd_bounds', '`dvd_bounds a b` is a proof that if `a ∣ b` and `b ≠ 0` then `1 ≤ a ∧ a ≤ b`.', '∣'),
    intro='''
The divisors of a nonzero number lie between `1` and that number.
Note that we really do need `b ≠ 0` here, because every number divides `0`.

The goal is an "and", so start with `constructor`.
''',
    stmt='dvd_bounds (a b : ℕ) (h1 : a ∣ b) (h2 : b ≠ 0) : 1 ≤ a ∧ a ≤ b',
    proof='''  constructor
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
    exact le_mul_right a c h2''',
    concl='''
So a number has only finitely many divisors: to know them all, we only have to look at the
numbers from `1` to `b`.

In Lean the second half is called `Nat.le_of_dvd`.
'''))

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

The last two levels in this world are easier. We will need them in the Temple of Primes, too.
'''))

D.append(dict(name='fact_ne_zero', title='Factorials', tab='!', extra='''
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

theorem fact_zero : (0 : ℕ) ! = 1 := _root_.rfl
theorem fact_succ (n : ℕ) : (succ n) ! = succ n * n ! := _root_.rfl

NewDefinition factorial

/-- `fact_zero` is a proof that `0 ! = 1`. -/
TheoremDoc MyNat.fact_zero as "fact_zero" in "!"

/-- `fact_succ n` is a proof that `(succ n)! = succ n * n !`. -/
TheoremDoc MyNat.fact_succ as "fact_succ" in "!"

NewTheorem MyNat.fact_zero MyNat.fact_succ
''',
    docs=thmdoc('fact_ne_zero', '`fact_ne_zero n` is a proof that `n ! ≠ 0`.', '!'),
    intro='''
What number is divisible by *every* number from `1` to `n`? The product of all of them:
`1 * 2 * ... * n`. It is called the *factorial* of `n` and written `n !`.
In this game it is defined by recursion, just like addition:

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

D.append(dict(name='dvd_fact', title='dvd_fact', tab='!',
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
So `n !` is divisible by `1`, `2`, ..., `n`. Remember it: in the Temple of Primes
we will look at the number right after it, `n ! + 1`.

You have finished Divisibility World.
'''))

write_world('Divisibility', 'Divisibility World', '''
In this world we define what it means for one number to divide another,
and prove the basic facts about divisibility.

`a ∣ b` (read "`a` divides `b`") means `∃ c, b = a * c`.
The symbol is a tall thin bar, not the letter `l`.
''', D, 'AdvMultiplication')

# ======================================================================= Prime World
P = []
P.append(dict(name=None, fname='not_prime_57', title='Not prime', tab='prime', extra='''
/--
`prime p` means `2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p`:
`p` is at least `2`, and nothing divides it except `1` and `p` itself.

* If you have `hp : prime p`, take it apart with `cases hp with h1 h2`.
* If `prime p` is your goal, split it with `constructor`.

(In Lean with Mathlib this is the theorem `Nat.prime_def`.)
-/
DefinitionDoc prime as "prime"

/-- `prime p`: `p` is at least `2` and its only divisors are `1` and `p`. -/
def prime (p : ℕ) : Prop := 2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p

NewDefinition prime
''',
    docs='',
    intro='''
Welcome to the Temple of Primes! A prime number is a number from `2` on which only `1` and the
number itself divide. In this game:

`prime p` means `2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p`.

A famous mathematician was once asked for an example of a prime number. He took `57`.
Show him that it is not one.

You have to prove `¬ prime 57`, that is `prime 57 → False`. So start with `intro h`.
''',
    stmt=': ¬ prime 57',
    proof='''  Hint "Assume that `57` is prime: `intro h`."
  intro h
  Hint "`cases {h} with h1 h2` takes the definition apart."
  cases h with h1 h2
  Hint "`{h2}` says that every divisor of `57` is `1` or `57`. So you only need one divisor for which this is wrong. Prove with `have` that it divides `57`."
  Hint (hidden := true) "`have h3 : 3 ∣ 57`"
  have h3 : 3 ∣ 57
  · Hint (hidden := true) "`57 = 3 * 19`. You can write `19` as `9 + 9 + 1`."
    use 9 + 9 + 1
    Hint (hidden := true) "`decide` can calculate."
    decide
  Hint (hidden := true) "`apply {h2} at {h3}`"
  apply h2 at h3
  tauto''',
    concl='''
`57 = 3 * 19`. It has been called a prime ever since, but only as a joke.
'''))

P.append(dict(name='eq_of_prime_dvd', title='Two primes', tab='prime',
    docs=thmdoc('eq_of_prime_dvd', '`eq_of_prime_dvd p q` is a proof that if `p` and `q` are prime and `p ∣ q` then `p = q`.', 'prime'),
    intro='''
Can one prime number divide another? No, unless they are the same.
''',
    stmt='eq_of_prime_dvd (p q : ℕ) (hp : prime p) (hq : prime q) (h : p ∣ q) : p = q',
    proof='''  Hint "What do we know about the divisors of `{q}`? `cases {hq} with h1 h2`."
  cases hq with h1 h2
  Hint (hidden := true) "`apply {h2} at {h}`"
  apply h2 at h
  cases h with h h
  · Hint "`{p} = 1` is impossible, since `{p}` is prime."
    rw [h] at hp
    cases hp with h3 h4
    Hint (hidden := true) "`2 ≤ 1`: what does `le_one` make of it?"
    apply le_one at h3
    tauto
  · exact h''',
    concl='Every prime number stands alone.'))

P.append(dict(name='prime_two', title='Two is prime', tab='prime',
    docs=thmdoc('prime_two', '`prime_two` is a proof that `2` is prime.', 'prime'),
    intro='''
Now let's prove that a number *is* prime. `2`, for example.

It has to be shown that *every* `a` which divides `2` is `1` or `2`. For most of them that is easy, for they
are too big: remember `dvd_bounds`.
''',
    stmt='prime_two : prime 2',
    proof='''  Hint "`constructor` splits the definition in two."
  constructor
  · exact le_refl 2
  · intro a
    intro ha
    Hint "`dvd_bounds` needs to know that `2 ≠ 0`. Start with `have h2 : 2 ≠ 0`."
    have h2 : 2 ≠ 0
    · tauto
    Hint (hidden := true) "`have k := dvd_bounds {a} 2 {ha} {h2}`"
    have k := dvd_bounds a 2 ha h2
    cases k with k1 k2
    Hint "Which numbers are at most `2`? There was a lemma for that in ≤ World."
    Hint (hidden := true) "`apply le_two at {k2}`"
    apply le_two at k2
    cases k2 with k2 k2
    · rw [k2] at ha
      Hint (hidden := true) "What does `0` divide? `apply eq_zero_of_zero_dvd at {ha}`."
      apply eq_zero_of_zero_dvd at ha
      tauto
    · exact k2''',
    concl='''
Two is the only even prime number. Which makes it the oddest of them all.
'''))

P.append(dict(name='not_prime_mul', title='Products', tab='prime',
    docs=thmdoc('not_prime_mul', '`not_prime_mul a b` is a proof that if `a ≠ 1` and `b ≠ 1` then `a * b` is not prime.', 'prime'),
    intro='''
`57 = 3 * 19` is not prime. In general, a product is never a prime number, unless one of its factors is `1`.
''',
    stmt='not_prime_mul (a b : ℕ) (ha : a ≠ 1) (hb : b ≠ 1) : ¬ prime (a * b)',
    proof='''  intro h
  cases h with h1 h2
  Hint "`{a}` divides `{a} * {b}`, by `dvd_mul_right`. What does `{h2}` say about it?"
  Hint (hidden := true) "`have h3 := {h2} {a} (dvd_mul_right {a} {b})`"
  have h3 := h2 a (dvd_mul_right a b)
  cases h3 with h3 h3
  · tauto
  · Hint "Remember the last lemma of Advanced Multiplication World."
    symm at h3
    apply mul_right_eq_self at h3
    · tauto
    · Hint "Can `{a}` be `0`? Then the product is, too."
      intro h4
      rw [h4, zero_mul] at h1
      apply le_zero at h1
      tauto''',
    concl='In Lean this is `Nat.not_prime_mul`.'))

P.append(dict(name='prime_or_dvd', title='Prime or composite', tab='prime', extra='''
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
    docs=thmdoc('prime_or_dvd', '`prime_or_dvd n` is a proof that if `2 ≤ n` then `n` is prime or has a divisor `a` with `1 < a` and `a < n`.', 'prime'),
    intro='''
A number from `2` on is prime, or it is *composite*: something strictly between `1` and the number divides it.
There is nothing else.

Here is a new tactic for "either or", `by_cases`. Every statement is true or false, and `by_cases h : P` splits
the proof into these two cases.

Either there is such a divisor, or there is none. In the second case show that `n` is prime. This is a long proof, but a
straight one: every divisor `a` satisfies `1 ≤ a` and `a ≤ n`. When both are strict, `a` lies in between, and there is
nothing in between. When one of them is an equality, `a` is `1` or `n`.
''',
    stmt='prime_or_dvd (n : ℕ) (h1 : 2 ≤ n) : prime n ∨ ∃ a, a ∣ n ∧ 1 < a ∧ a < n',
    proof='''  Hint "Start with `by_cases h : ∃ a, a ∣ {n} ∧ 1 < a ∧ a < {n}`. You can copy that from the goal."
  by_cases h : ∃ a, a ∣ n ∧ 1 < a ∧ a < n
  · right
    exact h
  · left
    constructor
    · exact h1
    · intro a
      intro ha
      Hint "Which numbers can divide `{n}`? `dvd_bounds` knows: `have hh : 1 ≤ {a} ∧ {a} ≤ {n}`."
      have hh : 1 ≤ a ∧ a ≤ n
      · Hint (hidden := true) "`apply dvd_bounds a {n} {ha}` leaves `{n} ≠ 0`."
        apply dvd_bounds a n ha
        intro h0
        rw [h0] at h1
        apply le_zero at h1
        tauto
      cases hh with h4 h3
      Hint "`lt_or_eq_of_le` makes two cases of a `≤`. Use it at `{h4}` and at `{h3}`."
      apply lt_or_eq_of_le at h3
      apply lt_or_eq_of_le at h4
      cases h3 with h3 h3
      · Hint "Now `{a} < {n}`. But `{h}` says that nothing lies strictly between `1` and `{n}`: `have h5 : ¬ 1 < {a}`."
        have h5 : ¬ 1 < a
        · intro h6
          Hint (hidden := true) "`apply {h}`"
          apply h
          use a
          tauto
        cases h4 with h4 h4
        · tauto
        · tauto
      · tauto
''',
    concl='''
Prime or composite: you have just shown that there is no third kind.
'''))

P.append(dict(name='exists_prime_factor', title='Strong induction', tab='prime', extra='''
/--
## Summary

`strong_induction n with n ih` proves a goal about `n` assuming it already
holds for every *smaller* number.

## Details

After `strong_induction n with n ih` the goal is unchanged, and you get a new
hypothesis `ih : ∀ m, m < n → P m`.
Hypotheses that mention `n` become premises of `ih`, so for a goal with
`h : 2 ≤ n` you get `ih : ∀ m, m < n → 2 ≤ m → P m`.

There is no base case: for small `n` the hypothesis `ih` is simply useless.
-/
TacticDoc strong_induction

/-- Strong induction: to prove `P n` you may assume `P m` for every `m < n`. -/
theorem strong_rec {P : ℕ → Prop} (h : ∀ n, (∀ m, m < n → P m) → P n) (n : ℕ) : P n := by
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
    `(tactic| induction' $n:ident using MyNat.strong_rec with $m:ident $ih:ident)

NewTactic strong_induction
''',
    docs=thmdoc('exists_prime_factor', '`exists_prime_factor n` is a proof that if `2 ≤ n` then `n` has a prime factor.', 'prime'),
    intro='''
Every number from `2` on has a prime factor. By the last level it is prime itself, or it
has a smaller divisor `a`; and then a prime factor of `a` will do.

Plain induction on `n` doesn't help, because `a` is not `n - 1`.
We need to assume the result for *every* number smaller than `n`.
That is what the new tactic `strong_induction` does.
Start with `strong_induction n with n ih`.
''',
    stmt='exists_prime_factor (n : ℕ) (h : 2 ≤ n) : ∃ p, prime p ∧ p ∣ n',
    proof='''  Hint "Start with `strong_induction n with n ih`."
  strong_induction n with n ih
  Hint "`ih` says that every smaller number from `2` on has a prime factor. Is `{n}` prime itself? `have k := prime_or_dvd {n} {h}`."
  have k := prime_or_dvd n h
  cases k with k k
  · use n
    constructor
    · exact k
    · exact dvd_refl n
  · cases k with a k
    cases k with k1 k2
    cases k2 with k2 k3
    Hint "`{a}` is smaller than `{n}`, so `ih` applies to it: `apply ih {a} {k3} at {k2}`."
    apply ih a k3 at k2
    cases k2 with p k2
    cases k2 with k4 k5
    use p
    constructor
    · exact k4
    · Hint (hidden := true) "A divisor of a divisor is a divisor: `dvd_trans`."
      exact dvd_trans p a n k5 k1''',
    concl='''
In this game `strong_induction` is a built-in tactic, but you could have done
without it: induct on a bound `b ≥ n`, generalizing `n`.
'''))

P.append(dict(name='infinite_primes', title="Euclid's theorem", tab='prime',
    docs=thmdoc('infinite_primes', '`infinite_primes n` is a proof that there is a prime `p` with `n ≤ p`.', 'prime'),
    intro='''
The final boss: Euclid's theorem. There are infinitely many primes: for every `n` there is
a prime `p ≥ n`.

Euclid's proof: let `p` be a prime factor of `n ! + 1`. If `p ≤ n`
then `p ∣ n !` by `dvd_fact`, so `p ∣ 1` by `dvd_add_right`, so `p = 1`,
which is not prime. So `n ≤ p`.

(Remember `n !` from Divisibility World?)

First you will need `2 ≤ n ! + 1`.
''',
    stmt='infinite_primes (n : ℕ) : ∃ p, n ≤ p ∧ prime p',
    proof='''  Hint "Start with `have h2 : 2 ≤ n ! + 1`."
  have h2 : 2 ≤ n ! + 1
  · Hint "Use `have h1 := fact_ne_zero n`."
    have h1 := fact_ne_zero n
    apply one_le_of_ne_zero at h1
    cases h1 with c hc
    use c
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
      cases hp with h6 h7
      Hint (hidden := true) "`have h8 := le_trans 1 2 {p} (le_succ_self 1) {h6}` gives `1 ≤ {p}`, which `dvd_fact` needs."
      have h8 := le_trans 1 2 p (le_succ_self 1) h6
      apply dvd_fact p n h8 at h5
      apply dvd_add_right p (n !) 1 h5 at h3
      apply dvd_one at h3
      Hint "`{p} = 1`, but a prime is at least `2`."
      rw [h3] at h6
      apply le_one at h6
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
# ======================================================================= levels added to the original's worlds
import re, subprocess
def original(path): return subprocess.run(['git', '-C', BASE, 'show', 'HEAD:./' + path], capture_output=True, text=True, check=True).stdout
def change(path, *pairs, to=None):
    t = original(path)
    for a, b in pairs: assert t.count(a) == 1, (path, a); t = t.replace(a, b)
    open(f'{BASE}/{to or path}', 'w').write(t)
def added(world, n, prev, L):
    fname = f'L{n:02d}{L["name"]}'
    open(f'{BASE}/{world}/{fname}.lean', 'w').write(level(world, n, fname, L['title'], L['tab'], L['docs'], L['intro'], L['stmt'], L['proof'], L['concl'], prev, L.get('extra', '')))
    return fname

# Implication World: the other way to write "not"
change('Implication/L08ne.lean', ('`X → False` is the logical opposite of `X`.\n', '`X → False` is the logical opposite of `X`. This opposite is also written `¬ X`,\nso `a ≠ b` is the same as `¬ (a = b)`.\n'),
       ('`a ≠ b` is *notation* for `(a = b) → False`.\n\nThe reason', '`a ≠ b` is *notation* for `(a = b) → False`. It is the same as `¬ (a = b)`:\nfor any statement `P`, `¬ P` means `P → False`.\n\nThe reason'))

# Advanced Addition World ends with "and"
END = '''
That's the end of Advanced Addition World! You'll need these theorems
for the next world, `≤` World. Click on \\"Home\\" to access it.
'''
change('AdvAddition/L06add_left_eq_zero.lean', (END, ''))
f = added('AdvAddition', 7, 'L06add_left_eq_zero', dict(name='add_eq_zero', title='add_eq_zero', tab='+', extra='''
/--
## Summary

`constructor` splits a goal `P ∧ Q` ("`P` and `Q`") into two goals, `P` and `Q`.

If you *have* a hypothesis `h : P ∧ Q`, take it apart with `cases h with h1 h2`.
-/
TacticDoc constructor

NewTactic constructor
''',
    docs=thmdoc('add_eq_zero', '`add_eq_zero a b` is a proof that if `a + b = 0` then `a = 0 ∧ b = 0`.', '+'),
    intro='''
Let's put the last two levels together: if `a + b = 0` then `a = 0` *and* `b = 0`.

`P ∧ Q` means "`P` and `Q`". To prove it you have to prove both. The new tactic
`constructor` makes two goals of it.
''',
    stmt='add_eq_zero (a b : ℕ) (h : a + b = 0) : a = 0 ∧ b = 0',
    proof='''  Hint "Start with `constructor`."
  constructor
  · Hint (hidden := true) "`apply add_right_eq_zero at {h}`"
    apply add_right_eq_zero at h
    exact h
  · Hint (hidden := true) "And now the other one: `add_left_eq_zero`."
    apply add_left_eq_zero at h
    exact h''',
    concl=END.replace('\\\\', '\\')))
change('AdvAddition.lean', ('import Game.Levels.AdvAddition.L06add_left_eq_zero\n', f'import Game.Levels.AdvAddition.L06add_left_eq_zero\nimport Game.Levels.AdvAddition.{f}\n'))

# ≤ World ends with <
END = '''
The next step in the development of order theory is to develop
the theory of the interplay between `≤` and multiplication.
If you've already done Multiplication World, you're now ready for
Advanced Multiplication World. Click on \\"Home\\" to access it.
'''
change('LessOrEqual/L11le_two.lean', (END, ''))
f = added('LessOrEqual', 12, 'L11le_two', dict(name='lt_succ_self', title='lt_succ_self', tab='≤', extra='''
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
''',
    docs=thmdoc('lt_succ_self', '`lt_succ_self a` is a proof that `a < succ a`.', '≤'),
    intro='''
One symbol is still missing: `<`. We don't need anything new for it, because `a < b` says
that `a + 1` is at most `b`. So in this game `a < b` is *notation* for `succ a ≤ b`.

Prove that every number is smaller than the next one.
''',
    stmt='lt_succ_self (a : ℕ) : a < succ a',
    proof='''  Hint "The goal means `succ {a} ≤ succ {a}`."
  Hint (hidden := true) "`exact le_refl (succ {a})`"
  exact le_refl (succ a)''',
    concl='For Lean, `a < succ a` and `succ a ≤ succ a` are the same statement.'))
f2 = added('LessOrEqual', 13, f, dict(name='lt_or_eq_of_le', title='lt_or_eq_of_le', tab='≤',
    docs=thmdoc('lt_or_eq_of_le', '`lt_or_eq_of_le a b` is a proof that if `a ≤ b` then `a < b ∨ a = b`.', '≤'),
    intro='''
"Less than or equal" is what `≤` is called. Time to prove that it deserves the name.
''',
    stmt='lt_or_eq_of_le (a b : ℕ) (h : a ≤ b) : a < b ∨ a = b',
    proof='''  Hint "`{b}` is `{a}` plus something: `cases {h} with c hc`."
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
    rfl''',
    concl='Nice!\n' + END.replace('\\\\', '\\')))
change('LessOrEqual.lean', ('import Game.Levels.LessOrEqual.L11le_two\n', f'import Game.Levels.LessOrEqual.L11le_two\nimport Game.Levels.LessOrEqual.{f}\nimport Game.Levels.LessOrEqual.{f2}\n'))

# Advanced Multiplication World ends with its two hardest levels. The original's last one, mul_right_eq_self, comes before them, with a proof that
# does without mul_left_cancel
g = added('AdvMultiplication', 9, 'L08mul_eq_zero', dict(name='mul_right_eq_self', title='mul_right_eq_self', tab='*',
    docs=thmdoc('mul_right_eq_self', '`mul_right_eq_self a b` is a proof that if `a ≠ 0` and `a * b = a` then `b = 1`.', '*'),
    intro='''
The lemma proved in this level will be helpful
in Divisibility World.
''',
    stmt='mul_right_eq_self (a b : ℕ) (ha : a ≠ 0) (h : a * b = a) : b = 1',
    proof='''  Hint (hidden := true) "Split into cases `b = 0` and `b = succ d` with `cases b with d`."
  cases b with d
  · rw [mul_zero] at h
    symm at h
    tauto
  · Hint (hidden := true) "Start with `rw [mul_succ] at h`. Then `add_left_eq_self` and `mul_eq_zero` will help you."
    rw [mul_succ] at h
    apply add_left_eq_self at h
    apply mul_eq_zero at h
    cases h with h1 h2
    · tauto
    · rw [h2]
      rw [one_eq_succ_zero]
      rfl''',
    concl=''))
g2 = 'L10mul_left_cancel'
f = added('AdvMultiplication', 11, g2, dict(name='mul_le_left_cancel', title='mul_le_left_cancel', tab='≤',
    docs=thmdoc('mul_le_left_cancel', '`mul_le_left_cancel a b c` is a proof that if `a ≠ 0` and `a * b ≤ a * c` then `b ≤ c`.', '≤'),
    intro='''
If `a ≠ 0` you can cancel it in `a * b = a * c`. You can do the same with `≤`,
and the last level will help you.
''',
    stmt='mul_le_left_cancel (a b c : ℕ) (ha : a ≠ 0) (h : a * b ≤ a * c) : b ≤ c',
    proof='''  Hint "Either `{b} ≤ {c}` or `{c} ≤ {b}`: `have k := le_total {b} {c}`."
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
    exact le_refl c''',
    concl="In Lean's library this theorem is called `le_of_mul_le_mul_left`.\n\nWe now have all the tools necessary to set up the basic theory of divisibility of naturals."))
change('AdvMultiplication/L09mul_left_cancel.lean', ('Level 9\n', 'Level 10\n'), ('import Game.Levels.AdvMultiplication.L08mul_eq_zero', f'import Game.Levels.AdvMultiplication.{g}'), to=f'AdvMultiplication/{g2}.lean')
change('AdvMultiplication.lean', ('import Game.Levels.AdvMultiplication.L09mul_left_cancel\nimport Game.Levels.AdvMultiplication.L10mul_right_eq_self\n',
       ''.join(f'import Game.Levels.AdvMultiplication.{x}\n' for x in (g, g2, f))))
for x in ('L09mul_left_cancel', 'L10mul_right_eq_self', 'L10mul_le_left_cancel', 'L11mul_right_eq_self'):
    if os.path.exists(f'{BASE}/AdvMultiplication/{x}.lean'): os.remove(f'{BASE}/AdvMultiplication/{x}.lean')

# Tutorial World: 2 + 2 = 4 in six steps
change('Tutorial/L08twoaddtwo.lean', ('''  rw [one_eq_succ_zero]
  rw [add_succ]
  rw [add_zero]
  rw [four_eq_succ_three]
  rw [three_eq_succ_two]
  rfl
''', '''  rw [← succ_eq_add_one]
  rw [← three_eq_succ_two]
  rw [← four_eq_succ_three]
  rfl
'''))
# Algorithm World: contrapose is explained in the text, not in a hint
change('Algorithm/L07succ_ne_succ.lean', ('if `a ≠ b` then `succ a ≠ succ b`.\n', '''if `a ≠ b` then `succ a ≠ succ b`.

Start with `contrapose h`, to change the goal into its
contrapositive, namely a hypothesis of `succ m = succ n` and a goal of `m = n`.
If you try `contrapose h` again, it will take you back to where you started!
'''), ('''  Hint "Start with `contrapose h`, to change the goal into its
  contrapositive, namely a hypothesis of `succ m = succ n` and a goal of `m = n`."
''', ''), ('''  Hint "Can you take it from here? (note: if you try `contrapose h` again, it will
  take you back to where you started!)"
  apply succ_inj at h
  exact h
''', '''  exact succ_inj m n h
'''))
print('ok')
