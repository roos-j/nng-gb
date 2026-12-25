"""claude on FLT, FLT text, style 0 for shop tactics, the step list."""
import os, sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
ok = True
def check(name, c, gb):
    global ok
    print(('PASS ' if c else 'FAIL ') + name)
    if not c: ok = False; print('\n'.join(gb.text()))

FLT = [i for i, l in enumerate(RP.LEVELS) if l['title'] == "Fermat's Last Theorem"][0]
os.environ['SHOP'] = '0x80'
drive2.CUR_WORLD[0] = RP.LEVELS[FLT]['world']
gb = gb_with_progress(FLT); goto_level(gb, FLT)
gb.press('select', 60)
txt = ''
for _ in range(6):
    gb.settle(); txt += ' '.join(gb.text()[1:17]); gb.press('a', 30)
    if gb.has('A:tactic'): break
check('FLT intro mentions Claude', 'Claude' in txt and 'September 2026' in txt.replace('  ', ' ') or 'Claude' in txt, gb)
check('FLT intro: no "main quest" congratulations', 'main quest' not in txt, gb)
while not gb.has('A:tactic'): gb.press('b', 30)
avail = gb_avail(FLT) + ['claude']
P = Player(gb); P.level_start()
P.choose_tactic(avail, 'claude'); gb.tick(200)
check('claude proves FLT', gb.has('LEVEL CLEAR'), gb)
gb.tick(300); gb.shot('/home/claude/nng2/shots/flt_claude.png')
check('no PERFECT with claude', not gb.has('PERFECT'), gb)

os.environ['SHOP'] = '0x7F'
drive2.CUR_WORLD[0] = RP.LEVELS[30]['world']
gb = gb_with_progress(30); goto_level(gb, 30)
avail = gb_avail(30) + ['constructor', 'exfalso', 'norm_num', 'push_neg', 'ring', 'exact?', 'apply?']
P = Player(gb); P.level_start()
Rf, _ = RP.run_level(30)
for a in Rf.actions[:3]: P.do(a[:-1], avail, a[-1], None); gb.tick(40)
check('step list shows the rewrites', gb.has('1 rw [pow_two]') and gb.has('3 rw [pow_two]'), gb)
gb.shot('/home/claude/nng2/shots/steps_list.png')
P.choose_tactic(avail, 'ring'); gb.tick(400)
check('ring after 3 steps clears', gb.has('LEVEL CLEAR'), gb)
gb.tick(300)
check('a shop tactic: said once, no style line', gb.has('shop: half coins') and not gb.has('Style') and not gb.has('bonus'), gb)
gb.shot('/home/claude/nng2/shots/style_shop.png')
print('ALL OK' if ok else 'SOME FAILED')
