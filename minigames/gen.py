"""The data of the minigames' test ROM: font, portraits, figures, pictures, goals and statements -> build/*.c.
It also copies src/*.c to build/, with the symbols in their texts turned into the font's codes."""
import sys, os, re, random, itertools, math
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE)); os.chdir(HERE)
os.makedirs('build', exist_ok=True)
from art.px import Cv, tiles_of
from art import people as P
import fontart
random.seed(57)
GLYPH = {'→': 11, '←': 2, '↑': 8, '↓': 9, '►': 3, '≠': 12, '≤': 13, '∨': 15, '∧': 16, '¬': 20, '↔': 21, '×': 23, 'ü': 64, 'Ⓐ': 36, 'Ⓑ': 38, '✓': 4, '·': 26}
PAIR = {'Ⓢ': (96, 92), 'Ⓣ': (96, 126)}                   # SELECT, START
def codes(s):
    out = []
    for c in s: out += list(PAIR[c]) if c in PAIR else [GLYPH.get(c, ord(c))]
    assert all(0 < c < 128 for c in out), s
    return out
def esc(s): return ''.join('\\%03o' % c if not 32 <= c < 127 or c in (92, 34) else chr(c) for c in codes(s))
class Out:
    def __init__(s, name, bank): s.f = open(f'build/{name}.c', 'w'); s.f.write((f'#pragma bank {bank}\n' if bank else '') + '#include "common.h"\n')
    def arr(s, name, v, t='uint8_t'): s.f.write(f'const {t} {name}[{len(v)}] = {{' + ','.join(map(str, v)) + '};\n')
    def strs(s, name, v): s.f.write(f'const char * const {name}[{len(v)}] = {{\n' + ',\n'.join('"' + esc(x) + '"' for x in v) + '};\n')
    def tiles(s, name, cvs):
        """the canvases one after the other, row by row"""
        t = [b for c in cvs for r in tiles_of(c) for x in r for b in x]; s.arr(name, t); return len(t) // 16
    def pic(s, name, cv, base=144, room=112):
        """a picture for the background: its different tiles and its map"""
        ts = {}; m = [ts.setdefault(t, len(ts)) + base for r in tiles_of(cv) for t in r]
        assert len(ts) <= room, (name, len(ts))
        s.arr(name + '_t', [b for t in ts for b in t]); s.arr(name + '_m', m); s.f.write(f'const uint8_t {name}_n = {len(ts)};\n')
        return len(ts)
def columns(cv):
    """for 8 x 16 or 8 x 24 pieces: the tiles from top to bottom"""
    return cv

# ------------------------------------------------------------------ common (bank 0)
o = Out('d_common', 0)
o.arr('font', [b for g in fontart.font() for b in g])
def one(f):
    c = Cv(8, 8, 0); f(c); return c
def fr(l, r, t, b):
    c = Cv(8, 8, 0)
    if t: c.hl(0, 7, 2)
    if b: c.hl(0, 7, 5)
    if l: c.vl(2, 0, 7)
    if r: c.vl(5, 0, 7)
    for y in range(8):
        for x in range(8):
            if (l and x < 2) or (r and x > 5) or (t and y < 2) or (b and y > 5): c.px(x, y, 0)
    for on, x, y in ((l and t, 2, 2), (r and t, 5, 2), (l and b, 2, 5), (r and b, 5, 5)):
        if on: c.px(x, y, 0)
    return c
heart = P.fig(P.HEART); hollow = Cv(8, 8, 0)
for y in range(8):
    for x in range(8): hollow.px(x, y, 1 if heart.p[y][x] else 0)
def bar(n):
    c = Cv(8, 8, 0); c.hl(0, 7, 1); c.hl(0, 7, 6)
    for x in range(n): c.vl(x, 2, 5, 2)
    return c
