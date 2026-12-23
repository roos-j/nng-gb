"""The people of the worlds and the dog: every page they say, read off the screen; nobody in the house ever
moves diagonally, and the dog's coins."""
import sys, random; sys.path.insert(0, '/home/claude/nng2')
import gb_maps as G, gen_npcs as T
from gb_maps import *
from gen import enc
ok = True
def check(name, c, info=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else info, flush=True)
def start(ws, last=255, met=0):
    gb = GB.__new__(GB); gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    data = [ord(c) for c in 'NGB5'] + [ord(c) for c in 'NPC'] + [0] * 6 + [1 if l['world'] in ws else 0 for l in RP.LEVELS] + [5] * N + [0xFF, 0x0F, last, 0, met & 255, met >> 8, 0, 0, 0]
    for i, b in enumerate(data): gb.p.memory[0, 0xA010 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 240); return gb
def at(gb, k): m = gb.p.memory; return m[0xFE01 + 4 * k], m[0xFE00 + 4 * k]
import smallfont as F
def lines_on_screen(gb):
    """the three lines of the panel, read off the screen: columns of ink"""
    scr = gb.p.screen.ndarray[96:144, 40:158, 0] < 60
    return [scr[y:y + 8] for y in (7, 17, 27)]
def drawn(codes):
    a = np.zeros((8, 118 + 10), bool); x = 0
    for c in codes:
        w, r = F.T[c]
        for y in range(8):
            for i in range(8):
                if r[y] >> (7 - i) & 1: a[y, x + i] = True
        x += w
    return a[:, :118]
def pages(codes):
    out = [[[]]]
    for c in codes:
        if c == 0: break
        if c == T.FF: out.append([[]])
        elif c == T.NL: out[-1].append([])
        else: out[-1][-1].append(c)
    return [p + [[]] * (3 - len(p)) for p in out]
def talk(gb, w, codes, what):
    """reads all pages; the button is pressed only when a page is complete"""
    good = True
    for i, p in enumerate(pages(codes)):
        gb.tick(420); got = lines_on_screen(gb)
        good = good and all((g == drawn(q)).all() for g, q in zip(got, p))
        if not good: gb.shot('/tmp/bad_talk.png')
        gb.press('a', 4)
    gb.tick(60); check(f'{w} {T.NPC[w][0]}: {what}', good and gb.p.memory[0xFF4A] == 120, gb.hud())
closed = lambda gb: gb.p.memory[0xFF4A] == 120
for w, (nm, _, chat, greet) in enumerate(T.NPC[:11]):
    gb = start(needed({w}), w); gb.press('a', 100)
    if greet: talk(gb, w, T.pages(greet), 'introduction')
    gb.tick(60); check('  the hero waits before him or her', closed(gb) and 'A:talk' in gb.hud()[1] and at(gb, 0)[0] == at(gb, 4)[0] and at(gb, 0)[1] - at(gb, 4)[1] in (16, 17), (gb.hud(), at(gb, 0), at(gb, 4)))
    for k in range(3): gb.press('a', 20); talk(gb, w, T.pages([chat[k]]), f'hint {k + 1}')
    gb.press('a', 20); gb.press('b', 80); check('  B leaves the talk', closed(gb), gb.hud())
    gb.press('right', 160); check('  the first level', gb.hud()[0].startswith('1 '), gb.hud())
    gb.press('right', 160); check('  the second is not open: a few steps and back', gb.hud()[0].startswith('1 '), gb.hud())
    gb.press('left', 160); gb.press('down', 200); check('  out of the door to the map', '\t0/' in gb.hud()[1], gb.hud())
    gb.press('up', 200); check('  and in again, walking', closed(gb) and 'A:talk' in gb.hud()[1], gb.hud())
    gb.press('b', 160); check('  B leaves the world', '\t0/' in gb.hud()[1], gb.hud())
# ---- the road block
gb = start(()); gb.press('right', 200); check('the crossing: a stop without a name', gb.hud()[0] == '', gb.hud())
gb.press('up', 40); talk(gb, 11, T.pages(T.NPC[11][2]), 'the road is closed'); check('  back on the crossing', gb.hud()[0] == '', gb.hud())
gb.press('right', 200); check('  the Tutorial', 'Tutorial' in gb.hud()[0], gb.hud())
# ---- the house
gb = start({0}); gb.press('a', 90); rnd = random.Random(5); held = set(); diag = ddiag = jump = 0; pets = set(); seen = set()
hero = lambda: (min(at(gb, 0)[0], at(gb, 1)[0]), at(gb, 0)[1]); dog = lambda: (min(at(gb, 4)[0], at(gb, 5)[0]), at(gb, 4)[1])
h, d = hero(), dog()
for f in range(24000):
    if f % 11 == 0:
        b = rnd.choice(['up', 'down', 'left', 'right'])
        if b in held: gb.p.button_release(b); held.discard(b)
        else: gb.p.button_press(b); held.add(b)
    gb.tick(1); h2, d2 = hero(), dog(); out = 'Your house' not in gb.hud()[0] and 'ermutt' not in gb.hud()[0]
    if h2[1] > 0 and h[1] > 0 and abs(h2[0] - h[0]) + abs(h2[1] - h[1]) < 8:
        diag += h2[0] != h[0] and h2[1] != h[1]
        if d2[1] and d[1]: ddiag += d2[0] != d[0] and d2[1] != d[1]
    seen.add((h2[0] // 8, h2[1] // 8)); h, d = h2, d2
    if gb.p.memory[0xFF4A] != 120: break
    if 'rary' in gb.hud()[0] or 'trophy' in gb.hud()[0] or 'Home' in gb.hud()[0]:
        for b in list(held): gb.p.button_release(b)
        held.clear(); gb.press('a' if 'Home' in gb.hud()[0] else 'b', 90); h, d = hero(), dog()
for b in list(held): gb.p.button_release(b)
check(f'24000 frames of random buttons: no diagonal step ({len(seen)} places visited)', not diag and not ddiag and len(seen) > 60, (diag, ddiag, len(seen)))
gb = start({0}); gb.press('a', 90)
def near():
    for _ in range(200):
        if 'A:pet' in gb.hud()[1]: return True
        (x, y), (p, q) = dog(), hero()
        b = ('right' if x > p else 'left') if abs(x - p) > 5 else ('down' if y > q else 'up')
        gb.p.button_press(b); gb.tick(6); gb.p.button_release(b); gb.tick(2)
check('the dog can be reached', near(), gb.hud())
MET = 0xA010 + 13 + 2 * N + 4
def pet(n):
    out = []
    for _ in range(n): near(); gb.press('a', 20); out.append(' / '.join(r for r in gb.hud() if r)); gb.tick(190)
    return out
said = pet(4); gb.press('b', 200); gb.press('a', 200); said += pet(4)
check('4 + 4 times in two visits: no coins', not any('5 coins' in s for s in said) and not gb.p.memory[0, MET + 1] & 16, said)
r = pet(1); check('the fifth time: 5 coins, saved', '5 coins' in r[0] and gb.p.memory[0, MET + 1] & 16, r)
said += pet(8); check('only once; 12 different barks', not any('5 coins' in s for s in said) and len(set(said)) == 12, said)
gb.press('b', 200); check('in the wallet', chr(27) + ' %d' % (10 + 5 * N + 5) in gb.hud()[1], gb.hud())
print('\n'.join(sorted(set(said)))); print('ALL OK' if ok else 'SOME FAILED')
