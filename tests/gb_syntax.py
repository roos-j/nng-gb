"""Two shades in the proof: which words are grey, that nothing else on the screen changes with it, the setting, the small font; and the inputs of a term
are what was chosen, even where they do not fit."""
import sys, os; from tools.paths import ROOT
from tests.debug_at import *
from tests.drive2 import sym
import numpy as np
from PIL import Image
ok = True; shots = []
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x, flush=True)
def pic(gb): return 3 - np.digitize(gb.p.screen.ndarray[:, :, 0], [42, 127, 212])
def shot(gb): shots.append(gb.p.screen.image.convert('RGB').resize((320, 288), 0))
def start(i, opts=0):
    os.environ['OPTS'] = str(opts); gb = gb_with_progress(i)
    goto_level(gb, i); P = Player(gb); P.level_start()
    while not gb.has('A:tactic'): gb.press('b', 40)
    return gb, P
def words(gb):
    """every word of the proof view with its shade"""
    p = pic(gb); m = gb.p.memory; out = []
    for r, t in enumerate(gb.ocr(12)):
        s = p[8 + r * 8:16 + r * 8]; x = 11 if t.startswith('  ') else 1; w, sh = '', set()
        for c in t.strip() + ' ':
            a = next(g[0] for g in GLYPHS if g[2] == c); v = set(np.unique(s[:, x:x + a])) - {0}; x += a
            if c == ' ':
                if w: out.append((r, w, ''.join('?gG#'[q] for q in sorted(sh))))
                w, sh = '', set()
            else: w += c; sh |= v
    return out
from tests.drive2 import GLYPHS
L = 96; gb, P = start(L); av = gb_avail(L); R, _ = RP.run_level(L)
steps = [(0, 'at the start')] + [(k + 1, a[0]) for k, a in enumerate(R.actions[:6])]
for k, name in steps:
    if k: P.do(R.actions[k - 1][:-1], av, R.actions[k - 1][-1], None); gb.tick(60)
    bad = []; w = words(gb); rule = next((r for r, q, _ in w if set(q) == {'─'} or q.startswith('──')), 12)
    for r in {q[0] for q in w}:
        line = [q for q in w if q[0] == r]
        if r == rule: want = ['#'] * len(line)
        elif r < rule: c = next((j for j, q in enumerate(line) if q[1][0] == ':'), None); want = ['#'] * len(line) if line[0][1][0] == '⊢' else ['#' if c is not None and j < c else 'G' for j in range(len(line))]
        else: want = ['#' if (j == 0 and gb.text()[r + 1][0] != ' ') or q[1] in ('at', 'with') else 'G' for j, q in enumerate(line)]          # (a line that goes on is indented)
        if [q[2] for q in line] != want: bad.append((line, want))
    check(f'{name}: names, goal and tactics black, the rest grey', not bad, bad)
shot(gb)
# the same with one shade: the same letters in the same places, and so on every screen of a level
def tour(opts):
    gb, P = start(L, opts); out = []; seen = lambda n: out.append((n, pic(gb), gb.text()))
    for a in R.actions[:4]: P.do(a[:-1], av, a[-1], None); gb.tick(60)
    seen('proof'); gb.press('a', 60); seen('tactics')
    for k in ('down', 'down', 'up', 'right'): gb.press(k, 30); seen('tactics, ' + k)
    gb.press('b', 60); seen('back'); gb.press('start', 60); seen('menu'); gb.press('b', 60)
    gb.press('select', 60); gb.press('a', 60); gb.settle(); seen('help'); gb.press('b', 80); seen('back from help')
    P.choose_tactic(av, 'apply'); gb.tick(60); seen('theorems'); gb.press('down', 30); seen('theorems, down'); gb.press('select', 60); gb.settle(); seen('its text'); gb.press('b', 80); seen('back')
    gb.press('b', 80); seen('the proof after a text'); gb.press('start', 60); seen('the menu after a text'); gb.press('b', 60); P.choose_tactic(av, 'apply'); gb.tick(60)
    gb.press('up', 30); gb.press('start', 90); seen('inputs'); gb.press('a', 90); seen('a number'); gb.press('select', 90); seen('copying'); gb.press('down', 40); seen('copying, down'); gb.press('b', 60); gb.press('b', 60); gb.press('b', 60)
    seen('editor'); gb.press('b', 60); gb.press('b', 60); gb.press('b', 60); seen('the proof again'); return gb, out
