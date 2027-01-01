"""Cheat mode: DOWN DOWN LEFT LEFT DOWN LEFT DOWN LEFT before the house in the second file, then arrows that lead nowhere win levels and worlds; the mark in the corner. And rw forgets the reversed direction with the level."""
import sys; from paths import ROOT
from tests.debug_at import *
from pyboy import PyBoy
import re, numpy as np
ok = True
def check(name, c, gb):
    global ok; print(('PASS ' if c else 'FAIL ') + name)
    if not c: ok = False; print('\n'.join(gb.text())); print(gb.hud())
N = len(RP.LEVELS); w0 = [l for l in RP.LEVELS if l['world'] == 0]
def boot(slot):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60)
    for _ in range(slot): gb.press('down', 20)
    return gb
def done(gb, slot, i): return gb.p.memory[0, 0xA010 + 256 * slot + 13 + i]
KEYS = ('down', 'down', 'left', 'left', 'down', 'left', 'down', 'left')
def secret(gb, keys=KEYS):
    for b in keys: gb.press(b, 60)
    gb.tick(30)
def dot(gb):
    """the mark in the corner: three by three pixels of one shade, and another one next to them"""
    a = np.array(gb.p.screen.image.convert('L')); d = set(a[141:144, 157:160].flat)
    return len(d) == 1 and (a[140, 156:160] != a[143, 159]).all() and (a[140:144, 156] != a[143, 159]).all()
def new_game(slot):
    gb = boot(slot); gb.press('a', 200)
    if gb.has('NAME'): gb.press('a', 60); gb.press('start', 60)
    gb.tick(900); return gb
def leave_text(gb):
    for _ in range(15):
        if gb.p.memory[0xFF40] & 0x20: break
        gb.press('b', 200)
    gb.tick(300)
MAP = open(ROOT + '/src/gb/nng4.map').read(); adr = lambda n: int(re.search(rf'([0-9A-F]{{8}})\s+{n}\b', MAP)[1], 16) & 0xFFFF
def on(gb): return gb.p.memory[adr('_cheat_on')]
gb = boot(0); check('three empty files: none is made any more', sum('New game' in l for l in gb.text()) == 3, gb)
gb = new_game(1); check('a new game', gb.hud()[0].startswith('Home of') and not on(gb), gb)
secret(gb, KEYS[1:]); check('something else does nothing', not on(gb) and not dot(gb), gb)
secret(gb, KEYS[:7] + ('up',)); gb.tick(300); gb.press('b', 400); check('  nor does this', not on(gb), gb)
secret(gb, KEYS[:4]); check('  nor the old four', not on(gb), gb)
def last_key(gb):
    """the last key, and in every picture after it: the sparkles (sprites 28 to 35) in sight"""
    secret(gb, KEYS[:7]); gb.p.button('left', delay=3); m = gb.p.memory; seen = []
    for _ in range(130): gb.p.tick(1, True); seen.append(sum(0 < m[0xFE00 + 4 * k] < 160 for k in range(28, 36)))
    gb.tick(60); return seen
gb.press('up', 400); gb.press('b', 400)                          # (the keys begin anew)
seen = last_key(gb); check('DOWN DOWN LEFT LEFT DOWN LEFT DOWN LEFT: cheat mode, with its mark', on(gb) and dot(gb), gb)
check(f'  sparkles around the hero, twice ({max(seen)}), and then they are gone', max(seen) == 8 and seen[-1] == 0 and any(a == 0 and b for a, b in zip(seen[seen.index(8):], seen[seen.index(8) + 1:])), gb)
gb.press('up', 400); check('the mark in the house', dot(gb), gb); gb.press('b', 400)
gb.press('start', 120); check('  behind the menu', dot(gb), gb); gb.press('down', 20); gb.press('a', 200); check('  in the library', dot(gb), gb); gb.press('b', 400)
gb.press('start', 120); [gb.press('down', 20) for _ in range(4)]; gb.press('a', 200); check('  in the settings', dot(gb), gb); gb.press('b', 400)
gb.press('right', 200); gb.press('right', 200); h = gb.hud(); gb.press('select', 300); check('SELECT does nothing on the circle of a world', gb.hud() == h and gb.p.memory[0xFF40] & 0x20, gb)
gb.press('a', 900); check('  under a text', gb.has('B:back') and dot(gb), gb); leave_text(gb)
gb.press('right', 300); check('the first level, and the mark', gb.hud()[0].startswith('1 ') and dot(gb), gb)
gb.press('a', 700); check('A enters the level; the mark, and the number of steps beside it', gb.has('A:tactic') and dot(gb) and gb.text()[17].rstrip().endswith('0'), gb)
gb.press('start', 60); [gb.press('down', 12) for _ in range(3)]; gb.press('a', 500)
gb.press('up', 300); check('UP: won at once', done(gb, 1, 0) == 100, gb)
for _ in range(40):
    if gb.has('A:map'): check('  the results have the mark', dot(gb), gb); gb.press('a', 200)
    elif gb.hud()[0].startswith('2 '): break
    else: gb.tick(30)
