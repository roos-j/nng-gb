"""The sandbox's tactics on the Game Boy against the reference in Python: a file of small proofs, good and bad ones; the same ones must fail. Then "Check theorem",
which believes what stands before the cursor, and a level's file, changed and saved."""
import sys, re; from paths import ROOT
from tests import gb_folders as F, gb_sandbox as SB
from tests.gb_folders import check
from src.gb.generate import gen_sbfiles as SF; from src.reference.sandbox import run, syntax as S, tokens as TK
SRC = '''import AdvMultiplication
open MyNat
example (p q : Prop) (h : p → q) : ¬q → ¬p := by
  tauto
example (p q : Prop) (h : p → q) : q → p := by
  tauto
example (p q r : Prop) (h : p ↔ q) (h2 : ¬(q ∧ ¬r)) : p → r := by
  tauto
example (p q : Prop) : ((p → q) → p) → p := by
  tauto
example (p q : Prop) (h : ¬(p ↔ q)) : p ∨ q := by
  tauto
example (a b : MyNat) (h : a ≤ b) : b ≤ a := by
  tauto
example (a : MyNat) (h : succ a = 0) : a = 5 := by
  tauto
example (a b : MyNat) (h : a = b) (h2 : b ≠ a) : False := by
  tauto
example : (3 : MyNat) * 4 = 12 := by
  decide
example : (3 : MyNat) * 4 = 13 := by
  decide
example : (300 : MyNat) * 300 ≠ 90001 := by
  decide
example : 2 + 2 = 4 := by
  decide
example : 2 + 2 ≠ 5 := by
  decide
example (a : MyNat) : a = a := by
  decide
example (a b : MyNat) (h : a = b) : b = a + 0 := by
  simp [h]
example (a b : MyNat) (h : a = b) : a + 0 = 0 + b := by
  simp [← h]
example (a b c : MyNat) : c * (a * 1) + b = b + c * a := by
  simp [mul_one, add_comm]
example (a b : MyNat) : a + b = b := by
  simp
example (a b : MyNat) (h : a + 0 = b) : False := by
  simp at h
example (a : MyNat) (h : 0 + a ≠ a) : 1 = 2 := by
  simp at h
example (p : Prop) (h : p) : p ∧ (True ∨ False) := by
  simp [h]
example (a b : MyNat) (h : a ≠ b) : ¬(a = b) := by
  simp [h]
example (a b c d : MyNat) : d + (c + b) + a = a + b + c + d := by
  simp_add
example (a b : MyNat) : a + b = b + b := by
  simp_add
example (a b : MyNat) (h : a * b = 0) : a = 0 ∨ b = 0 := by
  apply mul_eq_zero at h
  exact h
example (a b : MyNat) (h : a = b) : a = b := by
  apply mul_eq_zero at h
  exact h
example (p q r : Prop) (f : p → q → r) (h : q) (h2 : p) : r := by
  apply f at h
  · exact h
  exact h2
example (n : MyNat) : n = 0 ∨ ∃ m : MyNat, n = succ m := by
  cases n with d
  · left
    rfl
  right
  use d
  rfl
example (a b : MyNat) (h : a ≤ b) : ∃ c : MyNat, b = a + c := by
  cases h with c hc
  use c
  exact hc
example (n : Nat) : n + 0 = n := by
  induction n with d hd
  · rfl
  rfl
example (n m : MyNat) (h : n = m) : succ n = succ m := by
  induction n with d hd generalizing m
  · rw [h]
    rfl
  rw [h]
  rfl
example (n : MyNat) (h : 1 ≤ n) : n ≠ 0 := by
  intro h2
  rw [h2] at h
  apply le_zero at h
  tauto
example (n : Nat) : n = n := by
  strong_induction n with n ih
  rfl
example (a b : MyNat) (h : a = b) : succ a = succ b := by
  contrapose h
  intro h2
  apply h
  rw [h2]
  rfl
example (p : Prop) : p ∨ ¬p := by
  by_cases h : p
  · left
    exact h
  right
  exact h
axiom magic (a : MyNat) : a = 7
theorem mine (a : MyNat) : a = 7 := magic a
theorem mine2 (a : MyNat) (p : Prop) : a = 7 ∧ ¬¬(p → p) := by
  constructor
  · exact mine a
  tauto
#print axioms mine2
#print axioms mul_eq_zero
#print axioms power_10
#print axioms nothing
example : (2 : MyNat) + 2 = 4 := by
  rfl
example (a b : MyNat) (h : a = b) : a + 1 = b + 1 := by
  rw [h]
'''
def tok(src): return TK.encode(S.lex(src, set(TK.SYMBOLS[28:])))
def split(src, n=560):
    """files that fit into the editor: whole commands, each with the head"""
    head, *cs = re.split(r'(?m)^(?=example|theorem|axiom|#print)', src); out = ['']
    for c in cs:
        if len(S.lex(head + out[-1] + c, set(TK.SYMBOLS[28:]))) > n: out.append('')
        out[-1] += c
    return [head + b for b in out]
