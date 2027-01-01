"""Files of builds 101 to 109 (NGBG, in bank 0) become files of today (NGBH, tests/saves.py) when the file picker reads them, whenever the Game Boy is switched off meanwhile; the old file stays.
Older ones are refused with a word, and so are those of a later version; nothing but SELECT, SELECT erases them."""
import random, sys; from paths import ROOT
from pyboy import PyBoy
from tests.drive2 import GB, sym
from tests import saves as S; from tests.saves import Rec, Sv
ok = True
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x, flush=True)
N, NW = 103, 11; src = open(ROOT + '/src/gb/oldsave.h').read(); HINTS = [int(x) for x in src[src.index('G_LEVELS] = {') + 13:].split('}')[0].split(',')]
START = [sum(HINTS[:i]) for i in range(N)]; FIRST = [0, 8, 13, 22, 32, 43, 50, 63, 73, 82, 94]; bits = lambda b, n: [sum(1 << (k & 7) for k in b if k >> 3 == i) for i in range(n)]; on = lambda v: {k for k in range(len(v) * 8) if v[k >> 3] >> (k & 7) & 1}
def ngbg(name='OLD', done=(0,) * N, coins=(0,) * N, revealed=1, world=255, level=0, met=0, spent=0, shop=0, hints=(), away=(), fresh=0x7FF, best=(0,) * N, told=0):
    a = bits(away, 19); lo = lambda v: [v & 255, v >> 8 & 255]
    return [ord(c) for c in 'NGBG' + name] + [0] * (8 - len(name)) + [told] + list(done) + list(coins) + lo(revealed) + [world, level] + lo(met) + lo(spent) + lo(shop) + bits(hints, 23), a[:4] + lo(fresh) + list(best) + a[4:]
def machine(files=(), ram=None):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    for s, (a, b) in enumerate(files):
        for k, v in enumerate(a): m[0, 0xA010 + 256 * s + k] = v
        for k, v in enumerate(b): m[0, 0xA480 + 128 * s + k] = v
    if ram:
        for (b, at), v in ram.items(): m[b, at:at + len(v)] = v
    return gb
def picker(gb):
    gb.tick(90)
    for _ in range(20):
        if gb.has('PICK A FILE'): break
        gb.press('start', 20)
    gb.tick(60); return gb
ram = lambda gb: {(0, 0xA000): list(gb.p.memory[0, 0xA000:0xA800]), (9, 0xB000): list(gb.p.memory[9, 0xB000:0xBFFF])}
def same(r, f):
    """everything in the old file f is in the record r? What is not"""
    a, b = f; o = 13 + 2 * N; aw = on(b[:4] + b[6 + N:]); word = lambda k: a[o + k] | a[o + k + 1] << 8; fresh = b[4] | b[5] << 8; w = word(0); m = word(4); out = []
    def eq(what, x, y):
        if x != y: out.append((what, x, y))
    eq('name', r.name, bytes(a[4:12]).split(b'\0')[0].decode()); h = on(a[o + 10:])
    for i in range(N): eq(f'level {i}', (r.done(i), r.coins(i), r.best(i), r[S.HINTS + i]), (a[13 + i], a[13 + N + i], b[6 + i], sum(1 << k for k in range(HINTS[i]) if START[i] + k in h)))
    for k in range(NW):
        told = a[12] >> k & 1 if k < 8 else fresh >> (k + 3) & 1
        eq(f'world {k}', r.world(k), (w >> k & 1) | (m >> (k or 11) & 1) << 1 | told << 2 | (not fresh >> k & 1) << 3 | (95 + 39 + k in aw) << 4)
    eq('theorems', on([r[S.LEMMAS + k] for k in range(32)]), {k for k in aw if k < 95}); eq('tactics', on([r[S.TACTICS + k] for k in range(8)]), {k - 95 for k in aw if 95 <= k < 95 + 39})
    eq('flags', (r.flags, r[S.FLAGS + 1]), ((m >> 12 & 1) | (m >> 13 & 1) << 1 | (m >> 14 & 1) << 2 | (m >> 15) << 3 | (fresh >> 14 & 1) << 4 | (fresh >> 15) << 5, (145 in aw) << 6 | (w >> 11 & 1) << 7))
    eq('spent', r.spent, word(6)); eq('shop', r.items, on([a[o + 8], a[o + 9]])); eq('where', (r[S.LAST], r[S.LAST + 1]), (a[o + 2], FIRST[a[o + 2]] + a[o + 3]) if a[o + 2] < NW else (255, 0)); eq('sum', r.good(), True); return out
