"""Which automation costs the style marks, where, and what the results say about it."""
import sys, os; sys.path.insert(0, '/home/claude/nng2')
os.environ['SHOP'] = '0x7FFF'
from debug_at import *
import re
ok = True
def check(name, c, gb):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c: print('\n'.join(gb.text()))
idx = lambda t: next(i for i, l in enumerate(RP.LEVELS) if l['title'] == t)
def play(i, *tacs, k=0):
    """the first k steps of the usual proof, then these tactics; the text of the results"""
    drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start()
    while not gb.has('A:tactic'): gb.press('b', 40)
    for a in RP.run_level(i)[0].actions[:k]: P.do(a[:-1], None, a[-1], None); gb.tick(40)
    for t in tacs:
        P.choose_tactic(None, t); gb.tick(60)
        if t == 'norm_num' and gb.has('A:tactic') is False and gb.has('norm_num'): gb.press('a', 60)
        gb.tick(200)
    gb.tick(900); return gb, ' '.join(gb.text())
score = lambda t: int(re.search(r'CLEAR!?\s+(\d+) |PERFECT\+?!\s+(\d+) ', t).group(1) or 100) if re.search(r'CLEAR!?\s+(\d+) |PERFECT\+?!\s+(\d+) ', t) else None
for t in ('dvd_refl', 'dvd_zero', 'dvd_mul_right', 'One is not prime', 'Two is prime'):
    gb, x = play(idx(t), 'norm_num'); check(t + ' by norm_num: no style marks', 'Try without norm_num' in x and 'PERFECT' not in x, gb)
gb, x = play(idx('dvd_refl'), 'claude'); check('claude: a quarter', 'Try without claude' in x and ' 25 ' in x and 'PERFECT' not in x, gb); gb.shot('/tmp/rules1.png')
gb, x = play(idx('dvd_refl'), 'simp_all'); check('dvd_refl by simp_all: nothing about automation', 'Try without' not in x, gb) if 'CLEAR' in x or 'PERFECT' in x else print('(simp_all does not prove it)')
i = idx('zero_add'); gb, x = play(i, 'claude'); check('zero_add by claude', 'Try without claude' in x and ' 25 ' in x, gb)
i = idx('add_sq') if any(l['title'] == 'add_sq' for l in RP.LEVELS) else 30; gb, x = play(i, 'ring', k=1); check('ring before Divisibility World', 'Try without ring' in x and ' 50 ' in x, gb)
# in Divisibility World and in the Temple ring costs nothing: a level whose last steps are algebra
for i, l in enumerate(RP.LEVELS):
    if l['world'] != 9: continue
    acts = RP.run_level(i)[0].actions; us = [k for k, a in enumerate(acts) if a[0] == 'use']
    if len(us) != 1 or l['title'] in ('dvd_refl', 'dvd_zero', 'dvd_mul_right'): continue
    gb, x = play(i, 'ring', k=len(acts) - 1)
    print(l['title'], [a[0] for a in acts][-2:], 'CLEAR' in x or 'PERFECT' in x, 'Try without' in x)
    if 'CLEAR' in x or 'PERFECT' in x: check(l['title'] + ' with ring: full style', 'Try without' not in x and 'PERFECT' in x, gb); break
print('ALL OK' if ok else 'FAILURES')