o.tiles('common_t', [Cv(8, 8, 0), Cv(8, 8, 1), Cv(8, 8, 2), Cv(8, 8, 3), fr(1, 0, 1, 0), fr(0, 0, 1, 0), fr(0, 1, 1, 0), fr(1, 0, 0, 0), fr(0, 1, 0, 0), fr(1, 0, 0, 1), fr(0, 0, 0, 1), fr(0, 1, 0, 1), heart, hollow, bar(8), bar(0)])
# "PAUSE" as sprites: white letters on black
F = fontart.font()
def letter(ch):
    c = Cv(8, 8, 3)
    for y in range(8):
        for x in range(8):
            if F[ord(ch)][y] >> (7 - x) & 1: c.px(x, min(y + 1, 7), 1)
    return c
o.tiles('pause_t', [letter(c) for c in 'PAUSE'])

# ------------------------------------------------------------------ people: the hosts of the eight games
HOSTS = [3, 12, 10, 9, 13, 4, 15, 1]        # Sensei, Herr K., Octavia, Max Pain, Gregor, the Count, Little Fermat, Dr. Rieux
o = Out('d_people', 1)
o.tiles('faces', [P.FACES[h]() for h in HOSTS])
figs = lambda s: [P.fig(s), P.bob(P.fig(s))]
o.tiles('figures', [c for h in HOSTS for c in (figs(P.FIG[h]) if h != 15 else [P.fig(P.DOG['sit0']), P.fig(P.DOG['sit1'])])])

# ------------------------------------------------------------------ 1 Rewrite Rush
V = 'abc'
LEM = {   # name: (tier, left, right); x y z stand for terms
 'add_zero': (0, ('+', 'x', '0'), 'x'), 'zero_add': (0, ('+', '0', 'x'), 'x'), 'add_succ': (0, ('+', 'x', ('s', 'y')), ('s', ('+', 'x', 'y'))),
 'succ_add': (0, ('+', ('s', 'x'), 'y'), ('s', ('+', 'x', 'y'))),
 'mul_zero': (1, ('*', 'x', '0'), '0'), 'zero_mul': (1, ('*', '0', 'x'), '0'), 'mul_one': (1, ('*', 'x', '1'), 'x'), 'one_mul': (1, ('*', '1', 'x'), 'x'),
 'mul_succ': (1, ('*', 'x', ('s', 'y')), ('+', ('*', 'x', 'y'), 'x')), 'succ_mul': (1, ('*', ('s', 'x'), 'y'), ('+', ('*', 'x', 'y'), 'y')), 'two_mul': (1, ('*', '2', 'x'), ('+', 'x', 'x')),
 'pow_zero': (2, ('^', 'x', '0'), '1'), 'pow_one': (2, ('^', 'x', '1'), 'x'), 'one_pow': (2, ('^', '1', 'x'), '1'), 'pow_succ': (2, ('^', 'x', ('s', 'y')), ('*', ('^', 'x', 'y'), 'x')),
 'pow_two': (2, ('^', 'x', '2'), ('*', 'x', 'x')), 'mul_add': (2, ('*', 'x', ('+', 'y', 'z')), ('+', ('*', 'x', 'y'), ('*', 'x', 'z'))), 'add_mul': (2, ('*', ('+', 'x', 'y'), 'z'), ('+', ('*', 'x', 'z'), ('*', 'y', 'z')))}
NAMES = list(LEM)
def match(p, t, s):
    if p in ('x', 'y', 'z'):
        if p in s: return s[p] == t
        s[p] = t; return True
    if isinstance(p, str) or isinstance(t, str): return p == t
    return len(p) == len(t) and p[0] == t[0] and all(match(a, b, s) for a, b in zip(p[1:], t[1:]))
def inst(p, s): return s.get(p, p) if isinstance(p, str) else (p[0],) + tuple(inst(a, s) for a in p[1:])
def subterms(t):
    yield t
    if not isinstance(t, str):
        for a in t[1:]: yield from subterms(a)
