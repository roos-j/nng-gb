"""The save files (src/gb/saves.c): what this build does not know stays in a file; damage is repaired; a Game Boy that is switched off while it saves loses nothing; neither undo nor the sandbox write over them;
and save_ids.json lets nobody change a number."""
import random, copy, sys; from paths import ROOT
from tests.gb_migrate import *; from tests.gb_migrate import check as check_
from tests import saves as S; import tests.gb_migrate as M
R = random.Random(11); check = check_
done = [100 if i < 50 else 0 for i in range(N)]; F = ngbg('SAVE', done, [10 * (d > 0) for d in done], 0x1FF, 2, 0, 0xFFF, 30, 5, [0, 3], [5, 99], 0x7FC)
gb = picker(machine([F])); base = ram(gb); W = list(base[(9, 0xB000)]); base[(9, 0xB000)] = W; fix = lambda w: w.__setitem__(slice(4, 6), list((sum(w[6:S.END]) & 0xFFFF).to_bytes(2, 'little')))
def files(w): return {(0, 0xA000): [79, 80, 4, 251], (9, 0xB000): w}
def play(gb):
    """opens the file, goes to the next circle, saves and comes back to the files"""
    gb.press('a', 500); gb.press('right', 200); gb.press('start', 80); gb.press('up', 14); gb.press('a', 200); return Rec(gb)
# ---- a file from a game with more in it: a twelfth world, levels, theorems, tactics and items beyond those of today
w = W[:]; extra = {S.DONE + 200: 77, S.COINS + 200: 30, S.BEST + 200: 9, S.HINTS + 200: 5, S.WORLDS + 11: 31, S.WORLDS + 31: 3, S.LEMMAS + 31: 128, S.TACTICS + 7: 128, S.SHOP + 3: 64, S.DONE + 254: 100, S.FLAGS + 1: 0, 20: 9}
for k, v in extra.items(): w[k] = v
fix(w); r = play(picker(machine(ram=files(w)))); check('what this build does not know stays in the file', all(r[k] == v for k, v in extra.items()) and r.good(), [(k, r[k], v) for k, v in extra.items() if r[k] != v])
gb = picker(machine(ram=files(w))); gb.press('a', 500); check('  and the coins earned there count', Sv(gb).earned == 530, Sv(gb).earned)
# ---- damage
bad = []
for t in range(14):
    w = W[:]
    for _ in range(R.choice((1, 3, 40, 400))): w[R.randrange(4, S.END)] = R.randrange(256)
    gb = picker(machine(ram=files(w))); r = Rec(gb); c = r.good() and gb.text()[16].startswith('PICK') and 'New game' not in gb.text()[1] and max(r.done(i) for i in range(N)) <= 100
    gb.press('a', 500); c = c and '%' in gb.hud()[1] + '%' and gb.p.memory[0xFF40] & 0x20 and Sv(gb).revealed & 1 and len(gb.hud()[1]) > 3; r = Rec(gb)
    if not (c and r.good()): bad.append((t, gb.hud(), r.good(), gb.text()[:4]))
check('14 damaged files: put right, and the game goes on', not bad, bad)
w = W[:]; w[S.DONE + 60] = 100; r = Rec(picker(machine(ram=files(w)))); check('a byte without its sum: what is there counts', r.good() and r.done(60) == 100 and r.done(3) == 100 and r.name == 'SAVE')
# ---- switched off while it saves: after every step of a large change
from tests.saves import Rec as _R
gb = picker(machine(ram=files(W))); gb.press('a', 600); v = Sv(gb); m = gb.p.memory
for i in range(50, 100): m[v.done + i] = 90
for k in range(0, 90, 2): v.flip(k)
was, seen = Rec(gb).all(), []; gb.press('start', 80); gb.press('up', 14); a, b = sym('sv'), 0
import re; T = open(ROOT + '/src/gb/nng4.map').read(); adr = int(re.search(r'([0-9A-F]{8})\s+_slot_wri\w*\b', T)[1], 16); inside = [0]
gb.p.hook_register(adr >> 16, adr & 0xFFFF, lambda _: inside.__setitem__(0, 1), None); gb.p.button('a', delay=3)
for _ in range(40):
    gb.tick(1); now = list(m[9, 0xB000:0xBFFF])
    if not seen or now != seen[-1]: seen.append(now)
bad = []
for w in seen:
    r = Rec(picker(machine(ram=files(w)))); new = [r.done(i) for i in range(N)]
    if not (r.good() and r.name == 'SAVE' and all(x in (d, 90) if 50 <= i < 100 else x == d for i, (x, d) in enumerate(zip(new, done)))): bad.append(new)
