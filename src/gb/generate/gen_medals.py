"""The eleven world medals: 24 x 24 px for the trophy room and 48 x 48 px for the award screen, in the four shades of
the Game Boy, drawn as shapes (coordinates in a 48 x 48 box) and written to src/gb/generated/medals.c (bank 56)."""
import math
from PIL import Image, ImageDraw
SS = 8                                     # supersampling
W0, W1, W2, W3 = 255, 170, 85, 0           # white, light grey, dark grey, black

class Pen:
    def __init__(self, size):
        self.k = size / 48 * SS; self.size = size
        self.im = Image.new('L', (size * SS, size * SS), W0); self.d = ImageDraw.Draw(self.im)
    def p(self, pts): return [(x * self.k, y * self.k) for x, y in pts]
    def poly(self, pts, fill): self.d.polygon(self.p(pts), fill=fill)
    def disc(self, cx, cy, r, fill): self.d.ellipse(self.p([(cx - r, cy - r), (cx + r, cy + r)]), fill=fill)
    def rect(self, x0, y0, x1, y1, fill): self.d.rectangle([v * self.k - (i > 1) for i, v in enumerate((x0, y0, x1, y1))], fill=fill)
    def line(self, pts, w, fill):
        self.d.line(self.p(pts), fill=fill, width=round(w * self.k), joint='curve')
        for x, y in pts: self.disc(x, y, w / 2, fill)
    def grid(self):
        g = self.im.reduce(SS)
        return [[(3 if v < 50 else 2 if v < 128 else 1 if v < 205 else 0) for v in (g.getpixel((x, y)) for x in range(self.size))] for y in range(self.size)]

CX, CY = 24, 31
def star(n, r0, r1, a0=-math.pi / 2):
    return [(CX + (r0 if i % 2 == 0 else r1) * math.cos(a0 + i * math.pi / n), CY + (r0 if i % 2 == 0 else r1) * math.sin(a0 + i * math.pi / n)) for i in range(2 * n)]
def ngon(n, r, a0=-math.pi / 2): return [(CX + r * math.cos(a0 + 2 * i * math.pi / n), CY + r * math.sin(a0 + 2 * i * math.pi / n)) for i in range(n)]
def ribbon(d, a, b):
    d.poly([(10, 0), (20, 0), (28, 17), (18, 17)], W3); d.poly([(28, 0), (38, 0), (30, 17), (20, 17)], W3)
    d.poly([(30, 2), (35, 2), (27.5, 17), (22, 17)], b); d.poly([(13, 2), (18, 2), (26, 17), (21, 17)], a)
def round_medal(d, r=16, rim=W1, face=W0):
    d.disc(CX, CY, r, W3); d.disc(CX, CY, r - 2, rim); d.disc(CX, CY, r - 4, W3); d.disc(CX, CY, r - 5.4, face)
def shaped(d, f, face=W0, rim=W1):
    """f(r): the outline at size r"""
    d.poly(f(17), W3); d.poly(f(14.6), rim); d.poly(f(11.6), W3); d.poly(f(10), face)
def shield(r):
    k = r / 16
    return [(CX - 14 * k, CY - 14 * k), (CX + 14 * k, CY - 14 * k), (CX + 14 * k, CY + 2 * k), (CX + 8 * k, CY + 11 * k), (CX, CY + 16.5 * k), (CX - 8 * k, CY + 11 * k), (CX - 14 * k, CY + 2 * k)]
def plus(d, r, w, c=W3): d.rect(CX - r, CY - w / 2, CX + r, CY + w / 2, c); d.rect(CX - w / 2, CY - r, CX + w / 2, CY + r, c)
def times(d, r, w, c=W3): d.line([(CX - r, CY - r), (CX + r, CY + r)], w, c); d.line([(CX - r, CY + r), (CX + r, CY - r)], w, c)

