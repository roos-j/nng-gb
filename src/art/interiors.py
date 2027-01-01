"""The furniture and walls of the worlds' interiors. Every world is a room of one kind: a school, a hospital, a mill, a
dojo, a palace, a castle, an observatory, a laboratory, a computer room, a bakery, a temple.
THEMES[w] = dict(floor, wall: draw them; hang: things on the back wall (24 high at most); stand: things on the floor)."""
import math
from src.art.px import Cv, sprite, FONT3
from src.art import props as P
FONT3.setdefault('5', ["###", "#..", "##.", "..#", "##."]); FONT3.setdefault('U', ["#.#", "#.#", "#.#", "#.#", "###"])
def new(w, h): return Cv(w, h)
def legs(c, xs, y0, y1):
    for x in xs: c.vl(x, y0, y1, 3); 
def drop(c, x0, x1, y): c.hl(x0, x1, y, 2)
# ------------------------------------------------------------------------------------------ floors (period 16)
def f_planks(a=1, line=2):
    def g(x, y):
        k = y // 8
        return line if y % 8 == 7 or (x - (k * 40) % 64) % 64 == 0 else a
    return g
def f_check(a, b): return lambda x, y: a if (x // 8 + y // 8) % 2 else b
def f_tiles(a, line): return lambda x, y: line if x % 16 == 0 or y % 16 == 0 else a
def f_flags(a, line):
    def g(x, y):
        k = y // 8
        return line if y % 8 == 0 or (x + 8 * (k % 2)) % 16 == 0 else a
    return g
def f_tatami(x, y):
    x, y = x % 64, y % 32
    if y in (0, 1, 16, 17): return 2 if y in (0, 16) else 1 if 0 else 2
    if (x + (32 if y > 16 else 0)) % 64 in (0, 1): return 2
    return 0 if y % 2 and (x + y // 2) % 4 == 0 else 1
def f_marble(x, y):
    if x % 16 == 0 or y % 16 == 0: return 1
    d = abs(x % 16 - 8) + abs(y % 16 - 8)
    return 2 if d >= 15 else 0
# ------------------------------------------------------------------------------------------ walls, 24 high
def base(c, w, f, skirt=2):
    """fill, cornice, skirting board and the shadow on the floor"""
    for x in range(w):
        for y in range(24): c.px(x, y, f(x, y))
    c.rect(0, 0, w - 1, 1, 3, None); c.rect(0, 20, w - 1, 23, skirt, None); c.hl(0, w - 1, 20, 3); c.hl(0, w - 1, 23, 3)
def w_plain(x, y): return 1 if y == 13 else 0 if y < 13 else 1 if x % 4 == 0 else 0
def w_tile(x, y): return 0 if y < 9 else 1 if y % 4 == 1 or (x + 4 * (y // 4 % 2)) % 8 == 0 else 0
def w_board(x, y): return 2 if x % 8 == 0 else 1 if (x * 7 + y * 3) % 29 else 2
def w_shoji(x, y): return 3 if x % 32 in (0, 1) else 2 if x % 8 == 0 or y % 6 == 2 else 0
def w_brick(a, line): return lambda x, y: line if y % 4 == 3 or (x + 4 * (y // 4 % 2)) % 8 == 0 else a
def w_panel(x, y): return 2 if x % 16 in (0, 15) or y in (3, 18) else 1
def w_dark(x, y): return 3 if x % 16 == 0 else 2
def w_marble(x, y):
    if y in (3, 8): return 3
    if 3 < y < 8: return 3 if (y == 5 and x % 8 in (1, 2, 3, 4)) or (y == 6 and x % 8 in (1, 4, 6)) or (y == 4 and x % 8 == 6) or (y == 7 and x % 8 in (4, 5, 6)) and 0 else 0
    return 0 if y > 8 else 1
# ------------------------------------------------------------------------------------------ things
def clock():
    c = new(16, 16); c.disc(7.5, 7.5, 7, 0, 3); c.vl(7, 3, 8, 3); c.hl(7, 11, 8, 3)
    for x, y in ((7, 1), (13, 7), (7, 13), (1, 7)): c.px(x, y, 2)
    return c
def win(night=False, w=24, h=16):
    c = new(w, h); c.rect(0, 0, w - 1, h - 1, 3 if night else 1, 3); c.rect(1, 1, w - 2, h - 2, None, 0 if not night else 2)
    c.vl(w // 2, 1, h - 2, 3 if not night else 2)
    if night:
        for x, y in ((4, 4), (8, 9), (16, 5), (19, 11), (5, 12)): c.px(x, y, 0)
    else:
        for k in (0, 1): c.line(3 + k, h - 4, 9 + k, 3, 0); c.line(w // 2 + 3 + k, h - 4, w - 5 + k, 5, 0)
    c.hl(0, w - 1, h - 1, 3); return c
def text_w(t): return sum(len(FONT3[ch][0]) + 1 for ch in t) - 1
def board(lines, w=48, h=18, f=3, ink=0):
    c = new(w, h); c.rect(0, 0, w - 1, h - 1, f, 3); c.rect(1, 1, w - 2, h - 2, None, 1 if f == 3 else 2)
    y = (h - 7 * len(lines) + 3) // 2                            # in the middle
    for i, t in enumerate(lines): c.text((w - text_w(t) + 1) // 2, y + 7 * i, t, ink)
    return c
def divides(a, b):
    """a | b on a small board, the bar taller than the letters"""
    c = new(24, 14); c.rect(0, 0, 23, 13, 0, 3); c.rect(1, 1, 22, 12, None, 2); x = (24 - text_w(a) - text_w(b) - 4) // 2
    c.text(x, 5, a); x += text_w(a) + 2; c.vl(x, 3, 10); c.text(x + 3, 5, b); return c
def shelf_books(w=24, h=20):
    c = new(w, h); c.rect(0, 0, w - 1, h - 1, 0, 3)
    for r in range(2):
        y = 9 + r * 9; c.hl(1, w - 2, y, 3); x = 1; k = r * 3
        while x < w - 4:
            q = 2 + (k * 7 + 3) % 3; t = 5 + (k * 5) % 3; c.rect(x, y - t, x + q, y, (0, 2, 1, 2, 0, 1)[k % 6], 3); x += q; k += 1
    return c
def desk():                                                     # a pupil's desk with a book, and its chair
    c = new(24, 16); c.rect(1, 3, 22, 9, 0, 3); c.hl(2, 21, 8, 1); legs(c, (2, 21), 10, 14); c.rect(7, 4, 11, 7, 1, 3); c.rect(11, 4, 15, 7, 1, 3)
    c.rect(9, 11, 14, 12, 2, 3); drop(c, 3, 22, 15); return c
def lectern():
    c = new(16, 16); c.poly([(1, 4), (13, 1), (14, 5), (2, 8)], 0, 3); c.rect(5, 8, 10, 13, 2, 3); c.rect(3, 13, 12, 15, 2, 3); return c
def globe():
    c = new(16, 16); c.disc(7.5, 6, 5.6, 0, 3); c.poly([(4, 3), (8, 2), (9, 5), (6, 8), (3, 6)], 2, None); c.poly([(10, 7), (12, 6), (11, 10)], 2, None)
    c.vl(7, 12, 13, 3); c.vl(8, 12, 13, 3); c.rect(4, 13, 11, 15, 2, 3); return c
def books():
    c = new(16, 8); c.rect(1, 5, 13, 7, 2, 3); c.rect(3, 2, 14, 5, 0, 3); c.rect(2, 0, 11, 2, 1, 3); return c
def bed():
    c = new(24, 16); c.rect(0, 1, 2, 13, 0, 3); c.rect(2, 5, 22, 11, 0, 3); c.rect(3, 4, 8, 8, 0, 3); c.rect(9, 5, 21, 11, 1, 3); c.hl(10, 20, 7, 0)
    c.rect(21, 4, 23, 13, 0, 3); c.px(4, 13, 3); c.px(19, 13, 3); c.vl(4, 12, 13, 3); c.vl(19, 12, 13, 3); drop(c, 3, 22, 15); return c
def drip():
    c = new(8, 16); c.vl(5, 1, 13, 3); c.hl(2, 5, 1, 3); c.rect(1, 2, 4, 7, 0, 3); c.hl(2, 3, 5, 2); c.hl(2, 3, 6, 2); c.vl(2, 8, 11, 2); c.hl(3, 7, 14, 3); return c
def monitor():
    c = new(16, 16); c.rect(1, 0, 14, 8, 3, 3); c.rect(1, 0, 14, 8, None, 3)
    for x, y in zip(range(3, 13), (4, 4, 4, 2, 1, 4, 6, 4, 4, 4)): c.px(x, y, 0)
    c.vl(7, 9, 11, 3); c.vl(8, 9, 11, 3); c.rect(3, 11, 12, 13, 0, 3); c.px(4, 15, 3); c.px(11, 15, 3); c.px(4, 14, 3); c.px(11, 14, 3); return c
def cabinet():
    c = new(24, 18); c.rect(0, 0, 23, 17, 0, 3); c.vl(12, 0, 17, 3); c.rect(4, 6, 8, 8, 3, None); c.rect(5, 5, 7, 9, 3, None)
    for x, y in ((14, 8), (14, 15)): 
        c.hl(13, 22, y, 3)
        for k in range(3): c.rect(x + k * 3, y - 4, x + 1 + k * 3, y - 1, (2, 1, 2)[k], 3 if 0 else None); c.hl(x + k * 3, x + 1 + k * 3, y - 5, 3)
    return c
def cross():
    c = new(16, 16); c.rect(0, 0, 15, 15, 0, 3); c.rect(6, 2, 9, 13, 2, 3); c.rect(2, 6, 13, 9, 2, 3); c.rect(7, 5, 8, 10, 2, None); return c
def eyechart():
    c = new(16, 18); c.rect(0, 0, 15, 17, 0, 3); c.rect(5, 2, 9, 3, 3, None); c.vl(5, 2, 6, 3); c.hl(5, 8, 4, 3); c.hl(5, 9, 6, 3)
    for y, xs in ((9, (4, 7, 10)), (12, (3, 5, 8, 11)), (14, (3, 5, 7, 9, 11))):
        for x in xs: c.hl(x, x + 1, y, 3)
    return c
def curtain():
    c = new(24, 16); c.hl(0, 23, 0, 3); c.vl(0, 0, 14, 3); c.vl(23, 0, 14, 3)
    for x in range(1, 23):
        for y in range(1, 13 - (x % 4 == 0)): c.px(x, y, 1 if x % 4 == 1 else 0)
        c.px(x, 13 - (x % 4 == 0), 3)
    return c
def cog():                                                      # the wooden wheel of a mill
    c = new(24, 20)
    for k in range(12):
        a = k * math.pi / 6; x, y = 11.5 + 9 * math.cos(a), 9.5 + 9 * math.sin(a); c.rect(round(x) - 1, round(y) - 1, round(x) + 1, round(y) + 1, 2, 3)
    c.disc(11.5, 9.5, 8, 1, 3); c.disc(11.5, 9.5, 5.2, 0, 3); c.rect(11, 3, 12, 16, 2, None); c.rect(5, 9, 18, 10, 2, None); c.disc(11.5, 9.5, 2, 2, 3); return c
def sack():
    c = new(16, 16); c.poly([(4, 4), (11, 4), (14, 9), (13, 15), (2, 15), (1, 9)], 0, 3); c.poly([(5, 4), (3, 0), (8, 2), (12, 0), (10, 4)], 0, 3); c.hl(5, 10, 4, 3)
    c.vl(12, 9, 13, 1); c.vl(11, 11, 14, 1); c.hl(5, 8, 9, 2); c.hl(5, 8, 11, 2); return c
def stone():                                                    # a pair of millstones
    c = new(24, 16)
    for y0 in (7, 1):
        c.poly([(3, y0 + 2), (8, y0), (15, y0), (20, y0 + 2), (20, y0 + 6), (15, y0 + 8), (8, y0 + 8), (3, y0 + 6)], 1, 3); c.poly([(4, y0 + 2), (8, y0 + 1), (15, y0 + 1), (19, y0 + 2), (15, y0 + 4), (8, y0 + 4)], 0, None)
    c.rect(10, 2, 13, 4, 3, None); return c
def barrel():
    c = new(16, 16); c.poly([(4, 1), (11, 1), (13, 5), (13, 11), (11, 15), (4, 15), (2, 11), (2, 5)], 1, 3); c.hl(2, 13, 5, 3); c.hl(2, 13, 11, 3); c.hl(5, 10, 2, 0); c.vl(5, 6, 10, 0); c.vl(8, 6, 10, 2); c.vl(11, 6, 10, 2); return c
def crate():
    c = new(16, 16); c.rect(1, 2, 14, 15, 1, 3); c.rect(3, 4, 12, 13, 0, 3); c.line(4, 12, 11, 5, 3); c.line(4, 11, 10, 5, 2); return c
def rope():
    c = new(16, 18); c.disc(7.5, 4, 3.6, 1, 3); c.px(7, 4, 3); c.vl(4, 5, 13, 3); c.vl(11, 5, 10, 3); c.rect(2, 13, 7, 17, 2, 3); return c
def scroll(t='x'):
    c = new(16, 20); c.hl(1, 14, 0, 3); c.rect(3, 1, 12, 17, 0, 3); c.hl(1, 14, 18, 3); c.hl(2, 13, 19, 3)
    c.hl(5, 10, 4, 3); c.line(8, 3, 5, 9, 3); c.line(8, 6, 11, 9, 3); c.hl(6, 9, 12, 3); c.vl(8, 11, 15, 3); return c
def scroll_wide():                                              # 0^0=1, on a scroll hung crosswise
    c = new(32, 16); c.rect(3, 2, 28, 13, 0, 3); c.rect(1, 1, 3, 14, 3, 3); c.rect(28, 1, 30, 14, 3, 3)
    c.text(8, 6, '0'); c.text(12, 4, '0'); c.text(17, 6, '='); c.text(22, 6, '1'); return c
def lantern():
    c = new(16, 18); c.vl(7, 0, 2, 3); c.vl(8, 0, 2, 3); c.rect(4, 2, 11, 4, 3, 3); c.poly([(4, 5), (11, 5), (13, 8), (13, 12), (11, 15), (4, 15), (2, 12), (2, 8)], 0, 3)
    for y in (7, 10, 13): c.hl(3, 12, y, 1)
    c.rect(5, 15, 10, 17, 3, 3); return c
def table_low():
    c = new(24, 16); c.rect(1, 5, 22, 9, 2, 3); c.hl(2, 21, 6, 1); legs(c, (3, 4, 19, 20), 10, 13); c.rect(6, 1, 10, 5, 0, 3); c.rect(10, 2, 11, 3, 3, None); c.rect(15, 2, 18, 5, 0, 3); drop(c, 3, 22, 14); return c
def drum():
    c = new(16, 16); c.poly([(3, 2), (12, 2), (14, 6), (14, 9), (12, 13), (3, 13), (1, 9), (1, 6)], 2, 3); c.disc(7.5, 7.5, 5, 0, 3); c.disc(7.5, 7.5, 1.4, 2); c.line(2, 15, 5, 12, 3); c.line(13, 15, 10, 12, 3); return c
def cushion():
    c = new(16, 8); c.poly([(2, 2), (13, 2), (15, 5), (13, 7), (2, 7), (0, 5)], 0, 3); c.hl(3, 12, 6, 2); c.px(7, 4, 3); c.px(8, 4, 3); return c
def screen():
    c = new(24, 16)
    for k in range(3):
        x = k * 8; c.rect(x, 1 - k % 2 + 0, x + 7, 14 - k % 2, 0, 3); 
    c.line(3, 10, 12, 4, 2); c.line(12, 4, 20, 9, 2); c.disc(18, 4, 1.6, 3); c.hl(2, 21, 11, 1); return c
def f_parquet(x, y):                                              # large lozenges
    x, y = x % 32, y % 32; d = abs(x - 16) + abs(y - 16)
    return 2 if d == 16 else 0 if d < 5 else 1
def w_stucco(x, y):                                             # panels in thin gold mouldings above a wainscot
    if y == 2 or y == 16: return 2
    if y > 16: return 1
    k = x % 40
    return 1 if (k in (2, 37) and 4 <= y <= 14) or (y in (4, 14) and 2 <= k <= 37) else 0
def coat():                                                     # the family's arms: P -> Q
    c = new(40, 18); c.poly([(3, 1), (36, 1), (36, 10), (20, 17), (19, 17), (3, 10)], 3, 3); c.poly([(5, 2), (34, 2), (34, 9), (20, 15), (19, 15), (5, 9)], None, 0)
    c.text(9, 5, 'P', 0); c.hl(15, 23, 7, 0); c.px(22, 6, 0); c.px(22, 8, 0); c.px(21, 5, 0); c.px(21, 9, 0); c.text(27, 5, 'Q', 0); return c
def chandelier():
    c = new(32, 18); c.vl(15, 0, 6, 3); c.vl(16, 0, 6, 3); c.poly([(2, 9), (29, 9), (22, 14), (9, 14)], 1, 3); c.rect(13, 5, 18, 9, 0, 3); c.disc(15.5, 15.5, 1.8, 0, 3)
    for x in (2, 8, 22, 28): c.rect(x, 5, x + 1, 9, 0, 3); c.vl(x, 3, 4, 2); c.vl(x + 1, 2, 4, 3)
    for x in range(5, 28, 4): c.px(x, 11, 0); c.px(x + 1, 12, 3)
    return c
def mirror():
    c = new(16, 20); c.disc(7.5, 9.5, 7, 2, 3, 9); c.disc(7.5, 9.5, 4.6, 0, 3, 6.6); c.line(5, 11, 9, 6, 1); c.line(6, 13, 10, 8, 1); return c
def portrait():                                                 # an ancestor, in a heavy frame
    c = new(16, 20); c.rect(0, 0, 15, 19, 2, 3); c.rect(2, 2, 13, 17, 1, 3); c.disc(7.5, 7.5, 2.6, 0, 3); c.poly([(4, 17), (4, 13), (6, 11), (9, 11), (11, 13), (11, 17)], 3, 3); c.hl(5, 10, 4, 3); c.px(7, 13, 0); c.px(8, 14, 0); return c
def grand_window():
    c = new(32, 20); c.rect(0, 0, 31, 2, 2, 3); c.rect(9, 2, 22, 19, 1, 3); c.vl(15, 3, 18, 3); c.vl(16, 3, 18, 3); c.hl(10, 21, 9, 3)
    for k in (0, 1): c.line(11, 7 - k, 13, 5 - k, 0); c.line(18, 16 - k, 20, 14 - k, 0)
    c.poly([(1, 2), (11, 2), (9, 8), (5, 12), (5, 19), (1, 19)], 2, 3); c.poly([(30, 2), (20, 2), (22, 8), (26, 12), (26, 19), (30, 19)], 2, 3)
    c.line(5, 4, 3, 17, 3); c.line(26, 4, 28, 17, 3); c.hl(1, 5, 12, 0); c.hl(26, 30, 12, 0); return c
def armchair():
    c = new(16, 24); c.poly([(3, 3), (7, 0), (8, 0), (12, 3), (12, 14), (3, 14)], 2, 3); c.rect(5, 4, 10, 12, 1, 3); c.rect(1, 10, 3, 18, 0, 3); c.rect(12, 10, 14, 18, 0, 3); c.rect(3, 13, 12, 17, 1, 3); c.hl(4, 11, 14, 0)
    c.rect(1, 18, 14, 20, 0, 3); legs(c, (2, 13), 21, 23); c.px(1, 23, 3); c.px(14, 23, 3); return c
def settee():
    c = new(32, 16); c.poly([(2, 8), (4, 2), (11, 1), (16, 0), (20, 1), (27, 2), (29, 8)], 2, 3); c.rect(4, 7, 27, 10, 1, 3); c.hl(5, 26, 8, 0); c.rect(1, 5, 4, 11, 0, 3); c.rect(27, 5, 30, 11, 0, 3)
    for x in (9, 15, 21): c.px(x, 4, 0); c.px(x + 1, 4, 3)
    legs(c, (2, 3, 15, 16, 28, 29), 11, 14); drop(c, 4, 28, 15); return c
def piano():
    c = new(32, 24); c.poly([(2, 9), (8, 0), (27, 3), (29, 9)], 3, 3); c.line(9, 2, 25, 5, 1); c.rect(1, 9, 30, 14, 3, 3); c.hl(3, 28, 9, 1); c.rect(3, 11, 21, 14, 0, 3)
    for x in range(5, 21, 2): c.vl(x, 11, 12, 3)
    legs(c, (3, 4, 27, 28), 15, 22); c.vl(15, 15, 20, 3); c.hl(13, 17, 20, 3); drop(c, 3, 29, 23); return c
def candelabrum():
    c = new(16, 24); c.vl(7, 5, 20, 3); c.vl(8, 5, 20, 3); c.hl(2, 13, 9, 3); c.hl(4, 11, 12, 3); c.vl(2, 7, 9, 3); c.vl(13, 7, 9, 3); c.rect(3, 20, 12, 22, 1, 3)
    for x, y in ((2, 3), (7, 1), (12, 3)): c.rect(x, y + 1, x + 1, y + 4, 0, None); c.vl(x - 1, y + 1, y + 4, 3); c.vl(x + 2, y + 1, y + 4, 3); c.hl(x, x + 1, y, 3); c.px(x, y - 1, 2)
    return c
def vase():
    c = new(16, 24); c.rect(5, 0, 10, 2, 0, 3); c.rect(6, 2, 9, 4, 0, 3); c.disc(7.5, 9, 5.4, 0, 3); c.hl(4, 11, 8, 2); c.hl(4, 11, 10, 2); c.px(6, 9, 3); c.px(9, 9, 3); c.rect(5, 13, 10, 15, 0, 3); c.rect(2, 15, 13, 23, 1, 3); c.rect(4, 17, 11, 21, 0, 2); return c

def banner(sym='+'):
    c = new(16, 20); c.hl(0, 15, 0, 3); c.poly([(1, 1), (14, 1), (14, 18), (8, 14), (1, 18)], 2, 3)
    if sym == '+': c.rect(7, 3, 8, 11, 0, None); c.rect(4, 6, 11, 7, 0, None)
    return c
def shield():
    c = new(16, 18); c.line(1, 1, 14, 16, 3); c.line(14, 1, 1, 16, 3); c.poly([(3, 3), (12, 3), (12, 9), (8, 14), (3, 9)], 0, 3); c.vl(7, 4, 12, 2); c.vl(8, 4, 12, 2); c.hl(4, 11, 7, 2); return c
def torch():
    c = new(8, 18); c.poly([(3, 0), (6, 5), (5, 8), (2, 8), (1, 5)], 0, 3); c.px(3, 6, 1); c.px(4, 5, 1); c.rect(1, 8, 6, 10, 2, 3); c.rect(3, 11, 4, 16, 3, None); return c
def slit():
    c = new(8, 16); c.poly([(2, 0), (5, 0), (7, 2), (7, 15), (0, 15), (0, 2)], 3, 3); c.vl(3, 3, 12, 1); c.vl(4, 3, 12, 1); return c
def armour():
    c = new(16, 24); c.poly([(5, 1), (10, 1), (11, 6), (4, 6)], 0, 3); c.hl(5, 10, 4, 3); c.rect(3, 7, 12, 14, 0, 3); c.vl(7, 8, 13, 1); c.rect(1, 8, 3, 14, 1, 3); c.rect(12, 8, 14, 14, 1, 3)
    c.rect(4, 14, 7, 20, 0, 3); c.rect(8, 14, 11, 20, 0, 3); c.rect(2, 20, 13, 23, 2, 3); c.vl(15, 1, 20, 3); return c
def chest():
    c = new(16, 16); c.poly([(1, 7), (3, 3), (12, 3), (14, 7)], 1, 3); c.rect(1, 7, 14, 14, 2, 3); c.rect(6, 6, 9, 10, 0, 3); c.vl(3, 8, 13, 3); c.vl(12, 8, 13, 3); return c
def rack():
    c = new(24, 16); c.hl(0, 23, 4, 3); c.hl(0, 23, 11, 3); legs(c, (0, 23), 4, 15)
    for x in (4, 10, 16): c.vl(x, 2, 15, 2); c.poly([(x, 0), (x + 2, 3), (x - 2, 3)], 0, 3)
    c.vl(20, 1, 13, 0); c.vl(21, 1, 13, 3); c.hl(18, 22, 10, 3); return c
def telescope():
    c = new(24, 24); c.poly([(1, 11), (18, 0), (22, 5), (4, 15)], 0, 3); c.poly([(2, 12), (20, 3), (22, 5), (4, 15)], 1, None); c.poly([(16, 0), (19, 0), (23, 5), (20, 7)], 2, 3); c.rect(0, 11, 3, 15, 2, 3)
    c.line(11, 12, 5, 23, 3); c.line(11, 12, 17, 23, 3); c.vl(11, 11, 21, 3); c.disc(11, 11, 1.6, 2, 3); return c
def armillary():
    c = new(16, 16); c.disc(7.5, 6, 5.8, None, 3); c.hl(2, 13, 6, 3)
    for y in range(1, 12): c.px(7 + round(2.6 * math.sqrt(max(0, 1 - ((y - 6) / 5.5) ** 2))), y, 2)
    c.disc(7.5, 6, 1.8, 0, 3); c.vl(7, 12, 13, 3); c.rect(4, 13, 11, 15, 2, 3); return c
def chart():
    c = new(32, 18); c.rect(0, 0, 31, 17, 3, 3); c.rect(1, 1, 30, 16, None, 1); pts = [(5, 12), (9, 6), (15, 9), (20, 4), (26, 7), (23, 13)]
    for a, b in zip(pts, pts[1:]): c.line(*a, *b, 2)
    for x, y in pts: c.rect(x, y, x + 1, y + 1, 0, None)
    return c
def moons():
    c = new(40, 12); c.rect(0, 0, 39, 11, 0, 3)
    for k in range(4):
        x = 6 + k * 9; c.disc(x, 5.5, 3.4, 3); c.disc(x + (0, 2, 4, 9)[k], 5.5, 3.2, 0) if k else None
        if k: c.disc(x, 5.5, 3.4, None, 3)
    return c
def desk_big(dark=False):
    c = new(32, 16); c.rect(0, 4, 31, 8, 0, 3); c.hl(1, 30, 7, 1); c.rect(1, 9, 9, 14, 1, 3); c.rect(22, 9, 30, 14, 1, 3); c.px(5, 11, 3); c.px(26, 11, 3)
    c.poly([(5, 3), (14, 1), (16, 5), (7, 6)], 0, 3); c.hl(9, 12, 3, 2); c.vl(25, 0, 3, 3); c.rect(23, 1, 27, 2, 2, 3) ; c.hl(23, 27, 4, 3); return c
def flasks():
    c = new(32, 18)
    for y in (8, 17): c.hl(0, 31, y, 3); c.hl(0, 31, y - 0, 3)
    for k, (x, y) in enumerate(((3, 8), (11, 8), (19, 8), (27, 8), (5, 17), (14, 17), (23, 17))):
        if k % 2: c.poly([(x - 1, y - 7), (x + 1, y - 7), (x + 3, y - 1), (x - 3, y - 1)], 0, 3); c.hl(x - 1, x + 1, y - 2, 2)
        else: c.disc(x, y - 3, 2.6, 0, 3); c.rect(x - 1, y - 7, x + 1, y - 5, 0, 3); c.hl(x - 1, x + 1, y - 2, 2)
    return c
def furnace():
    c = new(24, 21); c.rect(8, 0, 15, 5, 1, 3); c.poly([(3, 5), (20, 5), (23, 10), (23, 20), (0, 20), (0, 10)], 1, 3); c.poly([(6, 19), (6, 12), (9, 9), (14, 9), (17, 12), (17, 19)], 3, 3)
    c.poly([(8, 18), (9, 14), (11, 16), (12, 12), (14, 15), (16, 18)], 0, None); c.hl(9, 14, 18, 1); return c
def cauldron():
    c = new(16, 16); c.poly([(1, 4), (14, 4), (14, 10), (11, 13), (4, 13), (1, 10)], 3, 3); c.poly([(2, 4), (4, 2), (11, 2), (13, 4), (11, 6), (4, 6)], 0, 3); c.disc(6, 4, 1, 1); c.px(10, 3, 2); c.px(9, 0, 0); c.px(5, 0, 0); c.vl(3, 13, 15, 3); c.vl(12, 13, 15, 3); c.vl(3, 8, 10, 1); return c
def lab_table():
    c = new(32, 16); c.rect(0, 7, 31, 10, 1, 3); legs(c, (2, 3, 28, 29), 11, 15); c.disc(6, 3.5, 3, 0, 3); c.rect(5, 0, 7, 1, 0, 3); c.hl(4, 8, 5, 2)
    c.line(9, 2, 14, 2, 3); c.line(14, 2, 17, 5, 3); c.poly([(16, 4), (19, 4), (21, 7), (14, 7)], 0, 3); c.rect(24, 1, 27, 6, 0, 3); c.hl(25, 26, 4, 2); return c
def candles():
    c = new(16, 16); c.vl(7, 4, 13, 3); c.vl(8, 4, 13, 3); c.hl(2, 13, 7, 3)
    for x in (2, 7, 12): c.rect(x - 0, 3 if x != 7 else 1, x + 1, 6 if x != 7 else 4, 0, None); c.vl(x + 0, 1 if x != 7 else 0, 2 if x != 7 else 0, 0)
    c.rect(4, 13, 11, 15, 1, 3); return c
def rose():
    c = new(16, 16); c.disc(7.5, 7.5, 7, 0, 3); c.line(4, 4, 11, 11, 3); c.line(11, 4, 4, 11, 3); c.line(5, 4, 11, 10, 3); c.line(10, 4, 4, 10, 3); return c
def server(h=21):
    c = new(16, h); c.rect(0, 0, 15, h - 1, 3, 3); c.rect(1, 1, 14, h - 2, 2, 3)
    for y in range(3, h - 3, 3): c.hl(3, 9, y, 3); c.px(11, y, 0); c.px(13, y, 0 if y % 2 else 1)
    return c
def wallscreen():
    c = new(32, 18); c.rect(0, 0, 31, 17, 1, 3); c.rect(2, 2, 29, 15, 3, 3)
    for y, a, b in ((4, 4, 12), (6, 6, 16), (8, 6, 13), (10, 4, 9), (12, 4, 15)): c.hl(a, b, y, 0)
    for i, h in enumerate((3, 5, 4, 7)): c.rect(18 + i * 3, 13 - h, 19 + i * 3, 13, 1, None)
    return c
def terminal():
    c = new(24, 16); c.rect(0, 9, 23, 11, 1, 3); legs(c, (2, 21), 12, 15); c.rect(4, 0, 15, 7, 3, 3); c.rect(4, 0, 15, 7, None, 1); c.hl(6, 10, 2, 0); c.hl(6, 12, 4, 0); c.hl(8, 11, 8, 3); c.rect(18, 4, 21, 8, 0, 3); return c
def oven():
    c = new(32, 21); c.rect(0, 2, 31, 20, 1, 3)
    for y in range(5, 20, 4):
        for x in range(2 + (y // 4 % 2) * 4, 30, 8): c.hl(x, x + 3, y, 2)
    c.rect(13, 0, 18, 2, 1, 3); c.poly([(7, 17), (7, 10), (11, 6), (20, 6), (24, 10), (24, 17)], 3, 3); c.poly([(9, 17), (11, 13), (13, 15), (15, 11), (18, 15), (20, 12), (22, 17)], 0, None); c.hl(5, 26, 17, 3); c.hl(5, 26, 18, 0); return c
def loaves():
    c = new(32, 18)
    for y in (8, 17):
        c.hl(0, 31, y, 3)
        for k in range(3 if y == 8 else 4):
            x = 2 + k * (10 if y == 8 else 8); w = 8 if y == 8 else 5; c.poly([(x, y - 1), (x, y - 3), (x + 2, y - 5), (x + w - 2, y - 5), (x + w, y - 3), (x + w, y - 1)], 1, 3); c.px(x + 2, y - 3, 0); c.px(x + w // 2 + 1, y - 3, 2)
    return c
def cake_table():
    c = new(24, 16); c.rect(1, 9, 22, 11, 0, 3); legs(c, (3, 20), 12, 15); c.rect(6, 4, 17, 9, 1, 3); c.rect(6, 3, 17, 5, 0, 3); c.rect(9, 0, 14, 3, 0, 3); c.px(9, 6, 0); c.px(13, 6, 0); c.px(16, 7, 0); return c
def pies():
    c = new(32, 16); c.rect(0, 5, 31, 14, 0, 3); c.hl(1, 30, 8, 3); c.vl(10, 9, 14, 1); c.vl(21, 9, 14, 1)
    for x in (2, 12, 22): c.poly([(x, 5), (x + 1, 2), (x + 6, 2), (x + 7, 5)], 1, 3); c.px(x + 3, 3, 0); c.px(x + 5, 3, 3)
    drop(c, 1, 31, 15); return c
def pillar(h=24):
    c = new(16, h); c.rect(1, 0, 14, 3, 0, 3); c.rect(3, 3, 12, h - 4, 0, 3); c.vl(5, 4, h - 5, 1); c.vl(8, 4, h - 5, 1); c.vl(10, 4, h - 5, 1); c.vl(11, 4, h - 5, 2); c.rect(1, h - 4, 14, h - 1, 0, 3); return c
def urn():
    c = new(16, 16); c.poly([(4, 0), (11, 0), (10, 3), (13, 6), (12, 10), (9, 13), (6, 13), (3, 10), (2, 6), (5, 3)], 0, 3); c.hl(3, 12, 6, 3); c.hl(4, 11, 8, 2); c.hl(5, 10, 3, 3); c.rect(4, 13, 11, 15, 1, 3); return c
def statue():
    c = new(16, 24); c.disc(7.5, 4, 3.4, 0, 3); c.poly([(4, 8), (11, 8), (13, 16), (2, 16)], 0, 3); c.line(6, 9, 5, 15, 1); c.line(9, 9, 10, 15, 1); c.rect(1, 16, 14, 18, 0, 3); c.rect(2, 18, 13, 23, 1, 3); return c
def altar(t):                                                   # primes; the spaces are narrow
    c = new(32, 16); c.rect(0, 3, 31, 6, 0, 3); c.rect(3, 6, 28, 14, 0, 3); ps = t.split(); x = 16 - (sum(map(text_w, ps)) + 3 * len(ps) - 3) // 2
    for p in ps: c.text(x, 8, p); x += text_w(p) + 3
    c.poly([(14, 3), (15, 0), (17, 0), (18, 3)], 1, 3); drop(c, 3, 30, 15); return c
def niche():
    c = new(16, 12); c.poly([(1, 11), (1, 4), (4, 0), (11, 0), (14, 4), (14, 11)], 2, 3); c.disc(7.5, 4, 2, 0); c.poly([(5, 11), (6, 6), (9, 6), (10, 11)], 0, None); return c

THEMES = [
 dict(name='school', floor=f_planks(), wall=w_plain, road=(0, 2), hang=[board(['2+2=4']), clock(), shelf_books(), win(), board(['a+0=a'], 40), shelf_books()], stand=[(desk(), 7), (globe(), 1), (books(), 2), (lectern(), 1)]),
 dict(name='hospital', floor=f_check(0, 1), wall=w_tile, road=(0, 3), hang=[cross(), eyechart(), win(), cabinet(), clock(), win()], stand=[(bed(), 5), (drip(), 3), (monitor(), 2), (curtain(), 2)]),
 dict(name='mill', floor=f_planks(1, 2), wall=w_board, road=(0, 3), hang=[cog(), win(), rope()], stand=[(sack(), 6), (stone(), 2), (barrel(), 3), (crate(), 2)]),
 dict(name='dojo', floor=f_tatami, wall=w_shoji, road=(0, 3), hang=[scroll(), None, lantern(), None, scroll_wide(), None, lantern(), None], stand=[(table_low(), 3), (drum(), 2), (cushion(), 6), (screen(), 3)]),
 dict(name='palace', floor=f_parquet, wall=w_stucco, road=(0, 3), hang=[coat(), grand_window(), portrait(), chandelier(), mirror(), grand_window(), portrait()], stand=[(settee(), 3), (armchair(), 3), (piano(), 0.6), (candelabrum(), 4), (vase(), 3)]),
 dict(name='castle', floor=f_flags(1, 2), wall=w_brick(1, 2), road=(0, 3), hang=[banner(), torch(), shield(), torch(), banner(), slit(), torch()], stand=[(armour(), 4), (chest(), 2), (barrel(), 2), (rack(), 3)]),
 dict(name='observatory', floor=f_planks(2, 3), wall=w_panel, road=(0, 3), hang=[win(True, 32, 16), chart(), moons(), shelf_books(), win(True, 32, 16), clock()], stand=[(telescope(), 5), (armillary(), 3), (desk_big(), 3), (books(), 3)]),
 dict(name='laboratory', floor=f_flags(2, 3), wall=w_brick(2, 3), road=(0, 3), hang=[flasks(), torch(), furnace(), rose(), shelf_books(), torch()], stand=[(cauldron(), 3), (lab_table(), 4), (candles(), 4), (barrel(), 2), (books(), 2)]),
 dict(name='computers', floor=lambda x, y: 2, wall=w_dark, road=(0, 3), hang=[server(), server(), server(), wallscreen(), server(), server()], stand=[(P.CHIP, 4), (P.CAPACITOR, 5), (P.LED, 5), (terminal(), 3), (server(24), 3)]),
 dict(name='bakery', floor=f_check(1, 0), wall=w_tile, road=(0, 3), hang=[x for p in (('1', 'n'), ('n', '0'), ('n', 'n!')) for x in (oven(), loaves(), divides(*p), win(), loaves())], stand=[(cake_table(), 4), (pies(), 4), (sack(), 4), (barrel(), 2)]),
 dict(name='temple', floor=f_marble, wall=w_marble, road=(1, 3), hang=[niche(), None], low=9, stand=[(pillar(), 6), (urn(), 4), (statue(), 3), ((altar('2 3 5'), altar('7 11 13'), altar('17 19')), 2)]),
]
