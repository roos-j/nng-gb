"""The island (world map) under its sea of clouds: one picture of the land, and for every stage of the game the clouds
that still lie over it. gfx_maps.py makes a map of each stage and an animation of each step from one stage to the next.
The geometry (places, roads) mirrors wm_build in src/gb/world.c; the test gb_maps.py checks that the two agree."""
import math
import numpy as np
from src.art.px import Cv, sprite
from src.art import props as P, buildings as B
from src.art.scenes import Scene
H = 77
NODES = {'home': (7, 71), 0: (19, 71), 'shop': (7, 62), 'sand': (22, 62), 1: (13, 54), 2: (22, 46), 3: (12, 46), 4: (22, 33),
         8: (12, 33), 5: (5, 20), 6: (13, 20), 7: (24, 20), 9: (20, 7), 10: (10, 7)}
# every road with the place whose uncovering opens it; it starts at the end that is reached first
EDGES = [(0, [(7, 71), (19, 71)]), (1, [(13, 71), (13, 54)]), ('shop', [(13, 62), (7, 62)]), ('sand', [(13, 62), (22, 62)]),
         (2, [(13, 54), (28, 54), (28, 46), (22, 46)]), (3, [(22, 46), (12, 46)]), (4, [(28, 46), (28, 33), (22, 33)]),
         (8, [(22, 33), (12, 33)]), (5, [(17, 33), (17, 26), (3, 26), (3, 20), (5, 20)]), (6, [(5, 20), (13, 20)]), (7, [(13, 20), (24, 20)]),
         (9, [(24, 20), (28, 20), (28, 7), (20, 7)]), (10, [(20, 7), (10, 7)])]
# what must be open before the beginning of a road can be seen
SEEN = {1: 'home', 'shop': 1, 'sand': 1, 2: 1, 3: 2, 4: 2, 8: 4, 5: 4, 6: 5, 7: 6, 9: 7, 10: 9}

def land():
    s = Scene(32, H, 1, 31)
    for _, r in EDGES: s.road(r)
    for p in NODES.values(): s.pad(*p); s.take(p[0] - 3, p[1] - 5, 7, 5)
    s.reserve_roads()
    # the coast repeats every 64 pixels, so that it needs few tiles
    wave = lambda t: 2 * math.sin(t * math.pi / 32) + 1.2 * math.sin(t * math.pi / 16 + 1)
    river = lambda x: 39.6 * 8 + 2 * wave(x)
    def sea(x, y):
        if x < 4 + wave(y) or x > 247 + wave(y + 24) or y < 6 + wave(x) or y > H * 8 - 6 + wave(x + 16): return True
        if x > 118 and river(x) - 8 < y < river(x) + 8: return True                             # the river past Implication
        return ((x - 112) / 26) ** 2 + ((y - 318) / 13) ** 2 < 1
    s.shape(sea, 2, 0)
    T, Pn = P.TREE, P.PINE
    # south: the village along the avenue
    for y in (58, 65): s.put(T, 11, y); s.put(T, 14, y)
    for x, y in ((26, 56), (28, 57), (26, 59), (28, 61), (26, 63), (2, 56), (4, 55), (1, 59), (26, 70), (28, 71), (27, 73), (1, 65),
                 (4, 49), (6, 48), (2, 47), (25, 48), (2, 42), (5, 43)): s.put(T, x, y)
    for x, y, w, h in ((18, 55, 5, 2), (25, 66, 4, 2), (18, 48, 4, 3)): s.field(x, y, w, h)
    s.put(P.COTTAGE, 4, 52)
    # west: the mountains of Power
    for m, x, y in ((P.mountain(40, 24, 2), 3, 37), (P.mountain(40, 24, 2), 8, 38), (P.mountain(24, 16, 4), 2, 35), (P.mountain(24, 16, 4), 6, 35)): s.put(m, x, y)
    for x, y in ((15, 37), (16, 41)): s.put(Pn, x, y)
    # river country and the workshop
    for x, y in ((25, 36), (19, 36), (21, 36), (23, 42), (25, 42), ): s.put(T, x, y)
    # the forest between the fortress and the dark keep
    for x in range(10, 27, 2):
        for y in (22, 24): s.put(Pn if x < 20 else P.DEAD, x + (y == 24), y)
    # north: the bakery and the marble coast
    for x, y in ((24, 3), (26, 1), (16, 9), (18, 10), (24, 9), (22, 10), (25, 5)): s.put((P.LOLLI, P.CUPCAKE)[(x + y) % 2], x, y)
    for x, y in ((2, 2), (4, 2), (14, 1), (5, 5), (3, 5), (15, 5), (2, 8), (6, 9), (9, 9), (13, 9)): s.put(P.CYPRESS if (x + y) % 3 else P.COLUMN, x, y)
    s.scatter([(P.BUSH, .5), (P.ROCK, .3), (P.FLOWER, .8), (P.FLOWER2, .6)], 60)
    s.tufts(60)
    names = {'home': B.home, 'shop': B.shop, 'sand': B.sandbox, **{i: B.ALL[i] for i in range(11)}}
    for k, (x, y) in NODES.items(): s.blit(names[k](), (x - 3) * 8, (y - 5) * 8)
    s.draw_roads()
    return s

