"""The people of the worlds and the dog: every page they say, read off the screen; nobody in the house ever
moves diagonally, and the dog's coins."""
import sys, os, random; from paths import ROOT
from tests import gb_maps as G; from src.gb.generate import gen_npcs as T
from tests.gb_maps import *
from src.gb.generate.gen import enc
from tests.gb_visit import panel, portrait, up
ok = True
def check(name, c, info=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else info, flush=True)
FLT = next(i for i, l in enumerate(RP.LEVELS) if l['title'] == "Fermat's Last Theorem")
def start(ws, last=255, met=0, flt=None):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    data = [ord(c) for c in 'NGBG'] + [ord(c) for c in 'NPC'] + [0] * 6 + [int(l['world'] in ws if flt is None or i != FLT else flt) for i, l in enumerate(RP.LEVELS)] + [5] * N + [0xFF, 0x0F, last, 0, met & 255, met >> 8 | (0x80 if last == 3 else 0), 0, 0, 0] + [0] * 24
    for i, b in enumerate(data): gb.p.memory[0, 0xA010 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 240); return gb
def at(gb, k): m = gb.p.memory; return m[0xFE01 + 4 * k], m[0xFE00 + 4 * k]
def lines_on_screen(gb):
    """the five lines of the panel, from the window's tiles"""
    return [[gb.p.memory[0x9C00 + 32 * y + x] for x in range(5, 20)] for y in range(2, 7)]
drawn = lambda codes: list(codes) + [32] * (15 - len(codes))
def pages(codes):
    out = [[[]]]
    for c in codes:
        if c == 0: break
        if c == T.FF: out.append([[]])
        elif c == T.NL: out[-1].append([])
        else: out[-1][-1].append(c)
    return [p + [[]] * (5 - len(p)) for p in out]
def talk(gb, w, codes, what, more=False):
    """reads all pages; the button is pressed only when a page is complete"""
    good = True
    for i, p in enumerate(pages(codes)):
        gb.tick(420); got = lines_on_screen(gb)
        good = good and all(g == drawn(q) for g, q in zip(got, p))
        if not good: gb.shot('/tmp/bad_talk.png')
        gb.press('a', 4)
    gb.tick(60); check(f'{w} {T.NPC[w][0]}: {what}', good and (more or gb.p.memory[0xFF4A] == 120), gb.hud())
def by_chance(gb, who, extra=()):
    """one of the sayings of Herr K. (0) or Gregor (1), then what comes after it: which one, and the last page is still there. None: something else is on the screen"""
    want = [[[drawn(q) for q in p] for p in pages(s) + (pages(extra) if extra else [])] for s in T.SAY[who]]; seen = []
    while True:
        gb.tick(500); seen.append(lines_on_screen(gb)); k = [i for i, w in enumerate(want) if w[:len(seen)] == seen]
        if not k: gb.shot('/tmp/bad_talk.png'); return None
        if len(k) == 1 and len(want[k[0]]) == len(seen): return k[0]
        gb.press('a', 4)
closed = lambda gb: gb.p.memory[0xFF4A] == 120
for w, (nm, _, chat, greet, _) in enumerate(T.NPC[:11]):
    gb = start(needed({w}), w); gb.press('a', 100)
    gb.tick(500); title = gb.text()[0]; check(f'{w} {nm}: the first time the explanation comes unasked, without a talk', gb.has('A:back') or gb.has('A:more'), title); gb.press('b', 200)
    gb.tick(60); check('  the hero waits before him or her', closed(gb) and 'A:talk' in gb.hud()[1] and at(gb, 0)[0] == at(gb, 4)[0] and at(gb, 0)[1] - at(gb, 4)[1] in (16, 17), (gb.hud(), at(gb, 0), at(gb, 4)))
    gb.press('select', 60); check('  the same as with SELECT', gb.text()[0] == title and (gb.has('A:back') or gb.has('A:more')), gb.text()[0]); gb.press('b', 120)
    for k in range(3): gb.press('a', 20); talk(gb, w, T.talk(w, k), f'hint {k + 1}')
    gb.press('a', 20); gb.press('b', 80); check('  B leaves the talk', closed(gb), gb.hud())
    gb.press('right', 160); check('  the first level', gb.hud()[0].startswith('1 '), gb.hud())
    gb.press('select', 60); seen = [gb.text()[0]]
    for _ in range(12):
        if gb.text()[0] != title: break
        gb.press('a', 60); gb.press('a', 60); seen.append(gb.text()[0])
    check('  SELECT on a level: the world, then the level', seen[0] == title and gb.text()[0] != title and (gb.has('A:more') or gb.has('back')), seen); gb.press('b', 160); check('  and back', gb.hud()[0].startswith('1 ') and closed(gb), gb.hud())
    gb.press('right', 160); check('  the second is not open: a few steps and back', gb.hud()[0].startswith('1 '), gb.hud())
    gb.press('left', 160); gb.press('down', 200); check('  out of the door to the map', '\t0/' in gb.hud()[1], gb.hud())
    gb.press('up', 200); check('  and in again, walking, without another word', closed(gb) and 'A:talk' in gb.hud()[1], gb.hud())
    gb.press('b', 160); check('  B leaves the world', '\t0/' in gb.hud()[1], gb.hud())
    gb = start(set(range(11)), w, 1, flt=1); gb.press('a', 400)
    for _ in range(12):
        if 'A:talk' in gb.hud()[1]: break
        gb.press('left', 160)
    gb.press('a', 4); talk(gb, w, T.talk(w, 4), 'an anecdote when the world is complete'); gb.tick(30)
    for k in range(4): gb.press('a', 20); talk(gb, w, T.talk(w, k % 3), f'  once: then hint {k % 3 + 1} again'); gb.tick(30)