check('  on to the second', gb.hud()[0].startswith('2 '), gb)
gb.press('right', 700); check('RIGHT, where the road is not open yet: won, too', done(gb, 1, 1) == 100, gb); gb.tick(200)
gb.press('b', 400); check('back on the island', 'Tutorial' in gb.hud()[0], gb)
def world(gb, w): return [done(gb, 1, i) for i, l in enumerate(RP.LEVELS) if l['world'] == w]
def money(gb, w): return [gb.p.memory[0, 0xA010 + 256 + 13 + N + i] for i, l in enumerate(RP.LEVELS) if l['world'] == w]
def still(gb):
    for _ in range(60):
        gb.tick(60)
        if gb.p.memory[0xFF4A] == 80: gb.press('a', 60)
        elif '/103' in gb.hud()[1] or '%' in gb.hud()[1] or '\t0/' in gb.hud()[1]: break
    gb.tick(300)
gb.press('right', 200); still(gb); check('an arrow that leads nowhere wins the world, with all of its coins', world(gb, 0) == [100] * len(world(gb, 0)) and all(money(gb, 0)), gb)
check('  and Addition is open', gb.p.memory[0, 0xA010 + 256 + 13 + 2 * N] & 2, gb); print(gb.hud())
for b in ('left', 'up', 'up', 'up'):
    if 'Addition' in gb.hud()[0]: break
    gb.press(b, 300)
gb.press('left', 100); gb.tick(900); still(gb); check('LEFT at Addition World', world(gb, 1) == [100] * len(world(gb, 1)), gb)
# ---- it stays: the same cartridge again
gb.tick(60); sav = [gb.p.memory[0, 0xA000 + k] for k in range(0x600)]
gb2 = GB.__new__(GB); gb2.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb2.p.set_emulation_speed(0)
for k, v in enumerate(sav): gb2.p.memory[0, 0xA000 + k] = v
gb = gb2; gb.tick(90)
for _ in range(10):
    if gb.has('PICK A FILE'): break
    gb.press('start', 40)
gb.tick(60); gb.press('down', 20); gb.press('a', 600); check('it belongs to the file for good', on(gb) and dot(gb), gb)
# ---- every world has an arrow that leads nowhere; Fermat's Last Theorem comes when all the rest of Power World is perfect, and then the credits
def at_world(w):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    d = [ord(c) for c in 'NGBGTRY'] + [0] * 6 + [50] * N + [5] * N + [0xFF, 0x0F, w, 0, 0xFF, 0xFF if w != 3 else 0x7F]
    F = [i for i, l in enumerate(RP.LEVELS) if l['world'] == 3][-1]
    if w == 3: d[13 + F] = 0
    for i, b in enumerate(d + [0] * (256 - len(d))): m[0, 0xA110 + i] = b
    for i, b in enumerate((79, 80, 4, 251)): m[0, 0xA000 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(40); gb.press('down', 20); gb.press('a', 900); m[adr('_cheat_on')] = 1; name = gb.hud()[0]
    return gb, name
for w in range(11):
    for b in ('left', 'right', 'down'):
        gb, name = at_world(w); m = gb.p.memory
        own = lambda: [done(gb, 1, i) for i, l in enumerate(RP.LEVELS) if l['world'] == w]
        gb.press(b, 500)
        if own()[0] == 100: break
    v = own(); check(f'{name}: {b}', v[:-1] == [100] * (len(v) - 1) and v[-1] == (0 if w == 3 else 100), gb)
    if w == 3:
        gb.press(b, 300); check('  once more: the last theorem', own()[-1] == 100, gb)
        for _ in range(40):
            if m[adr('_sv') + 13 + 2 * N + 5] & 0x80: break
            gb.press('a', 60)
        check('  and the credits begin', m[adr('_sv') + 13 + 2 * N + 5] & 0x80, gb)
# ---- not in the other files
gb = gb_with_progress(3); drive2.CUR_WORLD[0] = 0; goto_level(gb, 3); gb.tick(60); was = gb.hud(); check('not in the other files: no mark', not dot(gb) and not on(gb), gb)
for s in (0, 2):
    gb = new_game(s); secret(gb); check(f'file {s + 1}: the keys do nothing', not on(gb) and not dot(gb), gb)
# ---- rw's direction
lv = [i for i in range(N) if 'rw' in gb_avail(i)][1]
gb = gb_with_progress(lv); drive2.CUR_WORLD[0] = RP.LEVELS[lv]['world']; goto_level(gb, lv)
while not gb.has('A:tactic'): gb.press('a', 60)
REV = int(re.search(r'([0-9A-F]{8})\s+_rw_rev\b', open(ROOT + '/src/gb/nng4.map').read())[1], 16) & 0xFFFF
gb.p.memory[REV] = 1; gb.press('b', 30); check('rw stays reversed within a level', gb.p.memory[REV] == 1, gb)
gb.press('start', 30); [gb.press('down', 12) for _ in range(3)]; gb.press('a', 300); gb.press('a', 400)
while not gb.has('A:tactic'): gb.press('a', 60)
check('and is forgotten in the next one', gb.p.memory[REV] == 0, gb)
print('ALL OK' if ok else 'SOME FAILED')
