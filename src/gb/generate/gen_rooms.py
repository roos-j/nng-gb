"""The rooms of the hero's house: hall, library, trophy room, in the house style of src/art/px.py. Each is drawn as a
160 x 120 picture, cut into tiles, and written with a code map (what is solid, what can be looked at, where the doors
are) to src/gb/generated/roomdata.c (bank 52)."""
import re
from src.art.px import Cv, sprite, tiles_of, FONT3, PAL
FONT3.setdefault('U', ["#.#", "#.#", "#.#", "#.#", "###"])
RW, RH = 20, 15
BORDER = int(re.search(r'#define MT_BORDER (\d+)', open('src/gb/generated/mapgfx.h').read()).group(1))

def shell(wall_rows=4):
    """back wall with a skirting board, side walls, plank floor, a doorway in the front wall"""
    c = Cv(160, 120, 1); wh = wall_rows * 8
    c.rect(0, 0, 159, 119, 1, None)
    for y in range(wh, 120):
        k = (y - wh) // 8
        if (y - wh) % 8 == 7: c.hl(0, 159, y, 2)
        else:
            for x in range((k * 40) % 64 + 12, 160, 64): c.px(x, y, 2)
    c.rect(0, 0, 159, wh - 1, 0, None)
    for x in range(4, 160, 8): c.vl(x, 0, wh - 5, 1)                       # wallpaper stripes
    c.rect(0, wh - 4, 159, wh - 1, 2, None); c.hl(0, 159, wh - 5, 3); c.hl(0, 159, wh - 1, 3)
    c.rect(0, 0, 159, 2, 3, None)
    c.rect(0, 0, 6, 119, 2, None); c.vl(7, 0, 119, 3); c.rect(153, 0, 159, 119, 2, None); c.vl(152, 0, 119, 3)
    c.hl(8, 151, wh, 2); c.hl(8, 151, wh + 1, 2); c.vl(8, wh, 111, 2); c.vl(9, wh, 111, 2)      # the walls' shadow on the floor
    c.vl(5, 0, 119, 1); c.vl(154, 0, 119, 1)
    c.rect(0, 112, 159, 119, 2, None); c.hl(7, 152, 112, 3); c.hl(5, 154, 114, 1)     # front wall
    c.rect(68, 112, 91, 119, 0, None); c.vl(67, 112, 119, 3); c.vl(92, 112, 119, 3)
    c.rect(70, 104, 89, 111, 0, 3); c.rect(72, 106, 87, 109, 2, None)         # mat
    m = [['#' if y < wall_rows or x in (0, 19) or y == 14 else '.' for x in range(RW)] for y in range(RH)]
    for x in range(8, 12): m[14][x] = 'X'
    return c, m
