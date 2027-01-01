"""The title screen: Lean code (all levels with their proofs, src/reference/sandbox/title_code.py) runs up the screen at one speed; clouds drift past, then a bank of them brings
the board with the N and the title down. The pictures: src/art/title.py. Writes src/gb/generated/titledata.c (bank 19): the tiles, the maps, and for the
frames up to the finished title how far down the bank is and where the sprites are. src/gb/title.c plays it. The code
is in src/gb/generated/titlecode.c (bank 36), with the pairs of symbols that are frequent as symbols of their own (tl_pair), over and over: less than half the size."""
import math, re
from collections import Counter
import numpy as np
from src.art.title import *
from src.gb.generate.fontart import font
from src.reference.sandbox.title_code import rows
F = font(); GL = {'⊢': 1, 'ℕ': 19, '≤': 13, '←': 2, '→': 11, '≠': 12, '∨': 15, '∧': 16, '∃': 17, '∀': 18, '¬': 20, '·': 26, '∣': ord('|')}
KW = set('theorem by induction with rw rfl nth_rewrite at intro cases use have exact apply tauto decide simp constructor left right symm specialize by_cases strong_induction contrapose trivial sorry'.split())
DROP = 46; N = 44; DEEP = 83; EDGE = 11       # the bank starts down in this frame and takes N frames; pixels: the bank, its edge
FIRST = DROP + N + 24                                      # from here on nothing but the code moves (and PRESS START blinks)
tiles = {}
def tile(a): return tiles.setdefault(np.asarray(a, np.int8).tobytes(), len(tiles))
def cells(p): return [[tile(p[y:y + 8, x:x + 8]) for x in range(0, p.shape[1], 8)] for y in range(0, p.shape[0], 8)]
def text(s, shade, back=0):
    p = np.full((8, 8 * len(s)), back, np.int8)
    for i, c in enumerate(s):
        for r in range(8):
            for q in range(8):
                if F[GL.get(c, ord(c))][r] >> (7 - q) & 1: p[r, i * 8 + q] = shade[i]
    return p
def shades(s):
    if s.startswith('--'): return [1] * len(s)
    out = [2] * len(s)
    for m in re.finditer('[A-Za-z_]+', s):
        if m[0] in KW: out[m.start():m.end()] = [3] * len(m[0])
    return out
bk = cells(bank()); assert len({c for c in bk[0][15:]}) == 1, 'the build number goes there'
edge = cells(rim()); bar = np.full((8, 160), 3, np.int8); s = 'PRESS START'; bar[:, 36:36 + 88] = text(s, [0] * 11, 3); bar = cells(bar)[0]
src = rows(); k = src.index('theorem zero_add'); src = src[k:] + src[:k]         # it begins behind Tutorial World, which comes after Euclid's theorem then
LINES = len(src)
code = [cells(text(l.ljust(20), shades(l.ljust(20))))[0] for l in src]; assert max(map(len, code)) == 20
# the code, packed: symbols are cells, or pairs of symbols; 0 ends a line, the blanks at its end are left out
sym = sorted({c for r in code for c in r}); num = {c: i + 1 for i, c in enumerate(sym)}; BLANK = tile(np.zeros((8, 8))); lines = []; pairs = []
for r in code:
    while r and r[-1] == BLANK: r = r[:-1]
    lines.append([num[c] for c in r])
while len(sym) + len(pairs) < 255:
    p, n = Counter(q for r in lines for q in zip(r, r[1:])).most_common(1)[0]
    if n < 4: break
    pairs.append(p); new = len(sym) + len(pairs)
    for r in lines:
        i = 0
        while i + 1 < len(r):
            if (r[i], r[i + 1]) == p: r[i:i + 2] = [new]
            i += 1
packed = [v for r in lines for v in r + [0]]
# ---- the sprites: 8 x 16, three shades and see-through
SP = {0: 1, 2: 2, 3: 3}; spr = {}
def parts(img):
    for x in (0, 8):
        c = img[:, x:x + 8]
        if (c < 0).all(): continue
        t = np.zeros((16, 8), np.int8)
        for q in SP: t[c == q] = SP[q]
        yield x, spr.setdefault(t.tobytes(), len(spr))