def tutorial(d):
    round_medal(d)
    d.poly([(15, 26), (23, 28.5), (23, 38), (15, 35.5)], W3); d.poly([(33, 26), (25, 28.5), (25, 38), (33, 35.5)], W3)      # an open book
    d.poly([(16.6, 28), (22, 29.8), (22, 36.2), (16.6, 34.4)], W0); d.poly([(31.4, 28), (26, 29.8), (26, 36.2), (31.4, 34.4)], W0)
    d.disc(CX, 25, 1.6, W2)
def addition(d): round_medal(d); plus(d, 7, 4)
def multiplication(d):                      # a flower of eight equal petals
    for r, c in ((5.6, W3), (3.8, W1)):
        for i in range(8): d.disc(CX + 11 * math.cos(i * math.pi / 4), CY + 11 * math.sin(i * math.pi / 4), r, c)
    d.disc(CX, CY, 10.6, W3); d.disc(CX, CY, 9.2, W0); times(d, 4.4, 3.4)
def power(d):                               # Claude, who proves Fermat: a small friendly machine of our own design
    round_medal(d)
    d.line([(24, 23), (24, 18.5)], 1.8, W3); d.disc(24, 17.6, 2.2, W3)                                          # antenna
    d.rect(12.6, 28, 15.6, 34, W3); d.rect(32.4, 28, 35.4, 34, W3)                                              # ears
    d.rect(15.5, 22, 32.5, 39, W3); d.rect(14.5, 23.5, 33.5, 37.5, W3); d.rect(16.6, 24.2, 31.4, 36.8, W0)      # head
    d.rect(18.8, 26.6, 21.8, 31, W3); d.rect(26.2, 26.6, 29.2, 31, W3)                                          # eyes
    d.line([(20, 33), (22, 34.6), (26, 34.6), (28, 33)], 1.5, W3)                                               # a smile
def implication(d): shaped(d, lambda r: ngon(6, r, 0)); d.line([(17.5, CY), (29, CY)], 3.4, W3); d.poly([(26, CY - 6), (33, CY), (26, CY + 6)], W3)
def advadd(d): shaped(d, shield, face=W1); plus(d, 7, 4.4); plus(d, 5.2, 1.3, W0)
def ineq(d):                                # the night sky: a crescent, stars, and ≤
    round_medal(d, rim=W1, face=W2)
    d.line([(28.5, 22.5), (19, 27), (28.5, 31.5)], 2.6, W0); d.line([(19, 37), (28.5, 37)], 2.6, W0)
def advmul(d):
    d.poly(star(8, 17.5, 12.5), W3); d.poly(star(8, 14.6, 10.8), W1); d.disc(CX, CY, 9.8, W3); times(d, 4.3, 3.4, W0)
def algorithm(d):                           # a computer chip with its pins
    for k in (-9, -3, 3, 9):
        d.rect(CX + k - 1.5, CY - 17, CX + k + 1.5, CY + 17, W3); d.rect(CX - 17, CY + k - 1.5, CX + 17, CY + k + 1.5, W3)
    d.rect(CX - 13.5, CY - 13.5, CX + 13.5, CY + 13.5, W3); d.rect(CX - 11.6, CY - 11.6, CX + 11.6, CY + 11.6, W1)
    d.rect(CX - 6.5, CY - 6.5, CX + 6.5, CY + 6.5, W3); d.rect(CX - 4.5, CY - 4.5, CX + 4.5, CY + 4.5, W0); d.rect(CX - 2, CY - 2, CX + 2, CY + 2, W3)
