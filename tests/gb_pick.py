"""SELECT on a tactic: its help page; numbers from 10 on, digit by digit; the name of a new fact in the steps. The lemma list on the screen: left and right are quick ways through it, SELECT turns the arrow, SELECT held
opens the help page."""
import sys; from tools.paths import ROOT
from tests.debug_at import *
ok = True
def check(name, c, x=''):
    global ok; print(('PASS ' if c else 'FAIL ') + name, '' if c else x); ok &= bool(c)
gb = gb_with_progress(59); goto_level(gb, 59); P = Player(gb); P.level_start()
while not gb.has('A:tactic'): gb.press('b', 40)
P.choose_tactic(gb_avail(59), 'rw'); gb.tick(40)
def lst(): return [r[1:19].strip() for r in gb.text()[1:11]]
def cur():
    c = [k for k, r in enumerate(gb.text()[1:11]) if r.startswith('►')]
    return c[0] if c else None
def go(k): gb.press(k, 20)
a = lst(); n = max(k for k, x in enumerate(a) if x); check('the first is marked', cur() == 0, gb.text())
go('right'); check('right: the last one in sight', lst() == a and cur() == n, gb.text())
go('left'); check('left: the first in sight', lst() == a and cur() == 0, gb.text())
go('right'); go('right'); b = lst(); e = max(k for k, x in enumerate(b) if x)
check('right again: the end of the list', b != a and cur() == e, gb.text()); print(b[e])
if 'More' in b[e]:
    go('right'); check('  on More: right opens it', 'More' not in ' '.join(lst()), gb.text())
    for _ in range(3): go('right')
last = lst()[cur()]; go('down'); check('that was the last one: down leads to the first', lst() == a and cur() == 0, gb.text())
go('up'); check('  and up back to it', lst()[cur()] == last, gb.text())
go('left'); c = lst(); check('left: the first in sight', cur() == 0 and c != a, gb.text()); go('left'); check('left again: the top', lst() == a and cur() == 0, gb.text())
gb.press('down', 20); gb.press('down', 20); go('left'); check('from the middle: the first', cur() == 0, gb.text())
gb.press('down', 20); go('select'); check('SELECT: backwards', '←' in gb.text()[0], gb.text()); go('select'); check('SELECT: forwards', '←' not in gb.text()[0], gb.text())
t = gb.text(); gb.p.button_press('select'); gb.tick(80); gb.p.button_release('select'); gb.tick(60); check('SELECT held: help', gb.text()[1:11] != t[1:11], gb.text())
gb.press('b', 60); check('  and back, same place, same direction', gb.text() == t, gb.text())
# ---- the list of tactics, numbers, the name of a new fact
L = 100; drive2.CUR_WORLD[0] = RP.LEVELS[L]['world']; gb = gb_with_progress(L); goto_level(gb, L); P = Player(gb); P.level_start(); av = gb_avail(L)
while not gb.has('A:tactic'): gb.press('b', 40)
gb.press('a', 40); t = gb.text(); check('the tactics offer their help', 'SEL:doc' in t[13] and t[14].startswith('►'), t)
gb.press('down', 20); t = gb.text(); n = drive2.tac_row(gb)[0]; gb.press('select', 60); check('SELECT: its page', gb.text()[0].strip() == n and gb.has('Summary'), gb.text())
gb.press('b', 60); check('  and back in the same place', gb.text() == t, gb.text()); gb.press('b', 40)
from tests.drive2 import EQ, MUL, NUM0, num_toks
for e, w, nm in (([EQ, NUM0 + 57, MUL, NUM0 + 3, NUM0 + 19], '57=3*19', 'h2'), ([EQ] + num_toks(120) + [NUM0 + 10], '120=10', 'h2'), ([EQ] + num_toks(999) + [MUL, NUM0 + 27] + num_toks(37), '999=27*37', 'h2'),
                 ([EQ] + num_toks(96) + num_toks(305), '96=305', 'h2')):
    P.choose_tactic(av, 'have'); P.choose_index(0); gb.tick(30); drive2.enter_term(gb, e, 1, ['n']); gb.tick(60)
    check(f'have {nm} : {w}', any(r.strip() == f'have {nm} : {w} := by' for r in gb.text()) and any(r.strip() == '⊢ ' + w for r in gb.text()), gb.text()); gb.press('b', 60)
P.choose_tactic(av, 'have'); P.choose_index(1); gb.tick(40); go('right'); gb.press('up', 30); gb.press('a', 90) ; r = [x for x in gb.text() if x.startswith('have')]
check('have h2 := ... in the steps', r and r[0].startswith('have h2 := ') or gb.has('A:tactic'), gb.text()); print(r)
gb.press('b', 60); P.choose_tactic(av, 'use'); gb.tick(40); gb.p.button('a', delay=3); gb.p.button('select', delay=3); gb.tick(200)
check('A and SELECT at the same moment: only A counts', gb.has('⊢ prime n ∧ n|n') and gb.has('A:tactic'), gb.text())
print('ALL OK' if ok else 'FAILED')
