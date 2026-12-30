"""Who comes and stands on the island: the dog after Addition World, Claude after the Temple (once each), Gregor on the way to Advanced Multiplication:
in the way with a hint, beside the open road; the map's tiles are back after the talk; the man in the south is not disturbed."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from gb_retire import *
import gen_npcs as G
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
SV = sym('sv'); MET = SV + 13 + 2 * N + 4
def panel(gb):
    m = gb.p.memory; return [''.join(chr(c) if 32 <= c < 127 else '?' for c in m[0x9C00 + 32 * y + 5:0x9C00 + 32 * y + 20]).rstrip() for y in range(2, 7)]
def up(gb): return gb.p.memory[0xFF4A] == 80
def hear(gb, who, kind, name, shot=None):
    """somebody speaks: every page, then the portrait is a picture of him"""
    for _ in range(60):
        if up(gb): break
        gb.tick(10)
    ok_ = up(gb); face = None; seen = []
    for k, p in enumerate(pages(G.talk(who, kind))):
        gb.tick(500); got = lines_on_screen(gb); bad = [panel(gb)] if not all(g == drawn(q) for g, q in zip(got, p)) else []; ok_ = ok_ and not bad; seen += bad
        m = gb.p.memory; cells = [m[0x9C00 + 32 * (2 + (i >> 2)) + (i & 3)] for i in range(16)]
        face = [m[0x8000 + 16 * c:0x8010 + 16 * c] for c in cells]
        if shot and not k: gb.shot(shot)
        gb.press('a', 6)
    want = [t for r in __import__('art.px', fromlist=['x']).tiles_of(G.P.FACES[who]()) for t in r]
    check(f'{name}: the words', ok_, seen); check(f'  and the portrait', [list(f) for f in face] == [list(t) for t in want])
def by_chance(gb, who, extra=()):
    """one of the sayings of Herr K. (0) or Gregor (1), then what comes after it: which one, and the last page is still there. None: something else is on the screen"""
    want = [[[drawn(q) for q in p] for p in pages(s) + (pages(extra) if extra else [])] for s in T.SAY[who]]; seen = []
    while True:
        gb.tick(500); seen.append(lines_on_screen(gb)); k = [i for i, w in enumerate(want) if w[:len(seen)] == seen]
        if not k: gb.shot('/tmp/bad_talk.png'); return None
        if len(k) == 1 and len(want[k[0]]) == len(seen): return k[0]
        gb.press('a', 4)
def picture(gb): m = gb.p.memory; return [bytes(m[0x8000 + 16 * c:0x8010 + 16 * c]) for y in range(0, 32) for c in [m[0x9800 + 32 * y + x] for x in range(32)]] if 0 else gb.p.screen.ndarray[:118, :, 0].copy()
def win(w, ws, met=0x6F):
    """the last level of world w by A B A B, then the medal"""
    L = max(i for i in range(N) if W[i] == w and i != FLT); f = W.index(w)
    gb = boot(upto(ws + [w]) - {L}, w, L - f, 0x7FF & ~sum(1 << x for x in ws)); gb.p.memory[MET + 1] &= met
    gb.press('a', 500)
    for _ in range(L - f + 3):
        if gb.hud()[0].startswith(f'{L - f + 1} '): break
        gb.press('right', 160)
    for b in 'abab': gb.press(b, 10)
    for k in range(200):
        gb.tick(5)
        if gb.hud()[1].endswith('%') or gb.hud() == ['', '']: break
        if k % 12 == 0: gb.p.button('a', delay=3)
    return gb
if __name__ == '__main__':
    import numpy as np
    gb = win(1, [0]); hear(gb, 15, 0, 'the dog after Addition World', '/tmp/v_dog.png'); gb.tick(900); check('  then the map goes on', gb.hud()[1].endswith('%') and not up(gb), gb.hud())
    gb = win(1, [0], 0x7F); gb.tick(120); check('  not if he has given his coins already', not up(gb) or 'Little' not in panel(gb)[0], panel(gb))
    gb = win(10, [0, 1, 2, 4, 3, 5, 6, 7, 8, 9]); hear(gb, 14, 0, 'Claude after the Temple', '/tmp/v_claude.png'); gb.tick(900); check('  then the map goes on', gb.hud()[1].endswith('%'), gb.hud())
    gb = boot(upto(range(11)), 10, 0, 0); gb.tick(300); check('  only once', not up(gb), gb.hud())
    # Gregor in the way
    for ws, kind, why in (([0, 1, 4, 5], 4, 'neither stars nor mill'), ([0, 1, 4, 5, 6], 4, 'the mill'), ([0, 1, 2, 4, 5], 3, 'the stars')):
        gb = boot(upto(ws), 6, 0, 0); gb.tick(200); a = picture(gb); check('at the observatory', 'Inequality' in gb.hud()[0], gb.hud())
        gb.press('right', 60); check('  Gregor is in the way', gb.hud() == ['Gregor', '\tA:talk'], gb.hud()); gb.press('a', 6); check(f'Gregor: {why}', by_chance(gb, 1, G.talk(13, kind)) is not None); gb.shot(f'/tmp/v_gregor{kind}.png'); gb.press('a', 6)
        gb.tick(120); check('  still there', gb.hud() == ['Gregor', '\tA:talk'], gb.hud()); gb.press('left', 60)
        b = picture(gb); check("  the map's tiles are back", 'Inequality' in gb.hud()[0] and (a != b).mean() < .012, (a != b).mean())
    # beside the open road
    gb = boot(upto([0, 1, 2, 3, 4, 5, 6]), 6, 0, 0); gb.p.memory[MET + 1] &= 0xDF; gb.tick(200)
    gb.press('right', 90); check('the road is open: he stands beside it', gb.hud() == ['Gregor', '\tA:talk'], gb.hud()); gb.shot('/tmp/v_open.png'); a = picture(gb)
    ks = []
    for k in range(12): gb.tick(150 + 7 * k); gb.press('a', 6); ks.append(by_chance(gb, 1)); gb.press('a', 6)
    check('a line by chance, never the same twice in a row', None not in ks and all(a != b for a, b in zip(ks, ks[1:])) and len(set(ks)) >= 7 and len(G.SAY[1]) >= 30, ks)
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
        check('  then on to Divisibility World', 'Divisibility' in gb.hud()[0] and not up(gb), gb.hud()); check('  it is saved', m[0, 0xA110 + 13 + 2 * N + 10 + 23 + 5] & 0x80, '')
        gb.press('right', 400); check('  back without him', 'Advanced Mult' in gb.hud()[0] and not up(gb), gb.hud()); gb.shot(f'/tmp/v_back{skip}.png')
        gb.press('right', 400); check('  and only once', 'Divisibility' in gb.hud()[0] and not up(gb), gb.hud())
        gb.press('right', 400); gb.press('left', 300); check('  he is at his place', gb.hud()[0] == 'Gregor', gb.hud())
    print('ALL OK' if ok and __import__('gb_retire').ok else 'FAILED')
