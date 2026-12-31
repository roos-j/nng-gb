"""Plays the eight minigames on the ROM: usage test.py [pictures folder]. Each game is played well by a player who reads the
memory, then badly until it ends."""
import sys, re, os
from pyboy import PyBoy
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = sys.argv[1] if len(sys.argv) > 1 else None
NOI = open(HERE + '/build/minigames.noi').read()
def sym(n): return int(re.search(r'DEF _' + n + r' 0x([0-9A-Fa-f]+)', NOI)[1], 16) & 0xFFFF
S = {n: sym(n) for n in 'score lives game clock rush_right tauto_true sv_n sv_x sv_px eu_w eu_h nim_n nim_max st_x st_w st_bx st_bw fe_p fe_pond dm_row dm_sol dm_own'.split()}
ok = True
def check(name, c, info=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else info, flush=True)
class G:
    def __init__(s):
        s.p = PyBoy(HERE + '/minigames.gb', window='null', sound_emulated=False); s.p.set_emulation_speed(0); s.tick(60)
    def tick(s, n=1): s.p.tick(n, True)
    def m(s, n, i=0): return s.p.memory[S[n] + i]
    def score(s): return s.m('score') + 256 * s.m('score', 1)
    def press(s, b, w=8): s.p.button_press(b); s.tick(3); s.p.button_release(b); s.tick(w)
    def shot(s, n):
        if OUT: os.makedirs(OUT, exist_ok=True); s.p.screen.image.convert('RGB').save(f'{OUT}/{n}.png')
    def text(s):
        t = []
        win = s.p.memory[0xFF40] & 32; wy = s.p.memory[0xFF4A]
        for y in range(18):
            r = [s.p.memory[0x9C00 + 32 * (y - wy // 8) + x] if win and y >= wy // 8 else s.p.memory[0x9800 + 32 * y + x] for x in range(20)]
            t.append(''.join(chr(c) if 32 <= c < 127 else '.' for c in r))
        return '\n'.join(t)
    def start(s, g):
        for _ in range(4):
            if 'MINIGAMES' in s.text(): break
            s.press('b', 30)
        while s.m('game') != g: s.press('down', 6)
        if g == 0: s.shot('menu')
        s.press('a', 40); s.shot(f'{g}-card'); s.press('a', 40)
    def over(s, g):
        for _ in range(60):
            if 'Best' in s.text() and 'Score' in s.text(): break
            s.tick(10)
        s.shot(f'{g}-end'); r = 'Best' in s.text(); s.tick(30); s.press('a', 40); s.press('b', 40)
        return r and 'MINIGAMES' in s.text()
exec(re.search(r'def parse\(s\):.*?(?=def split)', open(HERE + '/gen.py').read(), re.S)[0])       # the generator's reader of statements
KEYS = ['up', 'left', 'right', 'down']
def rush(g, want):
    for n in range(want):
        g.tick(60)
        if n in (2, 12, 25): g.shot(f'0-play{n}')
        if n == 5: g.tick(60)
        g.press(KEYS[g.m('rush_right')], 12)
        if n == 2: g.shot('0-hit')
        g.tick(90)
    r = g.score()
    for n in range(3):
        g.tick(40); g.press(KEYS[(g.m('rush_right') + 1) % 4], 40)
        if n == 0: g.shot('0-miss')
        g.tick(110)
    return r
def sound(g):
    """the counterexample on the screen makes the statement on the screen false"""
    rows = [[g.p.memory[0x9800 + 32 * y + x] for x in range(20)] for y in range(18)]
    s = ''.join({11: '→', 15: '∨', 16: '∧', 20: '¬', 21: '↔'}.get(c, chr(c) if c < 128 else '') for y in (3, 4, 5, 6) for c in rows[y][1:19])
    v = {}
    for l in g.text().split('\n')[13:16]:
        m = re.search(r'([PQR]) is (true|false)', l)
        if m: v[m[1]] = m[2] == 'true'
    if not (v and not parse(s)(v)): check(f'{" ".join(s.split())} fails for {v}', False)
def tauto(g, want):
    for n in range(want):
        g.tick(12)
        if n in (1, 14, 26): g.shot(f'1-play{n}')
        t = g.m('tauto_true'); g.press('a' if t else 'b', 20)
        if n < 4: g.shot(f'1-right{n}')
        if not t: sound(g)
        g.tick(30 if t else 80)
    r = g.score()
    for n in range(3): g.tick(12); g.press('b' if g.m('tauto_true') else 'a', 20); g.shot(f'1-wrong{n}'); g.press('a', 12)
    return r
def sieve(g, want):
    prime = lambda n: n > 1 and all(n % d for d in range(2, n)); held = None; f = 0
    while g.score() < want and g.m('lives') == 3 and f < 40000:
        f += 1; g.tick(); xs = []
        for i in range(4):
            n = g.m('sv_n', i)
            if n: xs.append((g.p.memory[0xFE00 + 4 * (8 + 4 * i)], prime(n), g.m('sv_x', i)))
        px = g.m('sv_px'); t = None
        near = sorted((x for x in xs if x[0] < 118 and x[0] > 20), reverse=True)
        for y, p, x in near:
            if p: t = x - 4; break
        bad = [x for y, p, x in near if not p and 95 < y < 120 and x + 12 > px - 4 and x < px + 24]
        if bad and not [1 for y, p, x in near if p and y > 95]: t = bad[0] + 26 if bad[0] < 80 else bad[0] - 34
        want_b = None if t is None or abs(t - px) < 4 else 'right' if t > px else 'left'
        if want_b != held:
            if held: g.p.button_release(held)
            if want_b: g.p.button_press(want_b)
            held = want_b
        if f in (400, 1500, 3000): g.shot(f'2-play{f}')
    if held: g.p.button_release(held)
    r = g.score()
    for f in range(8000):
        g.tick()
        if g.m('lives') == 1 and f % 50 == 0: g.shot('2-miss')
        if not g.m('lives'): break
    return r
def euclid(g, want):
    n = 0
    while g.score() < want and g.m('lives') == 3:
        w, h = g.m('eu_w'), g.m('eu_h')
        if not w or not h:
            g.shot(f'3-gcd{n}'); n += 1; g.tick(20); g.press('a', 20); continue
        m = min(w, h); sp = max(14 - g.score() // 6, 4) if g.score() < 60 else 4
        g.p.button_press('a'); g.tick(sp * (m - 1) + 3)
        if m > 4 and n < 2: g.shot(f'3-cut{n}')
        g.p.button_release('a'); g.tick(12)
    r = g.score(); g.shot('3-play')
    for n in range(3):
        if not (g.m('eu_w') and g.m('eu_h')): g.tick(20); g.press('a', 20)
        g.p.button_press('a'); g.tick(250); g.p.button_release('a')
        if n == 0: g.shot('3-over')
        g.tick(70)
    return r
def nim(g, want):
    for n in range(want + 3):
        g.tick(10); N, k = g.m('nim_n'), g.m('nim_max') + 1; good = n < want
        g.shot(f'4-start{n}'); g.press('a' if bool(N % k) == good else 'b', 10); t = 0
        while g.m('nim_n') and t < 3000:
            if 'Take ' in g.text().split('\n')[16]:
                N = g.m('nim_n'); c = N % k if good and N % k else 1
                if not good and (N - c) % k == 0 and N > 1: c = 2
                for _ in range(c - 1): g.press('right', 5)
                if n == 0: g.shot('4-play')
                g.press('a', 60 + 12 * c)
            else:
                g.tick(5); t += 5
        g.tick(60); g.shot(f'4-done{n}'); r = g.score() if n == want - 1 else r if n >= want else 0
        g.press('a', 20)
    return r
def stack(g, want):
    while g.score() < want:
        n = g.score()
        for _ in range(2000):
            if g.m('st_x') == g.m('st_bx') : break
            g.tick()
        g.press('a', 50)
        if g.score() == n: break
        if n in (1, 4, 9, 14): g.shot(f'5-play{n}')
    r = g.score()
    for q in range(40):
        for _ in range(2000):
            if abs(g.m('st_x') - g.m('st_bx')) in (11, 12) and q == 0 or abs(g.m('st_x') - g.m('st_bx')) > 40 and q: break
            g.tick()
        g.press('a', 12 if q == 0 else 40)
        if q == 0: g.shot('5-cut')
        g.tick(40)
        if 'Best' in g.text(): break
    return r
def fetch(g, want):
    for n in range(5):
        for _ in range(3000):
            if 'throw' in g.text() and g.p.memory[0xFF47] == 0xE4 and (n == 3 or 40 + g.m('fe_p') * 3 // 2 in range(g.m('fe_pond') * 8 - 12, g.m('fe_pond') * 8 - 4)): break
            g.tick()
        if n == 3:
            while g.m('fe_p') < 122: g.tick()
        if n < 2: g.shot(f'6-aim{n}')
        g.press('a', 30); g.shot(f'6-fly{n}'); s = g.score(); t = 0
        while 'throw' not in g.text() and 'Best' not in g.text() and t < 900:
            g.tick(5); t += 5
            if n > 1 and t in (60, 100, 160): g.shot(f'6-{n}-{t}')
    return g.score()
def domino(g, want):
    def solve(leave=()):
        cur = 0
        for i in range(15):
            s = g.m('dm_sol', i)
            if s and not g.m('dm_row', i) and i not in leave:
                while cur < i: g.press('right', 4); cur += 1
                g.press('a' if s == 1 else 'b', 5)
    for n in range(want):
        g.tick(10); g.shot(f'7-start{n}') if n in (0, 5) else 0; solve(); g.shot(f'7-set{n}') if n in (0, 5) else 0
        g.press('start', 60); g.shot('7-fall') if n == 0 else 0
        for _ in range(100):
            if 'fall!' in g.text() or 'missing' in g.text() or 'nothing' in g.text(): break
            g.tick(5)
        g.tick(20); g.shot('7-done') if n == 0 else 0; g.press('a', 20)
    r = g.score()
    for n in range(9):
        if not g.m('lives'): break
        gone = [i for i in range(15) if g.m('dm_sol', i) and not g.m('dm_row', i)]
        if n == 1: solve(gone[len(gone) // 2:])
        g.press('start', 60)
        for _ in range(100):
            if 'missing' in g.text() or 'nothing' in g.text() or 'fall!' in g.text(): break
            g.tick(5)
        g.shot(f'7-fail{n}'); g.tick(20); g.press('a', 20)
    return r
GAMES = [(rush, 30), (tauto, 30), (sieve, 30), (euclid, 30), (nim, 5), (stack, 16), (fetch, 40), (domino, 8)]
if __name__ == '__main__':
    g = G(); only = [int(x) for x in sys.argv[2:]] or range(8)
    for i in only:
        f, want = GAMES[i]; g.start(i); r = f(g, want); check(f'{f.__name__}: {r}', r >= want); check(f'{f.__name__} ends, and back to the menu', g.over(i), '\n' + g.text())
    g.shot('menu-end')
    # pause, and out
    g.start(2); g.tick(50); g.press('select', 10); c = g.m('sv_px'); g.shot('pause'); g.p.button_press('right'); g.tick(20); g.p.button_release('right'); check('pause stops everything', g.m('sv_px') == c)
    g.press('b', 60); check('B leaves', 'MINIGAMES' in g.text(), g.text())
    print('ALL OK' if ok else 'SOME FAILED')
    g.p.stop(save=False)
