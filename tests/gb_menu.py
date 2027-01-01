"""The menu over the world map, the settings (music, small font, no animations), new tactics in the shop, the shop's list."""
import sys; from tools.paths import ROOT
from tests.debug_at import *
from tests.drive2 import sym
from PIL import Image
import numpy as np, random
from tests import gb_maps as G
N = len(RP.LEVELS); ok = True; shots = []
FIRST = [[i for i, l in enumerate(RP.LEVELS) if l['world'] == w][0] for w in range(11)]
def check(name, c, gb):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c: print('\n'.join(gb.text())); print(gb.hud()); shot(gb)
def shot(gb): gb.shot('/tmp/x.png'); shots.append(Image.open('/tmp/x.png').convert('RGB'))
_tick = GB.tick
def boot(done, opts=0, **k):
    """a file with these levels done, on the world map, with these settings"""
    todo = [1]
    def tick(self, n=1):
        while todo:
            todo.pop(); m = self.p.memory
            for i, b in enumerate((79, 80, opts & 5, 255 - (opts & 5))): m[0, 0xA000 + i] = b
        _tick(self, n)
    GB.tick = tick
    try: return G.boot(done, **k)
    finally: GB.tick = _tick
def item(gb, i):
    gb.press('start', 60)
    for _ in range(i): gb.press('down', 12)
    gb.press('a', 60); gb.settle()
screen = lambda gb: np.array(gb.p.screen.ndarray[:, :, 0])
def play(gb, i, n=None):
    """level i from its circle on the level map, up to the results"""
    P = Player(gb); P.level_start()
    for a in RP.run_level(i)[0].actions[:n]: P.do(a[:-1], gb_avail(i), a[-1], None)
SHOP = ['assumption', 'clear', 'intros', 'rwa', 'repeat', 'exfalso', 'contradiction', 'exact?', 'norm_num', 'ring', 'apply?', 'obtain', 'simp_all', 'claude']
tiles = lambda v: v[24 * 16:128 * 16] + v[136 * 16:232 * 16]
def overlay(gb, noise=100):
    """START and B: nothing moves, the left of the picture stays as it is, and afterwards everything is as before ('' if so)"""
    a = screen(gb); v = bytes(gb.p.memory[0x8000:0x9000]); hud = gb.hud()
    gb.press('start', 70); o = screen(gb)
    if gb.p.memory[sym('map_wx')] != 71: return 'not open', 0
    if (o[122:] != a[122:]).any(): return 'the bottom lines changed', 0
    if (o[:119, :56] != a[:119, :56]).sum() > noise: return 'the left changed', (o[:119, :56] != a[:119, :56]).sum()
    if (o[:119, 64:] != a[:119, 64:]).sum() < 1000: return 'no menu', 0
    gb.press('down', 15); gb.press('down', 15); gb.press('b', 80); b = screen(gb)
    if (a != b).sum() > noise: return 'the picture changed', (a != b).sum()
    if tiles(bytes(gb.p.memory[0x8000:0x9000])) != tiles(v): return 'tiles changed', [k for k in range(256) if bytes(gb.p.memory[0x8000 + k * 16:0x8010 + k * 16]) != v[k * 16:k * 16 + 16]]
    return ('' if gb.hud() == hud or noise > 500 else 'the hud changed'), 0      # (in the house the dog may come by)
def hold(gb, b, t): gb.p.button_press(b); gb.tick(t); gb.p.button_release(b); gb.tick(20)
def house(done):
    gb = boot(done, last_world=255, wait=400); gb.press('a', 200); gb.tick(60); return gb
