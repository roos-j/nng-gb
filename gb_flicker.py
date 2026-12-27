"""No garbage inside a level: cells of the proportional text (numbers 0-119 in a row) must never be seen through the font, nor letters
through the bitmap. Every scan line of every frame is compared with what the wrong half of the tile memory would show."""
import sys; sys.path.insert(0, '/home/claude/nng2')
import numpy as np
from debug_at import *
ok = True
def tiles(m, base, cells, signed):
    """the two bit planes of a row of 20 cells: 8 x 160"""
    lo, hi = np.zeros((8, 160), bool), np.zeros((8, 160), bool)
    for x, c in enumerate(cells):
        a = (0x9000 + (c if c < 128 else c - 256) * 16) if signed else 0x8000 + c * 16
        d = m[a:a + 16]
        for y in range(8):
            for b in range(8): lo[y, x * 8 + b] = d[2 * y] >> (7 - b) & 1; hi[y, x * 8 + b] = d[2 * y + 1] >> (7 - b) & 1
    return lo, hi
FONT = {}
def watch(gb, name, key=None, frames=60, hold=3):
    """press a key and look at every frame"""
    global ok; m = gb.p.memory; bad = []; white = 0
    if key: gb.p.button_press(key)
    old = [bytes(m[0x9800 + 32 * y:0x9814 + 32 * y]) for y in range(18)]
    for f in range(frames):
        if f == hold and key: gb.p.button_release(key)
        gb.p.tick(1, True)
        img = np.asarray(gb.p.screen.ndarray)[:, :, 0] < 200
        new = [bytes(m[0x9800 + 32 * y:0x9814 + 32 * y]) for y in range(18)]
        n = 0
        for y in range(18):
            for c in {old[y], new[y]}:
                if c[0] % 20 or c[0] >= 120 or c != bytes(range(c[0], c[0] + 20)): continue
                if c not in FONT: FONT[c] = np.logical_or(*tiles(m, 0, c, True))
                F = FONT[c]; S = img[y * 8:y * 8 + 8]
                n += sum(1 for k in range(8) if F[k].sum() > 12 and (F[k] == S[k]).all())
        white += not img[8:104].any()
        if n: bad.append((f, n))
        old = new
    ok = ok and not bad
    print(('FAIL ' if bad else 'PASS ') + name + (f': frames {bad[:6]}' if bad else '') + (f'   (blank for {white} frames)' if white else ''), flush=True)
if __name__ == '__main__':
    i = 35; drive2.CUR_WORLD[0] = 4; gb = gb_with_progress(i); goto_level(gb, i)
    for _ in range(8):
        if gb.has('A:tactic'): break
        gb.tick(30)
    watch(gb, 'standing still', None, 600)
    for n in range(3): watch(gb, 'tactic list', 'a'); watch(gb, 'a line down', 'down'); watch(gb, 'choose rw', 'a'); watch(gb, 'move in the list', 'down'); watch(gb, 'documentation', 'select'); watch(gb, 'back', 'b'); watch(gb, 'back to the proof', 'b')
    watch(gb, 'help', 'select'); watch(gb, 'back', 'b'); watch(gb, 'menu', 'start'); watch(gb, 'back', 'b')
    print('ALL OK' if ok else 'SOME FAILED')
