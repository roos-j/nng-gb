"""The maps inside the worlds as finished pictures, one scene per world (the world map is in island.py).
Geometry (nodes, roads, level rows) mirrors src/gb/world.c; the test gb_maps.py checks that the two agree."""
import math, random
from src.art.px import Cv, sprite
from src.art import props as P, buildings as B
from src.art.interiors import THEMES, base
from src.reference.engine.bosses import BOSS
START = (3, 9)                                                   # the first stop, inside the door

LVL_Y = [[5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5, 5, 9], [7, 4, 7, 10, 7, 4, 7, 10, 7, 4, 7, 4, 7], [4, 7, 10, 4, 7, 10, 4, 7, 10, 4, 7, 10, 4],
         [11, 9, 7, 5, 11, 9, 7, 5, 7, 11, 9, 7, 5], [4, 11, 4, 11, 4, 11, 4, 11, 4, 11, 5, 11, 4], [6, 9, 6, 9, 6, 9, 6, 9, 6, 9, 6, 9, 6],
         [12, 11, 10, 9, 8, 8, 7, 7, 6, 6, 5, 5, 6], [5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5], [4, 4, 10, 10, 4, 4, 10, 10, 5, 4, 10, 4, 10],
         [9, 6, 9, 6, 9, 6, 9, 6, 9, 6, 9, 6, 9], [9, 8, 6, 9, 6, 5, 9, 6, 4, 4, 7, 9, 6]]          # 13 for every world, as many as the longest has
COUNT = [8, 5, 9, 10, 11, 7, 13, 10, 9, 12, 9]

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

# a trace on a circuit board ends in one of these
VIA = sprite('''
        
  ....  
 .-##-. 
 .####. 
 .####. 
 .-##-. 
  ....  
        
''')
DOOR_X = 3                                                       # the way out, in the front wall; one comes in here
def front_wall(s):
    """the side walls, and the front wall with the doorway"""
    w, x0 = s.w, DOOR_X * 8 + 4 - 12
    s.rect(0, 0, 3, 119, 2, None); s.vl(4, 0, 119, 3); s.rect(w - 4, 0, w - 1, 119, 2, None); s.vl(w - 5, 0, 119, 3)
    s.rect(0, 112, w - 1, 119, 2, None); s.hl(4, w - 5, 112, 3); s.hl(2, w - 3, 114, 1)
    s.rect(x0, 112, x0 + 23, 119, 0, None); s.vl(x0 - 1, 112, 119, 3); s.vl(x0 + 24, 112, 119, 3)
    s.rect(x0 + 2, 104, x0 + 21, 111, 0, 3); s.rect(x0 + 4, 106, x0 + 19, 109, 2, None)            # the mat
def level_scene(w, th, seed):
    n = COUNT[w]; s = Scene(14 + 6 * n, 15, 1, seed, th['road'][1])
    for y in range(24, 120):
        for x in range(s.w): s.p[y][x] = th['floor'](x, y)
    base(s, s.w, th['wall']); 
    for x in range(s.w):
        for y in (24, 25): s.p[y][x] = max(s.p[y][x], 2)          # the back wall's shadow
    nd = [(10 + 6 * i, LVL_Y[w][i]) for i in range(n)]
    s.road([START, (8, START[1]), (8, nd[0][1]), nd[0]]); s.road([START, (START[0], 13)])
    for a, b in zip(nd, nd[1:]): s.road([a, (a[0] + 3, a[1]), (a[0] + 3, b[1]), b])
    for p in nd: s.pad(*p)
    s.nodes = nd; x, y = nd[-1]
    s.take(0, 0, s.tw, 3); s.take(0, 14, s.tw, 1); s.take(0, 0, 1, 15); s.take(s.tw - 1, 0, 1, 15)
    s.take(1, 4, 6, 10)                                          # the entrance; someone stands there (src/gb/npc.h)
    s.take(x - 3, y - 4, 7, 6)
    for k in bosses(w): s.take(nd[k][0] - 3, nd[k][1] - 4, 7, 6)
    s.reserve_roads()
    return s