if __name__ == '__main__':
    parts = split(SRC); gb = F.sandbox([('t%d' % i, tok(s)) for i, s in enumerate(parts)], 'H')
    for i, s in enumerate(parts):
        F.pick(gb, 't%d' % i); gb.tick(200)
        for a in range(0xB714, 0xBF00): gb.p.memory[15, a] = 0xFF
        gb.press('start', 60); F.pick(gb, 'Check file'); n = 0
        while not (gb.has('All good') or gb.has('rrors')) and n < 90000: gb.tick(60); n += 60
        ms = SB.messages(gb); ref = run.session().run(s); ref = ref[next(k for k in range(len(ref), -1, -1) if ref[k - 1:k] and ref[k - 1][0] == 'ok' and ref[k - 1][1].endswith('mul_right_eq_self')):]
        good = [k for k, _ in ms] == [k for k, _ in ref] and all(SB.squeeze(a) == SB.squeeze(b) for (k, a), (_, b) in zip(ms, ref) if k == 'info')
        check('part %d: %d messages, %d s' % (i, len(ref), n // 60), good, '')
        for k in range(max(len(ms), len(ref))):
            a, b = (ms + [('', '')] * 99)[k], (ref + [('', '')] * 99)[k]
            if a[0] != b[0] or '-v' in sys.argv: print('   GB', a, '\\n   PY', b)
        gb.press('start', 60); F.pick(gb, 'Close'); gb.tick(60)
    # ---- one theorem
    if len(sys.argv) < 2:
        F.pick(gb, '> Levels/'); F.pick(gb, '* Prime'); gb.tick(200)
        while not any('not_prime_mul' in r for r in gb.text()): gb.press('down', 8)
        for a in range(0xB714, 0xBF00): gb.p.memory[15, a] = 0xFF
        gb.press('start', 60)
        for _ in range(60):                              # (the last DOWN may still be drawn)
            if gb.has('Check theorem'): break
            gb.tick(10)
        F.pick(gb, 'Check theorem'); n = 0
        while not (gb.has('All good') or gb.has('rrors')) and n < 90000: gb.tick(60); n += 60
        ms = SB.messages(gb); check('one theorem of Prime alone, %d s' % (n // 60), gb.has('All good') and len(ms) == 1 and ms[0][0] == 'ok' and n < 60 * 60, (gb.text(), ms))
        gb.press('start', 60); F.pick(gb, 'Save as...'); F.name(gb, 'x'); gb.tick(60); check('a level file saved as one\'s own', 'x' in F.files(gb), F.files(gb).keys())
        gb.press('b', 60); check('  and it can be changed', not gb.has('View only'), gb.text())
    print('ALL OK' if F.ok else 'FAILURES')
