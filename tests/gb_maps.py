"""Maps: what the Game Boy shows while walking (and running) is compared pixel by pixel with the pictures in src/art/scenes.py and
src/art/island.py, apart from the hero and the middles of the discs. That checks the tile streaming and the geometry; on the
world map also every step by which the clouds draw back. usage: python3 -m tests.gb_maps [world 0-10 | island | steps ...]"""
import sys; from paths import ROOT
from tests.debug_at import *
import numpy as np
from src.art import scenes as S, island as I; import random
N = len(RP.LEVELS); ok = True
def boot(done, last_world=255, revealed=0xFFF, wait=300, met=15):
    gb = GB.__new__(GB)
    gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    m = gb.p.memory
    data = [ord(c) for c in 'NGBG'] + [ord(c) for c in 'MAP'] + [0] * 6 + done + [5] * N + [revealed & 255, revealed >> 8, last_world, 0, 0xFF, met | 0x80, 0, 0, 0] + [0] * 24
    for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.p.button('a', 3); gb.tick(wait)
    return gb
LUT = {255: 0, 153: 1, 170: 1, 85: 2, 0: 3}
def scene(i):
    s = S.SCENES[i](); pic = np.array(s.p); skip = np.zeros_like(pic, bool)
    for x, y in s.pads: skip[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = True
    return pic, skip
LAND = None
def island(stage):
    global LAND
    if LAND is None: LAND = np.array(I.land().p)
    pic = I.clouds(LAND, I.full(stage)); skip = np.zeros_like(pic, bool)
    for x, y in I.NODES.values(): skip[y * 8:y * 8 + 8, x * 8:x * 8 + 8] = True
    return pic, skip
bits = lambda st: sum(1 << (11 if k == 'sand' else k) for k in st if k not in ('home', 'shop'))
def needed(st):
    """the worlds that must be complete for this stage"""
    if 'sand' in st: return range(11)
    d = {0} if 1 in st else set()
    for w in st:
        if w not in ('home', 'shop'): d |= {k for k in range(11) if PREREQ[w] >> k & 1}
    return d
PREREQ = [sum(1 << k for k in RP.PREREQ[w]) for w in range(11)]
def compare(gb, pic, skip):
    m = gb.p.memory; sx, sy = m[0xFF43], m[0xFF42]; scr = gb.p.screen.ndarray[:120, :, 0]
    got = np.vectorize(lambda v: LUT.get(int(v), 9))(scr)
    # the scroll registers count modulo 256: find the place whose picture fits best
    best = None
    # (while walking, the picture on screen is one frame older than the registers)
    H, W = pic.shape
    for y0 in [v for b in range(sy, H, 256) for v in [b + s * k for k in range(9) for s in (1, -1)] if 0 <= v <= H - 120]:
        for x0 in [v for b in range(sx, W, 256) for v in [b + s * k for k in range(9) for s in (1, -1)] if 0 <= v <= W - 160]:
            d = (got != pic[y0:y0 + 120, x0:x0 + 160]) & ~skip[y0:y0 + 120, x0:x0 + 160]
            for k in range(8):                                   # the hero (sprites 0-3), and who stands there; running, they are up to four pixels ahead of the picture
                hy, hx = m[0xFE00 + 4 * k] - 16, m[0xFE01 + 4 * k] - 8
                d[max(hy - 6, 0):max(hy + 14, 0), max(hx - 6, 0):max(hx + 14, 0)] = False
            n = int(d.sum())
            if best is None or n < best: best = n
            if not best: return 0
    return 99999 if best is None else best
def walk(gb, name, pic, skip, keys, run):
    global ok; worst = 0; seen = 0
    for key in keys:
        if key == 'up' and (gb.hud()[0] or gb.p.memory[0xFE12] in (232, 236)): continue            # (he would walk into the building, or talk)
        gb.p.button_press(key); gb.tick(4); gb.p.button_release(key)
        if run == 2: gb.tick(3); gb.p.button_press(key); gb.tick(3); gb.p.button_release(key)       # the direction twice
        elif run: gb.p.button_press('b')
        for f in range(700):
            gb.tick(1)
            if f % 9 == 0:
                b = compare(gb, pic, skip); worst = max(worst, b); seen += 1
                if b > 40 and not getattr(walk, 'shot', None): walk.shot = 1; gb.shot('/tmp/bad_map.png'); print('  first difference at', key, f, b)
            if f > 24 and f % 9 == 0 and gb.p.memory[0xFF42] == last[0] and gb.p.memory[0xFF43] == last[1] and pos(gb) == last[2]: break
            if f % 9 == 0: last = (gb.p.memory[0xFF42], gb.p.memory[0xFF43], pos(gb))
        if run is True: gb.p.button_release('b')
        gb.tick(6)
    good = worst <= (30 if run == 2 else 2); ok = ok and good
    print(('PASS ' if good else 'FAIL ') + f'{name}: {seen} screens, worst difference {worst} pixels', flush=True)
pos = lambda gb: (gb.p.memory[0xFE00], gb.p.memory[0xFE01])
passing = lambda st: 8 in st and 5 not in st                     # Algorithm and Advanced Addition open together
def island_tests():
    for n, st in enumerate(I.STAGES):
        if n == 2 or passing(st): continue                        # (only on the way to the next one)
        gb = boot([1 if l['world'] in needed(st) else 0 for l in RP.LEVELS], 0, bits(st)); pic, skip = island(st)
        rnd = random.Random(n); up = ['up', 'right', 'right', 'up', 'left', 'left', 'left', 'up', 'right', 'right', 'right', 'up', 'left', 'left']
        walk(gb, f'island, stage {n}', pic, skip, ['left'] + up[:2 + n] + [rnd.choice(['up', 'down', 'left', 'right']) for _ in range(12)], 2 if n % 2 == 0 else True)
def step_tests():
    global ok
    for a, b, k in I.steps():
        if b == 2: b = 3                                          # Multiplication and Implication open together
        if a == 2: continue
        A, Z = I.STAGES[a], I.STAGES[b]
        gb = boot([1 if l['world'] in needed(Z) else 0 for l in RP.LEVELS], 0, bits(A), 100, 0x27); pic, skip = island(Z)
        for f in range(90):
            gb.tick(20)
            if '/' in gb.hud()[1]: break
        gb.tick(60); d = compare(gb, pic, skip); good = d == 0; ok = ok and good
        if d: gb.shot('/tmp/bad_step.png')
        print(('PASS ' if good else 'FAIL ') + f'clouds from stage {a} to {b} ({k}): {f * 20} frames, {d} pixels different', flush=True)
        if not passing(Z): walk(gb, '  walking afterwards', pic, skip, ['left', 'up', 'up', 'right', 'up', 'left', 'left', 'down'], False)
if __name__ == '__main__':
    for i in sys.argv[1:] or [*range(11), 'island', 'steps']:
        if i == 'island': island_tests(); continue
        if i == 'steps': step_tests(); continue
        i = int(i); pic, skip = scene(i)
        gb = boot([1] * N, last_world=i); gb.press('a', 160)
        n = S.COUNT[i]
        walk(gb, S.SCENES[i].__name__, pic, skip, ['left'] + ['right'] * (n + 1), 2)
        walk(gb, S.SCENES[i].__name__ + ' back', pic, skip, ['left'] * n, True)
    print('ALL OK' if ok else 'SOME FAILED')
