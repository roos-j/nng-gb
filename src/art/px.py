"""Pixel canvas for all map art. Shades: 0 white, 1 light grey, 2 dark grey, 3 black; -1 transparent.
House style (every map, building and prop follows it): light from the top left; black outlines around things that
stand up, dark grey ones around things that lie flat; dark grey shadow to the lower right; big calm areas of one shade
with a few details, never an all-over pattern."""
import math
CH = {'.': 0, '-': 1, '+': 2, '#': 3, ' ': -1}

def sprite(art):
    rows = [r for r in art.strip('\n').split('\n')]
    w = max(len(r) for r in rows)
    return [[CH[c] for c in r.ljust(w)] for r in rows]

class Cv:
    def __init__(s, w=56, h=40, fill=-1): s.w, s.h = w, h; s.p = [[fill] * w for _ in range(h)]
    def px(s, x, y, c):
        if c is not None and 0 <= x < s.w and 0 <= y < s.h: s.p[y][x] = c
    def get(s, x, y): return s.p[y][x] if 0 <= x < s.w and 0 <= y < s.h else None
    def rect(s, x0, y0, x1, y1, fill=None, out=3):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                edge = x in (x0, x1) or y in (y0, y1)
                s.px(x, y, out if edge and out is not None else fill)
    def hl(s, x0, x1, y, c=3):
        for x in range(x0, x1 + 1): s.px(x, y, c)
    def vl(s, x, y0, y1, c=3):
        for y in range(y0, y1 + 1): s.px(x, y, c)
    def line(s, x0, y0, x1, y1, c=3):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1): s.px(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)
    def disc(s, cx, cy, r, fill, out=3, ry=None):
        """cx, cy may be half integers"""
        ry = ry or r
        ins = lambda x, y: ((x - cx) / r) ** 2 + ((y - cy) / ry) ** 2 <= 1
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - r) - 1, int(cx + r) + 2):
                if ins(x, y):
                    e = not (ins(x + 1, y) and ins(x - 1, y) and ins(x, y + 1) and ins(x, y - 1))
                    s.px(x, y, out if e and out is not None else fill)
    def poly(s, pts, fill, out=3):
        ys = [p[1] for p in pts]
        for y in range(min(ys), max(ys) + 1):
            xs = []
            for (x0, y0), (x1, y1) in zip(pts, pts[1:] + pts[:1]):
                if y0 != y1 and min(y0, y1) <= y < max(y0, y1): xs.append(x0 + (y - y0) * (x1 - x0) / (y1 - y0))
            xs.sort()
            for a, b in zip(xs[::2], xs[1::2]):
                for x in range(math.ceil(a), int(b) + 1): s.px(x, y, fill)
        if out is not None:
            for a, b in zip(pts, pts[1:] + pts[:1]): s.line(*a, *b, out)
    def blit(s, spr, x, y, flip=False):
        g = spr.p if isinstance(spr, Cv) else spr
        for j, r in enumerate(g):
            for i, c in enumerate(r[::-1] if flip else r):
                if c >= 0: s.px(x + i, y + j, c)
    def text(s, x, y, t, c=3):
        for ch in t:
            for j, r in enumerate(FONT3.get(ch, [])):
                for i, b in enumerate(r):
                    if b == '#': s.px(x + i, y + j, c)
            x += len(FONT3.get(ch, ['...'])[0]) + 1

FONT3 = {
 'A': [".#.", "#.#", "###", "#.#", "#.#"], 'B': ["##.", "#.#", "##.", "#.#", "##."], 'C': [".##", "#..", "#..", "#..", ".##"],
 'D': ["##.", "#.#", "#.#", "#.#", "##."], 'E': ["###", "#..", "##.", "#..", "###"], 'F': ["###", "#..", "##.", "#..", "#.."], 'H': ["#.#", "#.#", "###", "#.#", "#.#"],
 'I': ["#", "#", "#", "#", "#"], 'K': ["#.#", "#.#", "##.", "#.#", "#.#"], 'L': ["#..", "#..", "#..", "#..", "###"],
 'M': ["#...#", "##.##", "#.#.#", "#...#", "#...#"], 'N': ["#..#", "##.#", "#.##", "#..#", "#..#"], 'O': [".#.", "#.#", "#.#", "#.#", ".#."],
 'P': ["##.", "#.#", "##.", "#..", "#.."], 'Q': [".#.", "#.#", "#.#", ".#.", "..#"], 'R': ["##.", "#.#", "##.", "#.#", "#.#"],
 'S': [".##", "#..", ".#.", "..#", "##."], 'T': ["###", ".#.", ".#.", ".#.", ".#."], 'V': ["#.#", "#.#", "#.#", "#.#", ".#."], 'Y': ["#.#", "#.#", ".#.", ".#.", ".#."],
 '0': ["###", "#.#", "#.#", "#.#", "###"], '1': [".#", "##", ".#", ".#", ".#"], '2': ["##.", "..#", ".#.", "#..", "###"],
 '3': ["##.", "..#", ".#.", "..#", "##."], '+': ["...", ".#.", "###", ".#.", "..."], '=': ["...", "###", "...", "###", "..."],
 'a': ["...", "...", ".##", "#.#", ".##"], 'b': ["#..", "#..", "##.", "#.#", "##."],
 'n': ["...", "...", "##.", "#.#", "#.#"], '!': ["#", "#", "#", ".", "#"], '4': ["#.#", "#.#", "###", "..#", "..#"],
 '7': ["###", "..#", ".#.", ".#.", ".#."], '9': ["###", "#.#", "###", "..#", "##."],
 'x': ["...", "#.#", ".#.", "#.#", "..."], '<': ["..#", ".#.", "#..", ".#.", "..#"], 'p': ["...", "##.", "#.#", "##.", "#.."], '|': ["#", "#", "#", "#", "#"],
 '>': ["#..", ".#.", "..#", ".#.", "#.."], ' ': ["..", "..", "..", "..", ".."],
}

def tiles_of(cv):
    """the canvas as rows of 16-byte tiles"""
    out = []
    for ty in range(cv.h // 8):
        row = []
        for tx in range(cv.w // 8):
            t = []
            for y in range(8):
                r = cv.p[ty * 8 + y][tx * 8:tx * 8 + 8]
                t += [sum((c & 1) << (7 - i) for i, c in enumerate(r)), sum((c >> 1) << (7 - i) for i, c in enumerate(r))]
            row.append(tuple(t))
        out.append(row)
    return out
PAL = [(224, 248, 208), (136, 192, 112), (52, 104, 86), (8, 24, 32)]
GREY = [(255, 255, 255), (170, 170, 170), (85, 85, 85), (0, 0, 0)]
def image(cv, k=1, pal=PAL, bg=1):
    from PIL import Image
    im = Image.new('RGB', (cv.w, cv.h))
    im.putdata([pal[bg if c < 0 else c] for r in cv.p for c in r])
    return im.resize((cv.w * k, cv.h * k), 0)
