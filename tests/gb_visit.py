"""Who comes and stands on the island: the dog after Addition World, Claude after the Temple (once each), Gregor on the way to Advanced Multiplication:
in the way with a hint, beside the open road; the map's tiles are back after the talk; the man in the south is not disturbed."""
import sys; from paths import ROOT
from tests.gb_retire import *; from tests import gb_retire as RET
from src.gb.generate import gen_npcs as G
T = G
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
from tests.saves import Rec, Sv, DOG, FINALE, GREGOR, SB
def panel(gb):
    m = gb.p.memory; return [''.join(chr(c) if 32 <= c < 127 else '?' for c in m[0x9C00 + 32 * y + 5:0x9C00 + 32 * y + 20]).rstrip() for y in range(2, 7)]
def up(gb): return gb.p.memory[0xFF4A] == 80
def portrait(gb, who):
    """Compare all 16 window tiles with the speaker's artwork."""
    m = gb.p.memory
    cells = [m[0x9C00 + 32 * (2 + i // 4) + i % 4] for i in range(16)]
    return all(c >= 128 and list(m[0x8000 + 16*c:0x8010 + 16*c]) == list(t)
               for c, t in zip(cells, G.fig_tiles(G.P.FACES[who]())))
def hear(gb, who, kind, name, shot=None):
    """somebody speaks: every page, then the portrait is a picture of him"""
    for _ in range(60):
        if up(gb): break
        gb.tick(10)
    ok_ = up(gb); face = True; seen = []
    for k, p in enumerate(pages(G.talk(who, kind))):
        gb.tick(500); got = lines_on_screen(gb); bad = [panel(gb)] if not all(g == drawn(q) for g, q in zip(got, p)) else []; ok_ = ok_ and not bad; seen += bad
        face &= portrait(gb, who)
        if shot and not k: gb.shot(shot)
        gb.press('a', 6)
    check(f'{name}: the words', ok_, seen); check('  and the portrait', face)
def by_chance(gb, who, extra=()):
    """one of the sayings of Herr K. (0) or Gregor (1), then what comes after it: which one, and the last page is still there. None: something else is on the screen"""
    want = [[[drawn(q) for q in p] for p in pages(s) + (pages(extra) if extra else [])] for s in T.SAY[who]]; seen = []
    while True:
        gb.tick(500); seen.append(lines_on_screen(gb)); k = [i for i, w in enumerate(want) if w[:len(seen)] == seen]
        if not k: gb.shot('/tmp/bad_talk.png'); return None
        if len(k) == 1 and len(want[k[0]]) == len(seen): return k[0]
        gb.press('a', 4)
def picture(gb): m = gb.p.memory; return [bytes(m[0x8000 + 16 * c:0x8010 + 16 * c]) for y in range(0, 32) for c in [m[0x9800 + 32 * y + x] for x in range(32)]] if 0 else gb.p.screen.ndarray[:118, :, 0].copy()
def leaves(gb, name):
    """the last page is there: A, and the panel slides away at once, complete"""
    m = gb.p.memory; o = m[sym('opts')]; m[sym('opts')] = 0; gb.tick(400); box = gb.p.screen.ndarray[80:140, :120, 0].copy(); gb.p.button('a', delay=3); ys = []; whole = True
    for _ in range(60):
        y = m[0xFF4A]; gb.tick(1); ys.append(y)                # (the picture shows what was set before it)
        if 80 < y < 112: whole = whole and max((gb.p.screen.ndarray[z + 8:140, :120, 0] == box[8:140 - z]).mean() for z in (y, y + 4)) > .97
        if y >= 120: break
    still = ys.count(80); check(f'{name}: the panel slides away at once and whole', whole and still < 8 and ys[-1] >= 120, (whole, ys)); gb.tick(60); m[sym('opts')] = o
def bar(gb, name, n, calls=()):
    """n frames: whenever no panel is up, the bottom lines say what hud() has put there, and nothing of the panel (its first lines lie there, too). Panels are closed with A, held for a while"""
    m = gb.p.memory; o = m[sym('opts')]; m[sym('opts')] = 0; bad = []; ups = 0; was = 120; left = 0
    for f in range(n):
        gb.tick(1); y = m[0xFF4A]; ups += y == 80 and was != 80
        left = 40 if y == 120 and was != 120 else max(left - 1, 0)              # (a panel that comes begins there)
        if y == 120 and left:
            want = [t.split('\t')[0][:6].strip() for t in gb.hud()]; have = [''.join(chr(c) if 32 < c < 127 else ' ' for c in m[0x9C00 + 32 * r:0x9C14 + 32 * r]).strip() for r in (1, 2)]
            if (not any(gb.hud()) and any(have)) or not all(a.startswith(b) for a, b in zip(have, want) if b.isalpha()) or any(w in h for h in have for w in ('NEW WORLD', 'next', 'then')): bad.append((f, have, gb.hud()))
        if f % 60 == 59 and y == 80: gb.p.button('a', delay=25)
        was = y
    check(f'{name}: nothing of the panel in the bottom lines', ups and not bad, (ups, bad[:4])); m[sym('opts')] = o
def up_there(gb): return (gb.p.memory[0xFE02] & 0x7F, gb.p.memory[0xFE06] & 0x7F)
def win(w, ws, no=DOG | FINALE):
    """the last level of world w by cheat mode, then the medal"""
    L = max(i for i in range(N) if W[i] == w and i != FLT); f = W.index(w)
    gb = boot(upto(ws + [w]) - {L}, w, L - f, 0x7FF & ~sum(1 << x for x in ws)); Sv(gb).flags &= ~no
    gb.press('a', 500)
    for _ in range(L - f + 3):
        if gb.hud()[0].startswith(f'{L - f + 1} '): break
        gb.press('right', 160)
    win_here(gb)
    for k in range(200):
        gb.tick(5)
        if gb.hud()[1].endswith('%') or gb.hud() == ['', '']: break
        if k % 12 == 0: gb.p.button('a', delay=3)
    return gb
if __name__ == '__main__':
    import numpy as np
    gb = win(1, [0]); hear(gb, 15, 0, 'the dog after Addition World', '/tmp/v_dog.png'); gb.tick(900); check('  then the map goes on', gb.hud()[1].endswith('%') and not up(gb), gb.hud())
    gb = win(1, [0], FINALE); gb.tick(120); check('  not if he has given his coins already', not up(gb) or 'Little' not in panel(gb)[0], panel(gb))
    gb = win(10, [0, 1, 2, 4, 3, 5, 6, 7, 8, 9])
    m = gb.p.memory; opts = sym('opts'); saved = m[opts]
    m[opts] = saved & ~4  # enable animations for the departure
    hear(gb, 14, 0, 'Claude after the Temple', '/tmp/v_claude.png')
    start = m[0xFE11]  # x of sprite 4, the top left of Claude
    xs = []
    for _ in range(240):
        gb.tick()
        x = m[0xFE11]
        if x >= 168: break
        if x != start: xs.append(x)
    m[opts] = saved
    check('  glides one pixel every two frames', 0 < start < 160 and xs == [x for x in range(start + 1, 168) for _ in range(2)], xs)
    gb.tick(900); check('  then the map goes on', gb.hud()[1].endswith('%'), gb.hud())
    bar(win(2, [0, 1]), 'new worlds', 1500); g = boot(upto([0, 1]), 1, 0, 0); g.press('a', 500); g.p.button('a', delay=12); bar(g, 'a talk in a world', 900)
    gb = boot(upto(range(11)), 10, 0, 0); gb.tick(300); check('  only once', not up(gb), gb.hud())
    # Gregor in the way
    for ws, kind, why in (([0, 1, 4, 5], 4, 'neither stars nor mill'), ([0, 1, 4, 5, 6], 4, 'the mill'), ([0, 1, 2, 4, 5], 3, 'the stars')):
        gb = boot(upto(ws), 6, 0, 0); gb.tick(200); a = picture(gb); check('at the observatory', 'Inequality' in gb.hud()[0], gb.hud())
        gb.press('right', 60); check('  Gregor is in the way', gb.hud() == ['Gregor', '\tA:talk'], gb.hud()); gb.press('a', 6); check(f'Gregor: {why}', by_chance(gb, 1, G.talk(13, kind)) is not None); gb.shot(f'/tmp/v_gregor{kind}.png'); gb.press('a', 6)
        gb.tick(120); check('  still there', gb.hud() == ['Gregor', '\tA:talk'], gb.hud()); gb.press('left', 60)
        b = picture(gb); check("  the map's tiles are back", 'Inequality' in gb.hud()[0] and (a != b).mean() < .012, (a != b).mean())
    # beside the open road
    gb = boot(upto([0, 1, 2, 3, 4, 5, 6]), 6, 0, 0); Sv(gb).flags &= ~SB; gb.tick(200)
    gb.press('right', 90); check('the road is open: he stands beside it', gb.hud() == ['Gregor', '\tA:talk'], gb.hud()); gb.shot('/tmp/v_open.png'); a = picture(gb)
    ks = []
    for k in range(12): gb.tick(150 + 7 * k); gb.press('a', 6); ks.append(by_chance(gb, 1)); gb.press('a', 6)
    check('a line by chance, never the same twice in a row', None not in ks and all(a != b for a, b in zip(ks, ks[1:])) and [k >= G.NSAY[1] for k in ks] == [bool(i & 1) for i in range(len(ks))] and len(set(ks)) >= 8 and G.NSAY[1] >= 30, ks)
    gb.tick(60); gb.press('a', 6); check('  once more', by_chance(gb, 1) is not None); leaves(gb, 'Gregor beside the road')
    gb.tick(100); b = picture(gb); check("  the map's tiles are back", (a != b).mean() < .012, (a != b).mean())
    gb.press('right', 90); check('  on to the laboratory', 'Advanced Mult' in gb.hud()[0], gb.hud())
    gb.p.memory[sym('opts')] = 0; gb.p.button_press('left'); gb.tick(150); gb.p.button_release('left'); gb.tick(60); check('  with the button down he stops in front of him, too', gb.hud()[0] == 'Gregor', gb.hud())
    gb.press('up', 60); check('  an arrow does not make him talk', not up(gb) and gb.hud()[0] == 'Gregor', gb.hud()); gb.press('left', 200); check('  and on', 'Inequality' in gb.hud()[0], gb.hud())
    # Herr K. is there again in the south: his figure, when he comes into sight
    gb.p.memory[sym('opts')] = 4
    for b in ('left', 'left', 'right', 'right', 'down', 'down', 'down'): gb.press(b, 260); print(gb.hud()[0], end=' > ')
    gb.tick(100); m = gb.p.memory; got = [list(m[0x8000 + 16 * c:0x8010 + 16 * c]) for c in range(232, 236)]; want = [list(t) for t in G.fig_tiles(G.P.fig(G.P.FIG[12]))]
    check('in the south it is Herr K.', got == want, gb.hud())
    # he runs after the hero, once, on the first way up to Divisibility World
    m = None
    for skip in (4, 0):
        gb = boot(upto(range(8)), 7, 0, 0); m = gb.p.memory; m[sym('opts')] = skip; gb.tick(200); check('at the laboratory', 'Advanced Mult' in gb.hud()[0], gb.hud())
        gb.press('right', 6); hear(gb, 13, 6, 'Gregor runs after the hero', f'/tmp/v_runs{skip}.png'); gb.tick(500)
        check('  then on to Divisibility World', 'Divisibility' in gb.hud()[0] and not up(gb), gb.hud()); check('  it is saved', Rec(gb, 1).flags & GREGOR, '')
        gb.press('right', 400); check('  back without him', 'Advanced Mult' in gb.hud()[0] and not up(gb), gb.hud()); gb.shot(f'/tmp/v_back{skip}.png')
        gb.press('right', 400); check('  and only once', 'Divisibility' in gb.hud()[0] and not up(gb), gb.hud())
        gb.press('right', 400); gb.press('left', 300); check('  he is at his place', gb.hud()[0] == 'Gregor', gb.hud())
    # when a place is uncovered nobody disappears: Gregor, while Divisibility World appears in the north
    gb = win(7, [0, 1, 2, 3, 4, 5, 6]); m = gb.p.memory; lost = near = 0
    for _ in range(1500):
        gb.tick(1); cy = m[0xFF42]; y = 137 - cy                                # (the island is taller than 256 lines: up there SCY is where the camera is)
        if m[0xFF40] & 2 and m[0xFF47] == 0xE4 and m[0xFF4A] == 120 and cy < 130 and 0 <= y < 100: near += 1; lost += not (0 < m[0xFE10] < 160)
    check('nobody disappears while a place is uncovered', near > 30 and lost < 8, (near, lost))
    # a new game: clouds everywhere, they draw back from the house, and he comes out
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); gb.tick(90); m = gb.p.memory
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 200); gb.press('a', 60); gb.press('start', 70); shade = lambda x0, x1: (gb.p.screen.ndarray[:112, x0:x1, 0] < 200).mean(); hidden = lambda: not any(0 < m[0xFE00 + 4 * i] < 160 for i in range(40))
    check('a new game: nothing but clouds', shade(0, 160) < .35 and hidden(), (shade(0, 160), hidden())); seen = []
    for _ in range(300): gb.tick(1); seen.append((shade(0, 60) > .45, shade(110, 160) > .45, not hidden()))
    first = [next((i for i, s in enumerate(seen) if s[k]), 999) for k in range(3)]
    check('  they draw back from the house, and then he comes out', first[0] < first[1] < first[2] < 300, first); gb.tick(200)
    check('  and the game begins', gb.hud()[0] == 'Home of A', gb.hud()); a = picture(gb); gb.press('right', 200); gb.press('left', 300); b = picture(gb); check('  every tile is where it belongs', (a != b).mean() < .012, (a != b).mean())
    print('ALL OK' if ok and RET.ok else 'FAILED')