def replace(t, a, b): return b if t == a else t if isinstance(t, str) else (t[0],) + tuple(replace(x, a, b) for x in t[1:])
def rw(t, n):
    """as rw does: the first place that fits, then everywhere the same term stands"""
    for u in subterms(t):
        s = {}
        if match(LEM[n][1], u, s): return replace(t, u, inst(LEM[n][2], s))
PREC = {'=': 0, '+': 1, '*': 2, '^': 3, 's': 4}
def show(t, p=0, right=False):
    if isinstance(t, str): return t
    if t[0] == 's': r = 'succ ' + show(t[1], 5)
    elif t[0] == '^': r = show(t[1], 4) + ' ^ ' + show(t[2], 4)
    else: r = show(t[1], PREC[t[0]]) + f' {t[0]} ' + show(t[2], PREC[t[0]] + 1)
    return f'({r})' if PREC[t[0]] < p else r
def value(t, e):
    if isinstance(t, str): return e[t] if t in e else int(t)
    if t[0] == 's': return value(t[1], e) + 1
    a, b = (value(x, e) for x in t[1:]); return a + b if t[0] == '+' else a * b if t[0] == '*' else a ** b if t[0] == '^' else a == b
def term(d, tier):
    if d == 0 or random.random() < .15: return random.choice('aabbc0' + ('12' if tier else '0'))
    k = random.random()
    if k < .22: return ('s', random.choice('abc'))
    op = random.choice(['++++', '+***', '+*^^'][tier]); return (op, term(d - 1, tier), term(d - 1, tier))
def normal(t):
    for _ in range(30):
        for n in NAMES:
            if n in ('mul_add', 'add_mul', 'pow_two', 'two_mul'): continue
            u = rw(t, n)
            if u: t = u; break
        else: return t
    return t
GOALS, seen = [], set()
want = {0: 45, 1: 60, 2: 60}
while any(want.values()):
    tier = random.choice([k for k in want if want[k]]); l = term(2, tier)
    if isinstance(l, str): continue
    r = normal(l); g = ('=', l, r) if random.random() < .75 else ('=', r, l); t = show(g)
    if l == r or len(t) > 18 or t in seen: continue
    app = {n: rw(g, n) for n in NAMES}; app = {n: u for n, u in app.items() if u}
    mine = [n for n in app if LEM[n][0] <= tier and len(show(app[n])) <= 18]
    if not any(LEM[n][0] == tier for n in mine) or not mine: continue
    # (statements like 0 ^ 0 = 1 are fine: that is how the game has it)
    for e in ({'a': 2, 'b': 3, 'c': 5}, {'a': 0, 'b': 1, 'c': 4}): assert value(g, e), t
    for n in mine:
        for e in ({'a': 2, 'b': 3, 'c': 5}, {'a': 0, 'b': 1, 'c': 4}): assert value(app[n], e), (t, n)
    seen.add(t); want[tier] -= 1; GOALS.append((tier, t, app, mine))
GOALS.sort(key=lambda g: g[0])
o = Out('d_rush', 2)
o.strs('rush_names', NAMES); o.arr('rush_tier_l', [sum(1 for n in NAMES if LEM[n][0] <= k) for k in range(3)]); o.arr('rush_tier_g', [sum(1 for g in GOALS if g[0] <= k) for k in range(3)])
res, first = [], []
for tier, t, app, mine in GOALS: first.append(len(res)); res += [(NAMES.index(n), show(app[n])) for n in mine]
first.append(len(res))
o.strs('rush_goal', [g[1] for g in GOALS]); o.arr('rush_app', [sum(1 << NAMES.index(n) for n in g[2]) for g in GOALS], 'uint32_t')
o.arr('rush_first', first, 'uint16_t'); o.arr('rush_lem', [r[0] for r in res]); o.strs('rush_res', [r[1] for r in res])
c = Cv(160, 32, 1)          # the lane: tatami mats between two posts
c.rect(0, 0, 7, 31, 2, None); c.rect(152, 0, 159, 31, 2, None); c.vl(7, 0, 31, 3); c.vl(152, 0, 31, 3)
for x in (3, 156): c.vl(x, 4, 12, 1); c.vl(x, 20, 28, 1)
c.vl(56, 0, 15, 2); c.vl(103, 0, 15, 2); c.hl(8, 151, 15, 2); c.vl(32, 16, 31, 2); c.vl(80, 16, 31, 2); c.vl(127, 16, 31, 2); c.hl(8, 151, 31, 2)
o.pic('rush_bg', c)

