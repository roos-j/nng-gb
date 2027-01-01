"""The shop: Alfons, locks, buying, saving."""
import sys; from paths import ROOT
from pyboy import PyBoy
from src.reference.engine import replay as RP
from tests.drive2 import GB

gb = GB.__new__(GB)
gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
m = gb.p.memory
N = len(RP.LEVELS)
done = [0 if l['world'] in (4, 10) else 1 for l in RP.LEVELS]          # Implication not finished, nor the Temple
data = [ord(c) for c in 'NGBG'] + [ord(c) for c in 'SHOP'] + [0] * 5 + done + [5] * N + [0xFF, 0x0F, 255, 0, 0xFF, 0x0F, 0, 0, 0] + [0] * 24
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
from src.gb.generate import gen_npcs as T; import re
LINES = re.findall(r'^    "(.*?)",?$', re.search(r'kline\[\] = \{(.*?)\};', open(ROOT + '/src/gb/npc.c').read(), re.S)[1], re.M)
from tests.check_coins import diff, flt, earn, cost, shop as PRICE
NT = 16; OWNED, SOLD, TEASE, SECRET = 3, 4, 4 + NT, 4 + 2 * NT
assert len(LINES) == 7 + 2 * NT; DEAL, GIFT = SECRET + 1, SECRET + 2
def panel(): return ' '.join(r[5:].strip() for r in gb.text()[11:16]).split()
def wrapped(t):
    """the page fits: 5 lines of 15"""
    y = x = 0
    for w in t.replace('\\x14', '~').replace('\\x0d', '~').split():
        if x and x + 1 + len(w) > 15: y += 1; x = 0
        x += len(w) + bool(x); assert len(w) <= 15, w
    return y < 5
check('every line fits', all(wrapped(p) for l in LINES for p in ('Alfons: ' + l).split('|')) and all(wrapped(f'Alfons: {n}? That is 100 coins. Do you want it?') for n in ('contradiction', 'norm_num', 'Simp pack 1')))
def joined(t):
    """the pages: the next part of a talk comes on the same one while there is room"""
    ps = t.split('|'); out = [ps[0]]
    for p in ps[1:]:
        if wrapped(out[-1] + ' ' + p): out[-1] += ' ' + p
        else: out.append(p)
    return out
def says(what, i, key='a'):
    for k, p in enumerate(joined('Alfons: ' + LINES[i])):
        gb.tick(260)
        if k == 0: gb.shot(f'/tmp/al{i}.png')
        check(f'{what}: {p[:30]}', panel() == p.replace('\\x14', '¬').replace('\\x0d', '≤').split())
        gb.press(key or 'a', 20)
says('first visit', 0)
check('the shop building opens the shop', gb.has('Tactic shop') and gb.has('assumption'))
def to(k):
    for _ in range(NT):
        r = [r for r in gb.text()[2:10] if '►' in r]
        if r and names[k] in r[0]: return
        gb.press('down', 20)
names = ['exfalso', 'norm_num', 'repeat rw', 'ring', 'exact?', 'apply?', 'claude', 'assumption', 'contradiction', 'obtain', 'rwa', 'simp_all', 'clear', 'intros', 'Simp pack 1', 'Simp pack 2']
for k in range(NT):
    if k in (1, 2, 3, 9, 11, 14, 15): continue            # for sale: Implication World is all that is missing, and nothing else asks for it
    if k in (5, 6): check(f'{names[k]}: not known yet', not gb.has(names[k])); continue
    to(k)
    t = ' '.join(gb.text()[11:18]); check(f'{names[k]}: locked, only the name', t.split() == ['?', 'A:ask', 'B:out'])
    if k == 0: gb.shot('/tmp/allock.png')
    gb.press('select', 60); check('  no doc', gb.has('Tactic shop')); gb.press('a', 20); says('  he hints at it', TEASE + k)
for _ in range(NT):
    if any('►' in r and '?????' in r for r in gb.text()[2:10]): break
    gb.press('down', 20)