sm = lambda u: (lambda u: u * u * (3 - 2 * u))(min(max(u, 0), 1))
frames = []
for t in range(FIRST):
    a = t - DROP; h = int(round(DEEP * sm(a / N))); xs = []
    if 0 < a - N < 16: h = DEEP - int(round(4 * math.sin((a - N) / 16 * math.pi)))
    if h > 8 and a < N + 20:
        k = 3 if a < N else max(0, 3 - (a - N) // 6)
        xs = [(BALL[k], px + 3 * math.sin(t / 8 + i * 2), h - EDGE - 1 + py + 2 * math.sin(t / 6 + i)) for i, (px, py) in enumerate(((-6, 2), (38, 5), (96, 3), (146, 6)))]
    elif t < DROP + 4:
        for ox, o in ((6, 60), (104, 175)):
            z = t * 1.6 + o; y = 170 - z % 250; x = ox + int(z // 250) * 37 % 22
            xs += [(BALL[k], x + dx, y + dy) for dx, dy, k in ((0, 5, 2), (11, 0, 3), (23, 4, 3))]
    o = []
    for img, x, y in xs:
        x, y = int(round(x)), int(round(y))
        for dx, k in parts(img):
            if -8 < x + dx < 160 and -16 < y < 144: o.append((y + 16, x + dx + 8, k * 2))
    assert len(o) <= 40; frames.append([h, len(o)] + [v for q in o for v in q])
def enc(b):
    o = []
    for r in np.frombuffer(b, np.int8).reshape(-1, 8).astype(int): o += [int(''.join(str(v & 1) for v in r), 2), int(''.join(str(v >> 1) for v in r), 2)]
    return o
assert len(tiles) + 5 <= 256
def arr(name, v): return f'const uint8_t {name}[{len(v)}] = {{\n' + '\n'.join(','.join(map(str, v[i:i + 32])) + ',' for i in range(0, len(v), 32)) + '\n};\n'
flat = lambda m: [v for r in m for v in r]
with open('src/gb/generated/titledata.c', 'w') as f:
    f.write('#pragma bank 19\n/* generated by gen_title.py */\n#include <stdint.h>\n' + arr('tl_tiles', flat(map(enc, tiles))) + arr('tl_spr', flat(map(enc, spr)))
            + arr('tl_bank', flat(bk)) + arr('tl_edge', flat(edge)) + arr('tl_bar', bar) + arr('tl_sym', sym) + arr('tl_pair', flat(pairs)) + arr('tl_move', flat(frames)))
with open('src/gb/generated/titledata.h', 'w') as f:
    f.write('/* generated by gen_title.py */\n#include <stdint.h>\n' + ''.join(f'extern const uint8_t {n}[];\n' for n in ('tl_tiles', 'tl_spr', 'tl_bank', 'tl_edge', 'tl_bar', 'tl_sym', 'tl_pair', 'tl_code', 'tl_move'))
            + f'#define TL_NTILES {len(tiles)}\n#define TL_NSPR {len(spr) * 2}\n#define TL_BLACK {tile(np.full((8, 8), 3))}\n#define TL_BLANK {BLANK}\n#define TL_FIRST {FIRST}\n#define TL_NSYM {len(sym)}\n#define TL_CODE {len(packed)}\n#define TL_CODE_BANK 36\n#define TL_DEEP {DEEP}\n#define TL_EDGE {EDGE}\n')
with open('src/gb/generated/titlecode.c', 'w') as f: f.write('#pragma bank 36\n/* generated by gen_title.py: the code of the title screen */\n#include <stdint.h>\n' + arr('tl_code', packed))
# ---- the file picker (src/gb/files.c, bank 15): a smaller bank of clouds, and the bar at the bottom with what the buttons do. Tiles from 32 on, behind the hero's
FIRST_T = 32; keep, tiles = tiles, {}
fbank, fedge = cells(small_bank()), cells(rim())
KEYS = {'A:': 36, 'B:': 38, 'S': 96}
def footer(t):
    p = np.full((8, 160), 3, np.int8); x = 8
    for a, b in re.findall(r'(A:|B:|SEL:)|(.)', t):
        for g in {'A:': [36], 'B:': [38], 'SEL:': [96, 92]}.get(a) or [ord(b)]:
            for r in range(8):
                for q in range(8):
                    if F[g][r] >> (7 - q) & 1: p[r, x + q] = 0
            x += 8
    return cells(p)[0]
foot = [footer('A:play  SEL:erase'), footer('A:new game')]
assert len(tiles) + FIRST_T <= 128, len(tiles)
shift = lambda m: [v + FIRST_T for v in m]
with open('src/gb/generated/filedata.c', 'w') as f:
    f.write('#pragma bank 15\n/* generated by gen_title.py: the pictures of the file picker */\n#include <stdint.h>\n' + arr('fp_tiles', flat(map(enc, tiles))) + arr('fp_bank', shift(flat(fbank)))
            + arr('fp_edge', shift(flat(fedge))) + arr('fp_foot', shift(foot[0] + foot[1])))
with open('src/gb/generated/titledata.h', 'a') as f: f.write(f'/* the file picker */\nextern const uint8_t fp_tiles[], fp_bank[], fp_edge[], fp_foot[];\n#define FP_TILES {len(tiles)}\n#define FP_FIRST {FIRST_T}\n')
nfile, tiles = len(tiles), keep
if __name__ == '__main__': print('file picker:', nfile, 'tiles'); print('title:', len(tiles), 'tiles,', len(spr) * 2, 'sprite tiles,', len(flat(frames)), 'bytes of movement,', LINES, 'lines of code in', len(packed) + 2 * len(pairs) + len(sym), 'bytes')
