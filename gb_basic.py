"""assumption, contradiction, obtain: on real levels, and the rule that only automation costs the bonus."""
import sys, os; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
from gb_have import *
from gb_have import n
ok = True
def check(name, c, gb):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c: print('\n'.join(gb.text()))
SHOPT = ['constructor', 'exfalso', 'norm_num', 'push_neg', 'ring', 'exact?', 'apply?', 'claude', 'assumption', 'contradiction', 'obtain']
idx = lambda t: next(i for i, l in enumerate(RP.LEVELS) if t in l['title'])
def start(i, k=0):
    os.environ['SHOP'] = '0x7FF'; drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']
    gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); av = gb_avail(i) + SHOPT
    R, _ = RP.run_level(i)
    for a in R.actions[:k]: P.do(a[:-1], av, a[-1], None); gb.tick(40)
    return gb, P, av, R
it = lambda gb: [r.replace(' ', '') for r in screen_items(gb)]
# assumption instead of the last exact: still perfect or under par, no word about automation
gb, P, av, R = start(33, 0); par = RP.LEVELS[33]
for a in R.actions[:-1]: P.do(a[:-1], av, a[-1], None); gb.tick(40)
P.choose_tactic(av, 'assumption'); gb.tick(700); check('assumption closes the goal; no loss through the shop', gb.has('LEVEL CLEAR') and not gb.has('utomation'), gb); gb.shot('/tmp/ba0.png')
gb, P, av, R = start(33, 0); P.choose_tactic(av, 'assumption'); gb.tick(60); check('assumption fails where there is none', gb.has('no such hypothesis'), gb)
# obtain on transitivity of ≤ and of ∣: all hypotheses in one step
for t in ('x ≤ y and y ≤ z', 'dvd_trans'):
    i = idx(t); gb, P, av, R = start(i); P.choose_tactic(av, 'obtain'); gb.tick(20); gb.shot('/tmp/ba1.png'); gb.press('up', 20); gb.press('a', 80)
    check(f'obtain all: {it(gb)}', sum('=' in r and not r.startswith('⊢') for r in it(gb)) == 2 and not any(('≤' in r or '∣' in r) and not r.startswith('⊢') for r in it(gb)), gb)
    gb.press('b', 60); check('  undone in one step', gb.has('Undone'), gb)
    P.choose_tactic(av, 'obtain'); gb.tick(20); gb.press('a', 80); check(f'obtain one: {it(gb)}', sum('=' in r and not r.startswith('⊢') for r in it(gb)) == 1, gb)
P.choose_tactic(av, 'contradiction'); gb.tick(60); check('contradiction fails without one', gb.has('no contradiction'), gb)
# nested: by_cases h : ∃ x, 1 ≤ x ∧ (x = 2 ∧ 3 ∣ x)
L = 94; gb, P, av, R = start(L); vs = sorted(k for k in ''.join(r.split(':')[0].replace(' ', '') for r in screen_items(gb)[:1] if 'ℕ' in r))
x = [ord('X')]; k0 = len(it(gb))
have(gb, P, L, [EX, ord('X')] + E_(AND, E_(LE, n(1), x), E_(AND, E_(EQ, x, n(2)), E_(DVD, n(3), x))), vs, 'by_cases'); nh = sum(':' in r and 'ℕ' not in r and not r.startswith('⊢') for r in it(gb))
P.choose_tactic(av, 'obtain'); gb.tick(20)
for _ in range(nh - 1): gb.press('down', 12)
gb.press('a', 100); r = it(gb); check(f'nested: three hypotheses, not unfolded further: {r}', any(q.endswith(':1≤x') for q in r) and any(q.endswith(':x=2') for q in r) and any(q.endswith(':3∣x') or q.endswith(':3|x') for q in r), gb); gb.shot('/tmp/ba2.png')
# contradiction: 0 = succ, and p with p -> False
i = idx('zero_ne_succ'); gb, P, av, R = start(i); P.choose_tactic(av, 'intro'); gb.tick(60); P.choose_tactic(av, 'contradiction'); gb.tick(500); check('contradiction: 0 = succ a', gb.has('LEVEL CLEAR'), gb)
i = 39; gb, P, av, R = start(i); P.choose_tactic(av, 'contradiction'); gb.tick(500); check('contradiction: a = b and a ≠ b', gb.has('LEVEL CLEAR'), gb); gb.shot('/tmp/ba3.png')
print('ALL OK' if ok else 'SOME FAILED')
