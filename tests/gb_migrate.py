"""Files of older versions load: NGB3 (98 levels), NGB4, NGB5 and NGB7 (97 levels, "constructor" for sale) and NGB8 (102 levels; done 1 or 2) into NGBD; NGBA and NGBB (102 levels, one of them gone):
scores, new coins, new prices."""
import sys, re; from paths import ROOT
from pyboy import PyBoy
from tests.drive2 import GB
from src.reference.engine import replay as RP
from tests.check_coins import diff as STAR, shop as PRICE, d as D
src = open(ROOT + '/src/gb/oldsave.h').read(); arr = lambda n: [int(x) for x in re.search(n + r'\[.*?\] = \{(.*?)\}', src)[1].split(',')]
LV, HT, FIRST = arr('old_level'), arr('old_hint'), arr('old_first'); N, NH = 101, len(HT); FLT = 31; ok = True
NEWHINTS = 177
# all of them become NGBF (101 levels, 177 hints, 93 theorems) and then what files are now. Here what is read is brought back to NGBF: down()
SRC = open(ROOT + '/src/gb/convert.c').read(); HU = [int(x) for x in re.search(r'hint_up\[.*?\] = \{(.*?)\}', SRC)[1].split(',')]; NN = len(RP.LEVELS)
UP = lambda i: i if i < 94 else i + 1 if i < 100 else 102
HUP = lambda h: h if h < 138 else HU[h - 138]
MUP = lambda k: 0 if not k else k + 1 if k < 6 else k + 2
new_empty = []
def down(gb, slot=0):
    """(main part, second part) as NGBF had them"""
    m = gb.p.memory; r = [m[0, 0xA010 + 256 * slot + i] for i in range(256)]; e = [m[0, 0xA480 + 128 * slot + i] for i in range(128)]; o = 13 + 2 * NN; hb = (NHN + 7) // 8
    hn = [h for h in range(NHN) if r[o + 10 + (h >> 3)] >> (h & 7) & 1]; hf = [h for h in range(177) if HUP(h) in hn]
    mk = e[:4] + e[6 + NN:6 + NN + 15]; mf = [k for k in range(144) if mk[MUP(k) >> 3] >> (MUP(k) & 7) & 1]
    bits = lambda bs, n: [sum(1 << (b & 7) for b in bs if b >> 3 == k) for k in range(n)]
    done, coins, best = r[13:13 + NN], r[13 + NN:o], e[6:6 + NN]; new_empty.append(not any(v[i] for v in (done, coins, best) for i in (94, 101)))
    F = [UP(i) for i in range(101)]; b = bits(mf, 18); w = r[o:o + 10]
    if w[2] == 10: w[3] = next(k for k in range(7) if UP(94 + k) - 94 == w[3])
    assert e[5] & 4, 'the Temple has something to do again'; e[5] &= ~4 if TEMPLE_DONE[0] else 255
    return r[:13] + [done[i] for i in F] + [coins[i] for i in F] + w + bits(hf, 23) + b[:4] + e[4:6], [best[i] for i in F] + b[4:]
