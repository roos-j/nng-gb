"""Cuts the map pictures of src/art/scenes.py and src/art/island.py into tiles and writes them for the engine.

Every map has its own tiles. At most N_SLOTS tiles can be in video memory; as the camera moves, the tiles of the line
(row on the island, column in a world) that comes next are loaded into slots that no line near the screen uses. The
slots are assigned here: a tile is needed from its first line to its last one (or in several such stretches), and two
stretches may share a slot when no window of W lines touches both.

The island has one map per stage of the game (which clouds are left); they share their tiles. For every step from one
stage to the next there is a script that plays the clouds' retreat: a list of tile loads and cell changes, found here by
following what is in every slot, which starts from the one map's slots and ends with the other's (see reveal.c).

Output, in the banks of BANKS: src/gb/generated/map_cells.c, src/gb/generated/maps_*.c (tiles and, per line, the stretches that begin or end there),
src/gb/generated/maptab.c, src/gb/generated/mapgfx.h, src/gb/generated/hero.c. Also writes shots/maps.png and shots/stages.png."""
import sys, os, glob
import numpy as np
from src.art.px import tiles_of, image, Cv, sprite
from src.art import scenes as S, states as ST, island as I
OUT = 'src/gb/generated/'
AHEAD = 1
SLOTS = list(range(128 + 8, 256)) + list(range(24, 128))
WORLD_SLOTS = list(range(24, 128)) + list(range(136, 232))       # 232-255 are for the person who lives there (npc.h)
def people(st):
    """the lines of the island on which somebody may be in sight (world.c): the road block or the man before the sandbox, and Little Fermat at Addition
    World; Gregor on the way to Advanced Multiplication; and at the Temple the visitor who comes once it is complete.
    The last two talk with their portraits in tiles that are free at the moment (talk_free in world.c)"""
    r = [(232, 235, 46, 99) if 'sand' in st else (232, 255, 0 if len(st) == 2 else 46, 99)]             # slots, lines (sand: Herr K. walks into the sandbox)
    if 6 in st: r.append((232, 235, 0 if 10 in st and 'sand' not in st else 4, 34))            # Gregor, the visitor: one picture at a time
    return r
def assign(lines, W, SLOTS=SLOTS, people_from=None):
    use = {}
    for i, l in enumerate(lines):
        for t in l: use.setdefault(t, []).append(i)
    spans = []
    for t, u in use.items():
        u = sorted(set(u)); a = u[0]; p = a
        for x in u[1:]:
            if x - p >= W: spans.append([a, p, t]); a = x
            p = x
        spans.append([a, p, t])
    spans.sort(key=lambda s: (s[0], -s[1])); held = {k: [] for k in SLOTS}; where = {}
    allowed = lambda s: [k for k in SLOTS if not any(m <= k <= n and s[1] >= a and s[0] <= b for m, n, a, b in people_from or ())]
    clash = lambda s, k: [q for q in held[k] if s[0] - spans[q][1] < W and spans[q][0] - s[1] < W]
    # where somebody talks up on the island 20 slots from 136 on have to be free, above the panel and behind it (talk_slot)
    k_low = lambda s: people_from is not None and len(people_from) and people_from[-1][1] == 235 and any(s[1] >= a and s[0] <= a + 15 for a in ((13, 0) if people_from[-1][2] == 0 else (13,)))
    def put(i, depth, taboo):
        """a slot for span i; if there is none, others make room (depth: how far that may go)"""
        s = spans[i]; ks = [k for k in allowed(s) if k not in taboo]; free = [k for k in ks if not clash(s, k)]
        if free:
            low = k_low(s)
            k = max(free, key=lambda k: (k < 128 if low else k >= 128, k >= 232 and people_from is not None and len(people_from) > 1, max([spans[q][1] for q in held[k] if spans[q][1] < s[0]] or [-99])))
            held[k].append(i); where[i] = k; return True
        if not depth: return False
        for k in sorted(ks, key=lambda k: len(clash(s, k))):
            cl = clash(s, k)
            if len(cl) > 2: break
            for q in cl: held[k].remove(q)
            held[k].append(i); where[i] = k; done = []
            for q in cl:
                if not put(q, depth - 1, taboo | {k}): break
                done.append(q)
            else: return True
            for q in done: held[where[q]].remove(q)
            held[k].remove(i)
            for q in cl: held[k].append(q); where[q] = k
        return False
    for i, s in enumerate(spans):
        if not put(i, 2, frozenset()): raise SystemExit(f'too many tiles near line {s[0]} {people_from}')
    for i, s in enumerate(spans): s.append(where[i])
    for a in (0, 5, 13):
        if a == 5 and people_from and people_from[-1][2] == 0: continue      # (Gregor does not run any more once the Temple is open)
        if people_from and people_from[-1][1] == 235 and a >= people_from[-1][2]:
            n = len(set(range(136, 256)) - set(range(232, 236)) - {where[i] for i, s in enumerate(spans) if s[1] >= a and s[0] <= a + 15}); print('  free above the panel', a, n)
            if n < 20: raise SystemExit('too few')
    return spans, len(set(where.values()))