def solid(m, x0, y0, x1, y1, ch='#'):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1): m[y][x] = ch
PLANT = sprite('''
     ##  ##     
   ##--##--##   
  #----##----#  
 #--.--##-.--+# 
 #-.--#--#---+# 
  #--#-..-#-+#  
 ##-#-.---+#+## 
#--##-----+##-+#
#-.--#---+#--++#
 #----+#+#--++# 
  ##+++##+++##  
   ##########   
   #.------+#   
    #.---++#+   
    #.---++#++  
     ######++   
''')
def plant(c, x, y): c.blit(PLANT, x, y)
def sign(c, x0, x1, y, t): c.rect(x0, y, x1, y + 8, 0, 3); w = sum(len(FONT3[k][0]) + 1 for k in t) - 1; c.text(x0 + (x1 - x0 + 1 - w) // 2, y + 2, t); c.hl(x0 + 1, x1 + 1, y + 9, 3)

def basket(c, X, Y):
    """with a cushion, and a bone on it"""
    c.poly([(X + 3, Y + 6), (X + 8, Y + 1), (X + 30, Y + 1), (X + 35, Y + 6), (X + 35, Y + 12), (X + 3, Y + 12)], 2, 3)
    c.poly([(X + 7, Y + 7), (X + 11, Y + 4), (X + 27, Y + 4), (X + 31, Y + 7), (X + 29, Y + 10), (X + 9, Y + 10)], 0, 3); c.hl(X + 12, X + 26, Y + 8, 1)
    c.rect(X + 1, Y + 9, X + 37, Y + 23, 0, 3)
    for x, y in ((X + 13, Y + 14), (X + 13, Y + 17), (X + 24, Y + 14), (X + 24, Y + 17)): c.rect(x, y, x + 1, y + 1, 3, 3)
    c.rect(X + 14, Y + 15, X + 24, Y + 17, 3, 3)
def datacentre(c, X, Y):
    """three racks with their lights, cables between them, on a raised floor"""
    c.rect(X, Y + 21, X + 39, Y + 23, 1, 3)
    for k in range(3):
        x = X + 1 + 13 * k; c.rect(x, Y + (k & 1 and 0 or 2), x + 11, Y + 21, 2, 3)
        for r in range(4):
            y = Y + 4 + 4 * r; c.rect(x + 2, y, x + 9, y + 2, 3, 3)
            c.hl(x + 3, x + 8, y + 1, 1); c.hl(x + 3, x + 3 + (r * 2 + k) % 3, y + 1, 0)
    for x in (X + 13, X + 26): c.hl(x, x, Y + 8, 3); c.hl(x, x, Y + 16, 3)
def hall(dog=True):
    c, m = shell(4)
    for x, t, code in ((24, 'LIBRARY', 'L'), (104, 'TROPHIES', 'T')):
        c.rect(x, 10, x + 31, 31, 3, 3); c.rect(x + 3, 13, x + 28, 31, 2, 3)   # an open doorway with light behind it
        c.rect(x + 6, 16, x + 25, 31, 1, None); c.rect(x + 9, 20, x + 22, 31, 0, None)
        sign(c, x - 2, x + 33, 2, t)
        solid(m, x // 8, 3, x // 8 + 3, 3, code)
    c.rect(65, 6, 94, 22, 1, 3); c.rect(67, 8, 92, 20, 0, 2)                   # a picture: 1 + 1 = 2
    c.text(71, 12, '1+1=2', 3)
    c.rect(56, 56, 103, 87, 0, 3); c.rect(58, 58, 101, 85, 1, 2); c.rect(62, 62, 97, 81, 0, 2)      # rug
    c.disc(79, 71, 6, 1, 3); c.disc(79, 71, 2, 3, 3)
    for x, y in ((8, 32), (136, 32), (8, 92), (136, 92)): plant(c, x, y); solid(m, x // 8, y // 8, x // 8 + 1, y // 8 + 1)
    if not dog: return c, m
    X, Y = 112, 56; basket(c, X, Y)                         # the dog's
    solid(m, X // 8, Y // 8, X // 8 + 4, Y // 8 + 2)
    return c, m

def books(c, x0, x1, y, seed):
    """one shelf board with books standing on it"""
    c.hl(x0, x1, y + 9, 3)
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
    c.vl(X + 2, Y + 16, Y + 23, 3); c.vl(X + 45, Y + 16, Y + 23, 3); c.hl(X, X + 47, Y + 17, 3)
    c.rect(X + 14, Y + 3, X + 23, Y + 10, 0, 3); c.rect(X + 23, Y + 3, X + 32, Y + 10, 0, 3)
    for y in (5, 7, 9): c.hl(X + 16, X + 21, Y + y, 2); c.hl(X + 25, X + 30, Y + y, 2)
    c.disc(X + 39, Y + 5, 3, 0, 3); c.vl(X + 39, Y + 8, Y + 11, 3); c.hl(X + 37, X + 41, Y + 11, 3)
    solid(m, X // 8, Y // 8, X // 8 + 5, Y // 8 + 2, 'c')                       # the definitions
    plant(c, 8, 92); solid(m, 1, 11, 2, 13); plant(c, 136, 44); solid(m, 17, 6, 18, 7)
    return c, m

SPOTS = [(1 + 3 * k, 1) for k in range(6)] + [(3 + 3 * k, 7) for k in range(5)]        # where each world's medal hangs (tiles)
def trophies():
    c, m = shell(5)
    c.rect(8, 7, 151, 32, 0, 3)                                                 # the wall case
    solid(m, 1, 4, 18, 4)
    c.rect(8, 33, 151, 39, 2, 3); c.hl(9, 150, 34, 1)
    c.rect(23, 55, 144, 80, 0, 3); c.rect(23, 80, 144, 90, 2, 3); c.hl(24, 143, 81, 1)      # the glass case in the room
    for x in range(44, 140, 24): c.vl(x + 3, 83, 88, 3)
    for i, (x, y) in enumerate(SPOTS): solid(m, x, y, x + 2, y + 2, chr(97 + i))
    for x, y in SPOTS[6:]: solid(m, x, 10, x + 2, 11, m[y][x])
    for x, y in SPOTS[:6]: solid(m, x, 4, x + 2, 4, m[y][x])
    solid(m, 3, 6, 17, 6)
    return c, m

rooms = [hall(), library(), trophies(), hall(False)]          # (3: the hall before the dog moves in)
MAXT = 0
C_SLOT = 190        # Claude's data centre (up to 15 tiles) and his figure (205-212): rooms.c
with open('src/gb/generated/roomdata.c', 'w') as f:
    f.write('#pragma bank 52\n/* generated by gen_rooms.py: the rooms of the house (tiles, cells, and what is where) */\n#include <stdint.h>\n')
    f.write('/* tile slots 24.. in the order the pictures use them, leaving out the line above the text */\n')
    slots = [s for s in range(24, 256) if s != BORDER]
    counts = []
    for r, (c, m) in enumerate(rooms):
        uniq, cells = [], []
        for ty, row in enumerate(tiles_of(c)):
            for tx, t in enumerate(row):
                if r == 2 and any(x <= tx < x + 3 and y <= ty < y + 3 for x, y in SPOTS): cells.append(0); continue
                if t not in uniq: uniq.append(t)
                cells.append(slots[uniq.index(t)])
        counts.append(len(uniq))
        f.write(f'static const uint8_t px{r}[] = {{\n' + ''.join(','.join(map(str, t)) + ',\n' for t in uniq) + '};\n')
        f.write(f'static const uint8_t cells{r}[300] = {{' + ','.join(map(str, cells)) + '};\n')
        f.write(f'static const char code{r}[] = "' + ''.join(''.join(row) for row in m) + '";\n')
    f.write('const uint8_t *const room_px[4] = {px0, px1, px2, px3};\nconst uint8_t room_nt[4] = {' + ','.join(map(str, counts)) + '};\n')
    f.write('const uint8_t *const room_cells[4] = {cells0, cells1, cells2, cells3};\nconst char *const room_code[4] = {code0, code1, code2, code3};\n')
    # Claude's data centre, on the other side: what it changes in the hall
    c, m = hall(); datacentre(c, 8, 56); new = [r[1:6] for r in tiles_of(c)[7:10]]; uniq = []
    for r in new: uniq += [t for t in r if t not in uniq]
    f.write('const uint8_t claude_px[] = {\n' + ''.join(','.join(map(str, t)) + ',\n' for t in uniq) + '};\nconst uint8_t claude_cells[15] = {' + ','.join(str(C_SLOT + uniq.index(t)) for r in new for t in r) + f'}};\nconst uint8_t claude_n = {len(uniq)};\n')
    assert not C_SLOT <= BORDER < C_SLOT + 24 and slots[counts[0]] <= 160  # HOME_FACE in npc.h
    f.write('const uint8_t medal_x[11] = {' + ','.join(str(x) for x, _ in SPOTS) + '};\nconst uint8_t medal_y[11] = {' + ','.join(str(y) for _, y in SPOTS) + '};\n')
print('room tiles', counts, 'free for medals', len(slots) - counts[2])
assert counts[0] <= 222 - 25                       # the dog's tiles begin at 222 (rooms.c)
assert len(slots) - counts[2] >= 9 * 12 and max(counts) <= len(slots)

from PIL import Image
from src.gb.generate import gen_medals as GM
im = Image.new('RGB', (655, 120))
for r, (c, m) in enumerate(rooms):
    for y in range(120):
        for x in range(160): im.putpixel((r * 165 + x, y), PAL[max(c.p[y][x], 0)])
for i, (tx, ty) in enumerate(SPOTS):
    for y, row in enumerate(GM.medal(i, 24) if i not in (5, 9) else GM.empty(24)):
        for x, v in enumerate(row): im.putpixel((330 + tx * 8 + x, ty * 8 + y), PAL[v])
im.resize((1965, 360), 0).save('shots/rooms.png')
