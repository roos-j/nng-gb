"""The people of the worlds and the dog: every page of every introduction, small talk and praise; nobody in the house ever
moves diagonally, and the dog never traps the hero."""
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
def panel(gb): return [[gb.p.memory[0x9C00 + y * 32 + x] for x in range(20)] for y in range(8)]
def want(codes):
    out = [[]]
    for c in codes:
        if c == 0: break
        if c == T.FF: out.append([])
        else: out[-1].append(c)
    res = []
    for p in out:
        rows = [[]]
        for c in p:
            if c == T.NL: rows.append([])
            else: rows[-1].append(c)
        res.append([(r + [32] * 15)[:15] for r in rows + [[]] * (5 - len(rows))])
    return res
def talk(gb, w, codes, what):
    """reads all pages; the button is pressed only when a page is complete"""
    good = True
    for i, p in enumerate(want(codes)):
        gb.tick(560); s = panel(gb); got = [r[5:20] for r in s[2:7]]
        if got != p: good = False; print(got, p)
        good = good and s[0][5:5 + len(T.NPC[w][0])] == [ord(c) for c in T.NPC[w][0]]
        gb.press('a', 4)
    gb.tick(60); check(f'{T.NPC[w][0]}: {what}', good and gb.p.memory[0xFF4A] == 120, gb.hud())
for w, (nm, _, greet, chat, done) in enumerate(T.NPC):
    gb = start(needed({w}), w); gb.press('a', 60)
    talk(gb, w, T.pages(greet), 'introduction')
    gb.tick(120); check('  then on to level 1', gb.hud()[0].startswith('1 '), gb.hud())
    gb.press('left', 160); check('  his or her name at the start', nm in gb.hud()[0] and 'A:talk' in gb.hud()[1], gb.hud())
    gb.press('a', 20); talk(gb, w, T.pages([chat[0]]), 'small talk 1')
    gb.press('a', 20); talk(gb, w, T.pages([chat[1]]), 'small talk 2')
    gb.press('a', 20); talk(gb, w, T.pages([chat[2]]), 'small talk 3')
    gb.press('b', 160); gb.press('a', 160); check('  no introduction the second time', gb.p.memory[0xFF4A] == 120 and gb.hud()[0].startswith('1 '), gb.hud())
    gb = start(range(11), w, 0x7FF); gb.press('a', 160)
    for _ in range(12):
        if nm in gb.hud()[0]: break
        gb.press('left', 100)
    gb.press('a', 20); talk(gb, w, T.pages([done]), 'praise')
    gb.press('a', 20); gb.press('b', 80); check('  B leaves the talk', gb.p.memory[0xFF4A] == 120 and nm in gb.hud()[0], gb.hud())
# ---- the house
m = lambda: gb.p.memory
def at(k): return m()[0xFE01 + 4 * k], m()[0xFE00 + 4 * k]
gb = start({0}); gb.press('a', 90); rnd = random.Random(5); held = set(); diag = ddiag = jump = 0; pets = set(); seen = set()
flip = lambda k: at(k)
hero = lambda: (min(at(0)[0], at(1)[0]), at(0)[1]); dog = lambda: (min(at(4)[0], at(5)[0]), at(4)[1])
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
check('Fermutt can be reached', near(), gb.hud())
said = []
for _ in range(13):
    near(); gb.press('a', 20); said.append(' / '.join(r.strip() for r in gb.hud())); gb.tick(190)
check('he has 13 things to say', len(set(said)) == 13, said)
print('\n'.join(said)); print('ALL OK' if ok else 'SOME FAILED')