def divisibility(d):                        # a cake cut into equal slices, one of them served
    d.disc(CX, CY, 16, W3); d.disc(CX, CY, 14, W1)
    for i in range(6):
        a = i * math.pi / 3; d.line([(CX, CY), (CX + 14 * math.cos(a), CY + 14 * math.sin(a))], 1.7, W3)
        b = a + math.pi / 6; d.disc(CX + 9.5 * math.cos(b), CY + 9.5 * math.sin(b), 2.2, W3)
    a = -math.pi / 3
    d.poly([(CX, CY), (CX + 14.4 * math.cos(a), CY + 14.4 * math.sin(a)), (CX + 16.4 * math.cos(a / 2), CY + 16.4 * math.sin(a / 2)), (CX + 14.4, CY)], W0)
    d.line([(CX, CY), (CX + 14 * math.cos(a), CY + 14 * math.sin(a))], 1.7, W3); d.line([(CX, CY), (CX + 14, CY)], 1.7, W3)
def prime(d):                               # an unbreakable gem
    top, mid, bot = 19, 26.5, 47
    d.poly([(13, top), (35, top), (41.5, mid), (24, bot), (6.5, mid)], W3)
    d.poly([(14.5, top + 2), (33.5, top + 2), (38, mid - .6), (10, mid - .6)], W1); d.poly([(10, mid + 1), (17, mid + 1), (23, bot - 4)], W1)
    d.poly([(18.6, mid + 1), (29.4, mid + 1), (24, bot - 4)], W0); d.poly([(31, mid + 1), (38, mid + 1), (25, bot - 4)], W2)
    d.poly([(20, top + 2), (28, top + 2), (31, mid - .6), (17, mid - .6)], W0); d.line([(20, top + 1), (17.5, mid)], 1.2, W3); d.line([(28, top + 1), (30.5, mid)], 1.2, W3)
MEDALS = [(tutorial, W0, W1), (addition, W1, W2), (multiplication, W0, W2), (power, W2, W1), (implication, W1, W0), (advadd, W2, W0),
          (ineq, W2, W2), (advmul, W1, W1), (algorithm, W2, W1), (divisibility, W0, W1), (prime, W2, W0)]
def medal(i, size):
    d = Pen(size); fn, a, b = MEDALS[i]; ribbon(d, a, b); fn(d); return d.grid()
def empty(size):
    d = Pen(size)
    for k in range(20):
        a = k * math.pi / 10; d.disc(CX + 14 * math.cos(a), CY + 14 * math.sin(a), 1.5, W2)
    d.rect(22, 6, 26, 10, W2); d.line([(24, 10), (24, 16)], 1.5, W1)
    return d.grid()
def tiles(g):
    out = []
    for ty in range(0, len(g), 8):
        for tx in range(0, len(g), 8):
            for y in range(8):
                r = g[ty + y][tx:tx + 8]
                out += [sum((v & 1) << (7 - i) for i, v in enumerate(r)), sum((v >> 1) << (7 - i) for i, v in enumerate(r))]
    return out
if __name__ == '__main__':
    small = [medal(i, 24) for i in range(11)] + [empty(24)]; big = [medal(i, 48) for i in range(11)]
    with open('src/gb/generated/medals.c', 'w') as f:
        f.write('#pragma bank 16\n/* generated by gen_medals.py: medals of 3 x 3 tiles (the last: an empty place) and of 6 x 6 tiles */\n#include <stdint.h>\n')
        for nm, gs in (('medal_small', small), ('medal_big', big)):
            f.write(f'const uint8_t {nm}[{len(gs)}][{len(tiles(gs[0]))}] = {{\n' + ''.join('{' + ','.join(map(str, tiles(g))) + '},\n' for g in gs) + '};\n')
    PAL = [(224, 248, 208), (136, 192, 112), (52, 104, 86), (8, 24, 32)]
    im = Image.new('RGB', (12 * 52, 80), (136, 192, 112))
    for i, g in enumerate(big + small):
        x0, y0 = ((i % 11) * 52 + 2, 2) if i < 11 else ((i - 11) * 52 + 14, 54)
        for y, r in enumerate(g):
            for x, v in enumerate(r): im.putpixel((x0 + x, y0 + y), PAL[v])
    im.resize((im.width * 3, im.height * 3), 0).save('shots/medals.png')