def main():
    # ---- the overlay, everywhere on the island: the map comes back as it was
    random.seed(5); bad = 0; n = 0
    for upto in (0, 8, 13, 22, 33, 43, 63, 82, N):
        gb = boot([1 if k < upto else 0 for k in range(N)], last_world=255, revealed=0, wait=200)
        for _ in range(3000 // 50):
            gb.tick(50)
            if gb.p.memory[0xFF4A] == 120 and gb.hud()[1]: break
        gb.tick(400)
        for _ in range(4):
            gb.press(random.choice(['left', 'right', 'up', 'down']), 260)
            for _ in range(12):
                if gb.p.memory[0xFF4A] == 120: break
                gb.press('b', 40)
            if not gb.hud()[1]: gb.tick(200)
            if gb.p.memory[sym('split_on')] != 1 or 'outside' in gb.hud()[1]: continue
            k, d = overlay(gb); n += 1; bad += bool(k)
            if k: print('  ', upto, k, d); shot(gb)
    # ---- the same menu in the worlds and in the house
    for w in range(11):
        gb = boot([1] * N, last_world=w, wait=300); gb.press('a', 300); walk_to(gb, random.randrange(1, 6)); gb.tick(40)
        k, d = overlay(gb); n += 1; bad += bool(k)
        if k: print('   world', w, k, d); shot(gb)
        if w in (3, 9): gb.press('start', 70); shot(gb); gb.press('b', 60)
        if w == 4:
            here = gb.hud(); item(gb, 3); check('the same screens from inside a world', gb.has('Perfect'), gb); gb.press('b', 300); check('  and back at the same level', gb.hud() == here, gb)
    gb = house([1] * N)
    for way in ((), (('left', 60), ('up', 120)), (('down', 150), ('right', 75), ('up', 120))):
        for b, t in way: hold(gb, b, t)
        gb.tick(60); k, d = overlay(gb, 900); n += 1; bad += bool(k)
        if k: print('   house', way, k, d); shot(gb)
        gb.press('start', 70); shot(gb); gb.press('b', 60)
    here = gb.hud(); item(gb, 4); check('the settings from the house', gb.has('Music'), gb); shot(gb); gb.press('b', 100); check('  and back in the same room', gb.hud()[0] == here[0], gb)
    check(f'menu and back, {n} places: nothing is changed', n > 20 and not bad, gb)
    # ---- the hero walks on the spot in the file screen's card
    gb = gb_with_progress(30)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(30); pics = set()
    for _ in range(40): gb.tick(1); pics.add(screen(gb)[46:62, 10:26].tobytes())
    check('the hero walks in the file screen', len(pics) == 3 and not gb.has('FILE 1') and all(len(set(p)) > 2 for p in pics), gb); shot(gb)
    # ---- its screens
    gb = boot([2 if k < 42 else 0 for k in range(N)], last_world=4)
    gb.press('start', 60); shot(gb); gb.press('b', 60)
    item(gb, 1); check('Library', gb.has('rfl'), gb); gb.press('b', 300); check('  and back on the map', gb.hud()[0] == 'Implication World', gb)
    item(gb, 2); t = ' '.join(gb.text()); check('About begins with what this is', 'GB edition' in t and 'original' in t, gb); shot(gb); n = 0
    while gb.has('A:more') and n < 30: gb.press('a', 30); n += 1; t += ' '.join(gb.text()); shot(gb) if n < 2 or not gb.has('A:more') else 0
    check('  and ends with the credits', 'and contributors' in t and gb.has('GB edition') and 'Buzzard' in t and 'Pedramfar' in t, gb); gb.press('a', 300)
    gb.press('a', 900); [gb.press('b', 200) for _ in range(4) if not gb.p.memory[0xFF40] & 0x20]; was = gb.p.memory[0xFF47]
    item(gb, 2); gb.press('b', 400); check('in a world: the shades are as before', was == gb.p.memory[0xFF47] == 0xE4 and gb.p.memory[0xFF40] & 0x20, gb); gb.press('b', 500)
    item(gb, 3); check('the file at a glance', gb.has(f'42/{N}') and gb.has('Medals'), gb); shot(gb); gb.press('b', 300)
    item(gb, 4); check('Settings', gb.has('Music') and gb.has('normal'), gb); shot(gb)
    m = gb.p.memory; song = sym('song_now')
    gb.press('right', 20); check('music off', gb.has('off') and m[0, 0xA002] == 1 and m[0, 0xA003] == 254 and m[song] != 255, gb)
    on = lambda: any(m[sym('ord') + k] for k in range(8)); check('  silence', not on(), gb)
    gb.press('right', 20); check('  and on again', on() and gb.has(' on'), gb)
    gb.press('down', 12); gb.press('right', 20); gb.press('down', 12); gb.press('right', 20); shot(gb); check('small and skip', m[sym('opts')] == 6 and gb.has('small') and gb.has('skip'), gb)
    gb.press('b', 100); item(gb, 5); gb.tick(200)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    check('Save & quit: the settings stay, but the font of the file picker is the normal one', gb.has('PICK A FILE') and m[sym('opts')] == 4 and m[0, 0xA002] == 4, gb)
    gb.press('a', 200); check('  the small font belongs to the file', m[sym('opts')] == 6, gb); gb.press('start', 60); [gb.press('down', 12) for _ in range(5)]; gb.press('a', 200)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    # ---- no waiting
    gb.press('a', 200); a = gb.hud(); gb.press('right', 14); b = gb.hud(); gb.press('left', 14)
    check('a walk takes no time', a != b and gb.hud() == a, gb)
    n = 0; gb.p.button('a', 3)
    while 'A:talk' not in gb.hud()[1] and n < 400: gb.tick(1); n += 1
    check(f'in the world after {n} frames', n < 60, gb); shot(gb)
    walk_to(gb, 11)
    check('at its last level', gb.hud()[0].startswith('11 '), gb)
    # ---- the last level of Implication: the results at once, then the shop is announced
    drive2.CUR_WORLD[0] = 4; i = FIRST[5] - 1
    gb = boot([1 if k < i else 0 for k in range(N)], 4, last_world=4); gb.press('a', 100)
    for _ in range(9):
        if m[0xFF4A] == 120: break
        gb.press('b', 40)
    m = gb.p.memory
    walk_to(gb, 11)
    gb.press('a', 60); play(gb, i); gb.tick(240); check('the results are there at once', gb.has('PERFECT') and gb.has('A:map'), gb); shot(gb)
    seen = ''; n = 0
    for _ in range(40):
        gb.press('a', 25)
        if m[sym('split_on')] == 1:
            w = ' '.join(gb.window()) if hasattr(gb, 'window') else ' '.join(''.join(drive2.GLY.get(m[0x9C00 + y * 32 + x] & 127, chr(m[0x9C00 + y * 32 + x] & 127) if 32 <= m[0x9C00 + y * 32 + x] & 127 < 127 else ' ') for x in range(20)) for y in range(10))
            if 'New tactics' in w and 'New tactics' not in seen: shot(gb)
            seen += w
            if gb.hud()[1].endswith('97') and 0: break
        if n > 20: break
        n += 1
    check('new worlds and new tactics are announced', 'New tactics' in seen and 'for purchase' in seen, gb)
    # ---- the list in the shop
    names = []
    for done in ([1] * FIRST[1] + [0] * (N - FIRST[1]), [1 if k < FIRST[5] else 0 for k in range(N)], [0 if k == FIRST[3] + 9 else 1 for k in range(N)]):
        gb = boot(done, 4, wait=400)
        for _ in range(9):
            if gb.p.memory[0xFF4A] == 120: break
            gb.press('b', 40)
        for k in ('right', 'up', 'left'): gb.press(k, 40)
        gb.press('a', 100)
        for _ in range(4): gb.press('b', 60) if gb.p.memory[0xFF4A] < 144 and gb.p.memory[0xFF40] & 32 else None
        gb.press('a', 60); gb.settle(); gb.press('b', 30) if 'A:ok' in gb.text()[17] else None; seen = []
        for _ in range(28):
            for r in gb.text()[2:12]:
                w = r[1:15].replace('►', ' ').split()
                if w and w[0] in SHOP and w[0] not in seen: seen.append(w[0])
            gb.press('down', 10)
        names.append(seen); shot(gb)
    print(names)
    check('after the Tutorial: the first tactics, locked or not', set(names[0]) == set(SHOP[:8]), gb)
    check('after Implication: what comes next', set(names[1]) == set(SHOP[:11]), gb)
    check('near the end: all', set(names[2]) == set(SHOP), gb)
    return gb
if __name__ == '__main__':
    gb = main()
    W = 5; im = Image.new('RGB', (W * 330, (len(shots) + W - 1) // W * 298), (90, 90, 160))
    for i, s in enumerate(shots): im.paste(s.resize((320, 288), 0), (i % W * 330, i // W * 298))
    im.save('/tmp/menu.png'); print('OK' if ok else 'FAILED'); sys.exit(not ok)
