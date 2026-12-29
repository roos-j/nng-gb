"""The library: what is listed, equipping tactics, theorems and whole worlds, what a level then offers, the save, and every tactic in a level
where there is nothing to choose from yet."""
import os, sys; sys.path.insert(0, '/home/claude/nng2')
import re, gb_maps as G
from debug_at import *
import numpy as np
LEV, LEM, N = RP.LEVELS, RP.LEMMAS, len(RP.LEVELS); ok = True
def check(name, c, gb):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c: print('\n'.join(gb.text()))
rows = lambda gb: [r for r in gb.text()[2:12]]
def totop(gb):
    """up is held down until nothing changes"""
    old = None
    while old != (now := bytes(gb.p.memory[0x9800:0x9A40])):
        old = now; gb.p.button_press('up'); gb.tick(60); gb.p.button_release('up'); gb.tick(10)
def names(gb):
    """all rows of the list, from the top"""
    out = []
    totop(gb); seen = None
    while True:
        cur = [i for i, r in enumerate(gb.text()) if 2 <= i < 16 and INVROW(gb, i)]
        out.append(gb.text()[cur[0]].strip('►?↓↑ ')); gb.press('down', 10); now = ([i for i in range(2, 16) if INVROW(gb, i)], gb.text()[2:16])
        if now == seen: return out[:-1] if len(out) > 1 and out[-1] == out[-2] else out
        seen = now
def ruleset(gb):
    """the names in the list of theorems, which goes round"""
    out = []
    while True:
        x = [gb.text()[i].strip('►?↓↑ ') for i in range(1, 11) if gb.text()[i][0] == '►'][0]
        if out and x == out[0]: return out
        out.append(x); gb.press('down', 10)
def INVROW(gb, i):
    lo = gb.p.memory[0x9800 + 32 * i + 19]; return lo >= 0x80 and lo not in (138, 159, 128, 255)
def into(gb):                                 # from the level's screen into its library
    gb.press('start', 40); gb.press('down', 14); gb.press('a', 60)
def level(done, w, k):
    gb = G.boot([1 if i in done else 0 for i in range(N)], last_world=w); gb.press('a', 400)
    for _ in range(k): gb.press('right', 160)
    gb.press('a', 400)
    for _ in range(4):
        if gb.has('A:tactic'): break
        gb.press('a', 200)
    assert gb.has('A:tactic'), gb.text()
    return gb
