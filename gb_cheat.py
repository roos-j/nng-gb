"""The second file: A B A B wins a level, on its circle and inside it; elsewhere it does not. And rw forgets the reversed direction with the level."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
from pyboy import PyBoy
import re
ok = True
def check(name, c, gb):
    global ok; print(('PASS ' if c else 'FAIL ') + name)
    if not c: ok = False; print('\n'.join(gb.text())); print(gb.hud())
N = len(RP.LEVELS); w0 = [l for l in RP.LEVELS if l['world'] == 0]
def boot(slot):
    gb = GB.__new__(GB); gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60)
    for _ in range(slot): gb.press('down', 20)
    return gb
def done(gb, slot, i): return gb.p.memory[0, 0xA010 + 256 * slot + 13 + i]
def coins(gb): return int(re.search(r'\d+', gb.hud()[1])[0])
def abab(gb, n=10):
    for b in 'abab': gb.press(b, n)
gb = boot(1); check('a file for trying things out', gb.has('Cheat') and gb.has('0/101'), gb)
gb.press('a', 500); check('it starts at the beginning', 'Home of Cheat' in gb.hud()[0] and '0/101' in gb.hud()[1], gb)
gb.press('right', 200); gb.press('right', 200); gb.press('a', 300)
gb.tick(500); gb.press('b', 400)      # what the world is about
gb.press('right', 200); check('the first level', gb.hud()[0].startswith('1 '), gb)
abab(gb); gb.tick(260); check('on the circle: won at once, on to the second', done(gb, 1, 0) == 100 and gb.hud()[0].startswith('2 '), gb)
check('  with its coins', gb.p.memory[0, 0xA010 + 256 + 13 + N] >= 10, gb)
gb.press('a', 24); gb.press('b', 100); check('A and B alone do nothing', gb.hud()[0].startswith('2 ') and not done(gb, 1, 1), gb)
E = 1
gb.press('a', 400); check('alone, A enters the level', gb.has('A:tactic'), gb)
abab(gb); gb.tick(60); check('inside the level: won', gb.has('LEVEL CLEAR'), gb); gb.tick(400); check('  perfectly', gb.has('PERFECT'), gb)
gb.press('a', 400); check('  the coins are credited', done(gb, 1, E) == 100, gb)
for i in range(N):
    if 'A:talk' in gb.hud()[1] or not gb.hud()[0]: break
    k = sum(1 for j in range(len(w0)) if done(gb, 1, j))
    if k == len(w0): break
    abab(gb); gb.tick(260)
check('all of the Tutorial, up to the medal', all(done(gb, 1, j) for j in range(len(w0))) and gb.has('You receive'), gb)
gb.tick(300); gb.press('a', 200)
for _ in range(8): gb.press('a', 200) if gb.p.memory[0xFF4A] == 80 else gb.tick(120)
gb.tick(300); check('back on the map, Addition is open', '\t' in gb.hud()[1] and gb.p.memory[0, 0xA010 + 256 + 13 + 2 * N] & 2, gb); print(gb.hud())
# ---- on the island: DOWN on a world's circle wins all of it; inside, UP and DOWN win a level
def world(gb, w): return [done(gb, 1, i) for i, l in enumerate(RP.LEVELS) if l['world'] == w]
def money(gb, w): return [gb.p.memory[0, 0xA010 + 256 + 13 + N + i] for i, l in enumerate(RP.LEVELS) if l['world'] == w]
def still(gb):
    for _ in range(60):
        gb.tick(60)
        if gb.p.memory[0xFF4A] == 80: gb.press('a', 60)
        elif '/101' in gb.hud()[1] or '%' in gb.hud()[1] or '\t0/' in gb.hud()[1]: break
    gb.tick(200)
for b in ('left', 'up', 'up', 'up'):
    if 'Addition' in gb.hud()[0]: break
    gb.press(b, 300)
check('at Addition World', 'Addition' in gb.hud()[0] and not any(world(gb, 1)), gb)
gb.press('down', 100); gb.tick(900); still(gb)
check('DOWN: all of it, with all of its coins', world(gb, 1) == [100] * len(world(gb, 1)) and all(money(gb, 1)), gb); print(gb.hud(), money(gb, 1))
check('  and the next world is open', gb.p.memory[0, 0xA010 + 256 + 13 + 2 * N] & 4, gb)
for b in ('right', 'left', 'left'):
    if 'Multiplication' in gb.hud()[0]: break
    gb.press(b, 400)
check('at Multiplication World', 'Multiplication' in gb.hud()[0], gb); gb.press('a', 900); gb.press('b', 400); gb.press('right', 300)
for k, b in enumerate(('up', 'down')): gb.press(b, 500); check(f'inside, {b} on a circle: won', world(gb, 2)[:k + 2] == [100] * (k + 1) + [0], gb)
# ---- not in the other files
gb = gb_with_progress(3); drive2.CUR_WORLD[0] = 0; goto_level(gb, 3)
while not gb.has('A:tactic'): gb.press('a', 60)
abab(gb); abab(gb); gb.tick(100); check('nothing of the kind in the first file', gb.has('A:tactic') and not gb.has('CLEAR'), gb)
# ---- rw's direction
lv = [i for i in range(N) if 'rw' in gb_avail(i)][1]
gb = gb_with_progress(lv); drive2.CUR_WORLD[0] = RP.LEVELS[lv]['world']; goto_level(gb, lv)
while not gb.has('A:tactic'): gb.press('a', 60)
REV = int(re.search(r'([0-9A-F]{8})\s+_rw_rev\b', open('/home/claude/nng2/gb/nng4.map').read())[1], 16) & 0xFFFF
gb.p.memory[REV] = 1; gb.press('b', 30); check('rw stays reversed within a level', gb.p.memory[REV] == 1, gb)
gb.press('start', 30); [gb.press('down', 12) for _ in range(3)]; gb.press('a', 300); gb.press('a', 400)
while not gb.has('A:tactic'): gb.press('a', 60)
check('and is forgotten in the next one', gb.p.memory[REV] == 0, gb)
print('ALL OK' if ok else 'SOME FAILED')
