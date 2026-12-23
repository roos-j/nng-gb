"""The twelve maps as finished pictures: the island (world map) and one scene per world.
Geometry (nodes, roads, level rows) mirrors gb/world.c; the test gb_maps.py checks that the two agree."""
import math, random
from art.px import Cv, sprite
import art.props as P, art.buildings as B

LVL_Y = [[5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5], [7, 4, 7, 10, 7, 4, 7, 10, 7, 4, 7], [4, 7, 10, 4, 7, 10, 4, 7, 10, 4, 7],
         [11, 9, 7, 5, 11, 9, 7, 5, 3, 11, 9], [4, 11, 4, 11, 4, 11, 4, 11, 4, 11, 4], [6, 9, 6, 9, 6, 9, 6, 9, 6, 9, 6],
         [11, 10, 9, 8, 7, 6, 5, 4, 3, 3, 2], [5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5], [4, 4, 10, 10, 4, 4, 10, 10, 4, 4, 10],
         [9, 6, 9, 6, 9, 6, 9, 6, 9, 6, 9], [9, 8, 6, 9, 6, 4, 9, 6, 4, 3, 7]]
COUNT = [8, 5, 9, 10, 11, 6, 11, 10, 9, 10, 8]

class Scene(Cv):
    def __init__(s, tw, th, ground, seed=1, edge=2):
        super().__init__(tw * 8, th * 8, ground)
        s.tw, s.th, s.ground, s.edge = tw, th, ground, edge
        s.occ = [[0] * tw for _ in range(th)]; s.rnd = random.Random(seed); s.roads = []; s.pads = []; s.water = set()
    # ---- occupancy, in tiles
    def free(s, x, y, w=1, h=1):
        return 0 <= x and x + w <= s.tw and 0 <= y and y + h <= s.th and not any(s.occ[j][i] for j in range(y, y + h) for i in range(x, x + w))
    def take(s, x, y, w=1, h=1):
        for j in range(max(y, 0), min(y + h, s.th)):
            for i in range(max(x, 0), min(x + w, s.tw)): s.occ[j][i] = 1
    def put(s, spr, x, y, flip=False, force=False):
        """a sprite with its top left at tile (x, y), if there is room"""
        g = spr.p if isinstance(spr, Cv) else spr
        w, h = (len(g[0]) + 7) // 8, (len(g) + 7) // 8
        if not force and not s.free(x, y, w, h): return False
        s.blit(g, x * 8, y * 8 + (h * 8 - len(g)), flip); s.take(x, y, w, h); return True
    def scatter(s, things, n, area=None):
        """try n random places for each (sprite, weight)"""
        x0, y0, x1, y1 = area or (0, 0, s.tw, s.th)
        for spr, k in things:
            for _ in range(int(n * k)): s.put(spr, s.rnd.randrange(x0, x1), s.rnd.randrange(y0, y1))
    def grove(s, spr, x, y, pattern):
        """rows of trees: 'x' a tree (2 tiles), every other row shifted by one tile"""
        for j, row in enumerate(pattern):
            for i, c in enumerate(row):
                if c == 'x': s.put(spr, x + 2 * i + (j & 1), y + 2 * j if len(spr) > 8 else y + j)
    # ---- flat things
    def shape(s, inside, fill, rim, line=3, wave=True):
        """a flat area (water, lava) where inside(px, py); a dark shore, a pale rim, then the fill with little waves"""
        m = {(x, y) for y in range(s.h) for x in range(s.w) if inside(x, y)}
        for (x, y) in m:
            d = 9
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                for k in (1, 2, 3):
                    q = (x + dx * k, y + dy * k)
                    if q not in m and 0 <= q[0] < s.w and 0 <= q[1] < s.h: d = min(d, k); break
            v = line if d == 1 else rim if d == 2 or (d == 3 and (x // 2 + y // 2) % 2) else fill
            if v == fill and wave and d > 3:
                if (y % 16 == 4 and x % 16 in (3, 4, 5, 6)) or (y % 16 == 12 and x % 16 in (11, 12, 13, 14)): v = rim if (x % 16) in (4, 5, 12, 13) else 1
            s.p[y][x] = v
        s.water |= m
        for y in range(s.th):
            for x in range(s.tw):
                if any((x * 8 + i, y * 8 + j) in m for i in (0, 3, 7) for j in (0, 3, 7)): s.occ[y][x] = s.occ[y][x] or 2
    def field(s, x, y, w, h):
        """a fenced field of w x h plants"""
        if not s.free(x, y, w, h): return False
        for j in range(h):
            for i in range(w): s.blit(P.CROP, (x + i) * 8, (y + j) * 8)
        s.rect(x * 8, y * 8, (x + w) * 8 - 1, (y + h) * 8 - 1, None, 2); s.take(x, y, w, h); return True
    def fences(s, x, y, n):
        for i in range(n): s.put(P.FENCE, x + i, y)
    # ---- roads
    def road(s, pts): s.roads.append(pts)
    def pad(s, x, y): s.pads.append((x, y))
    def reserve_roads(s):
        for r in s.roads:
            for (x0, y0), (x1, y1) in zip(r, r[1:]): s.take(min(x0, x1), min(y0, y1), abs(x1 - x0) + 1, abs(y1 - y0) + 1)
        for x, y in s.pads: s.take(x - 1, y - 1, 3, 3)
    def draw_roads(s, fill=0, spot=1, edge=None):
        edge = s.edge if edge is None else edge
        m = set()
        for r in s.roads:
            for (x0, y0), (x1, y1) in zip(r, r[1:]):
                n = max(abs(x1 - x0), abs(y1 - y0)) * 8 or 1
                for k in range(n + 1):
                    cx, cy = (x0 * 8 + 3.5) + (x1 - x0) * 8 * k / n, (y0 * 8 + 3.5) + (y1 - y0) * 8 * k / n
                    for y in range(int(cy) - 4, int(cy) + 6):
                        for x in range(int(cx) - 4, int(cx) + 6):
                            if (x - cx) ** 2 + (y - cy) ** 2 <= 13.5 and 0 <= x < s.w and 0 <= y < s.h: m.add((x, y))
        wet = m & s.water
        for (x, y) in m:
            rim = any((x + dx, y + dy) not in m for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if (x, y) in wet:                                   # a bridge of planks, laid across the way one walks
                hor = (x - 8, y) in m and (x + 8, y) in m
                s.p[y][x] = 3 if rim else (3 if (x if hor else y) % 4 == 3 else 0)
            else:
                s.p[y][x] = edge if rim else spot if (x * 7 + y * 13) % 32 == 5 and (x // 8 + y // 8) % 2 else fill
        for (x, y) in s.pads:                                  # a stone disc; its middle tile shows the state of the level
            s.disc(x * 8 + 3.5, y * 8 + 3.5, 7, 0, 3)
        for (x, y) in s.pads:
            for k in range(2, 6): s.px(x * 8 + k, y * 8 + 11, 2 if s.get(x * 8 + k, y * 8 + 11) == s.ground else None)
    def tufts(s, n, kinds=(P.TUFT, P.TUFT2)):
        for spr in kinds:
            for _ in range(n):
                x, y = s.rnd.randrange(s.tw), s.rnd.randrange(s.th)
                if s.free(x, y): s.blit(spr, x * 8, y * 8)

def pick(a, b): return lambda *k: a if (k[0] + k[1]) % 2 else b
LIGHT_TREE = [[{2: 1, 1: 0}.get(c, c) if c != 3 else 3 for c in r] for r in P.TREE]
NIGHT_PINE = [[{2: 3, 1: 2, 0: 1}.get(c, c) for c in r] for r in P.PINE]
NIGHT_PINE = [[(-1 if P.PINE[y][x] == 2 and not any(P.PINE[y][i] == 3 for i in range(x + 1, 16)) else c) for x, c in enumerate(r)] for y, r in enumerate(NIGHT_PINE)]
PLUSBED = sprite('''
    ########    
    #..--..#    
    #.-##-.#    
    #-#..#-#    
#####-#..#-#####
#..--.-##-.--..#
#.-##-....-##-.#
#-#..#-..-#..#-#
#-#..#-..-#..#-#
#.-##-....-##-.#
#..--.-##-.--..#
#####-#..#-#####
    #-#..#-#+   
    #.-##-.#+   
    #..--..#+   
    ########+   
''')
WALLBIT = sprite('''
####    ####    
#..#    #..#    
#..######..#####
#..............-
################
----+-------+---
----+-------+---
++++++++++++++++
+-------+-------
+-------+-------
++++++++++++++++
----+-------+---
----+-------+---
################
++++++++++++++++
                
''')
BANNER = sprite('''
 #######
 #++.++#
 #+...+#
 #++.++#
 #+++++#
 #++#++#
 ### ###
 #      
 #      
 #      
 #      
 #      
 #      
 #      
 ##     
 +++    
''')
XBANNER = sprite('''
 #######
 #.---.#
 #-.-.-#
 #--.--#
 #-.-.-#
 #.-#-.#
 ### ###
 #      
 #      
 #      
 #      
 #      
 #      
 #      
 ##     
        
''')
GRAVE = sprite('''
  ####  
 #-..-# 
#-.##.-#
#-####-#
#-.##.-#
#--##--#
#------#
########
''')
MOON = sprite('''
     ####       
   ##.--##      
  #..-##        
 #..-#          
 #.--#          
#..-#           
#..-#           
#..-#           
#..--#          
 #..-#          
 #..--##    ##  
  #..---####-#  
   #..-------#  
    ##.---##    
      ####      
''')
CLOUD = sprite('''
      ####              
    ##....##   ###      
   #........###...##    
  #................-#   
 #.................--#  
#..-....-.....-....--#  
#--------------------#  
 ####################   
''')
CRACK = sprite('''
        
 #      
  ##    
    #   
    ##  
   #  # 
        
        
''')
VIA = sprite('''
        
  ....  
 .-##-. 
 .####. 
 .####. 
 .-##-. 
  ....  
        
''')

def level_scene(w, ground, seed, edge=2):
    n = COUNT[w]; s = Scene(14 + 6 * n, 15, ground, seed, edge)
    nd = [(10 + 6 * i, LVL_Y[w][i]) for i in range(n)]
    s.road([(3, 4), (3, 7), (8, 7), (8, nd[0][1]), nd[0]])
    for a, b in zip(nd, nd[1:]): s.road([a, (a[0] + 3, a[1]), (a[0] + 3, b[1]), b])
    x, y = nd[-1]; yc = max(0, y - 5); yr = yc + 5
    s.road([(x, y), (x + 2, y), (x + 2, yr), (x + 6, yr), (x + 6, yr - 1)])
    for p in nd: s.pad(*p)
    s.nodes = nd; s.castle = (x + 3, yc)
    s.take(0, 0, 7, 5); s.take(x + 3, yc, 7, 5); s.reserve_roads()
    return s
def finish(s, w, **kw):
    s.draw_roads(**kw)
    s.blit(B.ALL[w](), 0, 0); s.blit(B.castle(), s.castle[0] * 8, s.castle[1] * 8)
    return s

def tutorial():
    s = level_scene(0, 1, 3)
    for x in range(8, s.tw - 12, 14): s.grove(P.TREE, x, 0, ['xxx'])
    pond = [(30, 13.6, 5, 1.7), (56, 1.6, 4.6, 1.7)]
    s.shape(lambda x, y: any(((x / 8 - a) / c) ** 2 + ((y / 8 - b) / d) ** 2 < 1 for a, b, c, d in pond), 2, 0)
    for x in (12, 24, 40, 52): s.fences(x, 12, 4)
    for x in range(1, s.tw, 9): s.put(P.TREE, x, 13)
    s.scatter([(P.FLOWER, 1), (P.FLOWER2, 1), (P.BUSH, .5), (P.TREE, .3), (P.STUMP, .15)], 40)
    s.tufts(26); return finish(s, 0)
def addition():
    s = level_scene(1, 1, 5)
    for x, y in ((13, 0), (20, 7), (32, 7), (26, 12), (38, 0), (6, 11), (13, 11)): s.put(PLUSBED, x, y)
    for x, y in ((8, 0), (10, 0), (20, 0), (22, 0), (29, 0), (16, 13), (35, 12), (37, 12), (1, 12), (3, 12), (42, 13)): s.put(P.COTTAGE, x, y)
    s.scatter([(P.TREE, .6), (P.BUSH, 1.2), (P.FLOWER, 1), (P.FLOWER2, .8)], 26); s.tufts(14)
    return finish(s, 1)
def multiplication():
    s = level_scene(2, 1, 7)
    for w, h in ((5, 4), (4, 4), (4, 3), (3, 4), (3, 3), (5, 2), (3, 2)):
        for x in range(7, s.tw - w, 2):
            for y in (0, 11, 12, 8, 13, 5, 1, 9):
                if s.rnd.random() < .4 and s.free(max(x - 1, 0), y, min(w + 2, s.tw - x + 1), h): s.field(x, y, w, h)
    s.scatter([(P.HAY, .5), (P.TREE, .7), (P.BUSH, .6), (P.FLOWER, .7), (P.STUMP, .2)], 34); s.tufts(18)
    return finish(s, 2)
def power():
    s = level_scene(3, 1, 9)
    big = [P.mountain(56, 32, 1), P.mountain(40, 24, 2), P.mountain(24, 16, 4)]
    for k, m in enumerate(big):
        for x in range(8 if k else 9, s.tw - 6, 1):
            for y in (0, 1, 11, 12, 8, 13):
                if s.rnd.random() < .55: s.put(m, x, y)
    s.scatter([(P.PINE, 1.6), (P.BOULDER, .3), (P.ROCK, 1), (P.STUMP, .2)], 40); s.tufts(18, (P.TUFT2,))
    return finish(s, 3)
def implication():
    s = level_scene(4, 1, 11)
    top = lambda x: 6.1 * 8 + 5 * math.sin(x / 40) + 2 * math.sin(x / 13)
    s.shape(lambda x, y: top(x) < y < top(x) + 26 + 4 * math.sin(x / 29 + 1), 2, 0)
    water = [(x, y) for y in range(15) for x in range(s.tw) if s.occ[y][x] == 2]
    inner = [(x, y) for x, y in water if all((x + a, y + b) in set(water) for a in (-1, 1, 0) for b in (0,))]
    for (x, y) in inner:
        ok = all((x * 8 + i, y * 8 + j) in s.water and s.p[y * 8 + j][x * 8 + i] != 3 for i in range(8) for j in range(8))
        if ok and s.rnd.random() < .10: s.blit(P.LILY, x * 8, y * 8)
    for x in (17, 41, 65):
        if s.occ[7][x] == 2: s.blit(P.BOAT, x * 8, 6 * 8 + 6)
    s.scatter([(P.TREE, 1), (P.REEDS, .9), (P.BUSH, .7), (P.FLOWER, .8), (P.SIGN, .25), (P.COTTAGE, .12)], 42); s.tufts(24)
    return finish(s, 4)
def advaddition():
    s = level_scene(5, 1, 13)
    for x in range(8, s.tw - 13, 10):
        for k in range(4): s.put(WALLBIT, x + 2 * k, 0)
    for x in range(3, s.tw, 7): s.put(BANNER, x, 12)
    for x in range(0, s.tw, 5): s.put(LIGHT_TREE, x, 13)
    s.scatter([(LIGHT_TREE, 1), (P.ROCK, .5), (P.BUSH, .7), (P.FLOWER2, .5)], 34); s.tufts(18)
    return finish(s, 5)
def inequality():
    s = level_scene(6, 2, 15, 3)
    s.put(MOON, 16, 1); s.put(CLOUD, 24, 2); s.put(CLOUD, 40, 0); s.put(CLOUD, 34, 12); s.put(CLOUD, 60, 11)
    for x in range(0, s.tw):                                   # dark hills along the bottom
        for px in range(8):
            X = x * 8 + px; h = 9 + 5 * math.sin(X / 46) + 3 * math.sin(X / 17 + 2)
            for y in range(int(120 - h), 120): s.p[y][X] = 3 if y > 120 - h + 1 else 1
    for x in range(s.tw): s.occ[14][x] = s.occ[14][x] or 1; s.occ[13][x] = s.occ[13][x] or 1
    for x in range(2, s.tw - 1, 9): 
        if s.free(x, 11, 2, 1): s.blit(NIGHT_PINE, x * 8, 12 * 8 - 4)
    s.scatter([(P.LANTERN, .5), (P.STAR, 1.1), (P.STAR2, 2.2)], 44)
    return finish(s, 6, spot=1)
def advmultiplication():
    s = level_scene(7, 2, 17, 3)
    pools = [(24, 13.4, 4.5, 1.6), (47, 1.3, 4.5, 1.5), (62, 13.6, 4, 1.5)]
    s.shape(lambda x, y: any(((x / 8 - a) / c) ** 2 + ((y / 8 - b) / d) ** 2 < 1 for a, b, c, d in pools), 3, 1)
    for x in range(8, s.tw, 11): s.put(XBANNER, x, 12); s.put(XBANNER, x + 5, 1)
    s.scatter([(P.DEAD, .9), (P.TORCH, .5), (GRAVE, .6), (P.BROKEN, .3), (P.ROCK, .5), (CRACK, 1.5)], 40)
    return finish(s, 7)
def algorithm():
    s = level_scene(8, 2, 19, 3)
    keep = [r[:] for r in s.occ]
    for k in range(34):                                        # copper traces: straight, one 45 degree bend, a via at each end
        x, y = s.rnd.randrange(2, s.tw - 12), s.rnd.randrange(0, 15); n = s.rnd.randrange(3, 8); d = s.rnd.choice((-1, 1)); m = s.rnd.randrange(1, 3)
        cells = [(x + i, y) for i in range(n)] + [(x + n - 1 + i, y + d * i) for i in range(1, m + 1)] + [(x + n - 1 + m + i, y + d * m) for i in range(1, n)]
        if not all(0 <= a < s.tw and 0 <= b < 15 and not s.occ[b][a] for a, b in cells): continue
        Y, Y2 = y * 8 + 3, (y + d * m) * 8 + 3; X1 = (x + n - 1) * 8 + 4; X2 = X1 + m * 8
        for t in (0, 1): s.hl(x * 8 + 4, X1, Y + t, 1); s.line(X1, Y + t, X2, Y2 + t, 1); s.hl(X2, cells[-1][0] * 8 + 4, Y2 + t, 1)
        for a, b in (cells[0], cells[-1]): s.blit(VIA, a * 8, b * 8)
        for a, b in cells: s.occ[b][a] = 1
    s.scatter([(P.CHIP, .7), (P.LED, .5), (P.CAPACITOR, .7), (P.GEAR, .3)], 40)
    return finish(s, 8)
def divisibility():
    s = level_scene(9, 1, 21, 3)
    for y in range(s.h):
        for x in range(s.w):
            if x % 16 == 0 or y % 16 == 0: s.p[y][x] = 0
            if (x % 16, y % 16) in ((0, 0), (1, 0), (15, 0), (0, 1), (0, 15)): s.p[y][x] = 2
    for x in range(8, s.tw - 9, 6): s.put((P.CUPCAKE, P.LOLLI)[x // 6 % 2], x, 0)
    for x in range(1, s.tw, 7): s.put((P.LOLLI, P.CUPCAKE)[x // 7 % 2], x, 13)
    s.scatter([(P.LOLLI, .5), (P.CUPCAKE, .5), (P.PIE, .9)], 40)
    return finish(s, 9)
def primes():
    s = level_scene(10, 1, 23)
    pools = [(20, 13.5, 4, 1.4), (45, 13.4, 4, 1.5)]
    s.shape(lambda x, y: any(abs(x / 8 - a) < c and abs(y / 8 - b) < d for a, b, c, d in pools), 2, 0)
    for x in range(8, s.tw - 10, 4): s.put(P.COLUMN if x % 12 else P.CYPRESS, x, 0)
    for x in range(0, s.tw, 3): s.put(P.CYPRESS if x % 2 else P.COLUMN, x, 13)
    s.scatter([(P.CYPRESS, 1), (P.COLUMN, .4), (P.BROKEN, .5), (P.BUSH, .5), (P.ROCK, .3), (P.FLOWER, .6)], 36); s.tufts(16)
    return finish(s, 10)

# ------------------------------------------------------------------------------------------ the island
W_NODES = {'home': (5, 59), 'shop': (5, 51), 'sand': (17, 65), 0: (12, 59), 1: (22, 59), 2: (22, 46), 3: (12, 46), 4: (22, 33), 8: (12, 33),
           5: (8, 20), 6: (16, 20), 7: (24, 20), 9: (20, 7), 10: (10, 7)}
DOOR = (20, 20)
W_ROADS = [[(5, 59), (12, 59), (22, 59), (28, 59), (28, 46), (22, 46), (12, 46)], [(5, 59), (1, 59), (1, 51), (5, 51)], [(12, 59), (12, 65), (17, 65)],
           [(28, 46), (28, 33), (22, 33), (12, 33), (3, 33), (3, 20), (8, 20), (16, 20), (24, 20), (28, 20), (28, 7), (20, 7), (10, 7)]]
POST = sprite('''
 ###### 
 #..-+# 
 ###### 
  #.-#  
  #.-#  
  #.-#  
  #.-#  
 ###### 
''')
def island():
    s = Scene(32, 67, 1, 29)
    for r in W_ROADS: s.road(r)
    for k, p in W_NODES.items():
        s.pad(*p); s.take(p[0] - 3, p[1] - 5, 7, 5)
    s.reserve_roads(); s.take(19, 18, 3, 4)
    # the coast repeats every 64 pixels, so that it needs few tiles
    wave = lambda t: 2 * math.sin(t * math.pi / 32) + 1.2 * math.sin(t * math.pi / 16 + 1)
    left = lambda y: 4 + wave(y); right = lambda y: 247 + wave(y + 24)
    top = lambda x: 6 + wave(x); bot = lambda x: 530 + wave(x + 16)
    river = lambda x: 39.6 * 8 + 2 * wave(x)
    def sea(x, y):
        if x < left(y) or x > right(y) or y < top(x) or y > bot(x): return True
        if x > 118 and river(x) - 8 < y < river(x) + 8: return True                             # the river past Implication
        return ((x - 112) / 26) ** 2 + ((y - 318) / 13) ** 2 < 1
    s.shape(sea, 2, 0)
    T, Pn, L = P.TREE, P.PINE, LIGHT_TREE
    # south: the village
    for x, y in ((9, 48), (11, 48), (13, 48), (10, 50), (12, 50), (15, 50), (24, 61), (26, 61), (25, 63), (27, 63), (23, 63), (2, 61), (4, 62), (7, 61), (2, 64), (6, 64), (9, 63)): s.put(T, x, y)
    for x, y in ((8, 63),): s.put(P.COTTAGE, x, y)
    for x, y, w, h in ((17, 48, 5, 3), (23, 52, 3, 3), (18, 52, 3, 2)): s.field(x, y, w, h)
    s.put(T, 25, 48); s.put(T, 2, 42); s.put(T, 5, 43)
    # west: the mountains of Power
    for m, x, y in ((P.mountain(40, 24, 2), 3, 37), (P.mountain(40, 24, 2), 8, 38), (P.mountain(24, 16, 4), 2, 35), (P.mountain(24, 16, 4), 6, 35)): s.put(m, x, y)
    for x, y in ((15, 37), (16, 41)): s.put(Pn, x, y)
    # river country and the workshop
    for x, y in ((25, 36), (19, 36), (21, 36), (23, 42), (25, 42), (16, 29), (24, 25)): s.put(T, x, y)
    s.put(P.GEAR, 5, 29); s.put(P.CHIP, 16, 25); s.put(P.CHIP, 11, 27); s.put(P.GEAR, 10, 35)
    # the forest between the fortress and the dark keep
    for x in range(10, 27, 2):
        for y in (22, 24): s.put(L if x < 14 else Pn if x < 20 else P.DEAD, x + (y == 24), y)
    for x, y in ((1, 15), (3, 14), (3, 16), (1, 17), (5, 23), (7, 22), (5, 26), (8, 25), (9, 24), (12, 13), (10, 12), (12, 11)): s.put(L, x, y)
    for x, y in ((19, 13), (20, 16), (18, 11), (13, 13), (16, 12), (14, 11)): s.put(Pn, x, y)
    for x, y in ((28, 22), (25, 12), (23, 12), (26, 10), (25, 22), (29, 15)): s.put(P.DEAD, x, y)
    # north: the bakery and the marble coast
    for x, y in ((24, 3), (26, 1), (16, 9), (18, 10), (24, 9), (22, 10), (25, 5)): s.put((P.LOLLI, P.CUPCAKE)[(x + y) % 2], x, y)
    for x, y in ((2, 2), (4, 2), (14, 1), (5, 5), (3, 5), (15, 5), (2, 8), (6, 9), (9, 9), (13, 9)): s.put(P.CYPRESS if (x + y) % 3 else P.COLUMN, x, y)
    s.scatter([(P.BUSH, .5), (P.ROCK, .3), (P.FLOWER, .8), (P.FLOWER2, .6)], 60)
    s.tufts(60)
    names = {'home': B.home, 'shop': B.shop, 'sand': B.sandbox, **{i: B.ALL[i] for i in range(11)}}
    for k, (x, y) in W_NODES.items(): s.blit(names[k](), (x - 3) * 8, (y - 5) * 8)
    s.draw_roads()
    for d in (-1, 1): s.blit(POST, DOOR[0] * 8, (DOOR[1] + d) * 8)
    return s
SCENES = [tutorial, addition, multiplication, power, implication, advaddition, inequality, advmultiplication, algorithm, divisibility, primes, island]
