"""The shop: Alfons, locks, buying, saving."""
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
import gen_npcs as T, re
LINES = re.findall(r'^    "(.*?)",?$', re.search(r'kline\[\] = \{(.*?)\};', open('/home/claude/nng2/gb/npc.c').read(), re.S)[1], re.M)
assert len(LINES) == 12
def panel(): return ' '.join(r[5:].strip() for r in gb.text()[12:17]).split()
def wrapped(t):
    """the page fits: 5 lines of 15"""
    y = x = 0
    for w in t.replace('\\x14', '~').split():
        if x and x + 1 + len(w) > 15: y += 1; x = 0
        x += len(w) + bool(x); assert len(w) <= 15, w
    return y < 5
check('every line fits', all(wrapped(p) for l in LINES for p in l.split('|')) and all(wrapped(f'{n}? That is 100 coins. Do you want it?') for n in ('constructor', 'norm_num')))
def says(what, i, key='a'):
    for k, p in enumerate(LINES[i].split('|')):
        gb.tick(260)
        if k == 0: gb.shot(f'/tmp/al{i}.png')
        check(f'{what}: {p[:30]}', panel() == p.replace('\\x14', '¬').split())
        if p is not LINES[i].split('|')[-1] or key: gb.press(key or 'a', 20)
says('first visit', 0)
check('the shop building opens the shop', gb.has('Tactic shop') and gb.has('Splits a goal'))
check('constructor locked behind Implication', gb.has('Locked: finish') and gb.has('Implication'))
for _ in range(3): gb.press('down', 20)
check('push_neg for sale', gb.has('A:buy'))
gb.press('a', 200); check('he names the price', panel() == 'push_neg? That is 100 coins. Do you want it?'.split() and gb.has('B:no')); gb.shot('/tmp/alask.png')
gb.press('b', 40); check('B: nothing bought', gb.has('A:buy SEL'))
gb.press('a', 200); gb.press('a', 20); says('bought', 4 + 3)
check('paid', gb.has(str(10 + 5 * N - 100)) and gb.has('Yours'))
gb.press('down', 20); gb.press('a', 200); gb.press('a', 20); says('ring (400) is too expensive with 395 coins', 3)
gb.press('down', 20); gb.press('a', 60)
check('exact? locked: no offer', not gb.has('B:no') and gb.has('Locked'))
off = 0xA000 + 16 + 13 + 2 * N + 8
check('saved: shop byte and spent', m[0, off] == 0x08 and m[0, off - 2] + 256 * m[0, off - 1] == 100)
gb.press('b', 250); check('out on the map', 'Tactic shop' in ' '.join(gb.hud()) or 'hop' in gb.hud()[0])
gb.press('a', 160); says('second visit', 1)
gb.shot('/tmp/allist.png')
# everything: perfect proofs of all levels but Fermat pay for the whole shop, claude last, and the sandbox and the hints would still be paid
from check_coins import diff, flt, earn, cost
gb = GB.__new__(GB); gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
spent = cost - 999
data = [ord(c) for c in 'NGB5'] + [ord(c) for c in 'SHOP'] + [0] * 5 + [0 if i == flt else 2 for i in range(N)] + [0 if i == flt else 10 * x for i, x in enumerate(diff)] + [0xFF, 0x0F, 255, 0, 0xFF, 0x67, spent & 255, spent >> 8, 0x7F]
for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
gb.tick(90)
for _ in range(10):
    if gb.has('PICK A FILE'): break
    gb.press('start', 40)
gb.tick(60); gb.press('a', 40); gb.tick(720); gb.press('right', 200); gb.press('up', 200); gb.press('left', 200); gb.press('a', 160)
says('he knows us', 1); check('everything but claude is bought, enough is left', gb.has(str(earn - spent)))
gb.press('up', 20); gb.press('a', 200); check('the offer', 'claude?' in panel()); gb.press('a', 20); says('claude', 11)
check('all bought', gb.has(str(earn - cost)) and m[0, off] == 0xFF)
gb.press('b', 250); gb.press('a', 160); says('all owned', 2)
print('ALL OK' if ok else 'SOME FAILED')