# ------------------------------------------------------------------------------------------ the stages
def closure(ws):
    s = {'home', 0} | set(ws)
    if 1 in s: s.add('shop')
    return frozenset(s)
STAGES = [closure(()), closure((1,)), closure((1, 2))]
for p in ((), (3,)):
    for c in ((), (8,), (8, 5), (8, 5, 6)): STAGES.append(closure((1, 2, 4) + p + c))
STAGES += [closure((1, 2, 3, 4, 8, 5, 6, 7)), closure((1, 2, 3, 4, 8, 5, 6, 7, 9)), closure(range(11))]
STAGES.append(closure(list(range(11)) + ['sand']))
def steps():
    """(from stage, to stage, place uncovered)"""
    for i, a in enumerate(STAGES):
        for j, b in enumerate(STAGES):
            d = b - a - {'shop'}
            if a < b and len(d) == 1: yield i, j, next(iter(d))

# ------------------------------------------------------------------------------------------ the clouds
R = 11.5
def seg(r):
    for (x0, y0), (x1, y1) in zip(r, r[1:]):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1): yield (x0 + (x1 - x0) * i / n) * 8 + 4, (y0 + (y1 - y0) * i / n) * 8 + 4
def cover(stage):
    """{(i, j): distance to the open land} for every puff of cloud there is; puff (i, j) is at PUFF(i, j)"""
    if 'sand' in stage: return {}
    pts = []
    for k in stage:
        x, y = NODES[k]; pts += [((x + dx) * 8 + 4, (y - 2) * 8 + dy, 37) for dx in (-1.6, 1.6) for dy in (-6, 8)]
    for k, r in EDGES:
        if k in stage: pts += [(x, y, 17) for x, y in seg(r)]
    base = list(pts)
    for k, r in EDGES:                                          # roads that lead on, into the clouds
        if k in stage or SEEN[k] not in stage: continue
        n = 0
        for x, y in seg(r):
            if min(math.hypot(x - a, y - b) - c for a, b, c in base) > -2: n += 1
            if n > {'sand': 20, 7: 14}.get(k, 2): break           # (there is a man standing on the one to the sandbox, and Gregor)
            pts.append((x, y, 12))
    puffs = {}; hidden = [p for k, p in NODES.items() if k not in stage]
    for j in range(-1, H + 2):
        for i in range(-1, 18):
            x, y = PUFF(i, j); d = min(math.hypot(x - a, y - b) - c for a, b, c in pts)
            if d > 6 or any(abs(x - a * 8 - 4) < 24 and -44 < y - b * 8 < 7 for a, b in hidden): puffs[i, j] = max(d, 1)
    for _ in range(4):                                          # no lonely puffs
        for k in [k for k in puffs if sum(q in puffs for q in near(*k)) < 3 and 0 < k[0] < 15 and 0 < k[1] < H]: del puffs[k]
    return puffs
