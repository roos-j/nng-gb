"""A during an animation: what is left of it goes by at once, and the press does nothing else. And START chooses wherever A does, unless it has something of its own to do there."""
from paths import ROOT
from pyboy import PyBoy
from tests.debug_at import *; from tests import drive2; from tests.drive2 import sym
from tests.gb_migrate import ngbg, machine, picker; from tests.saves import Rec, Sv
ok = True
def check(name, c, gb):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c: print('\n'.join(gb.text()), gb.hud())
N = 103
def until(gb, f, a=0, most=1500):
    """frames until f; a: A is pressed after so many"""
    for n in range(most):
        if f(gb): return n
        if a and n == a: gb.p.button('a', delay=3)
        gb.tick(1)
    return most
def compare(name, start, f, a, atleast, then=None):
    """start makes a machine at the moment the animation begins; with A it is over much sooner, and everything is as without it"""
    g = [start(), start()]; n = [until(g[0], f), until(g[1], f, a)]
    for x in g: x.tick(150)
    check(f'{name}: {n[0]} frames, {n[1]} with A after {a}', n[0] < 1500 and n[1] + atleast <= n[0], g[1]); check('  and then all is the same', g[0].hud() == g[1].hud() and g[0].text() == g[1].text() and (not then or then(g[1])), g[1]); return g[1]
# ---- the start of a game: the clouds leave, the hero comes out of his house
def new():
    gb = picker(machine()); gb.press('a', 60); gb.press('a', 30); gb.p.button('start', delay=3); gb.tick(40); return gb
home = lambda gb: gb.hud()[0].startswith('Home')
compare('a new game', new, home, 30, 100, lambda gb: 'Home' in gb.hud()[0])
# ---- walking on the island, and in a world
done = [100 if i < 13 else 0 for i in range(N)]
def island(key, last=1, **k):
    def f():
        gb = picker(machine([ngbg('FAST', done, [10 * (d > 0) for d in done], 7, last, 0, 0xFFF, **k)])); gb.press('a', 700); was = gb.hud(); gb.p.button(key, delay=3); gb.was = was; gb.tick(6); return gb
    return f
compare('a walk over the island', island('down'), lambda gb: gb.hud() != gb.was, 6, 15)
compare('into a world', island('a'), lambda gb: 'A:talk' in gb.hud()[1], 2, 8)
def inside():
    gb = island('a')(); gb.tick(200); gb.was = gb.hud(); gb.p.button('right', delay=3); gb.tick(4); return gb
gb = compare('a walk in a world', inside, lambda gb: gb.hud()[0].startswith('1 '), 4, 10, lambda gb: not gb.has('A:tactic'))
# ---- into a level: the sweep, and the first screen
def level():
    gb = inside(); gb.tick(150); gb.p.button('a', delay=3); gb.tick(8); return gb
ready = lambda gb: gb.has('A:tactic') and gb.p.memory[sym('split_on')] != 3
compare('into a level', level, ready, 12, 50, lambda gb: gb.text()[16].startswith(' A:tactic'))
# ---- START = A
gb = level(); gb.tick(300); gb.press('start', 60); check('START: the menu of a level', not gb.has('A:tactic'), gb); gb.press('start', 60); check('  START again chooses, as A does', ready(gb) or gb.has('B:'), gb)
gb = island('start')(); gb.tick(60); check('START on the island: the menu', sym('map_wx') and gb.p.memory[sym('map_wx')] != 7, gb); gb.press('start', 60); check('  on Resume START goes on', gb.hud()[0] != '' and gb.p.memory[sym('map_wx')] == 7, gb)
gb.press('start', 60); gb.press('down', 12); gb.press('start', 200); check('  the next item: the library', gb.has('Tactics'), gb); gb.press('start', 400); check('  START reads', gb.has('A:more'), gb); gb.press('start', 400); check('  and turns the pages', gb.has('↑'), gb)
for _ in range(9):
    if gb.has('Tactics'): break
    gb.press('start', 400)
check('  and goes back after the last', gb.has('Tactics'), gb)
gb = picker(machine()); gb.press('start', 200); check('START in the files', not gb.has('PICK A FILE'), gb)
print('ALL OK' if ok else 'FAILED')