NHN = int(re.search(r'NHINTS (\d+)', open(ROOT + '/src/gb/generated/data.h').read())[1]); TEMPLE_DONE = [False]
# NGB8 to NGBB had 102 levels; what is gone is None. For NGBB: see INV
NB = 102
move = lambda v: v[:72] + v[73:]                          # up to NGBA: 71 mul_left_cancel, 72 (gone), 73 mul_right_eq_self
moveb = lambda v: v[:71] + [v[72], v[71]] + v[74:]        # NGBB: 71 mul_right_eq_self, 72 mul_left_cancel, 73 (gone)
HTA = lambda h: h if h < 102 else None if h < 106 else h - 4 if h < 116 else None if h < 118 else h - 6
HTB = lambda h: h if h < 98 else h + 4 if h < 100 else h - 2 if h < 104 else None if h < 108 else h - 4
MA = lambda k: k - (k > 27) if k != 27 else None
MB = lambda k: {26: None, 27: 27, 28: 26}.get(k, k - (k > 28))
from src.gb.generate import gen; NEED = [gen.RETIRE[n] for n, _ in gen.lem_sorted if n not in ('not_prime_one', 'two_le_fact_add_one')]
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x)
def run(ver, done, coins, spent, shop, hints=(), best=None, world=255, level=0):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    data = [ord(c) for c in f'NGB{ver}OLD'] + [0] * 6 + done + coins + [0xFF, 0x0F, world, level, 0xFF, 0x07, spent & 255, spent >> 8] + ([shop & 255, shop >> 8] if ver > 3 else [])
    EXT = (NH + 7) // 8 + 97
    for slot in (0, 1):                 # the second one stays as it is while the first is written
        for i, b in enumerate(data): m[0, 0xA010 + 256 * slot + i] = b
        if ver > 5:
            ext = [0] * EXT
            for h in hints: ext[h >> 3] |= 1 << (h & 7)
            ext[(NH + 7) // 8:] = best
            for i, b in enumerate(ext): m[0, 0xA310 + slot * EXT + i] = b
    old2 = [m[0, 0xA110 + i] for i in range(256)] + [m[0, 0xA310 + EXT + i] for i in range(EXT)]
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(30); gb.press('a', 40); gb.tick(500 if world == 255 else 300)
    gb.press('start', 80); gb.press('up', 14); gb.press('a', 120)   # Save & quit (last item)
    r, e = down(gb); o = 13 + 2 * N
    check(f'NGB{ver}: only the file that was used is converted', old2 == [m[0, 0xA110 + i] for i in range(256)] + [m[0, 0xA310 + EXT + i] for i in range(EXT)])
    sp = r[o + 6] + 256 * r[o + 7]
    return dict(magic=bytes(r[:4]), done=r[13:13 + N], coins=r[13 + N:o], world=r[o + 2], level=r[o + 3], spent=sp - 65536 * (sp > 32767), shop=r[o + 8] + 256 * r[o + 9],
                hints=[h for h in range(NEWHINTS) if r[o + 10 + (h >> 3)] >> (h & 7) & 1], best=e[:N])
PAR = [int(re.search(r'(\d+), (\d+)\},?$', l.strip())[1]) for l in (lambda a: a[a.index('const Level levels'):].split('\n')[1:104])(open(ROOT + '/src/gb/generated/data.c').read())]; OLD = arr('old_diff')
PAR = [PAR[UP(i)] for i in range(N)]; STAR = [STAR[UP(i)] for i in range(N)]
def score(i, d, c): return 0 if not d else 100 if d == 2 else max(1, min(99, c * 10 // OLD[i]))
def worth(i, d, c, b):
    s = score(i, d, c); return 0 if not s else max(1, s * STAR[i] // 10) + (5 * (PAR[i] - b) if d == 2 and b and b < PAR[i] else 0)
def spent_of(own, hints, sb): return sum(p for k, p in enumerate(PRICE) if own >> k & 1) + len(hints) * D('HINT_PRICE') + (D('SB_PRICE') if sb else 0)
NS = lambda o: o & 0x7FB | (o >> 11 & 3) << 14            # push_neg is gone (50 coins back), the simp packs have moved
NM = lambda k: None if k is None or k == 119 else k if k < 117 else k + (1 if k < 128 else 4)
# NGB3: the last two of the Temple were one level more
x = run(3, [1] * 95 + [1, 1, 0], [3] * 95 + [10, 20, 30], 7, 0)
check('NGB3', x['magic'] == b'NGBG' and x['done'][99:] == [score(99, 1, 20), 0] and x['shop'] == 0, x)
check('  new levels are open to be played', [i for i in range(N) if not x['done'][i]] == sorted(set(range(N)) - {v for v in LV if v != 255} | {100}), x)
# NGB5 and 7: everything done, perfect here and there; constructor, push_neg, claude and rwa bought
d = [1 + (i % 3 == 0) for i in range(97)]; d[FLT] = 1; c = [5 + i % 7 for i in range(97)]; shop = 1 | 1 << 3 | 1 << 7 | 1 << 11
for ver, sh, sp in ((4, shop & 255, 0), (5, shop & 255, 1099), (7, shop, 1139)):
    x = run(ver, d, c, sp, sh, range(0, NH, 2), [i + 1 for i in range(97)], 9, 8)
    dd = [0] * N; cc = [0] * N; bb = [0] * N
    for i in range(97):
        if LV[i] != 255: dd[LV[i]] = d[i]; cc[LV[i]] = c[i]; bb[LV[i]] = i + 1 if ver > 5 else 0
    dd[FLT] = 2
    check(f'NGB{ver}: scores', x['magic'] == b'NGBG' and x['done'] == [score(i, dd[i], cc[i]) for i in range(N)], x)
    want = [worth(i, dd[i], cc[i], bb[i]) for i in range(N)]
    check('  coins', x['coins'] == want, [(i, a, b) for i, (a, b) in enumerate(zip(x['coins'], want)) if a != b])
    check('  constructor is gone from the shop, the others stay', x['shop'] == NS(sh >> 1), x)
    check('  spent: the new prices, but nobody is in debt', x['spent'] == min(sum(want), spent_of(x['shop'], x['hints'], 0)), (x['spent'], sum(want)))
    check('  he stands at his level', (x['world'], x['level']) == (9, LV[FIRST[9] + 8] - 82), x)
    if ver > 5: check('  hints and best steps', x['hints'] == sorted(HT[h] for h in range(0, NH, 2) if HT[h] not in (255, 169)) and all(x['best'][LV[i]] == i + 1 for i in range(97) if LV[i] != 255 and i != FLT), x)
# NGB8: the same places, only the values are new
PB = PAR[:72] + [10] + PAR[72:]; d = [1 + (i % 2) for i in range(NB)]; c = [1 + i % 50 for i in range(NB)]; b = [max(1, PB[i] - i % 3) for i in range(NB)]; b[7] |= 0x80; m_ = 0x07FF | 0x3000
def run8():
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    data = [ord(ch) for ch in 'NGB8OLD'] + [0] * 6 + d + c + [0xFF, 0x0F, 255, 0, m_ & 255, m_ >> 8, 9, 1, 0x05, 0x02] + [0x81] + [0] * 22
    for i, v in enumerate(data): m[0, 0xA010 + i] = v
    for i, v in enumerate(b): m[0, 0xA310 + i] = v
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(30); gb.press('a', 40); gb.tick(500); gb.press('start', 80); gb.press('up', 14); gb.press('a', 120)
    r, e = down(gb); o = 13 + 2 * N
    return dict(magic=bytes(r[:4]), done=r[13:13 + N], coins=r[13 + N:o], spent=r[o + 6] + 256 * r[o + 7], best=e[:N])
x = run8(); d, c, b = move(d), move(c), move(b); want = [worth(i, d[i], c[i], 0 if b[i] & 0x80 else b[i]) for i in range(N)]
check('NGB8: scores, coins, best steps', x['magic'] == b'NGBG' and x['done'] == [score(i, d[i], c[i]) for i in range(N)] and x['coins'] == want and x['best'] == b, x)
check('  spent', x['spent'] == min(sum(want) + 30, spent_of(NS(0x205), [0, 7], 1)), x['spent'])
# NGBA and NGBB: the last levels of Advanced Multiplication World, hints, the library's marks
def run10(ver, level, hints, away, spent=100):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    bits = lambda bs, n: [sum(1 << (b & 7) for b in bs if b >> 3 == k) for k in range(n)]
    mv, ht, mk, lost = (move, HTA, MA, 72) if ver == 'A' else (moveb, HTB, MB, 73)
    d = list(range(1, 80)) + [100] * 23; d[85] = d[95] = d[2] = 0; c = [k % 50 for k in range(NB)]; b = [k + 1 for k in range(NB)]; ab = bits(away, 18)
    data = [ord(ch) for ch in f'NGB{ver}OLD'] + [0] * 6 + d + c + [0xFF, 0x0F, 7, level, 0xFF, 0x7F, spent, 0, 5, 2] + bits(hints, 23) + ab[:4]
    for i, v in enumerate(data): m[0, 0xA010 + i] = v
    for i, v in enumerate(b + ab[4:]): m[0, 0xA310 + i] = v
    for i in range(116): m[0, 0xA310 + 116 + i] = i
    for i, v in enumerate(data): m[0, 0xA110 + i] = v              # (or the game makes its own second file)
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(30); gb.press('a', 40); gb.tick(300); gb.press('start', 80); gb.press('up', 14); gb.press('a', 120)
    r, e = down(gb); o = 13 + 2 * N
    on = lambda a: [k for k in range(len(a) * 8) if a[k >> 3] >> (k & 7) & 1]
    back = c[lost] + 5 * sum(ht(h) is None for h in hints); cc = mv(c); cc[71] += max(0, back - spent)
    check(f'NGB{ver}, level {level + 1}: scores, coins, steps', r[:4] == list(b'NGBG') and r[13:13 + N] == mv(d) and r[13 + N:o] == cc and e[:N] == mv(b), [r[13 + N + 68:13 + N + 76], cc[68:76]])
    want = {'A': {7: 7, 8: 8, 9: 8, 10: 9}, 'B': {7: 7, 8: 9, 9: 8, 10: 8}}[ver][level]
    check('  he stands at the same level', r[o + 2] == 7 and r[o + 3] == want, r[o + 3])
    check('  the coins and the hints of the level that is gone are paid back', (r[o + 6] | r[o + 7] << 8) == (max(0, spent - back) - 50) & 0xFFFF and r[o + 8:o + 10] == [1, 2], r[o + 6])
    check('  hints', on(r[o + 10:o + 33]) == sorted(ht(h) for h in hints if ht(h) is not None), on(r[o + 10:o + 33]))
    c = [w for w in range(11) if all(r[13 + k] for k, l in enumerate(RP.LEVELS) if l['world'] == w and k != FLT)]; f = r[o + 37] | r[o + 38] << 8; check('  complete worlds have retired', f == 0x7FF & ~sum(1 << w for w in c), f)
    check('  what is put away', on(r[o + 33:o + 37] + e[N:N + 14]) == sorted({NM(mk(k)) for k in away if NM(mk(k)) is not None} | {k for k, x in enumerate(NEED) if x and not x & ~sum(1 << w for w in c)}), on(r[o + 33:o + 37] + e[N:N + 14]))
    check('  the next file is untouched', [m[0, 0xA310 + 116 + i] for i in range(116)] == list(range(116)))
for ver, H, W in (('A', [0, 97, 98, 101, 102, 105, 106, 115, 116, 118, 182], [3, 25, 26, 32, 93, 94, 128, 139, 140]), ('B', [97, 98, 99, 100, 103, 104, 107, 108, 180], [26, 28, 29, 31, 32, 33, 127, 140])):
    for lv in (7, 8, 9, 10): run10(ver, lv, H if lv % 2 else H[::2], W if lv < 9 else [27], 100 if lv < 10 else 7)
# ---- NGBF itself: everything it can hold comes over
gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
import random; R = random.Random(5); d = [R.choice([0, 50, 100]) for _ in range(101)]; c = [R.randrange(30) for _ in range(101)]; b = [R.randrange(1, 90) for _ in range(101)]
hb = [R.randrange(256) for _ in range(22)] + [1]; ab = [R.randrange(256) for _ in range(18)]; ab[17] &= 0x7F                       # (the large font)
data = [ord(x) for x in 'NGBFOLD'] + [0] * 5 + [0x15] + d + c + [0xFF, 0x0F, 10, 6, 0xFF, 0x7F, 200, 1, 5, 2] + hb + ab[:4] + [0, 0xF8]
for i, v in enumerate(data): m[0, 0xA010 + i] = v
for i, v in enumerate(b + ab[4:]): m[0, 0xA310 + i] = v
gb.tick(90)
for _ in range(10):
    if gb.has('PICK A FILE'): break
    gb.press('start', 40)
gb.tick(30); gb.press('a', 40); gb.tick(300); gb.press('start', 80); gb.press('up', 14); gb.press('a', 120)
r, e = down(gb); o = 213 + 2; lost = hb[169 >> 3] >> (169 & 7) & 1; hb[169 >> 3] &= ~2
check('NGBF: levels, coins, steps', r[3] == ord('G') and r[:3] == data[:3] and r[4:215] == data[4:215] and e[:101] == b, [(i, x, y) for i, (x, y) in enumerate(zip(r, data)) if x != y])
check('  the rest of the first part', r[217:221] == data[217:221] and r[223:225] == data[223:225] and (r[221] | r[222] << 8) == 456 - 5 * lost, (r[215:225], data[215:225]))
check('  hints', r[225:248] == hb, (r[225:248], hb)); check('  what is put away', r[248:252] == ab[:4] and e[101:] == ab[4:], (r[248:252], e[101:], ab))
check('  the new levels are to be played', all(new_empty), new_empty)
print('ALL OK' if ok else 'FAILED')
