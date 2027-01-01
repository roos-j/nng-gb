"""Real Lean code in the texts is small and complete with either font size; the lemma builder's "proves" gives quantifiers a free letter; Herr K."""
import sys, os; from paths import ROOT
from tests.debug_at import *
from src.gb.generate import gen, font6
from tests.drive2 import enter_term
ok = True
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x)
sq = lambda s: ''.join(ch for ch in s if ch > ' ')
adv, rows6 = font6.small()
GL = sorted(((adv[c], tuple(sum((rows6[c][y] >> (7 - x) & 1) << y for y in range(7)) for x in range(adv[c])), '`' if c == 29 else drive2.GLY.get(c, chr(c))) for c in range(1, 127) if adv[c]), key=lambda g: -g[0])
def small_rows(gb):
    """the small text of the picture, line by line"""
    m = gb.p.memory; a, n = m[drive2.VW['vw_a']], m[drive2.VW['vw_n']]
    im = gb.p.screen.image.convert('L'); px = [[x < 160 and im.getpixel((x, a * 8 + y)) < 128 for x in range(161)] for y in range(n * 8)]
    out = []
    for r in range((n * 8 - 2) // 7):
        x, t = 40 if small and r < 5 else 0, ''                          # (behind the portrait)
        while x < 161:
            col = [tuple(px[2 + r * 7 + y][q] for y in range(7)) for q in range(x, 161)]
            if not any(map(any, col)): break
            for w, ink, ch in GL:
                seg = tuple(sum(b << y for y, b in enumerate(c)) for c in col[:w])
                if any(ink) and seg == ink: t += ch; x += w; break
            else: x += 1; t += ' ' if not any(col[0]) else ''
        out.append(t)
    return out
for small in (0, 2):
    os.environ['OPTS'] = str(small)
    for i, key in ((76, 'intro'), (80, 'intro')):
        gb = gb_with_progress(i); goto_level(gb, i); gb.tick(30)
        while not gb.has('A:tactic') and not small: gb.press('b', 40)
        if small: gb.tick(100); gb.press('b', 60)
        gb.press('select', 60); code = ''
        for _ in range(6):
            gb.tick(900)
            if gb.p.memory[drive2.VW['vw_on']]: code += '\n'.join(small_rows(gb)) + '\n'
            gb.press('down', 60)
        t = [c if c in (30, 31) else c & 127 for c in gen.TEXTS[gen.level_rows[i][key]]]; lines = []; cur = None
        for c in t + [30]:
            if c in (30, 31):
                if cur: lines.append(cur)
                cur = '' if c == 31 else None
            elif cur is not None: cur += '`' if c == 29 else drive2.GLY.get(c, chr(c))
        got = sq(code); want = [sq(l) for l in lines]
        check(f'level {i}, font {"small" if small else "normal"}: {len(want)} lines of code', all(w in got for w in want) and (small or got == ''.join(want)), (code, [w for w in want if w not in got]))
os.environ['OPTS'] = '0'
# add_comm b: every n, b + n, and not b + b
i = 71; gb = gb_with_progress(i); goto_level(gb, i); gb.tick(30)
while not gb.has('A:tactic'): gb.press('b', 40)
R = RP.Replay(i); avail = [t for t in GB_TACTICS if t in R.tacs]; P = Player(gb); P.level_start(); P.choose_tactic(avail, 'exact')
for _ in range(120):
    r = [r for r in gb.text() if r.startswith('►')]
    if r and r[0][1:].split()[0] == 'add_comm': break
    gb.press('down', 12)
gb.press('start', 60); gb.press('a', 30) if gb.has('a number...') else None
enter_term(gb, [ord('b')], 2, 'abc'); gb.tick(60)
t = [r for r in gb.text() if 'proves' in r]
check('add_comm b proves: a new letter', t and '∀c' in t[0].replace(' ', '') and 'b+c=c+b' in t[0].replace(' ', ''), '\n'.join(gb.text())); gb.shot('/tmp/proves.png')
print('ALL OK' if ok else 'SOME FAILED')
