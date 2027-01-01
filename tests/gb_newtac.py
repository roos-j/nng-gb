"""specialize, clear (free of charge, also undone), simp_all, repeat rw, intros, not P as it is shown and copied, and assumption with quantifiers."""
import os, sys, re; from paths import ROOT
os.environ['SHOP'] = '0x7FFF'
from tests.debug_at import *
from tests import drive2; from src.gb.generate import gen
ok = True
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x, flush=True)
def start(i, k=0):
    global gb, P
    drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start()
    while not gb.has('A:tactic'): gb.press('b', 40)
    for a in RP.run_level(i)[0].actions[:k]: P.do(a[:-1], None, a[-1], None); gb.tick(40)
steps = lambda: int(gb.text()[17].split()[-1])
line = lambda s: any(r.strip().replace(' ', '') == s.replace(' ', '') for r in gb.text()[1:13])
idx = lambda t: next(i for i, l in enumerate(RP.LEVELS) if t in l['title'])
# ---- specialize
i = idx('Not prime'); start(i); check('¬ in the goal', line('⊢ ¬prime 57'), gb.text())
gb.press('select', 60); t = ''
for _ in range(9):
    gb.settle(); t += ' '.join(gb.text()[1:17]); gb.press('down', 60)
gb.press('b', 60); check('the level explains it', 'specialize' in t and 'newtactic' in t.replace(' ', '').lower(), t)
start(i, 5); n = steps(); P.choose_tactic(None, 'specialize'); gb.tick(20); check('it asks for the hypothesis', gb.has('specialize which?'), gb.text())
a = RP.run_level(i)[0].actions[5]; assert a[0] == 'specialize'; gb.press('b', 30); P.do(a[:-1], None, a[-1], None); gb.tick(60)
check('specialize hr 3 h2: in its place', line('hr : 3=1 ∨ 3=57') and line('specialize hr 3 h2') and steps() == n + 1, gb.text())
gb.press('b', 60); check('  undone', any('∀' in r for r in gb.text()) and steps() == n, gb.text())
P.choose_tactic(None, 'specialize'); gb.tick(20); P.choose_index(0); gb.tick(60); check('nothing to put in: an error', gb.has('takes no input'), gb.text())
P.do(a[:-1], None, a[-1], None); gb.tick(60); P.choose_tactic(None, 'tauto'); gb.tick(900); check('the level: full style, perfect', gb.has('PERFECT'), gb.text())
start(i, 5); P.do(('apply', (1, []), 3, a[2]), None, a[-1], None); gb.tick(60); P.choose_tactic(None, 'tauto'); gb.tick(900); check('without it: the results name it', gb.has('specialize') and not gb.has('PERFECT'), gb.text())
# ---- clear
i = idx('dvd_bounds'); start(i, 1); n = steps(); P.choose_tactic(None, 'clear'); gb.tick(20); P.choose_index(0); gb.tick(60)
check('clear h1: gone, and no step', not any(r.startswith('h1') for r in gb.text()) and line('clear h1') and steps() == n, gb.text())
P.choose_tactic(None, 'intro'); gb.tick(40); P.choose_tactic(None, 'exfalso'); gb.tick(40); check('the next one counts', steps() == n + 1, gb.text()); gb.press('b', 60); check('undone', steps() == n and line('clear h1'), gb.text())
gb.press('b', 60); check('clear undone: it is back, the steps stay', steps() == n and any(r.startswith('h1') for r in gb.text()), gb.text()); gb.press('b', 60); check('  and the step before', steps() == n - 1, gb.text())
start(33); P.choose_tactic(None, 'have'); P.choose_index(1); gb.tick(40); gb.press('a', 60); P.choose_tactic(None, 'clear'); gb.tick(20); P.choose_index(0) ; gb.tick(60); s0 = steps(); print(s0, gb.text()[1:12])
# ---- simp_all
start(i); P.choose_tactic(None, 'constructor'); gb.tick(40); P.choose_tactic(None, 'cases'); P.choose_index(0); gb.tick(40); P.choose_tactic(None, 'cases'); P.choose_index(4); gb.tick(60); check('b = a * 0', line('hc : b=a*0'), gb.text())
P.choose_tactic(None, 'simp_all'); gb.tick(300); check('simp_all sees the contradiction', gb.has('Goal 1/2') and line('hc : b=a*S d'), gb.text())
gb.press('b', 60); check('  undone', line('hc : b=a*0'), gb.text())
start(0); P.choose_tactic(None, 'simp_all'); gb.tick(400); check('automation', gb.has('Try without'), gb.text())
i = idx('mul_assoc'); start(i); P.choose_tactic(None, 'simp_all'); gb.tick(300); check('nothing to do: an error, no step', gb.has('no change') and steps() == 0, gb.text())
# ---- repeat rw
i = 37; start(5); gb.press('a', 30)
for _ in range(30):
    if drive2.tac_row(gb)[0] == 'rw': break
    gb.press('down', 8)
