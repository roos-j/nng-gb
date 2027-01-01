"""The screen after a level, for every level and several outcomes (level_result is called with other arguments than the game gives): score, coins, what
the lines at the bottom say, no cell without a tile, the new theorem and tactics, and what a skip leaves out. gb_results.py [LEVEL ...] [shots]: pictures in /tmp/res_*.png"""
import sys, os, re; from paths import ROOT
from tests.debug_at import *; from tests.saves import Rec, Sv, COINS, BEST, LEVEL
D = open(ROOT + '/src/gb/generated/data9.c').read(); LS = [(int(a), [int(x) for x in b.split(',')], int(c)) for a, b, c in re.findall(r'\{(\d+)UL,\{([\d,]*)\},(\d+)\}', D[D.index('lstyle['):])]
from tests.check_coins import diff
A = open(ROOT + '/src/gb/generated/data.c').read(); A = A[A.index('const Level levels'):].split('\n')[1:104]; PAR = [int(re.search(r'(\d+), (\d+)\},?$', l.strip())[1]) for l in A]
MAP = open(ROOT + '/src/gb/nng4.map').read(); f = lambda n: int(re.search(rf'([0-9A-F]{{8}})\s+{n}\b', MAP)[1], 16)
FEAT, ENTRY, MMA = f('_last_fea') & 0xFFFF, f('_level_re'), f('_MM') & 0xFFFF
F_SHOP, F_RULE = 1 << 26, 1 << 27; ok = True; low = 999; most = 0
from src.gb.generate import gen; RING, CLAUDE = (gen.GB_TACTICS.index(t) for t in ('ring', 'claude'))
def expect(i, steps, miss, shop, was):
    style = LS[i][0]; n = bin(style).count('1'); k = n - bin(miss).count('1')
    if not n: n = k = 1                # a level that asks for nothing: one mark, for a proof without automation
    if shop: k = 0                     # (shop: the tactic that was used)
    m = max(steps, PAR[i]); s = 100 * PAR[i] * (n + k) // (m * 2 * n)
    if shop == CLAUDE: s >>= 1
    s = max(1, s); c = max(1, diff[i] * s // 10)
    if s == 100 and steps < PAR[i]: c += 5 * (PAR[i] - steps)
    return s, c, f'{k}/{n}'
def run(gb, i, steps, miss, shop=False, old=0, was=0, most=1500):
    """cheat mode, on a circle: UP, with these arguments instead"""
    m = gb.p.memory; style, _, rule = LS[i]; feat = style & ~miss
    if style & F_RULE and rule != 5: feat ^= F_RULE            # (kept rules are not in last_feat)
    if shop: feat |= F_SHOP
    def cb(_):
        sp = gb.p.register_file.SP
        for k, v in enumerate((i, steps, old, 0)): m[sp + 6 + k] = v
        m[f('_last_bla') & 0xFFFF] = shop
        for k in range(4): m[FEAT + k] = feat >> 8 * k & 255
        r = Rec(gb, 1); r[COINS + LEVEL[i]] = was; r[BEST + LEVEL[i]] = 0
    gb.p.hook_register(27, ENTRY & 0xFFFF, cb, None)
    d = Sv(gb).done; m[d:d + 103] = [50] * 103; gb.press('up', 10)
    for _ in range(most):
        gb.tick(1)
        if m[f('_res_on') & 0xFFFF] == 1 and 'map' in gb.text()[17]: break
    gb.p.hook_deregister(27, ENTRY & 0xFFFF)
    return gb.text()
def check(name, c, gb):
    global ok
    if not c: ok = False; print('FAIL', name); print('\n'.join(gb.text()))
def boot(o=4):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    data = [ord(c) for c in 'NGBGTRY'] + [0] * 6 + [50] * 103 + [5] * 103 + [0xFF, 0x0F, 0, 0, 0xFF, 0x7F]
    for i, b in enumerate(data + [0] * (256 - len(data))): m[0, 0xA110 + i] = b
    for i, b in enumerate((79, 80, o, 255 - o)): m[0, 0xA000 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(40); gb.press('down', 20); gb.press('a', 40); gb.tick(420); gb.press('a', 60); gb.tick(300); m[f('_cheat_on') & 0xFFFF] = 1; walk_to(gb, 1); gb.tick(60)
    return gb
def leave(gb):
    gb.press('a', 60)
    for _ in range(300):
        if gb.p.memory[f('_res_on') & 0xFFFF] == 0 and gb.hud()[0].startswith('1 '): break
        gb.tick(5)
    gb.tick(30)
def news(i):
    out = [RP.LEVELS[i]['thm']] if RP.LEVELS[i].get('thm') else []
    return out
if __name__ == '__main__':
    gb = boot(); shots = 'shots' in sys.argv
    for i in [int(a) for a in sys.argv[1:] if a.isdigit()] or range(103):          # (numbers: only these levels)
        style, keys, rule = LS[i]; bits = [1 << b for b in range(32) if style >> b & 1]
        for name, steps, miss, shop, old, was in (('perfect', PAR[i], 0, 0, 0, 0), ('nothing', PAR[i] + max(1, PAR[i] // 2), style, 0, 0, 0), ('replay', PAR[i], bits[-1] if bits else 0, 0, 40, 3), ('under', max(1, PAR[i] - 1), 0, 0, 87, 9), ('auto', PAR[i], style, RING, 0, 0), ('claude', 1, style, CLAUDE, 0, 0)):
            t = run(gb, i, steps, miss, shop, old, was); s, c, st = expect(i, steps, miss, shop, was); j = ' '.join(t); m = gb.p.memory
            used = sum(m[MMA + 360 + k] for k in range(256)); low = min(low, 256 - used)
            n = f'{i} {name}'
            check(n + ' score', t[1].strip() == str(s), gb)
            check(n + ' coins', str(max(c, was)) in t[11].split(), gb)
            check(n + ' heading', ('PERFECT+!' if steps < PAR[i] else 'PERFECT!') in t[0] if s == 100 else 'PERFECT' not in t[0], gb)
            check(n + ' stars', t[3].count('★') == diff[i], gb)
            check(n + ' steps', f'{steps} (par {PAR[i]})' in t[8], gb)
            check(n + ' style line', 'Style' in t[9] and st in t[9].split(), gb)
            say = ' '.join(bytes(m[MMA + 968 + 40 * q + z] for z in range(40)).split(b'\0')[0].decode('latin1') for q in range(4) if t[12 + q].strip()) + ' '
            check(n + ' says why', bool(shop) == ('Try without ' + {0: '?', RING: 'ring', CLAUDE: 'claude'}[shop] + ' ' in say) and (shop or bool(miss) == ('tyle' in say or 'Try ' in say) and 'xyzzy' not in say), gb)
            thm = RP.LEVELS[i].get('thm') or ''; check(n + ' the new theorem', old or (('New:' in say) >= bool(thm) and thm.replace('_', '') in say.replace('_', '').replace(' ', '')), gb)
            rows = [q for q in t[12:17] if q.strip()]; check(n + ' room for all lines', len(rows) <= 3 and not t[15].strip(), gb); len(rows) > 3 and print(repr(say)); most = max(most, len(rows))
            check(n + ' no face', gb.p.memory[0xFF40] & 2 == 0 or all(gb.p.memory[0xFE00 + 4 * q] == 0 for q in range(16)), gb)
            if i in (69, 99, 8) or shots and name in ('nothing',): gb.p.tick(1, True); gb.p.screen.image.save(f'/tmp/res_{i}_{name}.png')
            leave(gb)
    print('fewest free tiles', low, 'most lines', most)
    # the bar: one pixel in every frame
    gb = boot(0); m = gb.p.memory; i = 69; seen = []
    def cb(_):
        sp = gb.p.register_file.SP
        for k, v in enumerate((i, PAR[i] + 3, 48, 0)): m[sp + 6 + k] = v
    gb.p.hook_register(27, ENTRY & 0xFFFF, cb, None)
    d = Sv(gb).done; m[d:d + 103] = [50] * 103; gb.press('up', 10); num = []
    for _ in range(300):
        gb.p.tick(1, True); num.append(gb.p.screen.ndarray[72:80, 64:152, 0].tobytes())
        if m[f('_res_on') & 0xFFFF] == 1: seen.append(int((gb.p.screen.ndarray[45, 10:150, 0] == 0).sum()))
    runs = [a for a, b in zip(num, num[1:] + [None]) if a != b]; check('the number of steps never goes back', len(runs) == len(set(runs)), gb)
    step = [b - a for a, b in zip(seen, seen[1:])]; a = step.index(1); e = len(step) - step[::-1].index(1); check('the bar grows evenly', e - a > 30 and set(step[a:e]) == {1} and set(step[:a] + step[e:]) <= {0}, gb); print('bar', a, e)
    print('ALL OK' if ok else 'SOME FAILED')
