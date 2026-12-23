"""Maps: what the Game Boy shows while walking (and running) is compared pixel by pixel with the pictures in art/scenes.py,
apart from the hero, the middles of the discs and the door. That checks the tile streaming and the geometry."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
import numpy as np
import art.scenes as S, art.buildings as B
N = len(RP.LEVELS); ok = True
def boot(done, last_world=255):
    gb = GB.__new__(GB)
    gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    m = gb.p.memory
    data = [ord(c) for c in 'NGB5'] + [ord(c) for c in 'MAP'] + [0] * 6 + done + [5] * N + [0xFF, 0x0F, last_world, 0, 0, 0, 0, 0, 0]
    for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 40); gb.tick(300)
    return gb
LUT = {255: 0, 153: 1, 170: 1, 85: 2, 0: 3}
def scene(i):
    s = S.SCENES[i](); pic = np.array(s.p); skip = np.zeros_like(pic, bool)
    for x, y in s.pads: skip[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = True
    if i == 11: x, y = S.DOOR; skip[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = True
    return pic, skip
def compare(gb, pic, skip):
    m = gb.p.memory; sx, sy = m[0xFF43], m[0xFF42]; scr = gb.p.screen.ndarray[:120, :, 0]
    got = np.vectorize(lambda v: LUT.get(int(v), 9))(scr)
    # the scroll registers count modulo 256: find the place whose picture fits best
    best = None
    # (while walking, the picture on screen is one frame older than the registers)
    H, W = pic.shape
    for y0 in [v for b in range(sy, H, 256) for v in (b, b - 1, b + 1, b - 2, b + 2) if 0 <= v <= H - 120]:
        for x0 in [v for b in range(sx, W, 256) for v in (b, b - 1, b + 1, b - 2, b + 2) if 0 <= v <= W - 160]:
            d = (got != pic[y0:y0 + 120, x0:x0 + 160]) & ~skip[y0:y0 + 120, x0:x0 + 160]
            for k in range(4):                                   # the hero (sprites 0-3)
                hy, hx = m[0xFE00 + 4 * k] - 16, m[0xFE01 + 4 * k] - 8
                d[max(hy - 2, 0):max(hy + 10, 0), max(hx - 2, 0):max(hx + 10, 0)] = False
            n = int(d.sum())
            if best is None or n < best: best = n
            if not best: return 0
    return 99999 if best is None else best
def walk(gb, name, pic, skip, keys, run):
    global ok; worst = 0; seen = 0
    for key in keys:
        gb.p.button_press(key); gb.tick(4); gb.p.button_release(key)
        if run: gb.p.button_press('b')
        for f in range(700):
            gb.tick(1)
            if f % 9 == 0:
                b = compare(gb, pic, skip); worst = max(worst, b); seen += 1
                if b > 40 and not getattr(walk, 'shot', None): walk.shot = 1; gb.shot('/tmp/bad_map.png'); print('  first difference at', key, f, b)
            if f > 24 and f % 9 == 0 and gb.p.memory[0xFF42] == last[0] and gb.p.memory[0xFF43] == last[1] and pos(gb) == last[2]: break
            if f % 9 == 0: last = (gb.p.memory[0xFF42], gb.p.memory[0xFF43], pos(gb))
        if run: gb.p.button_release('b')
        gb.tick(6)
    good = worst <= 0; ok = ok and good
    print(('PASS ' if good else 'FAIL ') + f'{name}: {seen} screens, worst difference {worst} pixels', flush=True)
pos = lambda gb: (gb.p.memory[0xFE00], gb.p.memory[0xFE01])
if __name__ == '__main__':
    which = [int(a) for a in sys.argv[1:]] or range(12)
    for i in which:
        pic, skip = scene(i)
        gb = boot([1] * N, last_world=i if i < 11 else 255)
        if i == 11:
            path = ['right', 'right', 'right', 'left', 'left', 'right', 'right', 'up', 'left', 'left', 'left', 'right', 'right', 'right', 'left', 'left', 'left', 'right']
            up = ['right', 'right', 'right', 'up', 'left', 'left', 'right', 'right', 'right', 'left', 'left']
            walk(gb, 'the island', pic, skip, ['left', 'left', 'left', 'right', 'down', 'left', 'right', 'right', 'up', 'left', 'right', 'up', 'left', 'left', 'left', 'right', 'right', 'right', 'left'] , False)
            walk(gb, 'the island, running back', pic, skip, ['left', 'left', 'left', 'right', 'right', 'right', 'left', 'left', 'down', 'down', 'right', 'down', 'left', 'left', 'left'], True)
        else:
            gb.press('a', 160)
            n = S.COUNT[i]
            walk(gb, S.SCENES[i].__name__, pic, skip, ['left'] + ['right'] * (n + 1), i % 2 == 1)
            walk(gb, S.SCENES[i].__name__ + ' back', pic, skip, ['left'] * n, True)
    print('ALL OK' if ok else 'SOME FAILED')
