"""The lemma list on the screen: left and right are quick ways through it, SELECT turns the arrow, SELECT held
opens the help page."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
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
print('ALL OK' if ok else 'FAILED')
