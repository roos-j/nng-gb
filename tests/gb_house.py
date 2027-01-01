"""Hints for coins, the file card, medals, the rooms of the house, level statistics, best steps, the two-part save."""
import os, sys; from paths import ROOT
from tests.debug_at import *
ok = True
def check(name, c, gb):
    global ok
    print(('PASS ' if c else 'FAIL ') + name)
    if not c: ok = False; print('\n'.join(gb.text())); print(gb.hud())
N = len(RP.LEVELS)
NH = int(__import__('re').search(r'NHINTS (\d+)', open(ROOT + '/src/gb/generated/data.h').read()).group(1))
MAIN, EXT = 0xA010, 0xA486; HB = (NH + 7) // 8; HM = MAIN + 13 + 2 * N + 10
def spent(gb): m = gb.p.memory; o = MAIN + 13 + 2 * N + 6; return m[0, o] + 256 * m[0, o + 1]
def bits(gb): return sum(bin(gb.p.memory[0, HM + k]).count('1') for k in range(HB))
def best(gb, i): return gb.p.memory[0, EXT + i]

# ---- hints
drive2.CUR_WORLD[0] = 1          # (in the Tutorial they are free, see below)
gb = gb_with_progress(8); goto_level(gb, 8)
gb.press('select', 40); gb.press('select', 40)
buy = lambda: ([gb.press('a', 260) for _ in range(3) if gb.has('A:next')], gb.press('a', 60))
gb.tick(250); check('a hint has to be bought: he offers it', gb.has('Dr. Rieux') and gb.has('Hint') and 'for 5 coins' in ' '.join(' '.join(gb.text()).split()), gb)
gb.press('b', 40); check('declined: nothing paid', spent(gb) == 0 and gb.has('A:tactic'), gb)
gb.press('select', 40); gb.press('select', 300); buy(); gb.settle()
check('bought: 5 coins, one hint bit, saved', spent(gb) == 5 and bits(gb) == 1 and not gb.has('A:buy'), gb); told = gb.text()[2:16]
while not gb.has('A:tactic'): gb.press('b', 40)
gb.press('select', 40); gb.press('select', 40); gb.settle()
check('the hint stays bought', gb.text()[2:16] == told and spent(gb) == 5, gb)

gb.press('b', 60); P = Player(gb); P.level_start(); P.do(RP.run_level(8)[0].actions[0][:-1], None, RP.run_level(8)[0].actions[0][-1], None); gb.tick(100)
gb.press('select', 60); gb.press('select', 300); [gb.press('a', 260) for _ in range(3) if gb.has('A:next')]; gb.tick(200)
check('the second hint in a level is 10 coins', gb.has('10 coins') or gb.has('10'), gb); gb.press('a', 60); gb.settle(); check('  and 10 are paid', spent(gb) == 15 and bits(gb) == 2, gb)

def boot(done, coins=5, magic='NGBG'):
    gb = GB.__new__(GB)
    gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    m = gb.p.memory
    data = [ord(c) for c in magic] + [ord(c) for c in 'ABCDEFGH'] + [0] + done + [coins] * N + [0xFF, 0x0F, 255, 0, 0xFE, 0x0F, 0, 0, 0] + [0] * 24
    for i, b in enumerate(data): m[0, MAIN + i] = b
    for i in range(3 * 128): m[0, 0xA480 + i] = 0
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(30); return gb
gb = boot([0] * N, 0)
check('the name in the first card', gb.text()[1][4:12] == 'ABCDEFGH', gb)
check('a new game starts without coins', gb.text()[2][14:].startswith('0'), gb)
gb.p.memory[0, MAIN + 13 + 2 * N + 6] = 8; gb.press('down', 20); gb.press('up', 20)          # spend 8 of them
gb.press('a', 200); gb.press('right', 200); gb.press('right', 200); gb.press('a', 200); gb.press('right', 300)
while 'rfl' not in gb.hud()[0]: gb.press('b', 60); gb.press('right', 200)
gb.press('a', 200)
gb.press('select', 40); gb.press('select', 300); gb.tick(200); check('a hint in the Tutorial: would you like one?', gb.has('A:yes'), gb)
gb.press('a', 60); gb.settle(); check('  it is free', spent(gb) == 8 and bits(gb) == 1 and not gb.has('A:yes'), gb)
while not gb.has('A:tactic'): gb.press('b', 60)
check('...and back in the level', spent(gb) == 8, gb)
# ---- later they cost something
_i = [k for k, l in enumerate(RP.LEVELS) if l['world'] == 1][0]; drive2.CUR_WORLD[0] = 1; gb = gb_with_progress(_i); goto_level(gb, _i); _m = gb.p.memory
_sp = (int(__import__('re').search(r'([0-9A-F]{8})\s+_sv\b', open(ROOT + '/src/gb/nng4.map').read())[1], 16) & 0xFFFF) + 13 + 2 * N + 6; _c = sum(_m[_sp - 6 - N + k] for k in range(N)) - 2; _m[_sp], _m[_sp + 1] = _c & 255, _c >> 8
gb.press('select', 60); gb.press('select', 300)
for _ in range(4):
    if gb.has('A:buy'): break
    gb.press('a', 200)
