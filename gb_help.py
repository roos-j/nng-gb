"""Help inside the levels: told by the person of the world, complete, and hints bought in a talk. usage: gb_help.py [level ...]"""
import sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
import npcs, gen
from PIL import Image
ok = True; ims = []
def check(name, c, gb=None):
    global ok; ok = ok and bool(c)
    if not c or not name.startswith('.'): print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c and gb: print('\n'.join(gb.text()))
sq = lambda s: ''.join(ch for ch in s if ch.isalnum() and ch < '\x7f')
face = lambda gb: gb.p.memory[0xFF40] & 2 and gb.p.memory[0xFE00] == 32 and gb.p.memory[0xFE01] == 12
def read(gb):
    """all pages of a text -> the letters"""
    out = ''
    for _ in range(40):
        gb.settle(); t = gb.text(); out += ' '.join(t[1:17]) + ' '
        if not any('A:more' in r for r in t): return out
        check('.face on every page', face(gb), gb); gb.press('down', 45)
def shot(gb): gb.shot('/tmp/x.png'); ims.append(Image.open('/tmp/x.png').convert('RGB'))
wallet = lambda gb: int(''.join(c for c in gb.text()[0][16:] if c.isdigit()))
for i in [int(a) for a in sys.argv[1:]] or range(len(RP.LEVELS)):
    w = RP.LEVELS[i]['world']; drive2.CUR_WORLD[0] = w; nm, ls = npcs.NPC[w][0].replace('ü', '@'), npcs.LINES[w]; col = nm + ':' * (len(nm) < 15)
    gb = gb_with_progress(i); goto_level(gb, i); gb.tick(30)
    while not gb.has('A:tactic'): gb.press('b', 40)
    before = gb.text(); gb.press('select', 60)
    want = sq(bytes(c for c in gen.TEXTS[gen.level_rows[i]['intro']] if 32 <= c < 127).decode('latin1')) if gen.level_rows[i]['intro'] is not None else ''
    if i in (0, 8, 23, 24, 63, 100): shot(gb)
    gb.settle(); named = sq(' '.join(gb.text()[2:6])).startswith(sq(nm)) and face(gb); t = read(gb); got = sq(t)
    check(f'.{i}: {nm} begins with {ls[i % 3]!r}', named and (got.startswith(sq(nm) + sq(ls[i % 3])) or len(want) > 100), gb)     # (left out if it would cost a second page)
    body = got.removeprefix(sq(nm)).removeprefix(sq(ls[i % 3])); body = body.replace(sq(nm), '') if len(want) else body
    check(f'.{i}: the whole text', not want or body == want.replace(sq(nm), ''), gb)
    if want and body != want.replace(sq(nm), ''): k = next((k for k in range(min(len(body), len(want))) if body[k] != want[k]), -1); print(k, len(body), len(want), body[k - 20:k + 40], '//', want[k - 20:k + 40])
    offered = 'SEL:hint' in gb.text()[17]; gb.press('select', 200)
    if not offered:
        check(f'.{i}: no hint here, so none is offered', not (gb.has('A:buy') or gb.has('More help')) and 'B:back' in gb.text()[17], gb)
        gb.press('b', 60); print(i, end=' ', flush=True); continue
    said = ' '.join(gb.text()[1:17])
    while gb.has('A:next') and not gb.has('ok'): gb.press('a', 260); said += ' '.join(gb.text()[1:17])
    if gb.has('A:buy'):
        c = wallet(gb); check(f'.{i}: the offer', sq(nm + ls[3]) == sq(said), gb)
        if i in (8, 23): shot(gb)
        gb.press('b', 50); check(f'.{i}: no', gb.has('A:tactic') and gb.text()[1:14] == before[1:14], gb)
        gb.press('select', 60)
        while not (gb.has('A:buy') or gb.has('Hint') or gb.has('More help')): gb.press('select', 200)
        gb.tick(200)
        while gb.has('A:next'): gb.press('a', 260)
        gb.press('a', 60); gb.settle(); check(f'.{i}: bought, told by the same person', sq(' '.join(gb.text()[2:17])).startswith(sq(nm + ls[4])) and face(gb), gb)
        check(f'.{i}: the coins are still in sight', wallet(gb) == c - 5 and gb.text()[0][15] == '¢', gb)
        if i in (8, 23): shot(gb)
        while not gb.has('A:tactic'): gb.press('b', 60)
    else: check(f'.{i}: the offer', False, gb)
    print(i, end=' ', flush=True)
print()
if ims:
    W = Image.new('RGB', (1300, 295 * ((len(ims) + 3) // 4))); [W.paste(m, (k % 4 * 325, k // 4 * 295)) for k, m in enumerate(ims)]; W.save('/tmp/s.png')
print('ALL OK' if ok else 'SOME FAILED')
