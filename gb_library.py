"""The library: what is listed, equipping tactics, theorems and whole worlds, what a level then offers, the save, and every tactic in a level
where there is nothing to choose from yet."""
import os, sys; sys.path.insert(0, '/home/claude/nng2')
import re, gb_maps as G
from debug_at import *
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
if __name__ == '__main__':
    # ---- the first level, with every tactic: nothing to choose from, no crash
    os.environ['SHOP'] = '0x7FF'
    tacs = [t for t in GB_TACTICS if t != 'xyzzy'] + ['exfalso', 'norm_num', 'push_neg', 'ring', 'exact?', 'apply?', 'claude', 'assumption', 'contradiction', 'obtain', 'rwa']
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
    gb.press('b', 60); m = gb.p.memory; ex = [m[0, 0xA010 + 250 + k] for k in range(4)] + [m[0, 0xA310 + 102 + k] for k in range(14)]
    on = {k for k in range(140) if ex[k >> 3] >> (k & 7) & 1}; order = [l for l in re.findall(r'\{"(\w+)", LS', open('/home/claude/nng2/gb/data.c').read())]
    check('saved', on == {order.index('add_comm'), 94 + 2, 94 + 35 + 2} and bytes(m[0, 0xA010 + k] for k in range(4)) == b'NGBA', gb)
    print('ALL OK' if ok else 'SOME FAILED')