check(f'switched off while it saves ({len(seen)} pictures)', inside[0] and len(seen) > 1 and not bad and seen[-1][S.DONE + 99] == 90, (inside, len(seen), bad[:1]))
# ---- undo: as many goals as there is room for, and back again
from tests.debug_at import *; from tests import drive2
j = 75; drive2.CUR_WORLD[0] = RP.LEVELS[j]['world']; gb = gb_with_progress(j); goto_level(gb, j); P = Player(gb); P.level_start(); m = gb.p.memory
while not gb.has('A:tactic'): gb.press('b', 40)
g = drive2.VW['MM'] + 1280; before = list(m[9, 0xA000:0xBFFF]); S_ = []
def tac(t): gb.tick(10); P.choose_tactic(None, t)
for b in range(2, 14):
    if b != 9:
        for a in range(0xA000, 0xBFFF, 64): m[b, a] = 0x5A
for _ in range(12):
    if m[g] == 5: break
    n = m[g]; tac('induction'); P.choose_index(0); gb.tick(60)
    if gb.has('generalizing'): gb.press('a', 60)
    gb.tick(40)
    if gb.has('too many') or m[g] == n: tac('simp_add'); gb.tick(60)
check('many goals', m[g] >= 4, (m[g], gb.text())); first = [m[g + k] for k in range(50)]
for k in range(44): tac('symm'); S_.append([m[g + k] for k in range(50)])
touched = [b for b in range(2, 14) if b != 9 and any(m[b, a] != 0x5A for a in range(0xA000, 0xBFFF, 64))]
check(f'44 steps with {m[g]} goals use all the banks but 9', len(touched) == 11 and list(m[9, 0xA000:0xBFFF]) == before, touched)
n = 0
while True:
    gb.press('b', 40)
    if gb.has('Nothing to undo'): break
    n += 1
    if n <= 43 and [m[g + k] for k in range(50)] != S_[-1 - n]: check(f'undo {n}', False, gb.text()); break
check(f'  and {n} of them can be undone, as 154 goals have room', n >= 154 // 5 - 1, n)
# ---- the sandbox: as many terms as there is room for
from tests import gb_folders as FO
from tests.gb_sbtac import tok
E = 'import Nat\ndef f : Nat → Nat → Nat\n| 0, m => m\n| n + 1, m => f n (m + n)\nexample (x : Nat) : f 400 x = x := rfl'
gb = FO.sandbox([('big', bytes(tok(E)))], 'H')
top = sym('sb_top'); m = gb.p.memory; before = list(m[9, 0xB000:0xBFFF]); FO.pick(gb, 'big'); gb.tick(200); gb.press('start', 60); FO.pick(gb, 'Check file'); peak = n = 0
while peak < 7680 and n < 20000: gb.tick(10); n += 10; peak = max(peak, m[top] | m[top + 1] << 8)
gb.tick(600); check(f'the sandbox with {peak} terms, all there is room for ({n // 60} s)', peak == 7680 and list(m[9, 0xB000:0xBFFF]) == before, (peak, gb.text()))
# ---- the numbers
from src.gb.generate import gen_ids as G
def stops(f, *a):
    try: f(*a)
    except (SystemExit, AssertionError): return True
I = ['a', 'b', 'c']; ids = I[:]; check('something new gets the next number', G.number('items', ids, ['c', 'x', 'a', 'b']) == [2, 3, 0, 1] and ids == I + ['x'])
ids = ['a', G.GONE + 'b', 'c']; check('  not one that is free', G.number('items', ids, ['a', 'n', 'c']) == [0, 3, 2])
check('what is gone without a word, twice there or too much stops the generator', stops(G.number, 'items', I[:], ['a', 'b']) and stops(G.number, 'items', I + ['a'], I) and stops(G.number, 'worlds', [], [str(k) for k in range(33)]) and not stops(G.number, 'worlds', [], [str(k) for k in range(32)]))
K = lambda *v: {'items': list(v)}; check('so does a list with other numbers than in the last commit', stops(G.compare, K(*I), K('b', 'a', 'c')) and stops(G.compare, K(*I), K('a', 'b')) and stops(G.compare, K('a', G.GONE + 'b'), K('a', 'z')) and not stops(G.compare, K(*I), K('a', 'renamed', 'c', 'd')))
print('ALL OK' if M.ok else 'FAILED')
