"""The landmarks, 56 x 40 each, built from one kit: plinth, walls, roofs, windows, doors, flags. The door is always in
the middle of the bottom row (x 24..31), where the road arrives."""
import math
from src.art.px import Cv, sprite
from src.art import props as P

def shadow(c, x0, x1, y=39):
    c.hl(x0 + 2, x1 + 1, y, 2)
def wall(c, x0, y0, x1, y1, f=0, brick=1, side=True):
    c.rect(x0, y0, x1, y1, f, 3)
    if brick is not None:
        for y in range(y0 + 3, y1 - 1, 4):
            k = ((y - y0) // 4) % 2
            for x in range(x0 + 3 + 4 * k, x1 - 3, 8): c.hl(x, x + 2, y, brick)
    if side: c.vl(x1 - 1, y0 + 1, y1 - 1, 1 if f == 0 else 2)
    c.hl(x0 + 1, x1 - 1, y0 + 1, 2 if f < 2 else 3)                 # shade under the eaves
def roof(c, x0, x1, y0, y1, inset, f=2, hi=1):
    """a tiled roof seen from the front: narrower at the top"""
    n = y1 - y0
    for y in range(y0, y1 + 1):
        k = round(inset * (y1 - y) / n); a, b = x0 + k, x1 - k
        for x in range(a, b + 1):
            r = (y - y0) % 4; o = ((y - y0) // 4 % 2) * 3
            c.px(x, y, 3 if r == 3 else hi if (r == 0 or (x + o) % 6 == 0) else f)
        c.px(a, y, 3); c.px(b, y, 3)
    c.hl(x0 + inset, x1 - inset, y0, 3); c.hl(x0, x1, y1, 3)
def gable(c, x0, x1, y0, y1, f=0):
    """a triangular front"""
    m = (x0 + x1) / 2
    for y in range(y0, y1 + 1):
        t = (y - y0) / (y1 - y0); a, b = round(m - (m - x0) * t), round(m + (x1 - m) * t)
        for x in range(a, b + 1): c.px(x, y, f)
        for d in (0, 1): c.px(a + d, y, 3); c.px(b - d, y, 3)
    c.hl(x0, x1, y1, 3)
def door(c, x=24, y=28, w=8, bottom=38, f=2):
    c.rect(x, y, x + w - 1, bottom, f, 3); c.px(x, y, None); c.vl(x + 2, y + 2, bottom - 1, 1)
    c.px(x + w - 3, (y + bottom) // 2 + 1, 0)
def arch(c, x, y, w, bottom, f=3):
    c.rect(x, y + 2, x + w - 1, bottom, f, 3); c.rect(x + 1, y + 1, x + w - 2, y + 2, f, 3); c.hl(x + 2, x + w - 3, y, 3)
def window(c, x, y, w=6, h=6, f=1):
    c.rect(x, y, x + w - 1, y + h - 1, f, 3); c.px(x + 1, y + 1, 0); c.px(x + 2, y + 1, 0); c.px(x + 1, y + 2, 0)
    c.hl(x - 1, x + w, y + h, 3)
def flag(c, x, y, h=10, f=2, d=1):
    c.vl(x, y, y + h, 3)
    for j, w in enumerate((7, 6, 5, 6, 7)):
        for i in range(1, w + 1): c.px(x + d * i, y + j, 3 if j in (0, 4) or i == w else f)
def crenels(c, x0, x1, y, f=0, h=3):
    for x in range(x0, x1 + 1):
        k = (x - x0) % 6
        if k < 4:
            for j in range(h): c.px(x, y + j, 3 if j == 0 or k in (0, 3) else f)
    c.hl(x0, x1, y + h, 3)
def tower(c, x0, x1, y0, y1=38, f=0, brick=1):
    wall(c, x0 + 1, y0 + 3, x1 - 1, y1, f, brick); crenels(c, x0, x1, y0, f)
def cone(c, x0, x1, y0, y1, f=2):
    m = (x0 + x1) // 2; n = y1 - y0
    for y in range(y0, y1 + 1):
        t = (y - y0) / n; a, b = round(m - (m - x0) * t), round(m + (x1 - m) * t)
        for x in range(a, b + 1): c.px(x, y, 1 if x < a + (b - a) * 0.35 else f)
        c.px(a, y, 3); c.px(b, y, 3)
    c.hl(x0, x1, y1, 3)

def villa():
    """the Tutorial: the Villa Maria"""
    c = Cv(); shadow(c,3,52)
    wall(c,5,16,50,38,0,None)
    roof(c,1,54,4,14,9)
    c.rect(23,0,32,7,0,3); c.hl(21,34,0); c.rect(26,2,29,7,2,3)                         # a little belvedere
    c.rect(4,13,51,23,0,3); c.text(8,16,'VILLA MARIA'); c.hl(5,50,24,2)                 # the name board
    for x in (9,40): window(c,x,27,7,8)
    c.rect(20,25,22,38,0,3); c.rect(33,25,35,38,0,3); arch(c,24,27,8,38,2); c.px(30,33,0)
    c.hl(18,37,38)
    return c
def addition():
    """a round plaza hall crowned by a great plus"""
    c = Cv(); shadow(c, 4, 51)
    wall(c, 5, 25, 50, 38); roof(c, 2, 53, 19, 25, 4)
    wall(c, 16, 21, 39, 38, 0, None); c.hl(14, 41, 20); c.hl(14, 41, 21, 1); c.hl(14, 41, 22)
    for a in ((23, 0, 32, 19), (18, 5, 37, 14)): c.rect(*a, 0, 3)                                               # the plus
    c.rect(24, 1, 31, 18, 1, None); c.rect(19, 6, 36, 13, 1, None); c.vl(24, 1, 5, 0); c.hl(24, 30, 1, 0); c.hl(19, 23, 6, 0); c.vl(19, 6, 12, 0); c.vl(24, 14, 18, 0)
    c.vl(31, 1, 5, 2); c.hl(32, 36, 13, 2); c.vl(36, 7, 13, 2); c.hl(19, 23, 13, 2); c.vl(31, 14, 18, 2)
    door(c, 24, 28); window(c, 8, 29); window(c, 42, 29); c.vl(18, 24, 38, 1); c.vl(37, 24, 38, 1)
    return c
def windmill():
    """a farm mill; its sails make a times sign"""
    c = Cv(); shadow(c, 8, 49)
    for y in range(14, 39):                                                                                     # tapering tower
        k = (38 - y) // 5; a, b = 16 + k, 39 - k
        for x in range(a, b + 1): c.px(x, y, 0 if x < b - 4 else 1)
        c.px(a, y, 3); c.px(b, y, 3)
        if y % 5 == 0: c.hl(a + 3 + y % 3, a + 6 + y % 3, y, 1)
    c.hl(16, 39, 38); cone(c, 18, 37, 5, 14); door(c, 24, 29); window(c, 25, 20, 6, 5)
    for sx, sy in ((1, 1), (-1, 1), (1, -1), (-1, -1)):                                                         # sails
        for t in range(3, 17):
            x, y = 27.5 + sx * t, 13.5 + sy * t * 0.8
            for q in range(0, 5):
                X, Y = round(x + sx * q * 0.62), round(y - sy * q * 0.8)
                if t > 4: c.px(X, Y, 3 if q == 4 or t in (5, 16) else (0 if (t + q) % 3 else 1))
            c.px(round(x), round(y), 3); c.px(round(x) + 1, round(y), 3)
    c.disc(27.5, 13.5, 2.5, 1)
    return c
def power():
    """a tower of towers: every storey narrower than the last"""
    c = Cv(); shadow(c, 8, 47)
    wall(c, 12, 28, 43, 38); roof(c, 9, 46, 23, 28, 4)
    wall(c, 19, 17, 36, 23, 0, None); roof(c, 16, 39, 13, 17, 3)
    wall(c, 23, 8, 32, 13, 0, None); roof(c, 21, 34, 5, 8, 3); c.vl(27, 0, 5); c.vl(28, 0, 5); c.disc(27.5, 1.5, 1.6, 0)
    door(c); window(c, 15, 31, 5, 5); window(c, 36, 31, 5, 5); window(c, 25, 18, 6, 4); c.px(27, 10, 3); c.px(28, 10, 3); c.px(27, 11, 3); c.px(28, 11, 3)
    return c
def implication():
    """the Count's palace: two wings, a great hall with a dome, and P -> Q over the gate"""
    c = Cv(); shadow(c, 0, 54)
    wall(c, 1, 21, 54, 38, 0, None); roof(c, 0, 55, 14, 21, 3)
    for x in (5, 11, 41, 47):                                                                                     # tall windows, a round one in the roof above
        arch(c, x, 25, 5, 34, 3); c.vl(x + 2, 27, 33, 1); c.hl(x - 1, x + 5, 35, 3)
    for x in (8, 47): c.disc(x, 17.5, 1.8, 0, 3)
    c.disc(27.5, 9, 8.5, 0); 
    for y in range(1, 10):                                                                                        # the dome's ribs and shade
        for x in range(19, 37):
            if c.get(x, y) == 0 and (x > 31 or x in (23, 27)): c.px(x, y, 1)
    c.rect(26, 0, 29, 2, 0, 3)
    wall(c, 17, 9, 38, 38, 0, None); c.hl(15, 40, 9); c.rect(15, 10, 40, 19, 0, 3)
    c.text(18, 12, 'P'); c.hl(23, 32, 14, 3); c.px(31, 13, 3); c.px(31, 15, 3); c.px(30, 12, 3); c.px(30, 16, 3); c.text(35, 12, 'Q')
    for x in (18, 34):                                                                                            # pairs of columns beside the gate
        c.rect(x, 21, x + 3, 38, 0, 3); c.vl(x + 2, 22, 37, 1)
    arch(c, 23, 22, 10, 38, 3); c.vl(27, 25, 38, 2); c.vl(28, 25, 38, 2); c.px(26, 31, 0); c.px(29, 31, 0)
    c.rect(20, 37, 35, 38, 0, 3)
    flag(c, 7, 4, 9, 2, 1); flag(c, 46, 4, 9)
    return c
def fortress():
    c = Cv(); shadow(c, 1, 53)
    wall(c, 12, 17, 43, 38, 1, 2); crenels(c, 12, 43, 14, 1)
    for x0, d in ((1, 1), (41, -1)): tower(c, x0, x0 + 13, 9, 38, 1, 2); c.rect(x0 + 4, 18, x0 + 9, 25, 3, 3); c.vl(x0 + 6, 19, 24, 0); c.vl(x0 + 7, 19, 24, 0)
    flag(c, 7, 0, 9); flag(c, 47, 0, 9)
    c.rect(22, 16, 33, 25, 0, 3); c.poly([(22, 25), (33, 25), (28, 29), (27, 29)], 0, 3); c.hl(23, 32, 25, 0)                 # shield with a plus
    c.rect(27, 17, 28, 25, 3, 3); c.rect(24, 20, 31, 21, 3, 3)
    arch(c, 22, 29, 12, 38, 3); 
    for x in range(24, 33, 2): c.vl(x, 31, 38, 1)
    c.hl(23, 32, 34, 1)
    return c
def observatory():
    c = Cv(); shadow(c, 5, 50)
    c.disc(27.5, 20, 17.5, 0)
    for y in range(3, 21):
        for x in range(8, 48):
            if c.get(x, y) == 0 and (x - 22) ** 2 / 1.2 + (y - 16) ** 2 > 210: c.px(x, y, 1)
    c.rect(24, 2, 31, 20, 3, 3); c.vl(25, 4, 19, 2)                                                             # the open slit and the telescope
    for k in range(-2, 3):
        for t in range(0, 23): c.px(round(27 + t + k * 0.5), round(14 - t * 0.55 + k), 3 if abs(k) == 2 or t in (0, 22) else (0 if k < 0 else 1))
    for y in range(20, 40):
        for x in range(0, 56): c.px(x, y, -1)
    shadow(c, 5, 50)
    wall(c, 6, 21, 49, 38); c.rect(4, 19, 51, 22, 1, 3)
    door(c); 
    for x, t in ((9, '1'), (39, '2')): c.rect(x, 26, x + 7, 34, 0, 3); c.text(x + (3 if t == '1' else 2), 28, t)
    c.text(19, 29, '<'); 
    return c
def keep():
    """a dark castle with a times-shaped rose window"""
    c = Cv(); shadow(c, 1, 53)
    wall(c, 13, 16, 42, 38, 2, 3, False); gable(c, 11, 44, 4, 16, 2)
    for x0 in (0, 42): wall(c, x0 + 1, 15, x0 + 12, 38, 2, 3, False); cone(c, x0, x0 + 13, 2, 15, 3); c.rect(x0 + 5, 20, x0 + 8, 26, 0, 3)
    c.disc(27.5, 17, 7, 0); c.disc(27.5, 17, 5.6, 0)
    for k in range(-3, 4):
        for d in (0, 1): c.px(27 + k + d, 17 + k, 3); c.px(27 - k + d, 17 + k, 3)
    arch(c, 22, 27, 12, 38, 3); c.rect(25, 31, 30, 38, 1, None); c.vl(27, 31, 38, 3); c.vl(28, 31, 38, 3)
    return c
def computer():
    c = Cv(); shadow(c, 2, 53)
    c.rect(8, 0, 47, 27, 1, 3); c.hl(9, 46, 1, 0); c.vl(9, 1, 26, 0); c.hl(9, 46, 26, 2); c.vl(46, 2, 26, 2)
    c.rect(12, 4, 43, 22, 3, 3)
    for y, a in ((7, (0, 3, 5, 9)), (10, (2, 6, 8, 12)), (13, (2, 5, 7, 14)), (16, (0, 4)), (19, (0, 2))):       # a program
        for i in range(0, len(a), 2): c.hl(15 + a[i], 15 + a[i + 1], y, 0)
    c.rect(35, 15, 39, 19, 0, None); c.px(36, 24, 3); c.px(39, 24, 0); c.px(42, 24, 3)
    c.rect(20, 27, 35, 30, 2, 3); c.rect(3, 30, 52, 38, 1, 3); c.hl(4, 51, 31, 0)
    for y in (33, 35):
        for x in list(range(6, 21, 3)) + list(range(35, 50, 3)): c.hl(x, x + 1, y, 3)
    c.rect(24, 32, 31, 38, 2, 3); c.vl(26, 34, 37, 1)
    return c
def bakery():
    """a cake cut into equal slices, one of them taken out"""
    c = Cv(); shadow(c, 3, 52)
    for (y0, y1, x0, x1) in ((22, 38, 4, 51), (9, 23, 12, 43)):                                                  # two layers with icing
        c.rect(x0, y0, x1, y1, 1, 3); c.vl(x1 - 1, y0 + 1, y1 - 1, 2)
        c.rect(x0, y0, x1, y0 + 4, 0, 3)
        for x in range(x0 + 1, x1):
            d = (4, 6, 7, 7, 6, 4, 3, 3)[(x - x0) % 8]
            for y in range(y0 + 1, y0 + d): c.px(x, y, 0)
            c.px(x, y0 + d, 3)
        c.hl(x0 + 1, x1 - 1, y1 - 3, 2)
    for x in (16, 24, 32, 40): c.rect(x - 1, 4, x, 9, 0, 3); c.px(x, 1, 3); c.px(x - 1, 2, 3); c.px(x, 2, 0); c.px(x - 1, 3, 3); c.px(x, 3, 3)
    c.rect(18, 12, 37, 22, 0, 3); c.text(22, 15, 'a'); c.vl(27, 14, 20); c.text(30, 15, 'b')
    door(c, 24, 28); window(c, 10, 30, 7, 5); window(c, 39, 30, 7, 5)
    return c
def temple():
    c = Cv(); shadow(c, 1, 54)
    c.rect(1, 36, 54, 38, 0, 3); c.rect(4, 33, 51, 36, 0, 3); c.hl(5, 50, 35, 1)
    c.rect(7, 16, 48, 33, 2, None); c.rect(22, 20, 33, 33, 3, 3)
    for x in (6, 14, 36, 44):
        c.rect(x, 15, x + 5, 33, 0, 3); c.vl(x + 2, 17, 31, 1); c.vl(x + 4, 17, 31, 1); c.rect(x - 1, 15, x + 6, 17, 0, 3)
    c.rect(3, 12, 52, 15, 0, 3); c.hl(4, 51, 14, 1); gable(c, 2, 53, 1, 12)
    c.text(26, 5, 'p')
    c.rect(25, 24, 30, 33, 2, 3); c.vl(27, 25, 32, 1)
    return c
def home():
    c = Cv(); shadow(c, 7, 48)
    wall(c, 8, 20, 47, 38); roof(c, 4, 51, 6, 20, 8)
    c.rect(39, 1, 45, 10, 0, 3); c.rect(38, 1, 46, 3, 0, 3); c.vl(44, 4, 9, 1); c.hl(40, 42, 6, 1)
    door(c); window(c, 12, 25); window(c, 37, 25)
    c.rect(22, 9, 33, 17, 0, 3); gable(c, 19, 36, 3, 10); c.rect(25, 11, 30, 16, 1, 3); c.vl(27, 12, 15); 
    for x in (0, 50): c.blit(P.BUSH, x - (1 if x else 0), 32)
    return c
CUP = sprite('''
   ############   
 ###..------++### 
#..#..------++#..#
#.##..--##--++##.#
#.##.--#--#-++##.#
#..#.-#-##-#++#..#
 #.#..-#--#-++#.# 
  ##..--##--++##  
   #..------++#   
    #..----++#    
     ##.--+##     
       #.+#       
       #.+#       
     ##.--+##     
    #..----++#    
    ##########    
''')
FLAME = sprite('''
   #    
  #.#   
  #.##  
 #..-#  
 #.--.# 
#..-..# 
#.....# 
 #...#  
########
#-++++3#
 #++++# 
  ####  
   #+#  
   #+#  
   #+#  
   #+#  
   #+#  
   #+#  
  #--+# 
  ##### 
'''.replace('3', '+'))
def podium(front, platform=True, trophy=True):
    """a boss: its disc lies on a platform with braziers; and at a world's last level the trophy one can win. 56 x 48, the
    middle of the disc at (28, 36). front: the spiked ring around the disc, drawn after the roads"""
    c = Cv(56, 48)
    if front:
        q = [(round(27.5 + (8 if k % 2 else 12) * math.sin(k * math.pi / 8)), round(35.5 - (8 if k % 2 else 12) * math.cos(k * math.pi / 8))) for k in range(16)]
        c.poly(q, 2, 3); return c
    if platform: c.poly([(9, 25), (47, 25), (52, 31), (52, 42), (47, 47), (9, 47), (4, 42), (4, 31)], 1, 3)          # two steps
    if platform: c.poly([(11, 25), (45, 25), (49, 30), (49, 39), (45, 43), (11, 43), (7, 39), (7, 30)], 0, 3)
    if trophy: c.rect(25, 24, 31, 33, 2, None); c.vl(24, 24, 33, 3); c.vl(32, 24, 33, 3)                          # the carpet
    if trophy: c.rect(21, 17, 35, 25, 0, 3); c.rect(19, 15, 37, 18, 0, 3); c.vl(34, 19, 24, 1); c.hl(23, 33, 24, 1)  # the pedestal
    if trophy: c.blit(CUP, 19, 0)
    if platform: c.blit(FLAME, 7, 10); c.blit(FLAME, 41, 10)
    return c
def sandbox():
    c = Cv(); shadow(c, 3, 52)
    c.rect(3, 26, 52, 38, 1, 3); c.rect(5, 28, 50, 36, 0, 3)
    for x, y in ((9, 31), (17, 34), (44, 31), (39, 34), (12, 34)): c.px(x, y, 2); c.px(x + 2, y - 1, 1)
    c.rect(18, 16, 37, 32, 0, 3); crenels(c, 17, 38, 12, 0); c.vl(35, 17, 31, 1); c.vl(36, 17, 31, 1); arch(c, 24, 24, 8, 32, 2)                       # a sand castle
    c.rect(24, 5, 31, 12, 0, 3); c.vl(30, 6, 11, 1); flag(c, 27, 0, 5, 2)
    c.poly([(42, 22), (50, 22), (48, 31), (44, 31)], 2, 3); c.hl(41, 51, 21); c.line(42, 20, 46, 15); c.line(46, 15, 50, 20)          # bucket
    c.line(8, 17, 12, 28); c.line(9, 17, 13, 28); c.rect(6, 12, 10, 17, 1, 3)                                                              # spade
    return c
def shop():
    c = Cv(); shadow(c, 2, 53)
    wall(c, 3, 17, 52, 38, 0, None)
    c.rect(12, 0, 43, 9, 0, 3); c.text(19, 3, 'SHOP')
    for x in range(1, 55):                                                                                     # striped awning
        k = (x - 1) // 6
        for y in range(9, 19):
            if y < 17 or (x - 1) % 6 not in (0, 5): c.px(x, y, 0 if k % 2 else 2)
        c.px(x, 18 if (x - 1) % 6 not in (0, 5) else 16, 3)
        if (x - 1) % 6 == 0: c.vl(x, 10, 16, 3)
    c.hl(1, 54, 9); c.vl(1, 9, 17); c.vl(54, 9, 17)
    c.rect(6, 22, 20, 33, 1, 3); c.rect(35, 22, 49, 33, 1, 3)
    for x in (8, 13, 37, 42): c.rect(x, 26, x + 4, 31, 0, 3); c.px(x + 2, 25, 3)
    c.hl(5, 21, 34); c.hl(34, 50, 34); door(c, 24, 23)
    return c
ALL = [villa, addition, windmill, power, implication, fortress, observatory, keep, computer, bakery, temple, home, sandbox, shop]
