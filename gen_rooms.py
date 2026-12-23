"""The rooms of the hero's house: hall, library, trophy room. Each is drawn as a 160 x 120 picture, cut into tiles, and
written with a code map (what is solid, what can be looked at, where the doors are) to gb/roomdata.c (bank 52)."""
import re
src = open('gfx.py').read()
ns = {}; exec(src[src.index('GRASS = '):src.index('def bricks(')], ns)
Cv, enc_rows, FONT3 = ns['Cv'], ns['enc_rows'], ns['FONT3']
FONT3.update({'T': ["###", ".#.", ".#.", ".#.", ".#."], 'E': ["###", "#..", "##.", "#..", "###"], 'D': ["##.", "#.#", "#.#", "#.#", "##."],
              'Y': ["#.#", "#.#", ".#.", ".#.", ".#."], 'U': ["#.#", "#.#", "#.#", "#.#", "###"], 'M': ["#.#", "###", "#.#", "#.#", "#.#"]})
RW, RH = 20, 15
BORDER = int(re.search(r'#define MT_BORDER (\d+)', open('gb/world_gfx.h').read()).group(1))

def shell(wall_rows=4):
    """back wall with a skirting board, side walls, plank floor, a doorway in the front wall"""
    c = Cv(160, 120); wh = wall_rows * 8
    c.rect(0, 0, 159, 119, 1, None)
    for y in range(wh, 120):
        k = (y - wh) // 8
        if (y - wh) % 8 == 7: c.hline(0, 159, y, 2)
        else:
            for x in range((k * 40) % 64 + 12, 160, 64): c.px(x, y, 2)
    c.rect(0, 0, 159, wh - 1, 0, None)
    for x in range(4, 160, 8): c.vline(x, 0, wh - 5, 1)                       # wallpaper stripes
    c.rect(0, wh - 4, 159, wh - 1, 2, None); c.hline(0, 159, wh - 5, 3); c.hline(0, 159, wh - 1, 3)
    c.rect(0, 0, 159, 2, 3, None)
    c.rect(0, 0, 6, 119, 2, None); c.vline(7, 0, 119, 3); c.rect(153, 0, 159, 119, 2, None); c.vline(152, 0, 119, 3)
    c.rect(0, 112, 159, 119, 2, None); c.hline(7, 152, 112, 3)                # front wall
    c.rect(68, 112, 91, 119, 0, None); c.vline(67, 112, 119, 3); c.vline(92, 112, 119, 3)
    c.rect(70, 104, 89, 111, 0, 3); c.rect(72, 106, 87, 109, 2, None)         # mat
    m = [['#' if y < wall_rows or x in (0, 19) or y == 14 else '.' for x in range(RW)] for y in range(RH)]
    m[14][9] = m[14][10] = 'X'
    m[14][8] = m[14][11] = '#'
    return c, m
def solid(m, x0, y0, x1, y1, ch='#'):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1): m[y][x] = ch
def plant(c, x, y):
    c.rect(x + 3, y + 10, x + 12, y + 15, 2, 3)
    for dx, dy in ((0, 4), (4, 1), (8, 1), (11, 4), (4, 6), (8, 6)): c.circle(x + 2 + dx, y + 2 + dy, 2, 1, 3)