# ------------------------------------------------------------------ 2 Tauto or not?
RAW = '''P → P|P ∨ ¬P|P ∧ ¬P|P → Q|P ∧ Q → P|P → P ∧ Q|P → P ∨ Q|P ∨ Q → P|¬¬P → P|P → ¬¬P|P ↔ P|¬(P ∧ ¬P)|P ∨ Q → Q ∨ P|P ∧ Q → Q ∧ P|P → ¬P|¬P → P|P ↔ ¬P|(P → Q) → Q|P ∨ Q
P → Q → P|P → Q → Q|(P → Q) → Q → P|P ∧ Q → P ∨ Q|P ∨ Q → P ∧ Q|¬(P ∨ Q) → ¬P|¬(P ∧ Q) → ¬P|¬P → P → Q|P ∧ ¬P → Q|P ∨ ¬P → Q|(P → Q) ∨ P|(P → Q) ∧ P → Q|(P → Q) ∧ Q → P|P ∨ Q → ¬P → Q|P ∧ (P → Q) → Q|(P → Q) ∨ (Q → P)|¬P ∨ Q → P → Q|(P → ¬P) → ¬P|(¬P → P) → P|(P → Q) → ¬P ∨ Q|(P → ¬P) → P|¬(P → Q) → P|¬(P → Q) → Q|¬(P → Q) → ¬Q|¬(P ↔ ¬P)|(P ↔ Q) → P → Q|(P → Q) → (P ↔ Q)
(P → Q) → ¬Q → ¬P|(P → Q) → ¬P → ¬Q|(¬Q → ¬P) → P → Q|¬(P ∧ Q) → ¬P ∨ ¬Q|¬(P ∧ Q) → ¬P ∧ ¬Q|¬(P ∨ Q) → ¬P ∧ ¬Q|¬(P ∨ Q) ↔ ¬P ∨ ¬Q|((P → Q) → P) → P|((P → Q) → Q) → P|((P → Q) → P) → Q|(P → Q) → P ∨ R → Q ∨ R|(P → Q) → P ∧ R → Q ∧ R|(P → Q) → Q ∨ R → P ∨ R|(P → Q) ∧ (Q → R) → P → R|(P → Q) ∧ (P → R) → Q → R|(P → Q) ∧ (R → Q) → P → R|P ∧ (Q ∨ R) → (P ∧ Q) ∨ R|(P ∧ Q) ∨ R → P ∧ (Q ∨ R)|P ∨ (Q ∧ R) ↔ (P ∨ Q) ∧ (P ∨ R)|P ∨ (Q ∧ R) ↔ (P ∧ Q) ∨ (P ∧ R)|(P ∧ Q → R) → P → Q → R|(P ∨ Q → R) → P → R|(P ∧ Q → R) → P → R|(P → R) → P ∧ Q → R|(P → R) → P ∨ Q → R|(P → Q ∨ R) → (P → Q) ∨ (P → R)|(P ∧ Q → R) → (P → R) ∨ (Q → R)|(P ∨ Q → R) ↔ (P → R) ∧ (Q → R)|(P ↔ Q) ∨ (Q ↔ R) ∨ (P ↔ R)|(P → Q) ∨ (Q → R)|(P → Q) ∨ (P → R)|(P ∨ Q) ∧ (¬P ∨ R) → Q ∨ R|(P ∨ Q) ∧ (¬P ∨ R) → R|((P ↔ Q) ↔ R) → (P ↔ (Q ↔ R))|(P → Q → R) → (P → Q) → R|(P → Q → R) → Q → P → R|(P → Q → R) → R → Q → P'''
def parse(s):
    toks = re.findall(r'[PQR()¬∧∨→↔]', s); pos = [0]
    def peek(): return toks[pos[0]] if pos[0] < len(toks) else None
    def atom():
        t = toks[pos[0]]; pos[0] += 1
        if t == '¬': a = atom(); return lambda v: not a(v)
        if t == '(': a = iff(); assert peek() == ')'; pos[0] += 1; return a
        assert t in 'PQR', s; return lambda v: v[t]
    def conj():
        a = atom()
        if peek() == '∧': pos[0] += 1; b = conj(); return lambda v: a(v) and b(v)
        return a
    def disj():
        a = conj()
        if peek() == '∨': pos[0] += 1; b = disj(); return lambda v: a(v) or b(v)
        return a
    def imp():
        a = disj()
        if peek() == '→': pos[0] += 1; b = imp(); return lambda v: (not a(v)) or b(v)
        return a
    def iff():
        a = imp()
        if peek() == '↔': pos[0] += 1; b = imp(); return lambda v: a(v) == b(v)
        return a
    f = iff(); assert pos[0] == len(toks), s; return f