gb.press('left', 10); check('to the left of rw', drive2.tac_row(gb)[0] == 'repeat rw', gb.text()); gb.press('b', 30)
rules = RP.available(5)[1]; P.choose_tactic(None, 'repeat_rw'); gb.tick(20); check('the list says what is done', gb.text()[0].strip().startswith('repeat rw ['), gb.text()); P.cursor_to(rules.index('add_zero'), len(rules)); gb.press('a', 60)
if gb.has('where?'): gb.press('a', 60)
check('repeat rw [add_zero]: both at once, one step', line('repeat rw [add_zero]') and steps() == 1 and '0' not in ''.join(r for r in gb.text() if r.startswith('⊢')), gb.text())
# ---- names of new facts: in the title, the steps and the context alike
start(33)
for k, d in enumerate('23'):
    P.choose_tactic(None, 'by_cases'); gb.tick(40); check(f'by_cases h{d} in the title', gb.text()[0].strip().startswith(f'by_cases h{d} :'), gb.text())
    drive2.enter_term(gb, [drive2.EQ, ord('x'), drive2.ZERO], 1, ['x', 'y']); gb.tick(60)
    check(f'  and in the steps', line(f'by_cases h{d} : x=0') and any(r.startswith(f'h{d}') for r in gb.text()), gb.text())
# ---- apply?: a proposal that proves the goal leaves another one, with other hypotheses, on the screen: the list is still that of this goal
start(72); v = [r for r in gb.text() if 'ℕ' in r][0].split(':')[0].split()
P.choose_tactic(None, 'have'); P.choose_index(0); gb.tick(40); drive2.enter_term(gb, [drive2.LE, drive2.ZERO, ord(v[0])], 1, v); gb.tick(60)
for _ in range(2):                                                 # two more hypotheses in this goal than in the one behind it
    P.choose_tactic(None, 'have'); P.choose_index(1); gb.tick(40); gb.press('a', 60)
T_ = gb.text(); P.choose_tactic(None, 'apply?'); gb.tick(900); seen = []
for _ in range(6): r = [r for r in gb.text()[14:18] if r.startswith('►')]; seen.append((r[0][1:].strip() if r else '', gb.text()[14:18])); gb.press('down', 60)
print(T_[:8], [a for a, _ in seen]); gb.shot('/tmp/ap1.png')
rows = {}
check('apply? with goals behind: at least two', 'Try apply' in gb.text()[13] and len({a for a, _ in seen}) > 1, gb.text())
for _ in range(6): gb.press('up', 60)
again = []
for _ in range(6): r = [r for r in gb.text()[14:18] if r.startswith('►')]; again.append((r[0][1:].strip() if r else '', gb.text()[14:18])); gb.press('down', 60)
check('  every row keeps its name while the state above changes', all(set(x.replace('►', ' ').strip() for x in b) <= {a for a, _ in seen} | {''} for _, b in seen) and [a for a, _ in seen] == [a for a, _ in again], (seen, again))
# ---- intros: all at once, one step; all of it or nothing; "not" and "is not" stay closed, as in Lean
goal = lambda: [r for r in gb.text() if r.startswith('⊢')][0].replace(' ', '')
hyps = lambda: [r.split(':')[0].strip() for r in gb.text()[1:12] if re.match(r'h\w* :', r)]
i = idx('dvd_bounds'); start(i); P.choose_tactic(None, 'have'); P.choose_index(0); gb.tick(40); V = [ord('a')], [ord('b')]; Z = [drive2.ZERO]; Q = lambda x, y: [drive2.EQ] + x + y
drive2.enter_term(gb, [drive2.IMP] + Q(V[0], Z) + [drive2.IMP] + Q(V[1], Z) + [drive2.IMP] + Q(V[1], V[0]) + [drive2.NE] + V[0] + V[1], 1, ['a', 'b']); gb.tick(60)
g0, h0 = goal(), hyps(); s0 = steps(); print(g0); P.choose_tactic(None, 'intros'); gb.tick(60); g1, h1 = goal(), hyps()
check('intros: one step, and ≠ stays', steps() == s0 + 1 and line('intros') and g1 == '⊢a≠b' and len(h1) == len(h0) + 3, gb.text())
gb.press('b', 60); check('  undone', (goal(), hyps()) == (g0, h0) and steps() == s0, gb.text())
k = 0
while '→' in goal() or '∀' in goal(): P.choose_tactic(None, 'intro'); gb.tick(60); k += 1
check(f'  the same as {k} times intro', k > 1 and (goal(), hyps()) == (g1, h1), gb.text())
n = steps(); P.choose_tactic(None, 'intros'); gb.tick(60); check('nothing left: an error, no step', gb.has('nothing to intro') and steps() == n, gb.text())
i = idx('Not prime'); start(i); g0 = goal(); P.choose_tactic(None, 'intros'); gb.tick(60); check('¬ stays closed', gb.has('nothing to intro') and goal() == g0 and steps() == 0, gb.text())
# ---- assumption and contradiction with quantifiers (they compared in memory that was switched off)
i = idx('Prime or composite'); start(i, 2); P.choose_tactic(None, 'assumption'); gb.tick(100); check('assumption finds ∃ a, ...', gb.has('prime n') and not gb.has('Goal 1/2') and not gb.has('no such'), gb.text())
start(i, 1); a = RP.run_level(i)[0].actions[0]; P.do(a[:-1], None, a[-1], None); gb.tick(60); check('  the same case again', gb.has('Goal 1/3'), gb.text())
gb.press('b', 60); P.choose_tactic(None, 'contradiction'); gb.tick(60); check('contradiction: there is none', gb.has('Goal 1/2') and steps() == 1, gb.text())
P.do(a[:-1], None, a[-1], None); gb.tick(60); P.choose_tactic(None, 'right'); gb.tick(40); P.choose_tactic(None, 'assumption'); gb.tick(100); check('  assumption with two of them', gb.has('Goal 1/2') and gb.has('¬'), gb.text())
P.choose_tactic(None, 'contradiction'); gb.tick(100); check('contradiction finds ∃ and ¬ ∃', not gb.has('Goal 1/2') and not gb.has('clash'), gb.text())
print('ALL OK' if ok else 'FAILED')