def bosses(w): return [k - 1 for v, k in sorted(BOSS) if v == w]
def finish(s, w, th):
    """the platforms of the bosses, with a spiked ring around the disc; the trophy at the end, on the platform if the last level is a boss.
    Two bosses in a row: the platform is the last one's"""
    at = lambda k: (s.nodes[k][0] * 8 - 24, s.nodes[k][1] * 8 - 32); last = len(s.nodes) - 1; bs = bosses(w); plat = [k for k in bs if k + 1 not in bs]; kw = dict(fill=th['road'][0], spot=th['road'][0])
    front_wall(s)
    pads = s.pads; s.pads = []; s.draw_roads(**kw)
    for k in sorted(set(plat + [last])): s.blit(B.podium(False, k in plat, k == last), *at(k))
    s.roads = [[(s.nodes[k][0] - 3, s.nodes[k][1]), (s.nodes[k][0] + (0 if k == last else 3), s.nodes[k][1])] for k in plat]; s.draw_roads(**kw)   # the road goes on over the platform
    for k in bs: s.blit(B.podium(True), *at(k))
    s.roads = []; s.pads = pads; s.draw_roads(**kw)
    return s
def hang(s, w, th):
    """things on the back wall, evenly spaced; none behind the trophy and the fires"""
    x = 1; tall = [s.nodes[-1]] + [s.nodes[k] for k in bosses(w)]
    for k in range(200):
        c = th['hang'][k % len(th['hang'])]
        if c is None: x += 2; continue
        n = (c.w + 7) // 8
        if x + n > s.tw - 1: continue
        hit = [bx for bx, by in tall if by < 8 and x + n > bx - 3 and x <= bx + 3]
        if hit: x = max(hit) + 4; continue
        low = th.get('low', 2); s.blit(c, x * 8, low + max((19 - low - c.h) // 2, 0) if c.h < 19 else 20 - c.h if c.h < 21 else 2); x += n + 1
def stand(s, th, tries=120):
    """furniture where there is room, with a free tile around it"""
    for c, n in th['stand']:
        many = c if isinstance(c, tuple) else (c,); c = many[0]         # (several: one after the other)
        g = c.p if isinstance(c, Cv) else c; w, h = (len(g[0]) + 7) // 8, (len(g) + 7) // 8; k = 0
        for _ in range(tries):
            if k >= max(1, round(n * s.tw / 45)): break
            x, y = s.rnd.randrange(8, s.tw - w - 1), s.rnd.randrange(3 if h < 3 else 4, 15 - h)
            if s.free(x, y, w, h) and not any(o == 5 for j in range(max(y - 1, 0), min(y + h + 1, 15)) for o in s.occ[j][max(x - 1, 0):x + w + 1]):
                s.put(many[k % len(many)], x, y); k += 1
                for j in range(y, y + h):
                    for i in range(x, x + w): s.occ[j][i] = 5
def traces(s):
    for k in range(60):                                        # copper traces: straight, one 45 degree bend, a via at each end
        x, y = s.rnd.randrange(8, s.tw - 12), s.rnd.randrange(3, 14); n = s.rnd.randrange(2, 7); d = s.rnd.choice((-1, 1)); m = s.rnd.randrange(1, 3)
        cells = [(x + i, y) for i in range(n)] + [(x + n - 1 + i, y + d * i) for i in range(1, m + 1)] + [(x + n - 1 + m + i, y + d * m) for i in range(1, n)]
        if not all(0 <= a < s.tw and 0 <= b < 15 and not s.occ[b][a] for a, b in cells): continue
        Y, Y2 = y * 8 + 3, (y + d * m) * 8 + 3; X1 = (x + n - 1) * 8 + 4; X2 = X1 + m * 8
        for t in (0, 1): s.hl(x * 8 + 4, X1, Y + t, 1); s.line(X1, Y + t, X2, Y2 + t, 1); s.hl(X2, cells[-1][0] * 8 + 4, Y2 + t, 1)
        for a, b in (cells[0], cells[-1]): s.blit(VIA, a * 8, b * 8)
        for a, b in cells: s.occ[b][a] = 1
def interior(w):
    def f():
        th = THEMES[w]; s = level_scene(w, th, 3 + 2 * w); hang(s, w, th)
        if w == 8: traces(s)
        stand(s, th)
        return finish(s, w, th)
    f.__name__ = THEMES[w]['name']; return f
SCENES = [interior(w) for w in range(11)]
LIGHT_TREE = [[{2: 1, 1: 0}.get(c, c) if c != 3 else 3 for c in r] for r in P.TREE]