def split(s):
    """at most three lines of 18, broken before connectives: as few lines as possible, then as far outside as possible"""
    at = [i for i, c in enumerate(s) if c in '→∧∨↔']; cost = lambda i: 4 * (s[:i].count('(') - s[:i].count(')')) + '↔→∨∧'.index(s[i])
    for n in range(3):
        best = None
        for br in itertools.combinations(at, n):
            ls = [s[a:b].rstrip() for a, b in zip((0,) + br, br + (len(s),))]
            if max(map(len, ls)) > 18: continue
            k = (sum(map(cost, br)), max(map(len, ls)))
            if best is None or k < best[0]: best = k, ls
        if best and (n == 2 or best[0][0] < 4): return best[1] + [''] * (2 - n)
    raise SystemExit(s)
T = []; tiers = []
for row in RAW.split('\n'):
    for s in row.split('|'):
        f = parse(s); vs = [v for v in 'PQR' if v in s]; bad = [m for m in range(1 << len(vs)) if not f({v: m >> i & 1 for i, v in enumerate(vs)})]
        T.append((split(s), len(vs), bad[0] if bad else 255))
    tiers.append(len(T))
print(len(T), 'statements,', sum(t[2] == 255 for t in T), 'true;', len(GOALS), 'goals,', len(res), 'rewrites')
o = Out('d_tauto', 3)
o.strs('tauto_a', [t[0][0] for t in T]); o.strs('tauto_b', [t[0][1] for t in T]); o.strs('tauto_c', [t[0][2] for t in T]); o.arr('tauto_vars', [t[1] for t in T]); o.arr('tauto_bad', [t[2] for t in T]); o.arr('tauto_tier', tiers)