def PUFF(i, j): return i * 16 + (8 if j % 2 else 0), j * 8 + 4
def near(i, j):
    a = -1 if j % 2 == 0 else 0
    return (i - 1, j), (i + 1, j), (i + a, j - 1), (i + a + 1, j - 1), (i + a, j + 1), (i + a + 1, j + 1)
def discs(shape, ps, dx, dy, grow):
    m = np.zeros(shape, bool)
    for x, y, r in ps:
        r += grow; x += dx; y += dy
        y0, y1, x0, x1 = max(int(y - r) - 1, 0), min(int(y + r) + 2, shape[0]), max(int(x - r) - 1, 0), min(int(x + r) + 2, shape[1])
        if y0 >= y1 or x0 >= x1: continue
        yy, xx = np.mgrid[y0:y1, x0:x1]; m[y0:y1, x0:x1] |= (xx - x) ** 2 + (yy - y) ** 2 <= r * r
    return m
def clouds(pic, puffs):
    """the picture (array of shades) under the puffs {(i, j): radius}"""
    pic = pic.copy()
    if not puffs: return pic
    ps = [(*PUFF(*k), r) for k, r in sorted(puffs.items(), key=lambda q: (q[0][1], q[0][0]))]
    sh = discs(pic.shape, ps, 3, 6, -.1); pic[sh & (pic < 2)] = 2                                  # the shadow on the land
    pic[discs(pic.shape, ps, 0, 0, 1.6)] = 3
    for x, y, r in ps:
        y0, y1, x0, x1 = max(int(y - r) - 1, 0), min(int(y + r) + 2, pic.shape[0]), max(int(x - r) - 1, 0), min(int(x + r) + 2, pic.shape[1])
        if y0 >= y1 or x0 >= x1: continue
        yy, xx = np.mgrid[y0:y1, x0:x1]; d = np.hypot(xx - x, yy - y); v = pic[y0:y1, x0:x1]
        v[d <= r] = 0; v[(d <= r) & (d > r - 1)] = 1
    return pic
def full(stage): return {k: R for k in cover(stage)}
FRAMES = 8
def opening(a, b):
    """the frames between two stages: the puffs shrink away, nearest to the open land first"""
    A, Z = cover(a), cover(b); gone = {k: d for k, d in A.items() if k not in Z}
    lo, hi = min(gone.values()), max(gone.values()); w = .4; out = []
    for f in range(1, FRAMES):
        t = f / FRAMES * (1 + w); q = {}
        for k, d in A.items():
            if k not in gone: q[k] = R; continue
            u = (t - (d - lo) / (hi - lo or 1)) / w; r = R * (1 - min(max(u, 0), 1) ** 1.3)
            if r > 3: q[k] = r
        out.append(q)
    return out
def beginning():
    """the frames of a new game: clouds everywhere, then they draw back from the hero's house"""
    Z = cover(STAGES[0]); A = {(i, j): math.hypot(PUFF(i, j)[0] - NODES['home'][0] * 8 - 4, PUFF(i, j)[1] - NODES['home'][1] * 8 + 12) for j in range(-1, H + 2) for i in range(-1, 18)}
    gone = {k: d for k, d in A.items() if k not in Z and k[1] > H - 20}; hi = max(gone.values()); w = .3; n = 12; out = [{k: R for k in A}]
    for f in range(1, n):
        t = f / n * (1 + w); q = {}
        for k, d in A.items():
            if k not in gone: q[k] = R; continue
            r = R * (1 - min(max((t - d / hi) / w, 0), 1) ** 1.3)
            if r > 3: q[k] = r
        out.append(q)
    return out
# the first of the 15 rows on screen while a place is uncovered
VIEW = {k: min(max(NODES[k][1] - 7, 0), H - 16) for k in NODES if k not in ('home', 'shop')}
VIEW['home'] = H - 16                                           # a new game: the screen shows the 15 rows from the second one on
VIEW[1] = 48                                                     # Addition World and the shop