nums = lambda v: ','.join(map(str, v))
BANKS = [17, 18, 20, 21, 22, 40, 50, 53, 57, 58, 59, 60, 61, 62, 63, 48, 49, 13, 25, 33, 55, 31, 24, 42]
room = {b: {49: 7400, 33: 12400, 31: 4500, 24: 3800, 42: 4500, 13: 7700, 25: 9500, 48: 11900, 55: 9800}.get(b, 10500 if b in (49, 33) else 16300) for b in BANKS}; src = {b: [] for b in BANKS}
def place(size, text):
    """put C source of that many bytes into the first bank with room"""
    for b in BANKS:
        if room[b] >= size: room[b] -= size; src[b].append(text); return b
    raise SystemExit(f'no bank has room for {size} bytes: {room}')
maps = []
def add_map(cv, W, vert, people_from=None):
    t = tiles_of(cv); lines = t if vert else [list(c) for c in zip(*t)]
    spans, used = assign(lines, W, SLOTS if vert else WORLD_SLOTS, people_from); slot = {}
    for a, b, tl, k in spans:
        for l in range(a, b + 1): slot[(l, tl)] = k
    tw, th = cv.w // 8, cv.h // 8
    cells = [[slot[(y if vert else x, t[y][x])] for x in range(tw)] for y in range(th)]
    maps.append(dict(cv=cv, t=t, cells=cells, spans=spans, used=used, n=len(lines), stride=tw if vert else 96))
def write_map(i, tname, tbank, num):
    m = maps[i]; n = m['n']; A = [[] for _ in range(n)]; E = [[] for _ in range(n)]; out = ''
    for a, b, tl, k in m['spans']: A[a].append((k, b, num[tl])); E[b].append((k, a, num[tl]))
    for nm, L in (('A', A), ('E', E)):
        off = [0]
        for l in L: off.append(off[-1] + len(l))
        out += f'const uint16_t map{i}_{nm}o[] = {{{nums(off)}}};\n'
        out += f'const uint8_t map{i}_{nm}[] = {{' + ','.join(f'{k},{o},{t & 255},{t >> 8}' for l in L for k, o, t in l) + '};\n'
    size = 8 * len(m['spans']) + 4 * (n + 1)
    m['bank'] = place(size, out); m['tname'], m['tbank'] = tname, tbank
    rows = [r + [0] * (m['stride'] - len(r)) for r in m['cells']]
    m['cbank'] = place(m['stride'] * len(rows), f'const uint8_t map{i}_cells[] = {{\n' + ''.join(nums(r) + ',\n' for r in rows) + '};\n')
def pool(name, tiles): return place(16 * len(tiles), f'const uint8_t {name}[] = {{\n' + ''.join(nums(t) + ',\n' for t in tiles) + '};\n')
# ---- the worlds
for i, fn in enumerate(S.SCENES):
    add_map(fn(), 21 + AHEAD, False); u = sorted({s[2] for s in maps[i]['spans']})
    write_map(i, f'map{i}_tiles', pool(f'map{i}_tiles', u), {t: k for k, t in enumerate(u)})
    print(f'{fn.__name__:18} tiles {len(u):3} slots {maps[i]["used"]:3}')
# ---- the island, stage by stage
NW = len(S.SCENES)
def canvas(a):
    c = Cv(a.shape[1], a.shape[0]); c.p = a.tolist(); return c
