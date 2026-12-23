"""Overworld art: base map tiles, eleven 56x40 landmarks, the hero.
Writes gb/world_px.c (pixel data, bank 8) and gb/world_gfx.c/.h (tables, bank 3).
Colour indices: 0 white, 1 light, 2 dark, 3 black; -1 = transparent (shows grass)."""
OUT = '/home/claude/nng2/gb/'
LW, LH = 7, 5          # landmark size in tiles

GRASS = ["........", "........", "...-....", "........", "........", "......-.", "........", "........"]
GRASS2 = ["........", ".-......", ".-.-....", "........", "....-...", "...-.-..", "........", "........"]
CH = {'.': 0, '-': 1, '+': 2, '#': 3}

def enc_rows(rows):
    out = []
    for r in rows:
        lo = hi = 0
        for x, ch in enumerate(r):
            v = CH[ch] if isinstance(ch, str) else ch
            if v & 1: lo |= 0x80 >> x
            if v & 2: hi |= 0x80 >> x
        out += [lo, hi]
    return tuple(out)

# ---------------------------------------------------------------- canvas helpers
class Cv:
    def __init__(s, w=56, h=40): s.w, s.h = w, h; s.p = [[-1] * w for _ in range(h)]
    def px(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h: s.p[y][x] = c
    def rect(s, x0, y0, x1, y1, fill=None, out=3):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                edge = x in (x0, x1) or y in (y0, y1)
                if edge and out is not None: s.px(x, y, out)
                elif fill is not None: s.px(x, y, fill)
    def hline(s, x0, x1, y, c=3):
        for x in range(min(x0, x1), max(x0, x1) + 1): s.px(x, y, c)
    def vline(s, x, y0, y1, c=3):
        for y in range(min(y0, y1), max(y0, y1) + 1): s.px(x, y, c)
    def line(s, x0, y0, x1, y1, c=3):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1): s.px(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)
    def tri(s, x0, x1, ytop, ybot, fill, out=3):
        """roof: apex at middle top, base from x0..x1 at ybot"""
        h = ybot - ytop
        for y in range(ytop, ybot + 1):
            t = (y - ytop) / max(h, 1)
            mid = (x0 + x1) / 2
            a = round(mid - (mid - x0) * t); b = round(mid + (x1 - mid) * t)
            for x in range(a, b + 1): s.px(x, y, fill)
            s.px(a, y, out); s.px(b, y, out)
        s.hline(x0, x1, ybot, out)
    def circle(s, cx, cy, r, fill=None, out=3):
        for y in range(cy - r, cy + r + 1):
            for x in range(cx - r, cx + r + 1):
                d = (x - cx) ** 2 + (y - cy) ** 2
                if d <= r * r:
                    s.px(x, y, out if d > (r - 1) ** 2 else (fill if fill is not None else s.p[y][x] if 0 <= y < s.h and 0 <= x < s.w else -1))
    def text(s, x, y, txt, c=3):
        for ch in txt:
            g = FONT3.get(ch)
            if g:
                for yy, row in enumerate(g):
                    for xx, b in enumerate(row):
                        if b == '#': s.px(x + xx, y + yy, c)
            x += 4
    def windows(s, x0, y0, n, dx, w=3, h=4, frame=3, glass=2):
        for i in range(n):
            x = x0 + i * dx
            s.rect(x, y0, x + w - 1, y0 + h - 1, glass, frame)
            s.px(x + 1, y0 + 1, 0)

FONT3 = {
 'S': ["###", "#..", "###", "..#", "###"], 'C': ["###", "#..", "#..", "#..", "###"], 'H': ["#.#", "#.#", "###", "#.#", "#.#"],
 'O': ["###", "#.#", "#.#", "#.#", "###"], 'L': ["#..", "#..", "#..", "#..", "###"], 'A': [".#.", "#.#", "###", "#.#", "#.#"],
 'B': ["##.", "#.#", "##.", "#.#", "##."], '1': [".#.", "##.", ".#.", ".#.", "###"], '2': ["##.", "..#", ".#.", "#..", "###"],
 '+': ["...", ".#.", "###", ".#.", "..."], '=': ["...", "###", "...", "###", "..."], '0': ["###", "#.#", "#.#", "#.#", "###"],
 'x': ["...", "#.#", ".#.", "#.#", "..."], '3': ["###", "..#", ".##", "..#", "###"], '6': ["###", "#..", "###", "#.#", "###"],
 '^': [".#.", "#.#", "...", "...", "..."], 'n': ["...", "##.", "#.#", "#.#", "#.#"], '>': ["#..", ".#.", "..#", ".#.", "#.."],
 '<': ["..#", ".#.", "#..", ".#.", "..#"], '_': ["...", "...", "...", "...", "###"],
 '4': ["#.#", "#.#", "###", "..#", "..#"], '5': ["###", "#..", "###", "..#", "###"], '9': ["###", "#.#", "###", "..#", "###"],
 'P': ["##.", "#.#", "##.", "#..", "#.."], 'V': ["#.#", "#.#", "#.#", "#.#", ".#."],
 'I': ["###", ".#.", ".#.", ".#.", "###"], '|': [".#.", ".#.", ".#.", ".#.", ".#."], '!': [".#.", ".#.", ".#.", "...", ".#."],
 'N': ["#.#", "###", "###", "###", "#.#"], '7': ["###", "..#", ".#.", ".#.", ".#."], 'M': ["#.#", "###", "###", "#.#", "#.#"], 'R': ["##.", "#.#", "##.", "#.#", "#.#"], 'Q': ["###", "#.#", "#.#", "###", "..#"],
}