g2, a = tour(0); g1, b = tour(8)
for (n, p, t), (_, q, u) in zip(a, b): check(f'  {n}: the same in one shade, which is black', ((p > 0) == (q > 0)).all() and t == u and not ((q == 2) & (p != 2)).any(), (int(((p > 0) != (q > 0)).sum()), t, u))
check('  grey in the one, not in the other', (a[0][1] == 2).any() and not (b[0][1] == 2).any())
# the settings
gb = g2; gb.press('start', 60); gb.press('up', 30); gb.press('a', 200); gb.press('b', 100); gb.tick(200)
gb.press('start', 80); [gb.press('down', 15) for _ in range(4)]; gb.press('a', 100); check('the settings', gb.has('Syntax') and gb.has('highlight     on'), gb.text())
gb.press('up', 20); shot(gb); m = gb.p.memory; gb.press('a', 30); shot(gb); check('  off', gb.has('off') and m[sym('opts')] == 8 and m[0, 0xA002] == 8, (gb.text(), m[sym('opts')])); gb.press('a', 30); check('  on', m[sym('opts')] == 0 and m[0, 0xA002] == 0, gb.text())
# the small font, for the eye
gb, P = start(L); [P.do(a[:-1], av, a[-1], None) for a in R.actions[:3]]; gb.p.memory[sym('opts')] = 2; gb.press('select', 60); gb.press('a', 60); gb.settle(); gb.press('b', 100); shot(gb)
# ---- inputs: what was chosen, even if it does not fit; _ is always in the list
idx = lambda t: next(i for i, l in enumerate(RP.LEVELS) if t in l['title'])
i = 32; gb, P = start(i); av = gb_avail(i); print(gb.text()[1:5])
names = [l['title'] for l in RP.LEVELS[:0]]
P.choose_tactic(av, 'apply'); gb.tick(40)
for _ in range(60):
    if gb.has('START:inputs') and gb.has('∀') or gb.has('add_left_cancel') and gb.text()[0].strip().startswith('apply add_left_c'): break
    gb.press('down', 12)
gb.press('start', 90); t = gb.text(); check('inputs: a number, the hypotheses, _', gb.has('a number...') and gb.has('(placeholder)') or gb.has('a number...') and t[17].strip().endswith('↓'), t); shot(gb)
gb.press('down', 30); h = gb.text()[15].strip('► ↓↑'); gb.press('a', 90); t = gb.text(); shot(gb)
check(f'  {h} for a number: it is there, no _ in front', h in ' '.join(t[1:3]).split() and '_' not in t[1].split(), t)
gb.press('a', 60); gb.press('a', 120); check('  run: refused, the proof is as it was', gb.has('A:tactic') and any(w in ' '.join(gb.text()[13:16]).lower() for w in ('mismatch', 'type', 'fit', 'expected')), gb.text()); shot(gb)
W = Image.new('RGB', (4 * 324, (len(shots) + 3) // 4 * 292), 'red')
for k, p in enumerate(shots): W.paste(p, (k % 4 * 324, k // 4 * 292))
W.save('/tmp/syntax.png')
# the small font: a portrait's tiles are where the odd inverse letters are; after it they are made again
start_ = lambda: start(L, 2)
gb, P = start_(); gb.press('a', 60); t0 = pic(gb)[104:112, :60]; gb.press('b', 60); gb.press('select', 300); gb.press('b', 60); gb.press('b', 60)
while 'A:tactic' not in gb.text()[16]: gb.press('b', 60)
gb.press('a', 60); check('small font: the titles are whole after a portrait', (pic(gb)[104:112, :60] == t0).all()); shot(gb)
print('ALL OK' if ok else 'SOME FAILED')