# ---- the road block
gb = start(()); gb.tick(500); gb.press('right', 200); check('the crossing: a stop without a name', gb.hud()[0] == '', gb.hud())
gb.press('up', 60); gb.tick(200); check('  one walks up to the guard, who waits to be spoken to', closed(gb) and gb.hud() == ['Sir Bors', '\tA:talk'], gb.hud()); gb.shot('/tmp/sb0.png')
for _ in range(2): gb.press('a', 20); talk(gb, 11, T.talk(11, 0), 'the road is closed'); check('  still before him', gb.hud()[0] == 'Sir Bors', gb.hud())
gb.press('down', 60); check('  back on the crossing', gb.hud()[0] == '', gb.hud())
gb.press('right', 200); check('  the Tutorial', 'Tutorial' in gb.hud()[0], gb.hud())
# ---- the man before the sandbox
def wallet(gb): return int(gb.hud()[1].split('\t')[0].split()[1])
PRICE = int(T.PRICE)
from tests.saves import Rec, DOG, SB
spent = lambda gb: Rec(gb).spent      # (in front of him the bottom line has no coins)
def at_crossing(ws, coins=5, revealed=0x7FF, spent=0):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    data = [ord(c) for c in 'NGBG'] + [ord(c) for c in 'NPC'] + [0] * 6 + [1 if l['world'] in ws and l['title'] != "Fermat's Last Theorem" else 0 for l in RP.LEVELS] + [coins] * N + [revealed & 255, revealed >> 8, 255, 0, 0, 0, spent & 255, spent >> 8, 0] + [0] * 24
    for i, b in enumerate(data): gb.p.memory[0, 0xA010 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 300); gb.press('right', 160); gb.press('up', 200); return gb
gb = at_crossing({0}, revealed=0xFFF); gb.tick(400); gb.press('a', 200)
check('after the Tutorial: at the upper crossing', gb.hud()[0] == '', gb.hud()); gb.shot('/tmp/sb1.png')
hx, gx = at(gb, 1)[0] + 8, at(gb, 4)[0]; check('  a man stands on the road stub, clear of the hero', gx and gx >= hx and at(gb, 4)[1] == at(gb, 0)[1], (hx, gx))
gb.press('right', 60); gb.tick(60); check('  he waits to be spoken to', closed(gb) and gb.hud() == ['Herr K.', '\tA:talk'], gb.hud()); gb.shot('/tmp/sb2.png'); 
ks = []
for _ in range(14): gb.press('a', 20); ks.append(by_chance(gb, 0)); gb.press('a', 60); gb.tick(random.Random(len(ks)).randrange(1, 40))
check('  never the same twice in a row, and every second one useful', None not in ks and all(a != b for a, b in zip(ks, ks[1:])) and [k >= T.NSAY[0] for k in ks] == [bool(i & 1) for i in range(len(ks))] and len(set(ks)) >= 8 and T.NSAY[0] >= 30, ks)
gb.press('left', 60); check('  the hero is back on the crossing', at(gb, 1)[0] + 8 == hx, at(gb, 1))
gb.press('up', 300); check('  the road north is free', 'Addition' in gb.hud()[0], gb.hud()); gb.press('down', 300); check('  he is still there', at(gb, 4)[0] == gx)
gb = at_crossing(set(range(11)), coins=1); w0 = wallet(gb); assert w0 < PRICE
gb.press('right', 60); gb.press('a', 20); check('Herr K.: the offer', by_chance(gb, 0, T.talk(12, 1)) is not None)
gb.shot('/tmp/sb8.png'); gb.press('a', 60); check('  not enough coins: A does nothing', not closed(gb), gb.hud()); gb.press('b', 100); check('  nothing is paid', closed(gb) and spent(gb) == 0 and at(gb, 4)[0], gb.hud())
for k in (13, 20):
    gb = at_crossing(set(range(11)), coins=k); w0 = wallet(gb)
    gb.press('right', 60); h0 = at(gb, 0), at(gb, 1); gb.press('a', 20)
    by_chance(gb, 0, T.talk(12, 1)); gb.shot('/tmp/sb3.png'); gb.press('b', 100); check('  B: no', spent(gb) == 0 and closed(gb) and at(gb, 4)[0], gb.hud())
    gb.press('a', 20)
    by_chance(gb, 0, T.talk(12, 1)); gb.press('a', 4)
    gb.tick(100); check('  paid', wallet(gb) == w0 - PRICE, gb.hud())
    talk(gb, 12, T.talk(12, 3), 'his thanks', True); gb.shot('/tmp/sb4.png'); xs = []
    diag = 0; q = at(gb, 4); h = at(gb, 0)
    for f in range(900):
        gb.tick(1); q2, h2 = at(gb, 4), at(gb, 0)
        if xs and xs[-1] > xs[0] + 14 and not os.path.exists('/tmp/sb5.png'): gb.shot('/tmp/sb5.png')
        if f % 24 == 0 and k == 13: gb.shot(f'/tmp/w{f:03d}.png')
        cam = gb.p.memory[0xFF43]; q2 = (q2[0] and q2[0] + cam, q2[1]); diag += bool(q2[0]) and q2[0] != q[0] + (0 if xs else cam) and q2[1] != q[1]; xs += [q2[0]] * bool(q2[0]); q = q2
        if not q2[0] and len(xs) > 40: break
    check('  he walks into the sandbox, never diagonally, and is gone', len(xs) > 40 and xs[-1] > xs[0] + 20 and not q2[0] and not diag, (xs[:3], xs[-3:], diag))
    gb.tick(700); gb.shot('/tmp/sb6.png'); gb.press('a', 300); gb.shot('/tmp/sb7.png'); m = gb.p.memory
    check('  the sandbox is uncovered and saved', Rec(gb).sandbox and Rec(gb).flags & SB, gb.hud())
    check('  the hero stayed where he was', (at(gb, 0), at(gb, 1)) == h0, (h0, at(gb, 0)))
    if k == 20: gb.press('up', 60); check('  no way up from there', at(gb, 0) == h0[0], at(gb, 0)); gb.press('left', 60); check('  back to the crossing', at(gb, 1)[0] + 8 == hx and gb.hud()[0] == '', (hx, at(gb, 1)))
    gb.press('right', 200); check('  and the way is free', gb.hud()[0] == 'Sandbox', gb.hud())
