"""assumption, contradiction, obtain: on real levels, and the rule that only automation costs the bonus."""
import sys, os; from tools.paths import ROOT
from tests.debug_at import *
from tests.gb_have import *
from tests.gb_have import n
ok = True
def check(name, c, gb):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c: print('\n'.join(gb.text()))
SHOPT = ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?', 'claude', 'assumption', 'contradiction', 'obtain']
idx = lambda t: next(i for i, l in enumerate(RP.LEVELS) if t in l['title'])
def start(i, k=0):
    os.environ['SHOP'] = '0x3FF'; drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']
    gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); av = gb_avail(i) + SHOPT
    R, _ = RP.run_level(i)
    for a in R.actions[:k]: P.do(a[:-1], av, a[-1], None); gb.tick(40)
    return gb, P, av, R
it = lambda gb: [r.replace(' ', '') for r in screen_items(gb)]
# assumption instead of the last exact: still perfect or under par, no word about automation
gb, P, av, R = start(33, 0); par = RP.LEVELS[33]
for a in R.actions[:-1]: P.do(a[:-1], av, a[-1], None); gb.tick(40)
P.choose_tactic(av, 'assumption'); gb.tick(700); check('assumption closes the goal; no loss through the shop', gb.has('LEVEL CLEAR') and not gb.has('Try without'), gb); gb.shot('/tmp/ba0.png')
gb, P, av, R = start(33, 0); P.choose_tactic(av, 'assumption'); gb.tick(60); check('assumption fails where there is none', gb.has('no such hypothesis'), gb)
# obtain on transitivity of ≤ and of ∣
for t in ('x ≤ y and y ≤ z', 'dvd_trans'):
    i = idx(t); gb, P, av, R = start(i); P.choose_tactic(av, 'obtain'); gb.tick(20); gb.shot('/tmp/ba1.png'); check('the hypotheses, and no "all"', not any(r.strip('► ') == 'all' for r in gb.text()), gb); gb.press('up', 20); gb.press('a', 80)
    check(f'obtain: the last one: {it(gb)}', sum('=' in r and not r.startswith('⊢') for r in it(gb)) == 1, gb)
    gb.press('b', 60); check('  undone in one step', gb.has('Undone'), gb)
    P.choose_tactic(av, 'obtain'); gb.tick(20); gb.press('a', 80); check(f'obtain one: {it(gb)}', sum('=' in r and not r.startswith('⊢') for r in it(gb)) == 1, gb)
P.choose_tactic(av, 'contradiction'); gb.tick(60); check('contradiction fails without one', gb.has('no contradiction'), gb)
# nested: by_cases h : ∃ x, 1 ≤ x ∧ (x = 2 ∧ 3 ∣ x)
L = 98; gb, P, av, R = start(L); vs = sorted(k for k in ''.join(r.split(':')[0].replace(' ', '') for r in screen_items(gb)[:1] if 'ℕ' in r))
x = [ord('X')]; k0 = len(it(gb))
have(gb, P, L, [EX, ord('X')] + E_(AND, E_(LE, n(1), x), E_(AND, E_(EQ, x, n(2)), E_(DVD, n(3), x))), vs, 'by_cases'); nh = sum(':' in r and 'ℕ' not in r and not r.startswith('⊢') for r in it(gb))
P.choose_tactic(av, 'obtain'); gb.tick(20)
for _ in range(nh - 1): gb.press('down', 12)
gb.press('a', 100); r = it(gb); check(f'nested: three hypotheses, not unfolded further: {r}', any(q.endswith(':1≤x') for q in r) and any(q.endswith(':x=2') for q in r) and any(q.endswith(':3∣x') or q.endswith(':3|x') for q in r), gb); gb.shot('/tmp/ba2.png')
# contradiction: 0 = succ, and p with p -> False
i = idx('zero_ne_succ'); gb, P, av, R = start(i); P.choose_tactic(av, 'intro'); gb.tick(60); P.choose_tactic(av, 'contradiction'); gb.tick(500); check('contradiction: 0 = succ a', gb.has('LEVEL CLEAR'), gb)
i = 39; gb, P, av, R = start(i); P.choose_tactic(av, 'contradiction'); gb.tick(500); check('contradiction: a = b and a ≠ b', gb.has('LEVEL CLEAR'), gb); gb.shot('/tmp/ba3.png')
# tauto knows no more about numbers than the original's: which numerals differ, nothing about ≤, and it does not calculate; decide calculates
F3 = [FACT] + n(3)
for nm, t, tac, good in (('1 ≠ 2', E_(NE, n(1), n(2)), 'tauto', 1), ('2 ≤ 5', E_(LE, n(2), n(5)), 'tauto', 0), ('1 < 2', E_(LT, n(1), n(2)), 'tauto', 0), ('1 + 1 ≠ 3', E_(NE, E_(ADD, n(1), n(1)), n(3)), 'tauto', 0),
                      ('1 < 2 → 2 ≤ 2 (the same by definition)', E_(IMP, E_(LT, n(1), n(2)), E_(LE, n(2), n(2))), 'tauto', 0), ('prime 2 → prime 2', E_(IMP, E_(PRIME, n(2)), E_(PRIME, n(2))), 'tauto', 1),
                      ('3! = 6', E_(EQ, F3, n(6)), 'decide', 1), ('3! ≠ 5', E_(NE, F3, n(5)), 'decide', 1), ('2 ≤ 5', E_(LE, n(2), n(5)), 'decide', 0)):
    gb, P, av, R = start(98); g0 = len(it(gb)); have(gb, P, 98, t, ['a', 'b']); check(f'  have {nm}', gb.has('Goal 1/2'), gb)
    P.choose_tactic(av, tac); gb.tick(80); check(f'{tac} on {nm}: {"proves" if good else "fails"}', gb.has('Goal 1/2') != bool(good) and gb.has('failed') != bool(good), gb)
print('ALL OK' if ok else 'SOME FAILED')