check('what comes later is ?????', any('►' in r and '?????' in r for r in gb.text()[2:10]) and gb.text()[17].split() == ['A:ask', 'B:out'])
gb.press('a', 20); says('  he keeps quiet about it', SECRET)
to(0); here = lambda: [r for r in gb.text()[2:10]].index(next(r for r in gb.text()[2:10] if '►' in r)); seen = []
for b in ('right', 'right', 'right', 'left', 'left', 'left'): gb.press(b, 20); seen.append((here(), '▼' in gb.text()[10] or '↓' in gb.text()[10], gb.text()[2 + here()]))
check('left and right: to the edge of the list in sight, then to its end', [s[0] for s in seen] == [7, 7, 7, 0, 0, 0] and seen[0][2] != seen[1][2] == seen[2][2] and seen[3][2] != seen[4][2] == seen[5][2]); print(seen) if not ok else 0
to(2); check('repeat rw for sale from the start', gb.has('A:buy') and gb.has('repeat rw'))
to(11); check('simp_all for sale', gb.has('A:buy') and gb.has('Simplifies'))
gb.press('a', 200); check('he names the price', panel() == 'Alfons: simp_all? That is 150 coins. Do you want it?'.split() and gb.has('B:no')); gb.shot('/tmp/alask.png')
gb.press('b', 40); check('B: nothing bought', gb.has('A:buy SEL'))
gb.press('a', 200); gb.press('a', 20); says('bought', SOLD + 11)
check('paid', gb.has(str(5 * N - PRICE[11])) and not gb.has('A:buy') and not gb.has('Yours'))
gb.press('a', 20); says('asked about what is his', OWNED); check('  and nothing happens', gb.has(str(5 * N - PRICE[11])))
to(9); gb.press('a', 200); gb.press('a', 20); says('bought', SOLD + 9); check('paid', gb.has(str(5 * N - PRICE[11] - PRICE[9])))
from tests.saves import Rec, Sv; V = Sv(gb); V.spent = 420
to(3); gb.press('a', 200); gb.press('a', 100); check('ring (150) is too expensive: A does nothing', 'ring?' in panel() and gb.has('A:buy')); gb.press('b', 40); check('  and B leaves', gb.has('A:buy SEL')); V.spent = PRICE[11] + PRICE[9]
check('saved: what is bought, and spent', Rec(gb).items == {9, 11} and Rec(gb).spent == PRICE[11] + PRICE[9] and Rec(gb).good())
gb.press('b', 250); check('out on the map', 'Tactic shop' in gb.hud()[0])
gb.press('a', 160); says('second visit', 1)
gb.shot('/tmp/allist.png')
# everything: perfect proofs of all levels but Fermat pay for the whole shop, the sandbox and all hints, claude last
gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
bonus = [0] * N; need = cost - earn          # so many coins from steps under par
for i in range(N):
    if i != flt and need > 0: bonus[i] = min(need, 5 * 4); need -= bonus[i]
earn = max(earn, cost); spent = cost - PRICE[6]
data = [ord(c) for c in 'NGBG'] + [ord(c) for c in 'SHOP'] + [0] * 5 + [0 if i == flt else 100 for i in range(N)] + [0 if i == flt else 10 * x + bonus[i] for i, x in enumerate(diff)] + [0xFF, 0x0F, 255, 0, 0xFF, 0x6F, spent & 255, spent >> 8, 0xBF, 0xFF] + [0] * 24
for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
gb.tick(90)
for _ in range(10):
    if gb.has('PICK A FILE'): break
    gb.press('start', 40)
gb.tick(60); gb.press('a', 40); gb.tick(720); gb.press('right', 200); gb.press('up', 200); gb.press('left', 200); gb.press('a', 160)
says('he knows us', 1); check('everything but claude is bought, enough is left', gb.has(str(earn - spent)))
gb.press('up', 20); gb.press('a', 200); gb.shot('/tmp/alend.png'); check('the offer', 'claude?' in panel()); gb.press('a', 20); says('claude', SOLD + 6)
check('all bought', gb.has(str(earn - cost)) and len(Rec(gb).items) == 16)
gb.press('b', 250); gb.press('a', 160); says('all owned', 2)
# all levels at 100%, but the coins are gone: claude for what is left, or for nothing. With one level at 99 there is no discount
def poor(left, short=False):
    global gb, m
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    sp = sum(10 * x for i, x in enumerate(diff) if i != flt) - left; sh = 0xFFFF & ~(1 << 6)
    done = [0 if i == flt else 100 for i in range(N)]; done[5] -= short
    data = [ord(c) for c in 'NGBG'] + [ord(c) for c in 'POOR'] + [0] * 5 + done + [0 if i == flt else 10 * x for i, x in enumerate(diff)] + [0xFF, 0x0F, 255, 0, 0xFF, 0x6F, sp & 255, sp >> 8, sh & 255, sh >> 8] + [0] * 23
    for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 40); gb.tick(720); gb.press('right', 200); gb.press('up', 200); gb.press('left', 200); gb.press('a', 160); says('he knows us', 1); gb.press('up', 20); gb.press('a', 200)
def tell(i):
    ps = joined('Alfons: ' + LINES[i])
    for k, p in enumerate(ps):
        gb.tick(260); check(f'  {p[:34]}', panel() == p.split()); gb.shot(f'/tmp/deal{i}{k}.png')
        if k + 1 < len(ps): gb.press('a', 20)
for left, line in ((123, DEAL), (0, GIFT)):
    poor(left); check(f'{left} coins left, everything at 100%', True); tell(line); gb.press('b', 60); check('  B: no', 6 not in Rec(gb).items)
    gb.press('a', 200); tell(line); gb.press('a', 20); says('  A: claude', SOLD + 6); check('  bought, and no coins left', 6 in Rec(gb).items and gb.text()[0].split('¢')[1].strip() == '0')
poor(123, True); check('one level at 99: the price stays', panel() == 'Alfons: claude? That is 666 coins. Do you want it?'.split()); gb.press('a', 100); check('  and A does nothing', 'claude?' in panel() and 6 not in Rec(gb).items)
print('ALL OK' if ok else 'SOME FAILED')
