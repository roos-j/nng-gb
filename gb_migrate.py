"""Files of older versions load: NGB3 (98 levels), NGB4, NGB5 and NGB7 (97 levels, "constructor" for sale) into the layout of NGB8 (102 levels)."""
import sys, re; sys.path.insert(0, '/home/claude/nng2')
from pyboy import PyBoy
from drive2 import GB
import replay as RP
src = open('/home/claude/nng2/gb/oldsave.h').read(); arr = lambda n: [int(x) for x in re.search(n + r'\[.*?\] = \{(.*?)\}', src)[1].split(',')]
LV, HT, FIRST = arr('old_level'), arr('old_hint'), arr('old_first'); N, NH = 102, len(HT); FLT = 31; ok = True
NEWHINTS = int(re.search(r'NHINTS (\d+)', open('/home/claude/nng2/gb/data.h').read())[1]); diff = int(re.search(r'\{3, 10, .*?, \d+, (\d+)\},', open('/home/claude/nng2/gb/data.c').read())[1])
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x)
def run(ver, done, coins, spent, shop, hints=(), best=None, world=255, level=0):
    gb = GB.__new__(GB); gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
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
    r = [m[0, 0xA010 + i] for i in range(256)]; o = 13 + 2 * N
    check(f'NGB{ver}: only the file that was used is converted', old2 == [m[0, 0xA110 + i] for i in range(256)] + [m[0, 0xA310 + EXT + i] for i in range(EXT)])
    sp = r[o + 6] + 256 * r[o + 7]
    return dict(magic=bytes(r[:4]), done=r[13:13 + N], coins=r[13 + N:o], world=r[o + 2], level=r[o + 3], spent=sp - 65536 * (sp > 32767), shop=r[o + 8] + 256 * r[o + 9],
                hints=[h for h in range(NEWHINTS) if r[o + 10 + (h >> 3)] >> (h & 7) & 1], best=[m[0, 0xA310 + i] for i in range(N)])
wallet = lambda d, c, s: sum(c) + 22 * d.count(2) - s
# NGB3: the last two of the Temple were one level more
x = run(3, [1] * 95 + [1, 1, 0], [3] * 95 + [10, 20, 30], 7, 0)
check('NGB3', x['magic'] == b'NGB8' and x['done'][100:] == [1, 0] and x['coins'][100:] == [20, 30] and x['shop'] == 0, x)
check('  new levels are open to be played', [i for i in range(N) if not x['done'][i]] == sorted(set(range(N)) - {v for v in LV if v != 255} | {101}), x)
# NGB5 and 7: everything done, perfect here and there; constructor, push_neg, claude and rwa bought
d = [1 + (i % 3 == 0) for i in range(97)]; d[FLT] = 1; c = [5 + i % 7 for i in range(97)]; shop = 1 | 1 << 3 | 1 << 7 | 1 << 11; price = 40 + 100 + 999 + 40
for ver, sh, sp in ((4, shop & 255, 0), (5, shop & 255, price - 40), (7, shop, price)):
    x = run(ver, d, c, sp, sh, range(0, NH, 2), [i + 1 for i in range(97)], 9, 8)
    check(f'NGB{ver}: levels and coins are where they belong', x['magic'] == b'NGB8' and all(x['done'][LV[i]] == d[i] and x['coins'][LV[i]] == c[i] for i in range(97) if LV[i] != 255 and i != FLT), x)
    check("  claude's proof is perfect", x['done'][FLT] == 2 and x['coins'][FLT] == 10 * diff, x)
    check('  constructor is gone from the shop, the others stay', x['shop'] == sh >> 1, x)
    had = wallet(d, c, sp or price - 40); now = wallet(x['done'], x['coins'], x['spent'])
    check('  its price came back, no coin is lost', now == had + 40 + 22 + 10 * diff - c[FLT], (had, now, x['spent']))
    check('  he stands at his level', (x['world'], x['level']) == (9, LV[FIRST[9] + 8] - 83), x)
    if ver > 5:
        check('  hints and best steps', x['hints'] == sorted(HT[h] for h in range(0, NH, 2) if HT[h] != 255) and all(x['best'][LV[i]] == i + 1 for i in range(97) if LV[i] != 255 and i != FLT), x)
print('ALL OK' if ok else 'FAILED')
