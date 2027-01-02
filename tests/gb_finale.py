"""The last scene: Fermat's Last Theorem is proved and the hero is back on the island: Claude thanks him and goes, the credits roll to the title, the title screen follows; the next time
Claude lives in the house, and none of it comes again. gb_finale.py film DIR: every fourth picture of it all, with the animations on."""
from paths import ROOT
import os
from tests.gb_retire import *; from tests import gb_retire as RET
from tests.gb_visit import hear, up, panel, portrait
from PIL import Image
import numpy as np; from tests.saves import Rec, Sv, FINALE, FLAGS, LAST
def begin(anim=0, done=None, revealed=0x7ff):
    d = (set(range(N)) if done is None else done) | {FLT}
    gb = GB.__new__(GB); gb.p = PyBoy(os.environ.get('ROM', ROOT + '/src/gb/nng4.gb'), window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    s = [100 if i in d else 0 for i in range(N)]
    data = [ord(c) for c in 'NGBGEMMY'] + [0] * 5 + s + [5 if x else 0 for x in s] + [revealed & 255, revealed >> 8, 3, 0, 0xFF, 0x7F, 0, 0, 0xFF, 0xFF] + [0] * 23
    for i, b in enumerate(data): m[0, 0xA110 + i] = b
    for i in range(128): m[0, 0xA500 + i] = 0
    if not anim: m[0, 0xA000], m[0, 0xA001], m[0, 0xA002], m[0, 0xA003] = 79, 80, 4, 251
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(40); gb.press('down', 20); return gb
MAP = open(ROOT + '/src/gb/nng4.map').read()
SCY, STAGE, OVER = (sym(n) for n in ('fin_scy', 'fin_stage', 'fin_over'))
GUEST = 12
def credits(gb): return bytes(gb.p.memory[0xFF00 + r] for r in (0x47,)) == b'\x1b'
if __name__ == '__main__' and sys.argv[1:2] == ['film']:
    out = sys.argv[2]; os.makedirs(out, exist_ok=True); gb = begin(1); gb.p.button('a', delay=4); k = 0; last = 0; state_ = 'scene'; n = 0
    while n < 30000:
        gb.tick(4); n += 4; k += 1; gb.p.screen.image.convert('L').save(f'{out}/{k:05d}.png')
        if up(gb) and n - last > 420: gb.p.button('a', delay=4); last = n
        if credits(gb) and state_ == 'scene': state_ = k; print('credits from', k)
    print(k)
elif __name__ == '__main__':
    NOW = sym('song_now'); song = lambda gb: gb.p.memory[NOW]
    def met(gb): return Sv(gb).flags
    # Power World under clouds: only eight tiles are free if offscreen columns are counted.
    gb = begin(revealed=0x1f); gb.press('a', 400)
    check('Claude at Power World before the clouds lift', up(gb) and portrait(gb, 14), panel(gb))
    gb = begin(); gb.press('a', 200); hear(gb, 14, 1, 'Claude, back on the island'); check('  with his music', song(gb) == 20, song(gb))
    for _ in range(200):
        gb.tick(10)
        if credits(gb): break
    check('then the credits, with their own music', credits(gb) and song(gb) == 21, song(gb))
    check('  and it is saved at once', Rec(gb, 1).flags & FINALE, '')
    # the text as it goes out at the top, pixel by pixel
    from src.gb.generate import gen_finale as F
    m = gb.p.memory
    def shown(row):
        p = np.zeros((16, 160), int)
        for y in range(2):
            for x in range(20):
                c = m[0x9C00 + 32 * ((row + y) & 31) + x]; a = (0x9000 if c < 128 else 0x8000) + 16 * c; b = m[a:a + 16]
                for q in range(8):
                    for k in range(8): p[y * 8 + q, x * 8 + k] = (b[2 * q] >> (7 - k) & 1) | (b[2 * q + 1] >> (7 - k) & 1) << 1
        return p
    def wanted(l):
        p = np.zeros((16, 160), int); b = l[:1] == '*'; l = 'EMMY' if l == '@' else l[b:]; x = (160 - sum(F.G[b][c][0] for c in l)) >> 1
        for c in l:
            adv, x0, cols = F.G[b][c]
            for k, (lo, hi) in enumerate(cols):
                for y in range(16): p[y, x + x0 + k] |= (lo >> y & 1) | (hi >> y & 1) << 1
            x += adv
        return p
    def figure(n):                                                     # the pixels of the sprites n to n + 3, on the screen
        q = set()
        for k in range(n, n + 4):
            y, x, t = (m[0xFE00 + k * 4 + i] for i in range(3))
            for i in range(8):
                b = m[0x8000 + t * 16 + 2 * i] | m[0x8000 + t * 16 + 2 * i + 1]
                q |= {(x + c, y + i) for c in range(8) if b >> 7 - c & 1}
        return q, m[0xFE00 + n * 4 + 1]
    met_, holes = set(), 0
    def in_front():                                                    # the three walk in front of the others: nobody has a pixel where they have one
        global holes
        for _ in range(4):
            a = bytes(m[0xFE00:0xFE50]); gb.tick(1)
            if bytes(m[0xFE00:0xFE50]) == a: break
        for g in (GUEST, GUEST + 4):
            p, x = figure(g)
            for w in (0, 4, 8):
                q, z = figure(w)
                if p and m[0xFE00 + g * 4] < 160 and abs(x - z) < 16: met_.add((g, w)); holes += bool(p & q)
    bad = []; n = 0; first = gb.p.frame_count
    for fast in (1, 0):
        for i in range(*((0, 40) if fast else (40, len(F.TEXT)))):
            if fast: gb.p.button_press('down')
            for _ in range(900):
                if (m[SCY] - 112 - 16 * i & 255) < (4 if fast else 1): break       # line i is the first on the screen (with DOWN it goes on by three)
                gb.tick(1)
            if not (shown(m[SCY] >> 3) == wanted(F.TEXT[i])).all(): bad.append(F.TEXT[i])
            n += 1; gb.tick(1); in_front()
        gb.p.button_release('down')
    check(f'the {n} lines of the text, and who has played', not bad and n == len(F.TEXT), bad)
    check('hero, dog and Claude walk in front of the others', len(met_) > 3 and not holes, (met_, holes))
    a = m[SCY]; gb.tick(160); check('  a line of the sky in five pictures', m[SCY] - a & 255 == 32, m[SCY] - a)
    for _ in range(600):
        gb.tick(10)
        if m[OVER]: break
    gb.tick(60); check('the title stands still', m[OVER] == 1 and song(gb) == 21, '')
    check('  and is whole', [bytes(m[0x9000 + 16 * i:0x9010 + 16 * i]) for i in range(len(F.logo))] == [bytes(x) for x in F.logo], '')
    a = m[SCY]; gb.tick(400); check('  and waits', m[SCY] == a and m[OVER] == 1, ''); gb.shot('/tmp/f_title.png')
    gb.press('start', 250); check('a button: the title screen', song(gb) == 1, song(gb))
    # the next time
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(40); gb.press('down', 20); gb.press('a', 500); check('the next time the map as ever', not up(gb) and song(gb) == 0 and met(gb) & FINALE, (gb.hud(), song(gb)))
    gb = begin(); Rec(gb, 1)[FLAGS] |= FINALE; Rec(gb, 1)[LAST] = 0
    gb.press('a', 500); gb.press('left', 250); gb.press('left', 250); gb.press('up', 400); check('in the house', gb.hud()[0] == 'Your house', gb.hud())
    for _ in range(60):
        gb.p.button('left', delay=2); gb.tick(3)
        if gb.hud()[0] == 'Claude': break
    for _ in range(40):
        if gb.hud()[0] == 'Claude': break
        gb.p.button('up', delay=2); gb.tick(3)
    check('  Claude is there', gb.hud() == ['Claude', '\tA:talk B:outside'], gb.hud()); gb.shot('/tmp/f_house.png'); said = set()
    for k in range(300):                                            # (the dog comes by and wants to be petted, too: then wait)
        if len(said) == 12: break
        if gb.hud()[0] != 'Claude': gb.tick(20); continue
        gb.press('a', 120)
        if not up(gb): continue
        lines = panel(gb)
        if lines[0] == 'Claude:':
            assert portrait(gb, 14)
            said.add(''.join(lines[1:]).replace('-', ''))
        gb.press('b', 60 + k * k % 23)
    check('  and is busy with all sorts of things', len(said) == 12 and all(s.endswith('ing...') for s in said), said)
    gb = begin(1); gb.press('a', 300)
    for _ in range(60):
        if credits(gb): break
        gb.press('a', 40)
    gb.tick(60); gb.press('start', 3000); check('START leaves the text out', gb.p.memory[OVER] == 1, gb.p.memory[STAGE])
    gb = begin(); gb.press('a', 200)
    for _ in range(60):
        if credits(gb): break
        gb.press('a', 40)
    m = gb.p.memory; gb.tick(100); far = []
    for b in (None, 'a', 'down'):
        if b: gb.p.button_press(b)
        c = m[SCY]; d = 0
        for _ in range(600): gb.tick(1); d += m[SCY] - c & 255; c = m[SCY]
        if b: gb.p.button_release(b)
        far.append(d)
    check('A held: faster; DOWN: much faster', far[1] > 1.4 * far[0] and far[2] > 3.7 * far[0], far)
    # the music of the level itself
    gb = boot(set(range(N)) - {FLT}, 3, FLT - W.index(3), 0, 0xFFFF); gb.press('a', 500)
    for _ in range(FLT - W.index(3) + 3):
        if 'Last' in gb.hud()[0]: break
        gb.press('right', 160)
    gb.press('a', 30); a = song(gb); gb.tick(600); check("Fermat's Last Theorem has his music", song(gb) == 20, (a, song(gb), gb.hud()))
    # as it happens: the level won, out of the world
    gb = boot(set(range(N)) - {FLT}, 3, FLT - W.index(3), 0, 0xFFFF); gb.press('a', 500)
    for _ in range(FLT - W.index(3) + 3):
        if 'Last' in gb.hud()[0]: break
        gb.press('right', 160)
    win_here(gb)
    for k in range(1200):
        gb.tick(5)
        if up(gb): break
        if k % 12 == 0: gb.p.button('ab'[k // 12 & 1], delay=3)
    gb.tick(100); check('won, out of the door: there he is', up(gb) and song(gb) == 20 and panel(gb)[0].startswith('Claude'), (gb.hud(), song(gb)))
    print('ALL OK' if RET.ok else 'FAILURES')
