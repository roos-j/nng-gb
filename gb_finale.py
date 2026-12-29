"""The last scene: Fermat's Last Theorem is proved and the hero is back on the island: Claude thanks him and goes, the credits roll to the title, the title screen follows; the next time
Claude lives in the house, and none of it comes again. gb_finale.py film DIR: every fourth picture of it all, with the animations on."""
import os
from gb_retire import *
from gb_visit import hear, up, panel, SV, MET
from PIL import Image
def begin(anim=0, done=None):
    d = (set(range(N)) if done is None else done) | {FLT}
    gb = GB.__new__(GB); gb.p = PyBoy(os.environ.get('ROM', '/home/claude/nng2/gb/nng4.gb'), window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    s = [100 if i in d else 0 for i in range(N)]
    data = [ord(c) for c in 'NGBFEMMY'] + [0] * 5 + s + [5 if x else 0 for x in s] + [0xFF, 7, 3, 0, 0xFF, 0x7F, 0, 0, 0xFF, 0xFF] + [0] * 23 + [0] * 4 + [0, 0]
    for i, b in enumerate(data): m[0, 0xA110 + i] = b
    for i in range(130): m[0, 0xA310 + 116 + i] = 0
    if not anim: m[0, 0xA000], m[0, 0xA001], m[0, 0xA002], m[0, 0xA003] = 79, 80, 4, 251
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(40); gb.press('down', 20); return gb
MAP = open('/home/claude/nng2/gb/nng4.map').read()
SCY, STAGE, OVER = (sym(n) for n in ('fin_scy', 'fin_stage', 'fin_over'))
def credits(gb): return bytes(gb.p.memory[0xFF00 + r] for r in (0x47,)) == b'\x1b'
def rows(gb): m = gb.p.memory; return [''.join(chr(m[0x9C00 + 32 * y + x]) if 32 < m[0x9C00 + 32 * y + x] < 127 else ' ' for x in range(20)) for y in range(32)]
if __name__ == '__main__' and sys.argv[1:2] == ['film']:
    out = sys.argv[2]; os.makedirs(out, exist_ok=True); gb = begin(1); gb.p.button('a', delay=4); k = 0; last = 0; state_ = 'scene'; n = 0
    while n < 9000:
        gb.tick(4); n += 4; k += 1; gb.p.screen.image.convert('L').save(f'{out}/{k:05d}.png')
        if up(gb) and n - last > 420: gb.p.button('a', delay=4); last = n
        if credits(gb) and state_ == 'scene': state_ = k; print('credits from', k)
    print(k)
elif __name__ == '__main__':
    NOW = sym('song_now'); song = lambda gb: gb.p.memory[NOW]
    def met(gb): return gb.p.memory[MET] | gb.p.memory[MET + 1] << 8
    gb = begin(); gb.press('a', 200); hear(gb, 14, 1, 'Claude, back on the island'); check('  with his music', song(gb) == 20, song(gb))
    for _ in range(200):
        gb.tick(10)
        if credits(gb): break
    check('then the credits, with their own music', credits(gb) and song(gb) == 21, song(gb))
    check('  and it is saved at once', gb.p.memory[0, 0xA110 + 13 + 2 * N + 5] & 0x80, '')
    # the text as it comes up: row (SCY >> 3) + 13 is the last one that is whole
    got = []; seen = -1; night = set(); m = gb.p.memory
    gb.p.button_press('a')
    for _ in range(9000):
        gb.tick(1);
        y = m[SCY]; r = y >> 3
        if r != seen: seen = r; got.append(rows(gb)[(r + 13) & 31])
        if m[STAGE] >= 20: break
    gb.p.button_release('a')
    text = ''.join(chr(c & 127) if (c & 127) >= 32 else ' ' for c in bytes(gen.shaded('GAME', '', gen.TEXT_LOG['GAME'][1])))
    sq = lambda t: re.sub(r'\W+', '', t); a = sq(' '.join(got)); b = sq(text)
    check('the whole text of About, then who has played', a.startswith(b) and a[len(b):] == 'ProvedbyEMMY', (a[:200], b[:200], a[-60:]))
    for _ in range(300):
        gb.tick(10)
        if m[OVER]: break
    gb.tick(60); check('the title stands still', m[OVER] == 1 and song(gb) == 21, '')
    a = m[SCY]; gb.tick(400); check('  and waits', m[SCY] == a and m[OVER] == 1, ''); gb.shot('/tmp/f_title.png')
    gb.press('start', 250); check('a button: the title screen', song(gb) == 1, song(gb))
    # the next time
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(40); gb.press('down', 20); gb.press('a', 500); check('the next time the map as ever', not up(gb) and song(gb) == 0 and met(gb) & 0x8000, (gb.hud(), song(gb)))
    gb = begin(); gb.p.memory[0, 0xA110 + 13 + 2 * N + 5] = 0xFF; gb.p.memory[0, 0xA110 + 13 + 2 * N + 2] = 0
    gb.press('a', 500); gb.press('left', 250); gb.press('left', 250); gb.press('up', 400); check('in the house', gb.hud()[0] == 'Your house', gb.hud())
    for _ in range(60):
        gb.p.button('left', delay=2); gb.tick(3)
        if gb.hud()[0] == 'Claude': break
    for _ in range(40):
        if gb.hud()[0] == 'Claude': break
        gb.p.button('up', delay=2); gb.tick(3)
    check('  Claude is there', gb.hud() == ['Claude', '\tA:pet B:outside'], gb.hud()); gb.shot('/tmp/f_house.png'); said = set()
    for _ in range(80):                                            # (the dog comes by and wants to be petted, too: then wait)
        if len(said) == 8: break
        if gb.hud()[0] != 'Claude': gb.tick(20); continue
        gb.press('a', 8); said.add(tuple(gb.hud())); gb.tick(200)
    check('  and says something else every time', len(said) == 8 and all(len(x) <= 20 for s in said for x in s), said)
    gb = begin(1); gb.press('a', 300)
    for _ in range(60):
        if credits(gb): break
        gb.press('a', 40)
    gb.tick(60); gb.press('start', 600); check('START leaves the text out', m is not gb.p.memory and gb.p.memory[OVER] == 1, gb.p.memory[STAGE])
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
    for b in 'abab': gb.press(b, 10)
    for k in range(1200):
        gb.tick(5)
        if up(gb): break
        if k % 12 == 0: gb.p.button('ab'[k // 12 & 1], delay=3)
    gb.tick(100); check('won, out of the door: there he is', up(gb) and song(gb) == 20 and panel(gb)[0].startswith('Claude'), (gb.hud(), song(gb)))
    print('ALL OK' if __import__('gb_retire').ok else 'FAILURES')