gb = at_crossing(set(range(11)), revealed=0xFFF); gb.press('right', 200); check('open in an earlier build: it stays open, free of charge', gb.hud()[0] == 'Sandbox' and wallet(gb) == 5 * N, gb.hud())
# ---- Power World: a hint once only Fermat's Last Theorem is left, and only when asked
gb = start(set(range(4)), 3, 0xFFF, flt=0); gb.press('a', 300); check('Fermat is left: nobody speaks unasked', closed(gb), gb.hud())
for _ in range(12):
    if 'A:talk' in gb.hud()[1]: break
    gb.press('left', 160)
gb.press('a', 4); talk(gb, 3, T.talk(3, 3), 'a hint about somebody who can help')
gb = start({0, 1, 2, 3}, 3, 1, flt=1); gb.press('a', 300)
for _ in range(12):
    if 'A:talk' in gb.hud()[1]: break
    gb.press('left', 160)
gb.press('a', 4); talk(gb, 3, T.talk(3, 4), 'afterwards the anecdote')
# ---- the house
gb = start({0}); gb.press('a', 90); check('no dog before Addition World is complete', at(gb, 4)[1] in (0, 160) or at(gb, 4)[0] == 0, at(gb, 4))
for b in ('up', 'right', 'up', 'right'): gb.press(b, 40)
check('  and nothing to pet', 'pet' not in gb.hud()[1], gb.hud())
gb = start({0, 1}); gb.press('a', 90); rnd = random.Random(5); held = set(); diag = ddiag = jump = 0; pets = set(); seen = set()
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
gb = start({0, 1}); gb.press('a', 90)
def near():
    for _ in range(200):
        if 'A:pet' in gb.hud()[1]: return True
        (x, y), (p, q) = dog(), hero()
        b = ('right' if x > p else 'left') if abs(x - p) > 5 else ('down' if y > q else 'up')
        gb.p.button_press(b); gb.tick(6); gb.p.button_release(b); gb.tick(2)
check('the dog can be reached', near(), gb.hud())
def pet(n):
    out = []
    while len(out) < n:
        assert near()
        gb.press('a', 120)
        if not up(gb): continue
        lines = panel(gb)
        assert lines[0] == 'Little Fermat:' and portrait(gb, 15), lines
        out.append(' '.join(lines[1:]).strip())
        gb.press('a', 60)
        assert not up(gb)
    return out
said = pet(4); gb.press('b', 200); gb.press('a', 200); said += pet(4)
check('4 + 4 times in two visits: no coins', not any('20 coins' in s for s in said) and not Rec(gb).flags & DOG, said)
r = pet(1); check('the fifth time: 20 coins, saved', '20 coins' in r[0] and Rec(gb).flags & DOG, r)
said += pet(8); check('only once; 12 different barks', not any('20 coins' in s for s in said) and len(set(said)) == 12, said)
gb.press('b', 200); check('in the wallet', chr(27) + ' %d' % (5 * N + 20) in gb.hud()[1], gb.hud())
print('\n'.join(sorted(set(said)))); print('ALL OK' if ok else 'SOME FAILED')
