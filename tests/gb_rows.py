"""The tactic list: rows of variants, left and right turn them, a level that brings a tactic begins with it, the choice stays until the level ends,
what is put away comes one by one behind More...; exact? counts like exact."""
import os, sys; from paths import ROOT
os.environ['SHOP'] = '0x3FFF'
from tests.debug_at import *
from tests.drive2 import tac_row
from src.gb.generate import gen
ok = True
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x, flush=True)
def start(i):
    gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start()
    while not gb.has('A:tactic'): gb.press('b', 40)
    return gb, P
def rows(gb):
    """every row with all its variants"""
    out = []; gb.press('a', 24)
    while True:
        r, side = tac_row(gb)
        if out and r == out[0][0]: break
        v = [r]
        while side:
            gb.press('right', 6); n = tac_row(gb)[0]
            if n == r: break
            v.append(n)
        out.append(v); gb.press('down', 6)
    gb.press('b', 24); return out
SHOP = gen.SHOP_TACTICS; tab = gen.TAC_GROUPS
def want(i):
    have = set(gb_avail(i)) | set(SHOP); new = {t for t in gen.GB_TACTICS if gen.tac_intro[gen.GB_TACTICS.index(t)] == i}; out = []
    for g in tab:
        g = [t for t in g if t in have and t != 'xyzzy']
        k = next((k for k, t in enumerate(g) if t in new), 0)
        g = [gen.TAC_LABEL(t) for t in g]
        if g: out.append(g[k:] + g[:k])
    return out
for i in (0, 7, 32, 56, 65, 76, 79, 80, 98, 99, 100):
    gb, P = start(i); r = rows(gb); check(f'{RP.LEVELS[i]["wkey"]} {RP.LEVELS[i]["num"]}: {len(r)} rows, {sum(map(len, r))} tactics', r == want(i), (r, want(i)))
gb.press('a', 24); gb.shot('/tmp/rows1.png'); gb.press('down', 6); gb.shot('/tmp/rows2.png'); f = tac_row(gb)[0]
gb.press('left', 6); check('left goes the other way', tac_row(gb)[0] == 'repeat rw', tac_row(gb)); gb.shot('/tmp/rows3.png'); gb.press('b', 24)
gb.press('a', 24); gb.press('down', 6) if tac_row(gb)[0] == 'rfl' else None; check('the choice stays', tac_row(gb)[0] == 'repeat rw', tac_row(gb)); gb.press('b', 24)
gb.press('start', 40); gb.press('down', 14); gb.press('down', 14); gb.press('a', 100); gb.press('a', 24); gb.press('down', 6) if tac_row(gb)[0] == 'rfl' else None
print('after a restart:', tac_row(gb))
# put away: rw's variant, and a whole row
from tests.drive2 import sym
gb, P = start(100); m = gb.p.memory; sv = sym('sv'); base = len(gen.lem_sorted); N = len(RP.LEVELS)
def away(t):
    k = base + gen.GB_TACTICS.index(t); m[sv + 13 + 2 * N + 10 + 23 + 6 + N + (k >> 3) - 4] |= 1 << (k & 7)
away('rwa'); away('symm'); gb.press('start', 40); gb.press('down', 14); gb.press('a', 60); gb.press('b', 60)
while not gb.has('A:tactic'): gb.press('b', 40)
r = rows(gb); check('what is put away is not in the rows', ['rw', 'nth_rewrite', 'repeat rw'] in r and ['symm'] not in r and r[-1] == ['More...'], r)
gb.press('a', 24); gb.press('up', 6) if tac_row(gb)[0] == 'rfl' else None
for _ in range(30):
    if tac_row(gb)[0] == 'More...': break
    gb.press('down', 6)
gb.press('a', 24); a = tac_row(gb); gb.press('down', 6); b = tac_row(gb); gb.press('down', 6)
check('  More... shows it', [a, b] == [('rwa', False), ('symm', False)] and tac_row(gb)[0] == 'rfl', (a, b, tac_row(gb)))
gb.press('b', 24); P.choose_tactic(None, 'symm'); gb.tick(40); check('  and it can be used', gb.has('symm') or gb.has('where'), gb.text())
gb, P = start(32); P.choose_tactic(None, 'exact?'); gb.tick(900); gb.press('a', 600); check('exact? is a perfect proof where exact is taught', gb.has('PERFECT'), gb.text())
gb, P = start(34); P.choose_tactic(None, 'apply?'); gb.tick(400); check('apply? asks', gb.has('Try apply'), gb.text())
gb, P = start(8); P.choose_tactic(None, 'repeat'); gb.press('down', 6); gb.press('right', 6); gb.tick(20); check('repeat has the same rows', tac_row(gb)[0] == 'rwa', gb.text())
print('ALL OK' if ok else 'FAILED')