ALL = set(range(N))
DISC = ['#.######.#', '.########.', '########.#', '#######..#', '##.###..##', '##..#..###', '###...####', '####.#####', '.########.', '#.######.#']
if __name__ == '__main__':
    # ---- the first level, with every tactic: nothing to choose from, no crash
    os.environ['SHOP'] = '0x3FFF'
    tacs = [t for t in GB_TACTICS if t != 'xyzzy'] + ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?', 'claude', 'assumption', 'contradiction', 'obtain', 'rwa', 'simp_all', 'clear', 'intros']
    for t in tacs:
        gb = gb_with_progress(0); goto_level(gb, 0); P = Player(gb); P.level_start()
        P.choose_tactic(tacs, t); gb.tick(60)
        for _ in range(6):
            if gb.has('CLEAR') or gb.has('PERFECT') or gb.has('A:undo') or gb.has('A:tactic'): break
            gb.press('a', 60)
        gb.tick(200); r = gb.has('CLEAR') or gb.has('PERFECT')
        if not r:
            for _ in range(8):
                if gb.has('A:tactic'): break
                gb.press('b', 40)
            m = gb.text()[14].strip(); r = gb.has('A:tactic') and len(gb.text()[17].strip()) > 10
        else: m = 'solved'
        if t in ('simp', 'rw', 'exact', 'apply'): print('   ', t, ':', m)
        if not r or t == 'simp' and m != 'solved': check(f'{t} in the first level', False, gb)
    check('every tactic in the first level', ok, gb)
    os.environ['SHOP'] = '0'
    # ---- only what is there: Tutorial done, Addition 1 and 2 done
    gb = level(set(range(10)), 1, 3); into(gb)
    check('the library comes up in a level', gb.has('Tactics'), gb); gb.press('right', 60); r = names(gb); print(r)
    check('worlds without theorems are not listed; the free ones are', [x.split()[0] for x in r if '/' in x] == ['Tutorial', 'Addition'], gb)
    check('  a theorem not proved yet is not there', not any('add_comm' in x for x in r) and any('succ_add' in x for x in r) and any('add_zero' in x for x in r), gb)
    # ---- everything done, Multiplication 3 (the world's own theorems always count as equipped)
    gb = level(ALL, 2, 4); i = [k for k, l in enumerate(LEV) if l['world'] == 2][0] + 3
    P = Player(gb); P.level_start(); av = gb_avail(i)
    def rules():
        P.choose_tactic(tac_now, 'rw'); gb.tick(20); return ruleset(gb)
    tac_now = av; before = rules(); gb.press('b', 40)
    check('at first there is no More', 'More...' not in before and 'add_comm' in before, gb)
    into(gb); gb.press('down', 10); gb.press('down', 10); gb.press('select', 20)          # nth_rewrite
    gb.press('right', 60); L = names(gb); at = lambda s: [k for k, x in enumerate(L) if s in x][0]
    def go(k):
        totop(gb)
        for _ in range(k): gb.press('down', 8)
    go(at('add_comm')); gb.press('select', 20)
    go(at('Mult.')); gb.press('select', 20); L = names(gb); check('a world that is put away is folded', not any('mul_comm' in x for x in L) and any('Mult.' in x for x in L), gb)
    go(at('Tutorial')); gb.press('select', 20); gb.press('b', 60); check('back in the level', gb.has('A:tactic'), gb)
    tac_now = [t for t in av if t != 'nth_rewrite']; P.tac_cur = 0; r = rules()
    check('rw: without them, but with the own world and More', 'add_comm' not in r and 'add_zero' not in r and 'mul_zero' in r and 'zero_add' in r and r[-1] == 'More...', gb); print(r)
    gb.press('up', 10); gb.press('a', 20); r2 = ruleset(gb); r2 = r2[r2.index(r[0]):] + r2[:r2.index(r[0])]; check('More: everything, the rest at the end', sorted(r2) == sorted(before) and r2[:len(r) - 1] == r[:-1], gb)
    while 'add_comm' not in [x for x in gb.text()[1:11]][[k for k in range(1, 11) if gb.text()[k][0] == '►'][0] - 1]: gb.press('up', 8)
    check('  and it can be used', gb.has('a + b = b + a') or gb.has('a+b=b+a'), gb); gb.press('b', 40)
    gb.press('a', 40); gb.press('up', 10); gb.press('up', 10); check('the tactics: More at the end', gb.text()[17].strip('► ') == 'More...', gb)
    gb.press('a', 30); check('  then the one that was put away', any('nth_rewrite' in x for x in gb.text()[14:18]), gb); gb.press('b', 30); check('  B: the short list again', gb.has('More...'), gb); gb.press('b', 40)
    # ---- quickly
    into(gb); gb.press('right', 60); totop(gb); worst = 0
    for k in ['down'] * 14 + ['select', 'up'] * 14:
        old = bytes(gb.p.memory[0x9800:0x9A40]); gb.p.button_press(k); f = 0
        while f < 120 and bytes(gb.p.memory[0x9800:0x9A40]) == old: gb.tick(1); f += 1
        while f < 120 and (gb.tick(1) or bytes(gb.p.memory[0x9800:0x9A40])) != old: old = bytes(gb.p.memory[0x9800:0x9A40]); f += 1
        gb.p.button_release(k); gb.tick(30); worst = max(worst, f)
    print('    slowest step', worst, 'frames'); check('quick', worst < 25, gb)
    for _ in range(14): gb.press('down', 30); gb.press('select', 30)
    gb.press('b', 60)
    # ---- the marks are kept for themselves, and saved
    into(gb); gb.press('right', 60); L = names(gb); go(at('Tutorial')); gb.press('select', 20); L = names(gb)
    check('a world that comes back has all its marks', any('Tutorial' in x and '7/7' in x for x in L) and any('Addition' in x and '4/5' in x for x in L), gb)
    gb.press('b', 60); m = gb.p.memory; ex = [m[0, 0xA010 + 248 + k] for k in range(4)] + [m[0, 0xA310 + N + k] for k in range(14)]
    on = {k for k in range(140) if ex[k >> 3] >> (k & 7) & 1}; order = [l for l in re.findall(r'\{"(\w+)", LS', open('/home/claude/nng2/gb/data.c').read())]
    check('saved', on == {order.index('add_comm'), 93 + 2, 93 + 39 + 2} and bytes(m[0, 0xA010 + k] for k in range(4)) == b'NGBF', gb)
    # ---- the book on the table in the library: the definitions, from every side
    gb = G.boot([100 if i % 3 else 70 for i in range(N)]); gb.press('a', 260)
    pos = lambda: (gb.p.memory[0xFE01] - 8, gb.p.memory[0xFE00] - 16)
    def to(x, y, order='xy'):
        for ax in order:
            for _ in range(200):
                d = (x, y)[ax == 'y'] - pos()[ax == 'y']
                if abs(d) < 2: break
                k = ('right' if d > 0 else 'left') if ax == 'x' else 'down' if d > 0 else 'up'; gb.p.button_press(k); gb.tick(1); gb.p.button_release(k); gb.tick(1)
    def face(k): gb.p.button_press(k); gb.tick(10); gb.p.button_release(k); gb.tick(10)
    for k in range(12):                                            # (the dog and Claude may be in the way, and his basket is: back and round it)
        if 'library' in gb.hud()[0]: break
        if k: to(60 + 8 * (k % 3), 50 + 8 * (k % 5))
        to(66, 44); to(32, 40); to(32, 30); face('up'); gb.tick(20)
    gb.tick(60)
    for x, y, k, o in ((112, 60, 'down', 'yx'), (74, 78, 'right', 'xy'), (118, 96, 'up', 'yx')):
        to(x, y, o); face(k); check(f'the book, {k}', gb.hud() == ['Definitions', '\tA:open B:hall'], gb); gb.shot('/tmp/book.png')
    gb.press('a', 100); r = [x.strip('► ') for x in gb.text()[2:12]]; check('  the definitions, without the word', gb.has('Definitions') and r == ['ℕ', 'a+b', 'a*b', 'a^b', 'a≠b', 'a≤b', 'a<b', 'a|b', 'n!', 'prime p'], gb); gb.shot('/tmp/defs.png'); print(r)
    gb.press('b', 200); to(74, 97, 'xy'); to(74, 60, 'xy'); check('  elsewhere nothing', gb.hud()[0] == 'The library', gb)
    # ---- the trophy room: a title of 285 pixels is cut, too
    gb.press('b', 260); to(112, 36, 'yx'); to(112, 30)
    for _ in range(20):
        if 'trophy' in gb.hud()[0]: break
        face('up'); gb.tick(20)
    gb.tick(60); to(72, 30, 'yx'); face('up')
    for _ in range(20):
        if 'A:levels' in gb.hud()[1]: break
        face('left'); face('up')
    gb.press('a', 80)
    for _ in range(12):
        if 'Implication' in gb.text()[0]: break
        gb.press('left', 40)
    gb.tick(30); gb.shot('/tmp/imp.png'); im = np.array(gb.p.screen.ndarray[6 * 8:7 * 8, :, 0]); gap = im[:, 97:100]        # between the stars and the scores
    check('no title runs into the numbers', (gap == 255).all(), gb)
    # the proportional text has twelve rows; worlds with 12 and 13 levels scroll. More rows would write over the letters behind it
    F = lambda: bytes(gb.p.memory[0x8800:0x8FF0]); keep = F()
    for w, k in (('Inequality', 2), ('Divisib', 1)):
        for _ in range(12):
            if w in gb.text()[0]: break
            gb.press('right', 40)
        n = sum(1 for _ in range(6) if '↓' in gb.text()[17] and (gb.press('down', 50) or 1)); gb.tick(20); gb.shot(f'/tmp/st{k}.png')
        check(f'{w}: scrolled by {n}', n == k and '↑' in gb.text()[17] and F() == keep, gb)
    # ---- the badge of perfect levels: a black disc of ten pixels, partly sprites; not over a panel, the menu or text
    gb = G.boot([100] * N, last_world=9); gb.press('a', 400); K = lambda: [''.join('#' if gb.p.screen.ndarray[60 + y, 84 + x, 0] == 0 else '.' for x in range(-6, 6)) for y in range(-6 + 16, 6 + 16)]
    want = K(); check('the black disc', [r[1:11] for r in want[1:11]] == DISC, gb); print('\n'.join(want))
    rims = lambda: sum(0 < gb.p.memory[0xFE00 + 4 * k] < 160 for k in range(16, 28))
    gb.press('select', 100); check('  not over a text', not gb.p.memory[0xFF40] & 2 or not rims(), gb); gb.press('b', 300); check('  back again', K() == want, gb)
    # ---- two buttons in the same frame count one after the other (LEFT and A opened the old list's line in the new list)
    gb = gb_with_progress(30); goto_level(gb, 30); P = Player(gb); P.level_start(); [gb.press('b', 40) for _ in range(4) if not gb.has('A:tactic')]; into(gb); gb.press('right', 60); check('theorems', gb.has('Theorems'), gb)
    for both, want in ((('left', 'a'), 'tactic'), (('right', 'select'), 'Definitions')):
        [gb.p.button_press(k) for k in both]; gb.tick(4); [gb.p.button_release(k) for k in both]; gb.tick(300); t = gb.text()
        check(f'  {both[0]} and {both[1]} at once', 'rfl' in t[0] or 'rfl' in t[2] if want == 'tactic' else want in t[0], gb); gb.press('b', 100) if want == 'tactic' and 'Tactics' not in t[0] else None
        if want == 'tactic': gb.press('right', 60)
    print('ALL OK' if ok else 'SOME FAILED')
