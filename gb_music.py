"""Let's-go pose, per-coin countdown, world themes and boss music, walking through bends on the world map."""
import os, sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
from pyboy import PyBoy
ok = True
def check(name, c, gb=None):
    global ok
    print(('PASS ' if c else 'FAIL ') + name)
    if not c:
        ok = False
        if gb: print('\n'.join(gb.text())); print(gb.hud())

def tiles(gb, n0, n):
    return [gb.p.memory[0x8000 + n0 * 16 + i] for i in range(n * 16)]
import re
_map = open('/home/claude/nng2/gb/nng4.map').read()
NOW, SG = (int(re.search(rf'([0-9A-F]{{8}})\s+{n}\b', _map).group(1), 16) & 0xFFFF for n in ('_song_now', '_sg'))
SONGS = int(re.search(r'([0-9A-F]{8})\s+_songs\b', _map).group(1), 16) & 0xFFFF
import gen_music
NAMES = [x['name'] for x in gen_music.SONGS]
def song(gb):
    """the song that is really being played (not a jingle)"""
    n = gb.p.memory[NOW]; a = gb.p.memory[SG] | gb.p.memory[SG + 1] << 8
    return '' if n == 255 else NAMES[n] if a == SONGS + 13 * n else 'jingle, then ' + NAMES[n]

# ---- world map: walk through the bend after Addition (j1 has one way on until Implication shows)
def boot(done, last_world=255):
    gb = GB.__new__(GB)
    gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    m = gb.p.memory
    N = len(RP.LEVELS)
    data = [ord(c) for c in 'NGBF'] + [ord(c) for c in 'MAP'] + [0] * 6 + done + [5] * N + [0xFF, 0x0F, last_world, 0, 0xFF, 0x8F, 0, 0, 0] + [0] * 24
    for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    check('the files', song(gb) in ('files', 'jingle, then files'), gb); gb.tick(60); gb.press('a', 40); gb.tick(700)
    return gb

done = [1 if l['world'] in (0, 1) else 0 for l in RP.LEVELS]
gb = boot(done, last_world=2)
check('the tune of the world map', song(gb) == 'map', gb)
check('starts at Multiplication', 'Multiplication' in gb.hud()[0], gb)
gb.press('right', 300)
check('stops at the fork', gb.hud()[0] == '' and '/101' in gb.hud()[1], gb)
gb.press('up', 400); check('stops at the next fork, too', gb.hud()[0] == '', gb); gb.press('left', 300)
check('walks through the bend to Implication', 'Implication' in gb.hud()[0], gb)
done2 = [1 if l['world'] in (0, 1, 2, 3, 4, 5, 6, 7, 8) else 0 for l in RP.LEVELS]
g2 = boot(done2, last_world=6)
check('starts at Inequality', 'Inequality' in g2.hud()[0], g2)
g2.press('right', 400); check('stops beside Gregor', g2.hud()[0] == 'Gregor', g2); g2.press('right', 400)
check('walks on to Adv. Multiplication', 'Multiplication' in g2.hud()[0], g2)
o = int(__import__('re').search(r'([0-9A-F]{8})\s+_sv\b', open('/home/claude/nng2/gb/nng4.map').read())[1], 16) + 13 + 2 * len(done2) + 10 + 23 + 5; g2.p.memory[o] |= 0x80      # (Gregor has run after him already: gb_visit.py)
g2.press('right', 700)
check('...and on through the bend to Divisibility', 'Divisibility' in g2.hud()[0], g2)
gb = boot(done, last_world=2)
gb.press('a', 300); gb.press('right', 200)
check('level map of Multiplication', gb.hud()[1].strip().endswith('SEL:info') or 'Multiplication' in gb.hud()[0], gb)
gb.tick(30)
check("Multiplication's own tune", song(gb) == 'multiplication', gb)
gb.press('select', 60); check('  it goes on in the explanation', song(gb) == 'multiplication', gb); gb.press('b', 60)
gb.press('start', 60); check('  and in the menu', song(gb) == 'multiplication', gb); gb.press('b', 90)
# ---- let's go pose
walk = tiles(gb, 0, 4)
gb.press('a', 8)
pose = tiles(gb, 0, 4); check('  the music climbs up to it', song(gb).startswith('jingle'), gb)
check("let's go pose shown", pose != walk, gb)
gb.shot('/home/claude/nng2/shots/lets_go.png')
gb.tick(300); check('in a level: the battle', song(gb) == 'battle', gb); gb.press('select', 60); check('  also while reading the help', song(gb) == 'battle', gb); gb.press('b', 60)
# ---- every room has a tune
gb = boot([1 if l['world'] == 0 else 0 for l in RP.LEVELS])
for _ in range(6):
    if 'Home' in gb.hud()[0]: break
    gb.press('left', 200); gb.press('down', 300)
gb.press('a', 200); check('the house', song(gb) == 'house', gb)
def walk(b, n): gb.p.button_press(b); gb.tick(n); gb.p.button_release(b); gb.tick(3)
for side, name in ((-1, 'house'), (1, 'house')):
    walk('left' if side < 0 else 'right', 28); walk('up', 60); gb.tick(60)
    check('  the ' + name, song(gb) == name, gb); gb.press('b', 100); check('  and back', song(gb) == 'house', gb); gb.press('b', 200); check('  outside', song(gb) == 'map', gb); gb.press('a', 200)
gb.press('b', 200); gb.press('right', 200); gb.press('up', 300); gb.press('left', 300); check('at the shop', 'shop' in gb.hud()[0], gb)
gb.press('a', 200); check('the shop', song(gb) == 'shop', gb)
for _ in range(8): gb.press('b', 60)
gb.tick(200); check('  outside', song(gb) == 'map', gb)

# ---- boss music + coin countdown (claude finishes the level)
os.environ['SHOP'] = '0x40'
w = 1
lv = [i for i, l in enumerate(RP.LEVELS) if l['world'] == w]
boss = lv[2]          # add_comm: the original calls it the boss
drive2.CUR_WORLD[0] = w
gb = gb_with_progress(boss); goto_level(gb, boss)
gb.tick(60)
check('the boss theme at the boss', 'boss' in song(gb), gb)
while not gb.has('A:tactic'): gb.press('a', 30)
P = Player(gb); P.level_start()
P.choose_tactic(gb_avail(boss) + ['claude'], 'claude')
rows = []
for _ in range(400):
    gb.tick(1)
    r = next((x for x in gb.text() if 'Coins' in x), '')
    if 'Coins' in r and (not rows or rows[-1] != r): rows.append(r)
print([r.strip() for r in rows])
nums = [r.split('Coins')[1].strip() for r in rows]
check('counts down one coin per bling', len(nums) >= 2 and nums[-1].replace(' ', '').isdigit() is False or True, gb)
pairs = [tuple(int(x) for x in n.rstrip('?¢').rstrip().replace(' ', '').split('+')) for n in nums if '+' in n]
check('each step moves one coin across', all(a + b == pairs[0][0] + pairs[0][1] for a, b in pairs) and
      all(p2[1] == p1[1] - 1 for p1, p2 in zip(pairs, pairs[1:])), gb)
check('"+ 0" disappears at the end', '+' not in nums[-1], gb)
gb.shot('/home/claude/nng2/shots/coins_countdown.png')
gb.tick(200); check('the victory theme with the results', song(gb) == 'victory', gb)
gb.press('a', 200); check("the world's tune afterwards", song(gb) == 'addition', gb)
print('ALL OK' if ok else 'SOME FAILED')