def bricks(cv, x0, y0, x1, y1, c=2):
    for y in range(y0, y1 + 1):
        if (y - y0) % 3 == 2: cv.hline(x0, x1, y, c)
        else:
            off = 0 if ((y - y0) // 3) % 2 == 0 else 3
            for x in range(x0 + off, x1 + 1, 6): cv.px(x, y, c)

def flag(cv, x, y, h=7, sym=None):
    cv.vline(x, y, y + h, 3)
    cv.rect(x + 1, y, x + 6, y + 4, 1, 3)
    if sym == 'x': cv.line(x + 2, y + 1, x + 5, y + 3); cv.line(x + 5, y + 1, x + 2, y + 3)
    if sym == '+': cv.hline(x + 2, x + 5, y + 2); cv.vline(x + 3, y + 1, y + 3); cv.vline(x + 4, y + 1, y + 3)

def tower(cv, x0, x1, ytop, ybot, wall=1, roof=2):
    cv.rect(x0, ytop + 4, x1, ybot, wall, 3)
    for x in range(x0, x1 + 1, 2): cv.vline(x, ytop + 2, ytop + 4, 3)
    cv.hline(x0, x1, ytop + 2, 3)

# ---------------------------------------------------------------- landmarks
def lm_school():   # Villa Maria
    c = Cv()
    # schoolyard fence
    for x in range(0, 56, 3): c.vline(x, 34, 38, 3)
    c.hline(0, 55, 35, 3); c.hline(0, 55, 37, 3)
    # main building
    c.rect(4, 16, 51, 36, 0, 3)
    bricks(c, 5, 17, 50, 35, 1)
    c.tri(2, 53, 9, 16, 2)
    for y in range(11, 16, 2): c.hline(14, 41, y, 3) if y > 12 else None
    # bell tower
    c.rect(23, 2, 32, 12, 1, 3)
    c.tri(21, 34, -4, 2, 2)
    c.rect(25, 4, 30, 9, 0, 3)                    # belfry opening
    c.circle(27, 7, 2, 2)                         # bell (rounded)
    c.px(28, 7, 2); c.px(27, 9, 3)
    flag(c, 33, 0, 6)
    # clock
    c.circle(27, 14, 2, 0); c.px(27, 13, 3); c.px(28, 14, 3)
    # sign
    c.rect(4, 18, 51, 24, 0, 3)
    c.text(6, 19, 'VILLA MARIA')
    # windows
    for x in (7, 12, 39, 44): c.rect(x, 26, x + 4, 32, 2, 3); c.vline(x + 2, 26, 32, 3); c.px(x + 1, 27, 0)
    # doors and steps
    c.rect(23, 26, 32, 35, 2, 3); c.vline(27, 26, 35, 3); c.vline(28, 26, 35, 3)
    c.px(26, 31, 0); c.px(29, 31, 0)
    c.rect(21, 36, 34, 37, 1, 3)
    return c

def lm_home():
    c = Cv()
    c.rect(8, 18, 40, 34, 0, 3)
    c.tri(5, 43, 6, 18, 2)
    for y in range(9, 18, 3): c.hline(5 + (18 - y) // 1 // 1, 43 - (18 - y), y, 1) if False else None
    c.rect(33, 4, 37, 12, 1, 3)                   # chimney
    for i, (x, y) in enumerate([(36, 2), (38, 0), (35, 0)]): c.px(x, y, 1); c.px(x + 1, y, 1)
    c.rect(12, 22, 18, 28, 2, 3); c.hline(12, 18, 25, 3); c.vline(15, 22, 28, 3); c.px(13, 23, 0)
    c.rect(30, 22, 36, 28, 2, 3); c.hline(30, 36, 25, 3); c.vline(33, 22, 28, 3); c.px(31, 23, 0)
    c.rect(21, 23, 27, 34, 1, 3); c.px(26, 29, 3)
    c.hline(20, 28, 35, 3)
    # fence + mailbox + flowers
    for x in range(42, 56, 3): c.vline(x, 30, 36, 3)
    c.hline(42, 55, 32, 3)
    c.rect(1, 26, 5, 29, 1, 3); c.vline(3, 30, 36, 3); c.px(5, 25, 3); c.px(5, 24, 3)
    for x in (10, 16, 32, 38): c.px(x, 37, 3); c.px(x - 1, 36, 2); c.px(x + 1, 36, 2)
    return c

def lm_sandbox():
    c = Cv()
    # wooden frame of the sandbox (seen slightly from above)
    c.rect(2, 22, 53, 37, 1, 3)
    c.rect(5, 25, 50, 34, 0, 3)
    for x in range(8, 50, 7): c.vline(x, 22, 24, 3); c.vline(x, 35, 37, 3)   # plank joints
    # sand with grains
    for y in range(26, 34):
        for x in range(6, 50):
            if (x * 3 + y * 5) % 11 == 0: c.px(x, y, 2)
    # a little sand castle with a flag
    c.rect(18, 14, 34, 30, 1, 3)
    for x in range(18, 35, 4): c.rect(x, 11, x + 1, 13, 1, 3)
    c.rect(24, 22, 28, 30, 2, 3)                      # gate
    c.vline(26, 3, 13, 3); c.rect(27, 3, 31, 6, 2, 3)  # flag
    # bucket and spade
    c.rect(39, 16, 47, 25, 2, 3); c.hline(38, 48, 16, 3)
    for x in (40, 46): c.px(x, 14, 3)
    c.hline(41, 45, 13, 3)
    c.vline(10, 8, 24, 3); c.rect(8, 20, 12, 27, 2, 3)  # spade
    return c

def lm_addition():
    c = Cv()
    # pedestal with columns
    c.rect(8, 30, 47, 34, 1, 3); c.rect(4, 35, 51, 38, 2, 3)
    for x in range(10, 47, 6): c.vline(x, 31, 33, 2)
    # big plus made of stone blocks
    c.rect(22, 1, 33, 29, 0, 3)
    c.rect(9, 10, 46, 20, 0, 3)
    c.rect(23, 11, 32, 19, 0, None)
    for y in range(4, 29, 4): c.hline(23, 32, y, 1)
    for x in range(13, 46, 5):
        if not 22 < x < 33: c.vline(x, 11, 19, 1)
    c.hline(10, 45, 15, 1)
    # shading
    for y in range(2, 29): c.px(32, y, 2)
    for x in range(10, 46): c.px(x, 19, 2)
    # plaque
    c.rect(16, 29, 40, 35, 0, 3); c.text(19, 30, '1+1=2')
    return c

def lm_multiplication():
    c = Cv()
    # a 5 x 3 array of crates, with an x on the banner
    for row in range(3):
        for col in range(5):
            x = 3 + col * 10; y = 9 + row * 10
            c.rect(x, y, x + 8, y + 8, 1, 3)
            c.line(x + 1, y + 1, x + 7, y + 7, 2); c.line(x + 7, y + 1, x + 1, y + 7, 2)
            c.rect(x + 1, y + 1, x + 7, y + 7, None, 2)
    c.rect(14, 0, 41, 7, 0, 3)
    c.text(16, 1, '3x5=15')
    c.hline(2, 53, 39, 3)
    return c

def lm_power():
    c = Cv()
    tiers = [(16, 39, 30, 38), (18, 37, 22, 30), (20, 35, 15, 22), (22, 33, 9, 15), (24, 31, 4, 9)]
    for x0, x1, y0, y1 in tiers:
        c.rect(x0, y0, x1, y1, 1, 3)
        for x in range(x0 + 2, x1 - 1, 3):
            for y in range(y0 + 2, y1 - 1, 3): c.px(x, y, 2); c.px(x, y + 1, 0)
    c.vline(27, 0, 4, 3); c.vline(28, 0, 4, 3)
    c.px(26, 1, 3); c.px(29, 1, 3)                    # ^ spire
    c.text(37, 2, '2'); c.text(41, 0, 'n')            # 2^n
    c.hline(10, 45, 39, 3)
    return c

def lm_implication():
    c = Cv()
    # river
    for y in range(31, 40):
        for x in range(56):
            c.px(x, y, 1 if (x + 2 * y) % 7 else 0)
    # stone arch bridge
    c.rect(0, 20, 55, 24, 1, 3)
    bricks(c, 1, 21, 54, 23, 2)
    for x0, x1 in ((2, 18), (20, 36), (38, 54)):
        for x in range(x0, x1 + 1):
            t = (x - x0) / (x1 - x0)
            yy = 25 + round(6 * (1 - (2 * t - 1) ** 2))
            c.vline(x, 25, yy, 2); c.px(x, yy, 3)
    for x in range(0, 56, 4): c.vline(x, 16, 19, 3)
    c.hline(0, 55, 16, 3)
    # arrow-shaped signpost: P => Q
    c.vline(12, 9, 15, 3); c.vline(13, 9, 15, 3)
    c.rect(3, 1, 28, 9, 0, 3)
    for i in range(5):
        c.px(29 + i, 1 + i, 3); c.px(29 + i, 9 - i, 3)
        c.vline(29 + i, 2 + i, 8 - i, 0)
    c.px(34, 5, 3)
    c.text(6, 3, 'P=>Q')
    return c

def lm_algorithm():
    c = Cv()
    # monitor
    c.rect(3, 3, 36, 25, 2, 3)
    c.rect(6, 6, 33, 22, 0, 3)
    lines = ["10110 01", "0110 101", "1 01101", "0101 10"]
    y = 8
    for ln in lines:
        x = 8
        for ch in ln:
            if ch == '1': c.vline(x, y, y + 2, 2)
            elif ch == '0': c.rect(x, y, x + 1, y + 2, None, 2)
            x += 3
        y += 4
    c.rect(15, 26, 24, 29, 1, 3); c.rect(8, 30, 31, 32, 2, 3)
    # keyboard
    c.rect(4, 34, 35, 38, 1, 3)
    for x in range(6, 34, 3): c.px(x, 36, 3)
    # tower with lights and a gear
    c.rect(40, 12, 52, 38, 1, 3)
    for y in range(15, 24, 3): c.hline(42, 50, y, 3)
    c.px(44, 27, 0); c.px(47, 27, 3); c.px(50, 27, 2)
    gx, gy = 46, 5
    c.circle(gx, gy, 4, 1)
    for dx, dy in ((0, -5), (0, 5), (-5, 0), (5, 0), (-4, -4), (4, 4), (-4, 4), (4, -4)): c.px(gx + dx, gy + dy, 3)
    c.circle(gx, gy, 1, 0)
    return c

def castle(c, x0, x1, ytop, ybot, sym, big=True):
    c.rect(x0, ytop + 10, x1, ybot, 1, 3)
    bricks(c, x0 + 1, ytop + 11, x1 - 1, ybot - 1, 2)
    for x in range(x0, x1 + 1, 3): c.vline(x, ytop + 8, ytop + 10, 3)
    c.hline(x0, x1, ytop + 8, 3)
    # towers
    for tx in (x0 - 2, x1 - 6):
        c.rect(tx, ytop + 2, tx + 8, ybot, 2, 3)
        for x in range(tx, tx + 9, 2): c.vline(x, ytop, ytop + 2, 3)
        c.rect(tx + 3, ytop + 6, tx + 5, ytop + 9, 0, 3)
        flag(c, tx + 4, max(ytop - 7, 0), 6, sym)
    # gate
    gx = (x0 + x1) // 2
    c.rect(gx - 4, ybot - 9, gx + 4, ybot, 3, 3)
    for y in range(ybot - 8, ybot, 2): c.hline(gx - 3, gx + 3, y, 2)

def lm_advaddition():
    c = Cv()
    castle(c, 8, 47, 9, 38, '+')
    c.rect(22, 21, 33, 27, 0, 3)
    c.hline(24, 31, 24); c.vline(27, 22, 26); c.vline(28, 22, 26)
    c.hline(24, 31, 24)
    return c

def lm_lessorequal():
    """an observatory on the hill, its telescope out under the night sky"""
    c = Cv()
    c.rect(8, 20, 47, 38, 1, 3)                       # building
    c.circle(27, 20, 14, 0)                           # dome
    for y in range(21, 39): c.px(8, y, 3); c.px(47, y, 3)
    c.hline(8, 47, 20, 3)
    c.rect(26, 7, 29, 20, 2, 3)                       # the dome's slit
    c.line(29, 12, 44, 2); c.line(29, 14, 46, 4); c.line(44, 2, 46, 4)   # telescope
    c.rect(23, 28, 32, 38, 2, 3)                      # door
    c.text(37, 31, '1<2')
    return c

def lm_advmult():
    c = Cv()
    castle(c, 6, 49, 8, 38, 'x')
    # keep
    c.rect(19, 2, 36, 22, 2, 3)
    for x in range(19, 37, 3): c.vline(x, 0, 2, 3)
    c.rect(24, 6, 31, 13, 0, 3)
    c.line(25, 7, 30, 12); c.line(30, 7, 25, 12)
    return c

def lm_castle():
    c = Cv()
    castle(c, 10, 45, 8, 38, None)
    c.rect(22, 1, 33, 20, 3, 3)
    c.rect(25, 5, 30, 10, 1, 3)
    c.px(27, 7, 3); c.px(28, 7, 3)
    return c

def lm_divisibility():
    c = Cv()
    # a big round pie cut into six equal slices on a table, and a sign 3|12
    c.rect(4, 33, 51, 36, 2, 3); c.vline(8, 37, 39, 3); c.vline(47, 37, 39, 3)
    cx, cy, r = 27, 19, 13
    c.circle(cx, cy, r, 1)
    c.circle(cx, cy, r - 3, 0)
    import math
    for k in range(6):
        a = math.pi / 6 + k * math.pi / 3
        c.line(cx, cy, round(cx + r * math.cos(a)), round(cy + r * math.sin(a)), 3)
    for k in range(6):                       # a cherry on each slice
        a = k * math.pi / 3
        c.px(round(cx + 7 * math.cos(a)), round(cy + 7 * math.sin(a)), 3)
    c.rect(36, 0, 54, 7, 0, 3); c.text(38, 1, '3|12')
    c.vline(46, 8, 9, 3)
    return c

def lm_prime():
    c = Cv()
    # Euclid's temple: steps, columns, a pediment inscribed N!+1
    c.rect(2, 35, 53, 38, 1, 3); c.rect(5, 32, 50, 35, 0, 3)
    for x in range(8, 48, 8):
        c.rect(x, 15, x + 4, 31, 0, 3)
        c.vline(x + 2, 17, 29, 1)
        c.rect(x - 1, 13, x + 5, 14, 1, 3)
    c.rect(4, 11, 51, 13, 1, 3)
    c.tri(3, 52, 0, 10, 0)
    for yy, row in enumerate(["#.##.", "##..#", "#...#", "##..#", "#.##.", "#....", "#...."]):   # a big p
        for xx, ch in enumerate(row):
            if ch == "#": c.px(25 + xx, 3 + yy, 3)
    return c

def lm_shop():
    c = Cv()
    # a little shop, drawn on the 8-pixel grid so that its tiles repeat (it shares tile slots with its neighbours):
    # a SHOP sign, a striped awning, plain walls with a window and a door
    c.rect(16, 0, 39, 7, 0, 3); c.text(18, 1, 'SHOP')     # sign: tiles 2..4 of row 0
    for x in range(0, 56, 4):                              # awning, row 1: stripes repeat every 4 px
        c.rect(x, 8, x + 1, 14, 2, 2); c.rect(x + 2, 8, x + 3, 14, 0, 0)
    c.hline(0, 55, 8, 3); c.hline(0, 55, 15, 3)
    for y in range(16, 40):                                # walls, rows 2..4
        for x in range(0, 56): c.px(x, y, 0)
    c.vline(0, 16, 39, 3); c.vline(55, 16, 39, 3)
    c.rect(8, 20, 31, 31, 2, 3)                            # window over three tiles
    for x in (8, 16, 24): c.vline(x, 20, 31, 3)
    c.rect(40, 20, 47, 39, 1, 3); c.px(45, 30, 3)         # door: one tile wide
    c.hline(0, 55, 39, 3)
    return c

LANDMARKS = [lm_school, lm_addition, lm_multiplication, lm_power, lm_implication, lm_advaddition, lm_lessorequal,
             lm_advmult, lm_algorithm, lm_divisibility, lm_prime, lm_home, lm_castle, lm_sandbox, lm_shop]
# worlds 0..10, then home, castle, sandbox, shop: all on the meadow of the world map.
# The level map of world w uses its own two (in LMV_BANK): the landmark and the castle on that world's ground.
NW_LM = 11

def lm_tiles(cv):
    tiles = []
    for ty in range(LH):
        for tx in range(LW):
            rows = []
            for y in range(8):
                row = []
                for x in range(8):
                    v = cv.p[ty * 8 + y][tx * 8 + x]
                    row.append(CH[getattr(cv, 'bg', GRASS)[y][x]] if v < 0 else v)
                rows.append(row)
            tiles.append(enc_rows(rows))
    return tiles

# ---------------------------------------------------------------- themed base tile sets
# Each theme: ground, ground2, prop1, prop2, band (special ground), path style, node rings.
T = {}
T[11] = dict(  # world map: meadow
    ground=GRASS, ground2=GRASS2,
    prop1=["........", "...#....", "..#.#...", "...#....", "...-....", "..---...", "........", "........"],
    prop2=["........", "........", "...###..", "..#--+#.", ".#--+++#", ".#+++++#", "..#####.", "........"],
    band=GRASS, fill='-', edge='+', speck=None)
T[0] = dict(  # Tutorial: a page of a ruled exercise book with pencils and apples
    ground=["........", "........", "........", "--------", "........", "........", "........", "--------"],
    ground2=[".+......", ".+......", ".+......", "-+------", ".+......", ".+......", ".+......", "-+------"],
    prop1=["......#.", ".....#+#", "....#++#", "...#++#.", "..#++#..", ".###.#..", ".##.....", "#......."],   # pencil
    prop2=["....#...", "...#....", ".##-##..", "#-----#.", "#--.--#.", "#-----#.", ".#---#..", "..###..."],   # apple
    band=["........"] * 8, fill='.', edge='#', speck='dash')
T[1] = dict(  # Addition: paved square with plus-shaped stones
    ground=["#.......", "........", "........", "........", "....#...", "........", "........", "........"],
    ground2=["........", "...-....", "..---...", "...-....", "........", "......-.", ".....---", "......-."],
    prop1=["........", "..###...", "..#+#...", "###+###.", "#+++++#.", "###+###.", "..#+#...", "..###..."],     # plus stone
    prop2=["........", ".######.", ".#-#-##.", ".######.", ".#-##-#.", ".######.", ".#..#...", "........"],     # abacus
    band=["........"] * 8, fill='-', edge='#', speck='plus')
T[2] = dict(  # Multiplication: farm fields planted in rows (arrays)
    ground=["..-...-.", "..-...-.", ".---.---", "..-...-.", "..-...-.", ".---.---", "..-...-.", "........"],
    ground2=["........", "..-...-.", "..-...-.", ".---.---", "..-...-.", "..-...-.", "........", "........"],
    prop1=["........", "########", "#-#--#-#", "##----##", "#-#--#-#", "########", "........", "........"],     # crate
    prop2=["........", ".#.#.#..", "#-#-#-#.", "........", ".#.#.#..", "#-#-#-#.", "........", "........"],     # sprouts
    band=["........"] * 8, fill='-', edge='+', speck=None)
T[3] = dict(  # Power: rocky mountain slopes with stone steps
    ground=["--------", "-.------", "--------", "------+-", "--------", "---.----", "--------", "+-------"],
    ground2=["--------", "--------", "---#----", "--#+#---", "-#+++#--", "#+++++#-", "--------", "--------"],
    prop1=["...#....", "..#-#...", "..#-#...", ".#-+-#..", ".#---#..", "#--+--#.", "#-----#.", "#######."],     # little tower
    prop2=["........", ".....##.", "....#--.", "...#---.", "..#----.", ".#-----.", "#------.", "########"],     # peak
    band=["--------"] * 8, fill='.', edge='#', speck='steps')
T[4] = dict(  # Implication: river country, wooden bridges, arrow signs
    ground=GRASS, ground2=GRASS2,
    prop1=["........", "#####...", "#---##..", "#----##.", "#---##..", "#####...", "..#.....", "..#....."],     # arrow sign
    prop2=["--------", "-.##----", "-#..#---", "-#...#--", "--###---", "--------", "----.---", "--------"],     # lily pad
    band=["--------", "-..----.", "--------", "--..----", "--------", "----..--", "--------", ".---..--"],     # river
    fill='+', edge='#', speck='planks')
T[5] = dict(  # Advanced Addition: brick courtyard of a fortress
    ground=["########", "-#---#--", "-#---#--", "########", "---#---#", "---#---#", "########", "-#---#--"],
    ground2=["########", "-#---#--", "-#-+-#--", "########", "---#---#", "--+#---#", "########", "-#---#--"],
    prop1=[".######.", ".#-##-#.", ".#####.#", ".#-##-#.", "..#--#..", "...##...", "........", "........"],     # shield +
    prop2=["#.......", "####....", "#-+-#...", "#+++#...", "#-+-#...", "####....", "#.......", "#......."],     # banner
    band=["........"] * 8, fill='.', edge='#', speck=None)
T[6] = dict(  # <= : a starlit night over the observatory hill; dark sky, small stars, lanterns, a pale lit road
    ground=["++++++++"] * 8,
    ground2=["++++++++", "++++++-+", "++++++++", "++++++++", "++++++++", "+-++++++", "++++++++", "++++++++"],      # faint stars
    prop1=["++++++++", "++++++++", "+++.++++", "++...+++", "+++.++++", "++++++++", "++++++++", "++++++++"],       # bright star
    prop2=["+++#++++", "++###+++", "++#.#+++", "++#.#+++", "++###+++", "+++#++++", "+++#++++", "++###+++"],       # lantern
    band=["++++++++"] * 8, fill='.', edge='#', speck=None)
T[7] = dict(  # Advanced Multiplication: dark cobblestones of the castle realm
    ground=["++#+++#+", "+++#++++", "#+++#+++", "++++++#+", "+#+++#++", "++#+++++", "+++#++#+", "#++++#++"],
    ground2=["+++#++++", "++++#+++", "+#++++#+", "++#+++++", "+++++#++", "#+++++++", "++#++#++", "++++++#+"],
    prop1=["#.......", "######..", "#-#-##..", "##-###..", "#-#-##..", "######..", "#.......", "#......."],     # x flag
    prop2=["...#....", "..#-#...", "...#....", "..###...", "..#+#...", "..#+#...", "..#+#...", ".#####.."],     # torch
    band=["++++++++"] * 8, fill='-', edge='#', speck=None)
T[8] = dict(  # Algorithm: a circuit board with copper traces
    ground=["++++++++", "++++++++", "++#+++++", "++++++++", "++++++++", "++++++#+", "++++++++", "++++++++"],
    ground2=["+++-++++", "+++-++++", "+++-----", "++++++-+", "++++++-+", "------++", "+++-++++", "+++-++++"],
    prop1=["+#.#.#.+", "########", "#------#", "#-####-#", "#------#", "########", "+#.#.#.+", "++++++++"],     # chip
    prop2=["++++++++", "+++##+++", "++#..#++", "+#....#+", "++#..#++", "+++##+++", "++++++++", "++++++++"],     # LED
    band=["++++++++"] * 8, fill='-', edge='#', speck='dots')

T[9] = dict(  # Divisibility: a bakery quarter, floor tiles split into equal squares, pies and cake stacks
    ground=["#.......", "#.......", "#.......", "#.......", "########", "....#...", "....#...", "....#..."],
    ground2=["#.......", "#..--...", "#.----..", "#..--...", "########", "....#...", "....#...", "....#..."],
    prop1=["........", "..####..", ".#-#--#.", "#--#---#", "#######.", "#---#--#", ".#--#-#.", "..####.."],     # pie in slices
    prop2=["........", ".######.", ".#----#.", ".######.", ".#----#.", ".######.", ".#----#.", ".######."],     # equal stack
    band=["........"] * 8, fill='-', edge='#', speck='plus')
T[10] = dict(  # Prime: marble ruins of an old academy
    ground=["--------", "--------", "-----.--", "--------", "--------", "-.------", "--------", "--------"],
    ground2=["-------#", "-------#", "-------#", "########", "---#----", "---#----", "---#----", "########"],
    prop1=["........", ".#####..", "..#.#...", "..#.#...", "..#.#...", "..#.#...", ".#####..", "#######."],     # column
    prop2=["........", "........", "........", "...##...", "..#--#..", ".#----#.", "#------#", "########"],     # fallen stone
    band=["--------"] * 8, fill='.', edge='#', speck='dots')

def styled_path(theme, mask, node=None):
    th = T[theme]
    g = [list(r) for r in th['ground']]
    fill, edge, speck = th['fill'], th['edge'], th['speck']
    cells = set()
    for y in range(2, 6):
        for x in range(2, 6): cells.add((x, y))
    if mask & 1: cells |= {(x, y) for y in range(0, 2) for x in range(2, 6)}
    if mask & 4: cells |= {(x, y) for y in range(6, 8) for x in range(2, 6)}
    if mask & 8: cells |= {(x, y) for y in range(2, 6) for x in range(0, 2)}
    if mask & 2: cells |= {(x, y) for y in range(2, 6) for x in range(6, 8)}
    for (x, y) in cells: g[y][x] = fill
    for (x, y) in cells:
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx_, ny_ = x + dx, y + dy
            if 0 <= nx_ < 8 and 0 <= ny_ < 8 and (nx_, ny_) not in cells:
                g[y][x] = edge; break
    inner = [(x, y) for (x, y) in cells if g[y][x] == fill]
    for (x, y) in inner:
        if speck == 'dash' and (x + y) % 4 == 0: g[y][x] = '-'
        if speck == 'plus' and (x % 4, y % 4) in ((1, 0), (0, 1), (1, 1), (2, 1), (1, 2)): g[y][x] = '+'
        if speck == 'steps' and y % 3 == 0: g[y][x] = '-'
        if speck == 'planks' and (x % 3 == 0 if mask & 5 and not mask & 10 else y % 3 == 0): g[y][x] = '#'
        if speck == 'ladder' and y % 3 == 1: g[y][x] = '+'
        if speck == 'dots' and (x + 2 * y) % 5 == 0: g[y][x] = '#'
    if node in ('lock', 'lockopen'):
        # a padlock instead of a circle (closed, or with the shackle swung open)
        pad = {'lock':     ["..###...", ".#...#..", ".#...#..", "#######.", "#-----#.", "#--#--#.", "#--#--#.", "#######."],
               'lockopen': ["....###.", "...#...#", "...#....", "#######.", "#-----#.", "#--#--#.", "#--#--#.", "#######."]}[node]
        for y in range(8):
            for x in range(8):
                if pad[y][x] != '.': g[y][x] = pad[y][x]
        return [''.join(r) for r in g]
    if node is not None:
        ring = ["..####..", ".#----#.", "#------#", "#------#", "#------#", "#------#", ".#----#.", "..####.."]
        inn = {'done': ["........", "........", "...##...", "..####..", "..####..", "...##...", "........", "........"],
               'open': ["........"] * 8,
               'lock': ["........", "...##...", "..#..#..", "..####..", "..####..", "..####..", "........", "........"]}[node]
        for y in range(8):
            for x in range(8):
                if ring[y][x] != '.': g[y][x] = ring[y][x]
                if inn[y][x] == '#': g[y][x] = '#'
    return [''.join(r) for r in g]

BORDER = ["########", "########", "........", "........", "........", "........", "........", "........"]
NODE_MASKS = [1, 2, 4, 8, 10]
THEMES = list(range(12))     # worlds 0..10, world map 11
named = {}
def on_ground(ground, mark):
    flat = ''.join(ground)
    bg = max('.-+', key=flat.count)                 # the colour the ground mostly has ('#' only draws its lines)
    ink = '#' if bg in '.-' else '.'
    g = [list(r) for r in ground]
    on = {(x, y) for y in range(8) for x in range(8) if mark[y][x] == '#'}
    for y in range(8):
        for x in range(8):
            if (x, y) in on: g[y][x] = ink
            elif any((x + dx, y + dy) in on for dx in (-1, 0, 1) for dy in (-1, 0, 1)): g[y][x] = bg
    return [''.join(r) for r in g]
def prop(th, rows):
    """a decoration on this theme's ground: the white around it (not inside it) becomes ground"""
    out = [list(r) for r in rows]; g = th['ground']
    todo = [(x, y) for y in range(8) for x in range(8) if x in (0, 7) or y in (0, 7)]; seen = set()
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < 8 and 0 <= y < 8) or rows[y][x] != '.': continue
        seen.add((x, y)); todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    bg = max('.-+', key=''.join(g).count)
    for x, y in seen: out[y][x] = bg
    return [''.join(r) for r in out]
def theme_set(t):
    th = T[t]; out = []
    def addb(name, rows):
        named[name] = len(out); out.append(enc_rows(rows))
    addb('grass', th['ground']); addb('grass2', th['ground2']); addb('flower', prop(th, th['prop1'])); addb('rock', prop(th, th['prop2']))
    addb('band', th['band']); addb('border', BORDER)
    for m in range(16): addb(f'path{m}', styled_path(t, m))
    for kind in ('open', 'done', 'lock', 'lockopen'):
        for m in NODE_MASKS: addb(f'{kind}{m}', styled_path(t, m, kind))
    # a locked wooden door across a road (world map: between <= and Advanced Multiplication)
    addb('door', [".######.", "#-+--+-#", "#-+--+-#", "#-+##+-#", "#-+-#+-#", "#-+--+-#", "#-+--+-#", "########"])
    # a double check mark next to the circle of a perfect level or world: drawn on this theme's own ground, light on
    # dark grounds and dark on light ones, with a rim of the plain ground colour so that patterns do not touch it
    addb('perfect', on_ground(th['ground'], ['......#.', '.....#..', '#...#...', '.#.#...#', '..#...#.', '.#...#..', '..#.#...', '...#....']))
    return out
base_sets = [theme_set(t) for t in THEMES]
base = base_sets[0]
BASE_SLOT = 128
assert BASE_SLOT + len(base) <= 256

# landmarks: unique tiles each
lms = []
def on(fn, w):
    def f():
        c = fn(); c.bg = T[w]['ground']; return c
    return f
N_MEADOW = len(LANDMARKS)
LANDMARKS += [on(LANDMARKS[w], w) for w in range(11)] + [on(lm_castle, w) for w in range(11)]
for fn in LANDMARKS:
    t = lm_tiles(fn())
    uniq = []; cells = []
    for tt in t:
        if tt not in uniq: uniq.append(tt)
        cells.append(uniq.index(tt))
    lms.append((uniq, cells))
POOL = max(len(u) for u, _ in lms)
FREE = list(range(BASE_SLOT + len(base), 256)) + list(range(24, 128))
NPOOL = len(FREE) // POOL
print('base', len(base), 'landmark tiles', [len(u) for u, _ in lms], 'pool size', POOL, 'pools', NPOOL)

# ---------------------------------------------------------------- map grounds, laid out here instead of on the Game Boy
# per theme: chance of prop1, prop2, ground2 (out of 255)
DECO = [(10, 8, 16), (14, 6, 70), (10, 14, 110), (8, 14, 70), (10, 0, 70), (10, 8, 50), (16, 5, 28), (6, 10, 120),
        (12, 12, 50), (10, 10, 40), (8, 8, 60), (14, 6, 64)]
def cell_hash(x, y, t):
    h = (x * 73 + y * 151 + t * 29) & 0xFFFF
    h ^= (h << 5) & 0xFFFF; h ^= h >> 3
    h = (h * 0x09E3) & 0xFFFF
    return (h ^ (h >> 8)) & 0xFF
def base_tile(t, x, y):
    mt = lambda n: BASE_SLOT + named[n]
    if t == 4 and (y in (7, 8) or (y in (6, 9) and cell_hash(x, 50, t) & 1)): return mt('band')      # river
    h = cell_hash(x + 100, y + 7, t); d = DECO[t]
    if t == 4 and y in (5, 6, 9, 10) and h < 40: return mt('rock')                                    # lily pads
    if h < d[0]: return mt('flower')
    if h < d[0] + d[1]: return mt('rock')
    return mt('grass2') if h < sum(d) else mt('grass')
LEVEL_W, LEVEL_H, WORLD_W, WORLD_H = 80, 15, 32, 67
grounds = [[base_tile(t, x, y) for y in range(LEVEL_H) for x in range(LEVEL_W)] for t in range(11)]
grounds.append([base_tile(11, x, y) for y in range(WORLD_H) for x in range(WORLD_W)])

# ---------------------------------------------------------------- hero
HERO = {
 'down0': ["................", ".....######.....", "....#++++++#....", "...#++++++++#...", "...##########...",
           "....#------#....", "....#-#--#-#....", "....#------#....", ".....#-##-#.....", "....##++++##....",
           "...#-#++++#-#...", "...#-#----#-#...", "....#------#....", "....#--##--#....", "...####..####...", "................"],
 'down1': ["................", ".....######.....", "....#++++++#....", "...#++++++++#...", "...##########...",
           "....#------#....", "....#-#--#-#....", "....#------#....", ".....#-##-#.....", "....##++++##....",
           "...#-#++++#-#...", "...#-#----#-#...", "....#------#....", "....#--##-##....", "...####..##.....", "........##......"],
 'up0':   ["................", ".....######.....", "....#++++++#....", "...#++++++++#...", "...#++++++++#...",
           "....#++++++#....", "....#++++++#....", "....#------#....", ".....######.....", "....##++++##....",
           "...#-#++++#-#...", "...#-#----#-#...", "....#------#....", "....#--##--#....", "...####..####...", "................"],
 'up1':   ["................", ".....######.....", "....#++++++#....", "...#++++++++#...", "...#++++++++#...",
           "....#++++++#....", "....#++++++#....", "....#------#....", ".....######.....", "....##++++##....",
           "...#-#++++#-#...", "...#-#----#-#...", "....#------#....", "....##-##--#....", ".....##..####...", "......##........"],
 'side0': ["................", ".....######.....", "....#++++++#....", "...#++++++++###.", "...###########..",
           "....#----#-#....", "....#----#-##...", "....#-------#...", ".....#---###....", ".....#++++#.....",
           ".....#+-++#.....", ".....#----#.....", ".....#----#.....", ".....#-##-#.....", ".....###.####...", "................"],
 # "let's go!": arms up, mouth open, feet apart (loaded over down0 for a moment when a level starts)
 'go':    ["................", ".#...######...#.", "#-#.#++++++#.#-#", "#-##++++++++##-#", ".#-##########-#.",
           ".#-##------##-#.", ".#-##-#--#-##-#.", "..#-#--##--#-#..", "...#-#----#-#...", "....##++++##....",
           ".....#++++#.....", ".....#----#.....", "....#------#....", "...#--#..#--#...", "..####....####..", "................"],
 'side1': ["................", ".....######.....", "....#++++++#....", "...#++++++++###.", "...###########..",
           "....#----#-#....", "....#----#-##...", "....#-------#...", ".....#---###....", "....#++++++#....",
           "...#-#+++#-#....", "....#------#....", "...#--#--#--#...", "...#-#....#-#...", "..###......###..", "................"],
}
def opaque(rows):
    out = []
    for r in rows:
        if '#' in r:
            a, b = r.index('#'), r.rindex('#')
            r = r[:a] + r[a:b + 1].replace('.', '-') + r[b + 1:]
        out.append(r)
    return out
spr = []
for nm in ['down0', 'down1', 'up0', 'up1', 'side0', 'side1', 'go']:
    art = opaque(HERO[nm])
    for ty in range(2):
        for tx in range(2):
            spr.append(enc_rows([r[tx * 8:tx * 8 + 8] for r in art[ty * 8:ty * 8 + 8]]))

# ---------------------------------------------------------------- write
with open(OUT + 'world_themes.c', 'w') as f:
    f.write('#pragma bank 9\n#include <stdint.h>\n')
    f.write(f'const uint8_t base_sets[{len(base_sets) * len(base) * 16}] = {{\n')
    for bs in base_sets: f.write(''.join(','.join(map(str, t)) + ',\n' for t in bs))
    f.write('};\n')
with open(OUT + 'world_ground.c', 'w') as f:
    f.write('#pragma bank 53\n/* generated by gfx.py: the ground tiles of every map (levels 80 x 15, then the world map 32 x 67) */\n#include <stdint.h>\n')
    f.write(f'const uint8_t map_ground[{sum(map(len, grounds))}] = {{\n' + ''.join(','.join(map(str, g)) + ',\n' for g in grounds) + '};\n')
def write_lms(name, bank, part, pre, hero):
    with open(OUT + name, 'w') as f:
        f.write(f'#pragma bank {bank}\n#include <stdint.h>\n')
        for i, (u, _) in enumerate(part):
            f.write(f'static const uint8_t px{i}[{len(u) * 16}] = {{\n' + ''.join(','.join(map(str, t)) + ',\n' for t in u) + '};\n')
        # the tables live with the pixels; common.c reads them with lm_ntiles / lm_cell / lm_load_at
        f.write(f'const uint8_t * const {pre}_px[%d] = {{%s}};\n' % (len(part), ','.join(f'px{i}' for i in range(len(part)))))
        f.write(f'const uint8_t {pre}_nt[%d] = {{%s}};\n' % (len(part), ','.join(str(len(u)) for u, _ in part)))
        f.write(f'const uint8_t {pre}_cells[%d][%d] = {{%s}};\n' % (len(part), LW * LH, ','.join('{' + ','.join(map(str, c)) + '}' for _, c in part)))
        if hero: f.write(f'const uint8_t hero_tiles[{len(spr) * 16}] = {{\n' + ''.join(','.join(map(str, t)) + ',\n' for t in spr) + '};\n')
write_lms('world_px.c', 8, lms[:N_MEADOW], 'lm', True)
write_lms('world_pxv.c', 57, lms[N_MEADOW:], 'lmv', False)
with open(OUT + 'world_gfx.c', 'w') as f:
    f.write('#pragma bank 3\n/* tables for world.c (same bank) */\n#include <stdint.h>\n')
    f.write('const uint8_t path_t[16] = {' + ','.join(str(BASE_SLOT + named[f'path{m}']) for m in range(16)) + '};\n')
    for kind in ('open', 'done', 'lock', 'lockopen'):
        f.write(f'const uint8_t n{kind}_t[16] = {{' + ','.join(str(BASE_SLOT + named[f'{kind}{m}']) if m in NODE_MASKS else str(BASE_SLOT + named[f'path{m}']) for m in range(16)) + '};\n')
with open(OUT + 'world_gfx.h', 'w') as f:
    f.write(f'#define N_BASE {len(base)}\n#define N_HERO_TILES {len(spr)}\n#define LMW {LW}\n#define LMH {LH}\n')
    f.write(f'#define POOL {POOL}\n#define NPOOL {NPOOL}\n#define FREE0 {BASE_SLOT + len(base)}\n#define LM_SLOTS {len(FREE)}\n')
    for k, v in named.items(): f.write(f'#define MT_{k.upper()} {BASE_SLOT + v}\n')
    f.write(f'#define LM_HOME {NW_LM}\n#define LM_CASTLE {NW_LM + 1}\n#define LM_SANDBOX {NW_LM + 2}\n#define LM_SHOP {NW_LM + 3}\n#define WM_THEME 11\n')
    f.write(f'#define LM_VAR {N_MEADOW}      /* + w: world w\'s landmark on its own ground, + 11 + w: the castle there */\n')
    for pre in ('lm', 'lmv'): f.write(f'extern const uint8_t * const {pre}_px[];\nextern const uint8_t {pre}_nt[];\nextern const uint8_t {pre}_cells[][{LW * LH}];\n')
    f.write('#define GROUND_BANK 53\nextern const uint8_t map_ground[];\n#define LM_BANK 8\n#define LMV_BANK 57\nvoid lm_place(uint8_t id, uint8_t base, uint8_t *dst, uint8_t stride);\nuint8_t lm_ntiles(uint8_t id);\nvoid lm_load_at(uint8_t id, uint8_t base);\n')
    f.write('extern const uint8_t path_t[16], nopen_t[16], ndone_t[16], nlock_t[16], nlockopen_t[16];\n')

# preview
from PIL import Image
pal = [(224, 248, 208), (136, 192, 112), (52, 104, 86), (8, 24, 32)]
NR = (len(LANDMARKS) + 3) // 4
img = Image.new('RGB', (4 * 60, NR * 44 + 20), (255, 255, 255))
for i, fn in enumerate(LANDMARKS):
    cv = fn()
    for y in range(40):
        for x in range(56):
            v = cv.p[y][x]
            img.putpixel(((i % 4) * 60 + x, (i // 4) * 44 + y), pal[CH[getattr(cv, 'bg', GRASS)[y % 8][x % 8]]] if v < 0 else pal[v])
for i, nm in enumerate(['down0', 'down1', 'up0', 'up1', 'side0', 'side1']):
    art = opaque(HERO[nm])
    for y, r in enumerate(art):
        for x, ch in enumerate(r):
            if ch != '.': img.putpixel((i * 18 + x, NR * 44 + 2 + y), pal[[0, 0, 2, 3][CH[ch]]])
img.resize((img.width * 4, img.height * 4), 0).save('/home/claude/nng2/shots/art.png')
timg = Image.new('RGB', (10 * 8 * 7, 12 * 9), (255, 255, 255))
for ti, bs in enumerate(base_sets):
    sel = [0, 1, 2, 3, 4, 6 + 10, 6 + 6, 6 + 5, 22 + 1, 22 + 6, 22 + 3]
    for k, idx in enumerate(sel):
        t = bs[idx]
        for y in range(8):
            lo, hi = t[2 * y], t[2 * y + 1]
            for x in range(8):
                v = ((lo >> (7 - x)) & 1) | (((hi >> (7 - x)) & 1) << 1)
                timg.putpixel((k * 8 + x, ti * 9 + y), pal[v])
timg.resize((timg.width * 4, timg.height * 4), 0).save('/home/claude/nng2/shots/themes.png')