base = np.array(I.land().p)
for st in I.STAGES: add_map(canvas(I.clouds(base, I.full(st))), 16 + AHEAD, True, people(st))
# Claude's second conversation can occur before the clouds have lifted.
# tight_talk keeps the 21 visible columns at Power World's door, including the panel area.
for st, m in zip(I.STAGES, maps[NW:]):
    if 3 in st:
        x, y = I.NODES[3]
        used = {c for row in m['cells'][y-7:y+9] for c in row[x-10:x+11]}
        assert len(set(range(136, 256)) - used - set(range(232, 236))) >= 20, st
u = sorted({s[2] for m in maps[NW:] for s in m['spans']}); num = {t: k for k, t in enumerate(u)}; tb = pool('island_tiles', u)
for k, st in enumerate(I.STAGES): write_map(NW + k, 'island_tiles', tb, num)
print('island tiles', len(u), 'slots', [m['used'] for m in maps[NW:]])
# ---- the clouds' retreat
def script(ia, ib, place_):
    """steps [(loads [(slot, tile)], cells {(x, y): slot})] that turn 16 rows of map ia into map ib"""
    A, Z = maps[NW + ia], maps[NW + ib]
    new = place_ == 'home'                                         # a new game: from stage 0 to clouds at once, and back
    lo = I.VIEW[place_]; hi = lo + 15
    folk = {k for m, n, a, b in people(I.STAGES[ia]) if lo <= b and hi >= a for k in range(m, n + 1 if new else min(n, m + 7) + 1)}          # who is standing there stays in sight
    slots = [k for k in SLOTS if k not in folk]
    keep = set() if new else {I.NODES[k] for k in I.STAGES[ia]}                     # their state tiles stay
    pos = [(x, y) for y in range(lo, hi + 1) for x in range(32) if (x, y) not in keep]
    have = {k: t for a, b, t, k in A['spans'] if a <= hi and b >= lo}          # what every slot holds
    pin = {k: t for a, b, t, k in Z['spans'] if a <= hi and b >= lo}           # what it must hold in the end
    home = {t: k for k, t in pin.items()}
    cur = {(x, y): A['cells'][y][x] for x, y in pos}; out = []
    def frame(want):
        while True:                                               # in several goes when there are not enough free slots
            need = {want[p] for p in pos}; where = {}
            for k, t in have.items():
                if t in need and (t not in where or home.get(t) == k): where[t] = k
            used = set(cur.values()) | set(where.values()); loads = []; todo = sorted(need - set(where))
            if len(need) > len(slots): raise SystemExit(f'a frame of step {ia} -> {ib} has {len(need)} tiles')
            for t in todo:
                free = [k for k in slots if k not in used]
                if not free: break
                k = home[t] if home.get(t) in free else min(free, key=lambda k: (k in pin, k in have))
                where[t] = k; have[k] = t; used.add(k); loads.append((k, t))
            ch = {p: where[want[p]] for p in pos if want[p] in where and where[want[p]] != cur[p]}
            assert loads or ch or not todo
            cur.update(ch); out.append([loads, ch, 0])
            if len(loads) == len(todo): out[-1][2] = 1; return
    c0 = 3 if new else min(max(I.NODES[place_][0] * 8 + 4 - 80, 0), 96) // 8
    # what is off screen gives its slots away until the last frame: it shows the commonest tile
    seen = [A['t'][y][x] for x, y in pos if c0 <= x <= c0 + 20 and y < hi]; dull = max(set(seen), key=lambda t: (seen.count(t), t))
    for q in I.beginning() if new else I.opening(I.STAGES[ia], I.STAGES[ib]):
        t = tiles_of(canvas(I.clouds(base, q)[lo * 8:hi * 8 + 8])); frame({(x, y): t[y - lo][x] if c0 <= x <= c0 + 20 and (new or y < hi) else dull for x, y in pos})
    frame({(x, y): Z['t'][y][x] for x, y in pos})
    for _ in range(60):                                           # now every tile goes to the slot where the map expects it
        used = set(cur.values())
        loads = [(k, t) for k, t in pin.items() if have.get(k) != t and k not in used]
        for k, t in loads: have[k] = t
        ch = {(x, y): home[Z['t'][y][x]] for x, y in pos if cur[x, y] != home[Z['t'][y][x]] and have.get(home[Z['t'][y][x]]) == Z['t'][y][x]}
        if not loads and not ch:
            bad = [k for k, t in pin.items() if have.get(k) != t]
            if not bad: break
            k = bad[0]; f = next(q for q in slots if q not in used and q not in pin or q not in used and have.get(q) != pin.get(q)); have[f] = have[k]; loads = [(f, have[k])]
            ch = {p: f for p in pos if cur[p] == k}
        cur.update(ch); out.append([loads, ch, 0])
    assert all(have.get(k) == t for k, t in pin.items()) and all(cur[x, y] == Z['cells'][y][x] for x, y in pos)
    return out
