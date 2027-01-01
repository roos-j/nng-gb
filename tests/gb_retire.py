"""What no later world needs is put away when a complete world is left for the first time: silently, once, not for worlds that were complete before
Apply? is for sale when Power World is left, Fermat's Last Theorem or not."""
import sys, re; from paths import ROOT
from pyboy import PyBoy
from tests.drive2 import GB, sym; from tests.saves import Sv
from src.reference.engine import replay as RP; from src.gb.generate import gen
N = len(RP.LEVELS); W = [l['world'] for l in RP.LEVELS]; FLT = 31; ok = True
names = [n for n, _ in gen.lem_sorted]; TACS = gen.GB_TACTICS + gen.SHOP_TACTICS
def win_here(gb):
    """on a level's circle: cheat mode for a moment, and UP wins it"""
    a = int(re.search(r'([0-9A-F]{8})\s+_cheat_on\b', open(ROOT + '/src/gb/nng4.map').read())[1], 16) & 0xFFFF
    gb.p.memory[a] = 1; gb.press('up', 10); gb.p.memory[a] = 0
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x)
def boot(done, world, level, fresh=0x7FF, shop=0, away=()):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    d = [100 if i in done else 0 for i in range(N)]; bits = [sum(1 << (b & 7) for b in away if b >> 3 == k) for k in range(19)]
    rev = sum(1 << w for w in range(11) if all(i in done or i == FLT for i in range(N) if W[i] in RP.PREREQ[w])) | 1
    data = [ord(c) for c in 'NGBGCHEAT'] + [0] * 4 + d + [5 if x else 0 for x in d] + [rev & 255, rev >> 8, world, level, 0xFF, 0x7F, 0, 0, shop & 255, shop >> 8] + [0] * 23
    for i, b in enumerate(data): m[0, 0xA110 + i] = b
    for i, b in enumerate(bits[:4] + [fresh & 255, fresh >> 8] + [0] * N + bits[4:]): m[0, 0xA500 + i] = b
    m[0, 0xA000], m[0, 0xA001], m[0, 0xA002], m[0, 0xA003] = 79, 80, 4, 251         # no waiting
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(40); gb.press('down', 20); gb.press('a', 40); gb.tick(500); return gb
    gb.tick(200)
    for _ in range(4):
        if 'map' in gb.text()[17]: gb.press('a', 200)
def state(gb):
    v = Sv(gb); on, f = v.away(), v.fresh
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
        a0 = state(gb); win_here(gb); done = gb.p.memory[Sv(gb).done + L]; a1 = state(gb)
        seen = leave(gb); a2 = state(gb); want = expected(w, ws)
        check(f'{RP.LEVELS[L]["wkey"]}: nothing before one leaves', done == 100 and a0[:2] == a1[:2] == (set(), set()), (done, a0, a1, at))
        check(f'  then {len(want)} theorems', a2[0] == want and not a2[1] and a2[2] == fr & ~(1 << w), (a2, want, gb.hud()))
        if w == 3: check('  apply? is for sale: the map goes to the shop', seen, gb.hud())
        told |= want
    check('all in all', told == {n for n, x in gen.RETIRE.items() if x}, told ^ {n for n, x in gen.RETIRE.items() if x}); print(len(told))
    T = lambda *ts: [len(names) + TACS.index(t) for t in ts]
    gb = boot(upto(order), 255, 0, 0, away=[names.index('add_comm')] + T('symm', 'clear')); check('what was put away stays so', state(gb)[:2] == ({'add_comm'}, {'symm', 'clear'}), state(gb))
    gb = boot(upto(order), 255, 0, 0, 0x7FF); gb.tick(300); check('worlds that were complete before: nothing happens', state(gb) == (set(), set(), 1 << 10), state(gb))
    gb = boot(upto([0, 1]), 255, 0, 0x7FC, away=[names.index('add_comm')]); gb.press('up', 200); check("one's own choice stays", state(gb)[0] == {'add_comm'}, state(gb))
    gb = boot(upto([0, 1]) - {3}, 255, 0, 0); check('a world that has got a new level is to be left complete once more', state(gb)[2] == 0x7FF & ~2, state(gb))
    print('ALL OK' if ok else 'FAILED')
