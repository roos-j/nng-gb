"""What no later world needs is put away when a complete world is left for the first time: silently, once, not for worlds that were complete before
(older files). Ring is for sale when Power World is left, Fermat's Last Theorem or not. exact? counts like exact."""
import sys, re; sys.path.insert(0, '/home/claude/nng2')
from pyboy import PyBoy
from drive2 import GB, sym
import replay as RP, gen
N = len(RP.LEVELS); W = [l['world'] for l in RP.LEVELS]; FLT = 31; ok = True
names = [n for n, _ in gen.lem_sorted]; TACS = gen.GB_TACTICS + gen.SHOP_TACTICS
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x)
def boot(done, world, level, fresh=0x7FF, shop=0, away=()):
    gb = GB.__new__(GB); gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    d = [100 if i in done else 0 for i in range(N)]; bits = [sum(1 << (b & 7) for b in away if b >> 3 == k) for k in range(18)]
    rev = sum(1 << w for w in range(11) if all(i in done or i == FLT for i in range(N) if W[i] in RP.PREREQ[w])) | 1
    data = [ord(c) for c in 'NGBCCHEAT'] + [0] * 4 + d + [5 if x else 0 for x in d] + [rev & 255, rev >> 8, world, level, 0xFF, 0x7F, 0, 0, shop & 255, shop >> 8] + [0] * 23 + bits[:4] + [fresh & 255, fresh >> 8]
    for i, b in enumerate(data): m[0, 0xA110 + i] = b
    for i, b in enumerate([0] * N + bits[4:]): m[0, 0xA310 + 116 + i] = b
    m[0, 0xA000], m[0, 0xA001], m[0, 0xA002], m[0, 0xA003] = 79, 80, 4, 251         # no waiting
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(40); gb.press('down', 20); gb.press('a', 40); gb.tick(500); return gb
def abab(gb):
    for b in 'abab': gb.press(b, 10)
    gb.tick(200)
    for _ in range(4):
        if 'map' in gb.text()[17]: gb.press('a', 200)
def state(gb):
    m = gb.p.memory; sv = sym('sv'); o = sv + 13 + 2 * N + 10 + 23
    by = [m[o + k] for k in range(4)] + [m[o + 6 + N + k] for k in range(14)]; f = m[o + 4] | m[o + 5] << 8
    on = [k for k in range(144) if by[k >> 3] >> (k & 7) & 1]
    return {names[k] for k in on if k < len(names)}, {TACS[k - len(names)] for k in on if len(names) <= k < len(names) + len(TACS)}, f
def leave(gb):
    """out of the world; was the map moved to show something new?"""
    seen = False
    for k in range(200):
        if k % 12 == 0 and not gb.hud()[1].endswith('%') and gb.hud()[1]: gb.p.button('b', delay=3)
        gb.tick(10); seen |= gb.hud() == ['', '']
    return seen
def expected(new, complete):
    c = sum(1 << w for w in complete); return {n for n, x in gen.RETIRE.items() if x and x >> new & 1 and not x & ~c}
def upto(ws): return {i for i in range(N) if W[i] in ws and i != FLT}
if __name__ == '__main__':
    last = lambda w: max(i for i in range(N) if W[i] == w and i != FLT)
    first = lambda w: W.index(w)
    order = [0, 1, 2, 4, 3, 5, 6, 7, 8, 9]
    told = set()
    for q, w in enumerate(order):
        before = order[:q]; ws = order[:q + 1]; L = last(w); fr = 0x7FF & ~sum(1 << x for x in before)
        gb = boot(upto(ws) - {L}, w, L - first(w), fr, 0x780 | 1); gb.press('a', 400)
        for _ in range(3):
            if gb.hud()[1].endswith('info') or 'talk' in gb.hud()[1]: break
            gb.press('b', 200)
        for _ in range(L - first(w) + 1):
            if gb.hud()[0].startswith(f'{L - first(w) + 1} '): break
            gb.press('right', 160)
        at = gb.hud()
        a0 = state(gb); abab(gb); done = gb.p.memory[sym('sv') + 13 + L]; a1 = state(gb)
        seen = leave(gb); a2 = state(gb); want = expected(w, ws); tw = {t for t, x in gen.TAC_RETIRE.items() if x == 1 << w}
        check(f'{RP.LEVELS[L]["wkey"]}: nothing before one leaves', done == 100 and a0[:2] == a1[:2] == (set(), set()), (done, a0, a1, at))
        check(f'  then {len(want)} theorems, {len(tw)} tactics', a2[0] == want and a2[1] == tw and a2[2] == fr & ~(1 << w), (a2, want, gb.hud()))
        if w == 3: check('  ring is for sale: the map goes to the shop', seen, gb.hud())
        told |= want
    check('all in all', told == {n for n, x in gen.RETIRE.items() if x}, told ^ {n for n, x in gen.RETIRE.items() if x}); print(len(told))
    gb = boot(upto(order), 255, 0, 0, 0x7FF); gb.tick(300); check('worlds that were complete before: nothing happens', state(gb) == (set(), set(), 0), state(gb))
    gb = boot(upto([0, 1]), 255, 0, 0x7FC, away=[names.index('add_comm')]); gb.press('up', 200); check("one's own choice stays", state(gb)[0] == {'add_comm'}, state(gb))
    # ---- exact? is in the list of exact, and costs nothing
    import os; os.environ['SHOP'] = '0x30'
    from debug_at import *
    from PIL import Image
    for i, t in ((32, 'exact?'), (34, 'apply?')):
        gb = gb_with_progress(i); goto_level(gb, i); gb.p.memory[0xA000] = 0; P = Player(gb); P.level_start(); av = gb_avail(i) + ['exact?', 'apply?']
        gb.press('a', 30); check(f'{t}: not among the tactics', not gb.has(t), gb.text()); gb.press('b', 20)
        P.choose_tactic(av, t[:-1]); gb.tick(20); r = gb.text(); check('  the list begins with ? search, the cursor is on a theorem', '? search' in r[1] and '►' not in r[1], r); gb.press('b', 20)
        P.tac_cur = av.index(t[:-1]); P.choose_tactic(av, t); gb.tick(300)
        if i == 32: gb.tick(900); check('  a perfect proof', gb.has('PERFECT'), gb.text())
        else: check('  it applies something', gb.has('Found: apply'), gb.text())
        gb.shot(f'/tmp/{t[:-1]}q.png')
    gb = gb_with_progress(32); goto_level(gb, 32); P = Player(gb); P.level_start(); P.choose_tactic(gb_avail(32) + ['exact?', 'apply?'], 'exact'); gb.press('up', 20); gb.tick(20); gb.shot('/tmp/search.png')
    print('ALL OK' if ok else 'FAILED')