# ------------------------------------------------------------------ 3 Prime Sieve
D57 = ['.###.#...##..###.#.###...#.###.', '..#...##....#....#....#....#...###.', '.###.#...#....#...#...#...#...#####', '####.....#....#.###.....#....#####.', '...#...##..#.#.#..#.#####...#....#.', '######....####.....#....##...#.###.', '..##..#...#....####.#...##...#.###.', '#####....#...#...#...#....#....#...', '.###.#...##...#.###.#...##...#.###.', '.###.#...##...#.####....#...#..##..']
D57[0] = '.###.#...##...##...##...##...#.###.'
def ball(n):
    c = Cv(16, 16, 0); c.disc(7.5, 7.5, 7.6, 1); s = str(n); x = 8 - 3 * len(s) + (1 if len(s) == 1 else 0)
    for ch in s:
        for i, b in enumerate(D57[int(ch)]):
            if b == '#': c.px(x + i % 5, 4 + i // 5, 3)
        x += 6
    return c
o = Out('d_sieve', 4)
b1 = Cv(24, 8, 0); b1.poly([(0, 0), (23, 0), (20, 7), (3, 7)], 2); b1.hl(1, 22, 1, 1)
for x in range(4, 21, 4): b1.vl(x, 3, 6, 1)
o.tiles('sieve_spr', [b1, P.fig(P.FIG[10]), P.bob(P.fig(P.FIG[10]))])
o.tiles('sieve_ball', [ball(n) for n in range(2, 100)])
o.arr('sieve_div', [next((d for d in range(2, n) if n % d == 0), 0) for n in range(2, 100)])
c = Cv(160, 128, 0)        # a hall with columns
c.rect(0, 0, 159, 7, 1, None); c.hl(0, 159, 7, 3); c.hl(0, 159, 5, 2)
for x in (0, 136):
    c.rect(x + 2, 8, x + 21, 13, 0); c.rect(x + 5, 14, x + 18, 111, 0)
    for i in (8, 12, 15): c.vl(x + i, 15, 110, 1)
    c.rect(x + 1, 110, x + 22, 117, 0)
c.rect(0, 118, 159, 127, 1, None); c.hl(0, 159, 118, 3)
for x in range(10, 160, 24): c.hl(x, x + 8, 122, 2)
o.pic('sieve_bg', c)

# ------------------------------------------------------------------ 4 Euclid's Tiles
o = Out('d_euclid', 5)
def dough(k):
    c = Cv(8, 8, 1)
    for x, y in ((2, 1), (6, 4), (3, 6)) if k == 0 else ((1, 3), (5, 6)): c.px(x, y, 2)
    return c
def piece(l, r, t, b, f=0):
    c = Cv(8, 8, f)
    if t: c.hl(0, 7, 0)
    if l: c.vl(0, 0, 7)
    if r: c.vl(7, 0, 7); c.vl(6, 1 if t else 0, 7, 2)
    if b: c.hl(0, 7, 7); c.hl(1 if l else 0, 7 if not r else 6, 6, 2)
    return c
nine = lambda f: [piece(x == 0, x == 2, y == 0, y == 2, f) for y in range(3) for x in range(3)] + [piece(1, 1, 1, 1, f)]
table = Cv(8, 8, 2)
over = Cv(8, 8, 3); over.line(0, 0, 7, 7, 1); over.line(7, 0, 0, 7, 1)
o.tiles('euclid_t', [table, dough(0), dough(1)] + nine(0) + nine(2) + [over])          # 144.. : 3 + piece, 13 + the cutter
# ------------------------------------------------------------------ 5 Nim
o = Out('d_nim', 5)
c = Cv(16, 16, 1); c.poly([(3, 6), (7, 3), (12, 4), (14, 9), (11, 13), (4, 13), (1, 10)], 0); c.poly([(9, 12), (12, 7), (13, 9), (11, 12)], 2, None); c.px(5, 6, 1); c.px(6, 6, 1)
d = Cv(16, 16, 1); d.poly([(3, 6), (7, 3), (12, 4), (14, 9), (11, 13), (4, 13), (1, 10)], 2)
c2 = Cv(16, 16, 1); c2.hl(5, 10, 11, 2)
o.tiles('nim_t', [c, d, c2])
# ------------------------------------------------------------------ 6 Successor Stack
o = Out('d_stack', 6)
def slab(x0, x1, f):
    """eight wide, sixteen high; the block from x0 to x1 (outside: sky)"""
    c = Cv(8, 16, 0)
    for x in range(max(x0, 0), min(x1, 7) + 1):
        c.vl(x, 0, 15, f); c.px(x, 0, 3); c.px(x, 15, 3); c.px(x, 1, 0); c.px(x, 14, 2 if f == 1 else 3)
    if 0 <= x0 <= 7: c.vl(x0, 0, 15)
    if 0 <= x1 <= 7: c.vl(x1, 0, 15)
    return c
S6 = []
for f in (1, 2): S6 += [slab(k, 99, f) for k in range(8)] + [slab(-9, k, f) for k in range(8)] + [slab(-9, 99, f)]
o.tiles('stack_t', S6)                                      # shade * 34 + left k * 2 | 16 + right k * 2 | 32 middle
def spr(cv):
    d = Cv(cv.w, cv.h, 0)
    for y in range(cv.h):
        for x in range(cv.w): d.px(x, y, {0: 1, 1: 1, 2: 2, 3: 3}[cv.p[y][x]])
    return d
o.tiles('stack_s', [spr(slab(0, 99, 1)), spr(slab(-9, 7, 1)), spr(slab(-9, 99, 1))])
c = Cv(160, 128, 0)
def cloud(x, y):
    for dx, dy, r in ((0, 0, 5), (8, -3, 7), (17, 0, 5)): c.disc(x + dx, y + dy, r, 1, None)
    c.rect(x - 5, y + 1, x + 22, y + 9, 0, None); c.hl(x - 4, x + 21, y + 1, 2)
cloud(20, 24); cloud(116, 40)
for x, h in ((0, 24), (8, 40), (24, 16), (120, 24), (136, 48), (144, 32)):
    c.rect(x, 112 - h, x + 15, 112, 1, 2)
    for y in range(116 - h, 108, 8):
        for i in (3, 11): c.rect(x + i, y, x + i + 1, y + 2, 2, None)
c.rect(0, 112, 159, 127, 2, None); c.hl(0, 159, 112, 3)
c.rect(48, 96, 111, 127, 0)
for y, r in enumerate(['..####..', '.##..##.', '.##..##.', '.##..##.', '.##..##.', '.##..##.', '..####..']):
    for x, b in enumerate(r):
        if b == '#': c.rect(72 + 2 * x, 105 + 2 * y, 73 + 2 * x, 106 + 2 * y, 3, None)
o.pic('stack_bg', c, base=144 + 68, room=44)
# ------------------------------------------------------------------ 7 Fetch
o = Out('d_fetch', 6)
stick = [Cv(8, 8, 0) for _ in range(2)]; stick[0].line(0, 5, 7, 3, 3); stick[0].line(0, 6, 7, 4, 2); stick[1].line(3, 0, 5, 7, 3); stick[1].line(4, 0, 6, 7, 2)
paper = Cv(8, 8, 0); paper.rect(1, 0, 6, 7, 1); paper.hl(3, 4, 2, 3); paper.hl(3, 4, 4, 3)
splash = Cv(16, 8, 0)
for x, y in ((2, 3), (4, 1), (7, 2), (8, 0), (11, 1), (13, 3), (5, 4), (10, 4)): splash.px(x, y, 3); splash.px(x, y + 1, 2)
splash.hl(3, 12, 6, 3)
mark = Cv(8, 8, 0); mark.poly([(1, 1), (6, 1), (4, 5), (3, 5)], 3)
dog = [P.fig(P.DOG[k]) for k in ('side0', 'side1', 'sit0', 'sit1')]; hero = P.fig(P.FIG[0])
import importlib
h = [int(x) for x in re.findall(r'\d+', open('../gb/hero.c').read().split('{', 1)[1].split('}')[0])]
f = o.tiles('fetch_s', dog + stick + [paper, mark, splash])
o.arr('hero_t', h[:12 * 16 * (len(h) // 192 and 1)] if len(h) >= 192 else h)
c = Cv(256, 112, 0)
def tree(x, y):
    c.rect(x - 2, y, x + 2, y + 14, 2); c.disc(x, y - 8, 11, 1); c.disc(x - 3, y - 11, 3, 0, None)
c.disc(214, 22, 8, 0, 2)
c.poly([(0, 76), (40, 56), (90, 70), (140, 52), (200, 68), (255, 58), (255, 80), (0, 80)], 1, None)
for x in (112, 176): tree(x, 66)
c.rect(0, 80, 255, 111, 1, None); c.hl(0, 255, 80, 3)
for x in range(6, 256, 32):
    c.px(x, 87, 2); c.px(x + 1, 86, 2); c.px(x + 16, 103, 2); c.px(x + 17, 102, 2)
o.pic('fetch_bg', c, base=144, room=99)
w = [Cv(8, 8, 1), Cv(8, 8, 2), Cv(8, 8, 2)]; w[0].line(0, 0, 7, 0, 3); w[0].rect(2, 1, 7, 7, 2, None); w[0].line(1, 1, 1, 7, 3); w[1].hl(0, 7, 0); w[1].hl(1, 4, 4, 0); w[2].hl(4, 7, 3, 1); w[2].hl(0, 2, 6, 1)
e = Cv(8, 8, 2); e.line(1, 0, 1, 7, 3); e.vl(0, 0, 7, 1)
o.tiles('fetch_w', w + [e] + [bar(k) for k in range(9)])          # 244..: the pond, then the bar
# ------------------------------------------------------------------ 8 Domino Induction
o = Out('d_domino', 7)
def dom(h, lean, g=0):
    """in a cell of its own, 24 high: upright, or leaning to the right"""
    c = Cv(8, 24, 0); y0 = 24 - h
    if not lean: c.rect(1, y0, 6, 23, 0 if not g else 1); c.vl(6, y0 + 1, 22, 2 if not g else 3); c.hl(3, 4, y0 + h // 2, 3); c.px(3, y0 + 3, 3); c.px(4, 20, 3)
    else: c.poly([(0, 22), (5, y0 + 3), (7, y0 + 5), (7, y0 + 8), (3, 23)], 0)
    return c
goal = dom(16, 0); goal.rect(1, 8, 6, 23, 3); goal.vl(3, 11, 20, 1); goal.vl(4, 11, 20, 1)
goal2 = dom(16, 1); goal2.poly([(0, 22), (5, 11), (7, 13), (7, 16), (3, 23)], 3)
flat = [Cv(8, 24, 0) for _ in range(3)]
flat[0].rect(0, 18, 9, 23, 0); flat[1].rect(-2, 18, 9, 23, 0); flat[2].rect(-2, 18, 7, 23, 0)
rock = Cv(8, 24, 0); rock.poly([(0, 23), (1, 19), (4, 17), (7, 20), (7, 23)], 2); rock.px(3, 19, 0)
ghost = lambda c: c
o.tiles('dom_t', [Cv(8, 24, 0), dom(16, 0), dom(24, 0), dom(16, 1), dom(24, 1), goal, goal2, rock] + flat + [dom(16, 0, 1), dom(24, 0, 1)])
g = Cv(8, 8, 1); g.hl(0, 7, 0, 3); g.hl(0, 7, 1, 2); o.tiles('dom_g', [g])
cur = Cv(8, 8, 0); cur.poly([(3, 0), (4, 0), (7, 4), (0, 4)], 3); cur.rect(2, 4, 5, 7, 3)
o.tiles('dom_s', [P.fig(P.FIG[1]), P.bob(P.fig(P.FIG[1])), cur])
# ------------------------------------------------------------------ the code
BANK = {'main': 0, 'cards': 1, 'rush': 2, 'tauto': 3, 'sieve': 4, 'euclid': 5, 'nim': 5, 'stack': 6, 'fetch': 6, 'domino': 7}
for n, b in BANK.items():
    s = open(f'src/{n}.c').read()
    s = re.sub(r'"((?:[^"\\\n]|\\.)*)"', lambda m: m[0] if m[1].endswith('.h') else '"' + ''.join(c if 31 < ord(c) < 127 else esc(c) for c in m[1]) + '"', s)
    open(f'build/{n}.c', 'w').write((f'#pragma bank {b}\n' if b else '') + s)
open('build/common.h', 'w').write(open('src/common.h').read())