gb.press('a', 60); check('2 coins: A does nothing', gb.has('A:buy') and _m[_sp] + 256 * _m[_sp + 1] == _c, gb)
gb.press('b', 60); check('...and back in the level', gb.has('A:tactic'), gb)

# ---- medal and best steps
w = 1; lv = [i for i, l in enumerate(RP.LEVELS) if l['world'] == w]; boss = lv[-1]
drive2.CUR_WORLD[0] = w
os.environ['SHOP'] = '0x40'
gb = gb_with_progress(boss); goto_level(gb, boss)
P = Player(gb); P.level_start(); P.choose_tactic(gb_avail(boss) + ['claude'], 'claude'); gb.tick(500)
check('best steps saved, marked as with a shop tactic', best(gb, boss) == 0x81, gb)
gb.press('a', 100)
check('the medal is awarded', gb.has('You receive') and gb.has('Addition medal') and gb.has('of 11'), gb)
gb.press('a', 200); check('the clouds part: a panel', gb.p.memory[0xFF4A] == 80, gb); gb.press('a', 200); check('then the world map', 'Addition' in gb.hud()[0] and '5/5' in gb.hud()[1], gb)
gb.press('a', 200); gb.press('left', 300); gb.press('right', 100); gb.press('a', 200)
gb = None

os.environ['SHOP'] = '0'
i = lv[0]; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); av = gb_avail(i)
Rf, _ = RP.run_level(i)
for a in Rf.actions: P.do(a[:-1], av, a[-1], None); gb.tick(20)
gb.tick(500); check('best steps of a proof', best(gb, i) == len(Rf.actions), gb)

# ---- the house
done = [1 if l['world'] in (0, 1) else 0 for l in RP.LEVELS]
gb = boot(done); gb.press('a', 300)
def walk(b, n): gb.p.button_press(b); gb.tick(n); gb.p.button_release(b); gb.tick(8)
gb.press('a', 90); check('the hall', 'Your house' in gb.hud()[0], gb)
walk('up', 8); walk('left', 28); walk('up', 60); gb.tick(30); check('the library', 'library' in gb.hud()[0], gb)
walk('left', 6); walk('down', 40); gb.tick(30); check('walking out of the door leads back to the hall', ('Your house' in gb.hud()[0] or 'Little Fermat' in gb.hud()[0]), gb)
walk('up', 60); gb.tick(30); check('...and in again', 'library' in gb.hud()[0], gb)
walk('left', 16); walk('up', 50); check('at the tactics shelf', 'Tactics' in gb.hud()[0] and 'A:open' in gb.hud()[1], gb)
gb.press('a', 40); check('the list of tactics', gb.has('Tactics') and gb.has('rfl'), gb)
gb.press('b', 60); check('back in the library', 'Tactics' in gb.hud()[0], gb)
walk('right', 56); walk('up', 12); check('at the theorems shelf', 'Theorems' in gb.hud()[0], gb)
gb.press('a', 40); check('the list of theorems', gb.has('Theorems') and gb.has('zero_add'), gb); gb.press('b', 60)
gb.press('b', 60); check('B: back to the hall', 'Your house' in gb.hud()[0], gb)
walk('down', 6); walk('right', 54); walk('up', 34); gb.tick(30); walk('left', 45)
check('the trophy room counts the medals', '2/11 medals' in gb.hud()[1], gb)
walk('up', 60); walk('right', 14); walk('up', 20)
check('in front of a medal', 'medal' in gb.hud()[0] and 'A:levels' in gb.hud()[1], gb)
gb.press('a', 60); check('level statistics', gb.has('world') and gb.has('Medal won'), gb)
gb.press('left', 30); gb.press('left', 30); check('LEFT: another world', gb.has('No medal') or gb.has('Medal won'), gb)
names = set()
for _ in range(12): names.add(gb.text()[0].strip()); gb.press('left', 30)
check('only worlds that are on the map can be looked up', len(names) == 4, gb); print(names)
while not gb.has('Medal won'): gb.press('left', 30)
gb.press('b', 60); gb.press('b', 60); gb.press('b', 200); check('outside again', 'Home of' in gb.hud()[0], gb)
print('ALL OK' if ok else 'SOME FAILED')