sts = [(ia, ib, pl, script(ia, ib, pl)) for ia, ib, pl in [*I.steps(), (0, 0, 'home')]]           # (the last one: a new game)
# all of the steps' tiles in pools of POOL; the island's own come first, in the pool written above
POOL = 1000
extra = sorted({t for *_, st in sts for l, _, _ in st for _, t in l} - set(u)); no = {t: k for k, t in enumerate(u)}
no.update({t: POOL + k for k, t in enumerate(extra)})
pools = [('island_tiles', tb)] + [(f'move_tiles{k}', pool(f'move_tiles{k}', extra[k:k + POOL])) for k in range(0, len(extra), POOL)]
print(len(extra), 'more tiles for the steps')
moves, codes = [], []
for ia, ib, pl, st in sts:
    code = []
    for l, ch, end in st:
        runs = []
        for (x, y), k in sorted(ch.items(), key=lambda q: (q[0][1], q[0][0])):
            if runs and runs[-1][1] == y and runs[-1][0] + len(runs[-1][2]) == x: runs[-1][2].append(k)
            else: runs.append([x, y, [k]])
        assert len(l) < 256 and len(runs) < 256
        code += [end, len(l)] + [v for k, t in l for v in (k, no[t] % POOL & 255, no[t] % POOL >> 8 | no[t] // POOL << 4)] + [len(runs)] + [v for x, y, r in runs for v in (x, y, len(r), *r)]
    codes.append(code)
    print(f'step {ia:2} -> {ib:2} ({pl}): {len(st)} steps, ends {[e for *_, e in st]}, {sum(len(l) for l, _, _ in st)} tiles, largest {max(len(l) for l, _, _ in st)}, {len(code)} bytes')
at = {j: place(len(codes[j]), f'const uint8_t move{j}[] = {{{nums(codes[j])}}};\n') for j in sorted(range(len(codes)), key=lambda j: -len(codes[j]))}          # the longest first: so they all fit
moves = [(ia, ib, pl, at[j], len(st)) for j, (ia, ib, pl, st) in enumerate(sts)]
for f in glob.glob(OUT + 'maps_*.c') + glob.glob(OUT + 'map_cells.c'): os.remove(f)
for b in BANKS:
    if src[b]: open(f'{OUT}maps_{b}.c', 'w').write(f'#pragma bank {b}\n/* generated by gfx_maps.py */\n#include <stdint.h>\n' + ''.join(src[b]))
print('free bytes in the map banks', room)
names = ['BORDER', 'OPEN', 'DONE', 'PERFECT', 'CLOSED', 'LOCK', 'RIM', 'SPARK']
NM = len(maps)
bit = lambda k: 11 if k == 'sand' else k
mask = lambda st: sum(1 << bit(k) for k in st if k not in ('home', 'shop'))
with open(OUT + 'mapgfx.h', 'w') as f:
    f.write('/* generated by gfx_maps.py */\n#ifndef MAPGFX_H\n#define MAPGFX_H\n#include <stdint.h>\n')
    f.write('/* a map picture: tiles, and per line the tile stretches that begin (a) or end (e) there, as (slot, the stretch\'s other end,\n'
            '   tile number low, high); ao/eo: where each line\'s entries start; cells: worlds 96 x 15, the island 32 x ISLAND_H */\n')
    f.write('typedef struct { uint8_t bank, tbank, cbank; const uint8_t *tiles; const uint16_t *ao; const uint8_t *a; const uint16_t *eo; const uint8_t *e; const uint8_t *cells; } MapGfx;\n')
    f.write(f'extern const MapGfx mapgfx[{NM}];       /* worlds 0-10, then the stages of the island */\n#define MAPTAB_BANK 9\n#define ISLAND {NW}\n#define ISLAND_H {I.H}\n#define NSTAGE {len(I.STAGES)}\n')
    f.write('#define STAGE_MASKS {' + ', '.join(hex(mask(s)) for s in I.STAGES) + '}      /* the places open in each stage: bit w world w, bit 11 the sandbox */\n')
    f.write('/* the clouds\' retreat from one stage to the next: tiles and steps (reveal.c);\n   row: the first row on screen */\n')
    f.write(f'typedef struct {{ uint8_t from, to, bank, steps, row; const uint8_t *code; }} Move;\n#define NMOVE {len(moves)}\nextern const Move moves[NMOVE];\n')
    f.write('/* the tiles of the steps, in pools of 1000 */\ntypedef struct { uint8_t bank; const uint8_t *tiles; } Pool;\nextern const Pool pools[];\n')
    f.write('/* tiles that are always loaded: the line above the text, what the middle of a level\'s disc shows, and a sparkle */\n')
    for k, nm in enumerate(names): f.write(f'#define MT_{nm} {128 + k}\n')
    f.write('#define N_STATE %d\nextern const uint8_t state_tiles[];\nextern const uint8_t hero_tiles[];\n#endif\n' % len(names))
with open(OUT + 'maptab.c', 'w') as f:
    f.write('/* generated by gfx_maps.py; bank 9: world.c copies the entry it needs */\n#pragma bank 9\n#include "mapgfx.h"\n')
    for t in sorted({m['tname'] for m in maps}): f.write(f'extern const uint8_t {t}[];\n')
    for i in range(NM): f.write(f'extern const uint8_t map{i}_A[], map{i}_E[], map{i}_cells[]; extern const uint16_t map{i}_Ao[], map{i}_Eo[];\n')
    f.write(f'const MapGfx mapgfx[{NM}] = {{\n' + ''.join(f'    {{{m["bank"]}, {m["tbank"]}, {m["cbank"]}, {m["tname"]}, map{i}_Ao, map{i}_A, map{i}_Eo, map{i}_E, map{i}_cells}},\n' for i, m in enumerate(maps)) + '};\n')
with open(OUT + 'movetab.c', 'w') as f:
    f.write('/* generated by gfx_maps.py; bank 9, with reveal.c */\n#pragma bank 9\n#include "mapgfx.h"\n')
    for j in range(len(moves)): f.write(f'extern const uint8_t move{j}[];\n')
    f.write('const Move moves[NMOVE] = {\n' + ''.join(f'    {{{a}, {b}, {bk}, {n}, {I.VIEW[pl]}, move{j}}},\n' for j, (a, b, pl, bk, n) in enumerate(moves)) + '};\n')
    for nm, bk in pools: f.write(f'extern const uint8_t {nm}[];\n')
    f.write('const Pool pools[] = {' + ', '.join(f'{{{bk}, {nm}}}' for nm, bk in pools) + '};\n')
one = lambda rows: tiles_of(rows)[0][0]
with open(OUT + 'hero.c', 'w') as f:
    f.write('#pragma bank 8\n/* generated by gfx_maps.py from src/art/states.py: the hero and the state tiles */\n#include <stdint.h>\nconst uint8_t hero_tiles[] = {\n')
    for nm in ('down0', 'down1', 'up0', 'up1', 'side0', 'side1', 'go'):
        for r in tiles_of(ST.hero(nm)):
            for t in r: f.write(nums(t) + ',\n')
    f.write('};\nconst uint8_t state_tiles[] = {\n' + ''.join(nums(tiles_of(ST.state(n))[0][0]) + ',\n' for n in names) + '};\n')
from PIL import Image
o = Image.new('RGB', (640, 11 * 124), (40, 40, 40))
for i in range(NW): o.paste(image(maps[i]['cv'], 1), (0, i * 124))
__import__('os').makedirs('shots', exist_ok=True); o.save('shots/maps.png')
o = Image.new('RGB', (5 * 264, 3 * (I.H * 8 + 8)), (40, 40, 40))
for i, m in enumerate(maps[NW:]): o.paste(image(m['cv'], 1), (i % 5 * 264, i // 5 * (I.H * 8 + 8)))
o.save('shots/stages.png')
