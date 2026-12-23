"""The shop in the house: locks, buying, saving."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from pyboy import PyBoy
import replay as RP
from drive2 import GB

gb = GB.__new__(GB)
gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
m = gb.p.memory
N = len(RP.LEVELS)
done = [0 if l['world'] == 4 else 1 for l in RP.LEVELS]          # Implication not finished
data = [ord(c) for c in 'NGB5'] + [ord(c) for c in 'SHOP'] + [0] * 5 + done + [5] * N + [0xFF, 0x0F, 255, 0, 0xFF, 0x07, 0, 0, 0]
for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
gb.tick(90)
for _ in range(10):
    if gb.has('PICK A FILE'): break
    gb.press('start', 40)
gb.tick(60); gb.press('a', 40); gb.tick(420)
gb.tick(300); gb.press('right', 200); gb.press('up', 200); gb.press('left', 200); gb.press('a', 160)     # up the avenue to the shop, and in
ok = True
def check(name, c):
    global ok
    print(('PASS ' if c else 'FAIL ') + name)
    if not c: ok = False; print('\n'.join(gb.text()))
check('the shop building opens the shop', gb.has('Tactic shop'))
check('constructor locked behind Implication', gb.has('Locked: finish') and gb.has('Implication'))
gb.shot('/home/claude/nng2/shots/shop_screen.png')
for _ in range(3): gb.press('down', 20)
check('push_neg for sale', gb.has('A:buy'))
gb.press('a', 20)
check('asks to confirm', gb.has('Buy push_neg?'))
gb.press('a', 120)
check('bought', gb.has('Bought!') and gb.has(str(10 + 5 * N - 100)))
gb.shot('/home/claude/nng2/shots/shop_bought.png')
gb.press('down', 20); gb.press('a', 20); gb.press('a', 120)
check('ring (400) is too expensive with 395 coins', gb.has('Not enough coins'))
gb.press('down', 20); gb.press('a', 20)
check('exact? locked: no confirm', not gb.has('Buy exact?'))
off = 0xA000 + 16 + 13 + 2 * N + 8
check('saved: shop byte and spent', m[0, off] == 0x08 and m[0, off - 2] + 256 * m[0, off - 1] == 100)
print('ALL OK' if ok else 'SOME FAILED')