if __name__ == '__main__':
    R = random.Random(7); g = lambda n, p=.5: [k for k in range(n) if R.random() < p]
    def anything(name): return ngbg(name, [R.choice([0, R.randrange(1, 101), 100]) for _ in range(N)], [R.randrange(50, 231) for _ in range(N)], R.randrange(4096) | 1, R.randrange(NW), R.randrange(7), R.randrange(65536), R.randrange(3000), R.randrange(65536), g(184), g(146), R.randrange(65536), [R.randrange(256) for _ in range(N)], R.randrange(256))
    for t in range(4):
        F = [anything('OLD' + str(k)) for k in range(3)]; gb = picker(machine(F)); bad = [same(Rec(gb, s), F[s]) for s in range(3)]; m = gb.p.memory
        check(f'three files with anything in them, {t + 1}', not any(bad), [b[:4] for b in bad])
        check('  the old ones are still there', all(m[0, 0xA010 + 256 * s + k] == v for s in range(3) for k, v in enumerate(F[s][0])) and all(m[0, 0xA480 + 128 * s + k] == v for s in range(3) for k, v in enumerate(F[s][1])))
    for s in range(3): check(f'  card {s + 1}', f'OLD{s}' in gb.text()[1 + 4 * s] and str(sum(v > 0 for v in F[s][0][13:13 + N])) in gb.text()[2 + 4 * s], gb.text())
    # switched off in the middle: in every picture from the reading on
    first = picker(machine(F)); full = [Rec(first, s).all() for s in range(3)]; gb = machine(F); gb.tick(90); snaps = []; last = None
    for k in range(600):
        if k % 30 == 0: gb.p.button('start', delay=3)
        gb.tick(1); now = list(gb.p.memory[9, 0xB000:0xBFFF])
        if now != last: snaps.append(ram(gb)); last = now
        if gb.has('PICK A FILE'): break
    bad = []
    for k, r in enumerate(snaps):
        x = picker(machine(ram=r)); bad += [(k, s) for s in range(3) if Rec(x, s).all() != full[s]]
    check(f'switched off while the files are converted, at {len(snaps)} moments: it does not matter', len(snaps) > 5 and not bad, bad)
    # it is played on, and the old file does not come back
    done = [100 if i < 13 else 0 for i in range(N)]; f = ngbg('PLAY', done, [10 * (d > 0) for d in done], 7, 2, 0, 0xFFF, 30, 0, [0, 3], [5], 0x7FC)
    gb = picker(machine([f])); gb.press('a', 700); v = Sv(gb); check('the file is opened', (v.earned, v.spent, v.away() & {5}) == (130, 30, {5}) and 'Multiplication' in gb.hud()[0], (v.earned, v.spent, gb.hud()))
    gb.press('right', 300); gb.press('start', 80); gb.press('up', 14); gb.press('a', 300); r = ram(gb); x = picker(machine(ram=r)); check('  saved, and read again', Rec(x).all() == Rec(gb).all() and Rec(x).good() and 'PLAY' in x.text()[1], x.text())
    # refused
    for v in '29ABCDEF': f = ngbg(); f[0][3] = ord(v); gb = picker(machine([f])); check(f'NGB{v}: too old', 'Too old' in gb.text()[1] and '109' in gb.text()[2], gb.text())
    before = ram(gb); gb.press('a', 60); gb.press('start', 60); check('  A and START do not open it', gb.has('PICK A FILE') and ram(gb) == before, gb.text())
    gb.press('select', 60); check('  SELECT asks', gb.has('SEL:yes'), gb.text()); gb.press('start', 60); check('  START: no', 'Too old' in gb.text()[1] and ram(gb) == before, gb.text())
    gb.press('select', 60); gb.press('select', 90); check('  and SELECT erases', 'New game' in gb.text()[1] and gb.p.memory[0, 0xA010] == 0, gb.text())
    gb = picker(machine([ngbg('GONE')])); check('a converted file', 'GONE' in gb.text()[1], gb.text()); gb.press('select', 60); gb.press('select', 90); x = picker(machine(ram=ram(gb))); check('  once erased it does not come back from bank 0', 'New game' in x.text()[1] and 'New game' in gb.text()[1], x.text())
    gb = machine([ngbg('OLD')]); gb.p.memory[9, 0xB000:0xB004] = list(b'NGBI'); before = ram(gb); gb = picker(gb); check('a file of a later version', 'Newer file' in gb.text()[1], gb.text()); gb.press('a', 60); gb.tick(60); check('  is left alone', ram(gb) == before and gb.has('PICK A FILE'), gb.text())
    print('ALL OK' if ok else 'FAILED')