def sign(c, x0, x1, y, t): c.rect(x0, y, x1, y + 8, 0, 3); c.text(x0 + (x1 - x0 + 2 - 4 * len(t)) // 2 + 1, y + 2, t)

def hall():
    c, m = shell(4)
    for x, t, code in ((24, 'LIBRARY', 'L'), (104, 'TROPHIES', 'T')):
        c.rect(x, 10, x + 31, 31, 3, 3); c.rect(x + 3, 13, x + 28, 31, 2, 3)   # an open doorway with light behind it
        c.rect(x + 6, 16, x + 25, 31, 1, None); c.rect(x + 9, 20, x + 22, 31, 0, None)
        sign(c, x - 2, x + 33, 2, t)
        solid(m, x // 8 + 1, 3, x // 8 + 2, 3, code)
    c.rect(65, 6, 94, 22, 1, 3); c.rect(67, 8, 92, 20, 0, 2)                   # a picture: 1 + 1 = 2
    c.text(71, 12, '1+1=2', 3)
    c.rect(56, 56, 103, 87, 0, 3); c.rect(58, 58, 101, 85, 1, 2); c.rect(62, 62, 97, 81, 0, 2)      # rug
    c.circle(79, 71, 6, 1, 3); c.circle(79, 71, 2, 3, 3)
    for x, y in ((8, 32), (136, 32), (8, 92), (136, 92)): plant(c, x, y); solid(m, x // 8, y // 8, x // 8 + 1, y // 8 + 1)
    return c, m

def books(c, x0, x1, y, seed):
    """one shelf board with books standing on it"""
    c.hline(x0, x1, y + 9, 3)
    x = x0; k = seed
    while x < x1 - 1:
        w = 2 + (k * 7 + 3) % 3; h = 5 + (k * 5) % 4; f = (0, 1, 2, 1, 0, 2)[k % 6]
        if x + w > x1: break
        c.rect(x, y + 9 - h, x + w, y + 8, f, 3); x += w; k += 1
def library():
    c, m = shell(5)
    for x0, x1, t, code, s in ((16, 71, 'TACTICS', 'a', 1), (88, 143, 'THEOREMS', 'b', 4)):
        c.rect(x0, 4, x1, 43, 2, 3); c.rect(x0 + 2, 13, x1 - 2, 41, 0, 3)
        sign(c, x0 + 6, x1 - 6, 4, t)
        for k in range(3): books(c, x0 + 3, x1 - 3, 13 + k * 9, s + 5 * k)
        solid(m, x0 // 8, 0, x1 // 8, 5, code)
    X, Y = 96, 80                                                               # a reading table with an open book and a lamp
    c.rect(X, Y, X + 47, Y + 15, 0, 3); c.rect(X + 2, Y + 2, X + 45, Y + 13, 1, 1)
    c.vline(X + 2, Y + 16, Y + 23, 3); c.vline(X + 45, Y + 16, Y + 23, 3); c.hline(X, X + 47, Y + 17, 3)
    c.rect(X + 14, Y + 3, X + 23, Y + 10, 0, 3); c.rect(X + 23, Y + 3, X + 32, Y + 10, 0, 3)
    for y in (5, 7, 9): c.hline(X + 16, X + 21, Y + y, 2); c.hline(X + 25, X + 30, Y + y, 2)
    c.circle(X + 39, Y + 5, 3, 0, 3); c.vline(X + 39, Y + 8, Y + 11, 3); c.hline(X + 37, X + 41, Y + 11, 3)
    solid(m, X // 8, Y // 8, X // 8 + 5, Y // 8 + 2)
    plant(c, 8, 92); solid(m, 1, 11, 2, 13); plant(c, 136, 44); solid(m, 17, 6, 18, 7)
    return c, m

SPOTS = [(1 + 3 * k, 1) for k in range(6)] + [(3 + 3 * k, 7) for k in range(5)]        # where each world's medal hangs (tiles)
def trophies():
    c, m = shell(5)
    c.rect(8, 7, 151, 32, 0, 3)                                                 # the wall case
    solid(m, 1, 4, 18, 4)
    c.rect(8, 33, 151, 39, 2, 3); c.hline(9, 150, 34, 1)
    c.rect(23, 55, 144, 80, 0, 3); c.rect(23, 80, 144, 90, 2, 3); c.hline(24, 143, 81, 1)      # the glass case in the room
    for x in range(44, 140, 24): c.vline(x + 3, 83, 88, 3)
    for i, (x, y) in enumerate(SPOTS): solid(m, x, y, x + 2, y + 2, chr(97 + i))
    for x, y in SPOTS[6:]: solid(m, x, 10, x + 2, 11, m[y][x])
    for x, y in SPOTS[:6]: solid(m, x, 4, x + 2, 4, m[y][x])
    solid(m, 3, 6, 17, 6)
    return c, m

rooms = [hall(), library(), trophies()]
MAXT = 0
with open('gb/roomdata.c', 'w') as f:
    f.write('#pragma bank 52\n/* generated by gen_rooms.py: the rooms of the house (tiles, cells, and what is where) */\n#include <stdint.h>\n')
    f.write('/* tile slots 24.. in the order the pictures use them, leaving out the line above the text */\n')
    slots = [s for s in range(24, 256) if s != BORDER]
    counts = []
    for r, (c, m) in enumerate(rooms):
        uniq, cells = [], []
        for ty in range(RH):
            for tx in range(RW):
                if r == 2 and any(x <= tx < x + 3 and y <= ty < y + 3 for x, y in SPOTS): cells.append(0); continue
                t = enc_rows([[max(v, 0) for v in c.p[ty * 8 + y][tx * 8:tx * 8 + 8]] for y in range(8)])
                if t not in uniq: uniq.append(t)
                cells.append(slots[uniq.index(t)])
        counts.append(len(uniq))
        f.write(f'static const uint8_t px{r}[] = {{\n' + ''.join(','.join(map(str, t)) + ',\n' for t in uniq) + '};\n')
        f.write(f'static const uint8_t cells{r}[300] = {{' + ','.join(map(str, cells)) + '};\n')
        f.write(f'static const char code{r}[] = "' + ''.join(''.join(row) for row in m) + '";\n')
    f.write('const uint8_t *const room_px[3] = {px0, px1, px2};\nconst uint8_t room_nt[3] = {' + ','.join(map(str, counts)) + '};\n')
    f.write('const uint8_t *const room_cells[3] = {cells0, cells1, cells2};\nconst char *const room_code[3] = {code0, code1, code2};\n')
    f.write('const uint8_t medal_x[11] = {' + ','.join(str(x) for x, _ in SPOTS) + '};\nconst uint8_t medal_y[11] = {' + ','.join(str(y) for _, y in SPOTS) + '};\n')
print('room tiles', counts, 'free for medals', len(slots) - counts[2])
assert len(slots) - counts[2] >= 9 * 12 and max(counts) <= len(slots)

from PIL import Image
import gen_medals as GM
PAL = [(224, 248, 208), (136, 192, 112), (52, 104, 86), (8, 24, 32)]
im = Image.new('RGB', (490, 120))
for r, (c, m) in enumerate(rooms):
    for y in range(120):
        for x in range(160): im.putpixel((r * 165 + x, y), PAL[max(c.p[y][x], 0)])
for i, (tx, ty) in enumerate(SPOTS):
    for y, row in enumerate(GM.medal(i, 24) if i not in (5, 9) else GM.empty(24)):
        for x, v in enumerate(row): im.putpixel((330 + tx * 8 + x, ty * 8 + y), PAL[v])
im.resize((1960, 480), 0).save('shots/rooms.png')
