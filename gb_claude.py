"""claude on FLT, FLT text, style 0 for shop tactics, the step list."""
import os, sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
ok = True
def check(name, c, gb):
    global ok
    print(('PASS ' if c else 'FAIL ') + name)
    if not c: ok = False; print('\n'.join(gb.text()))

FLT = [i for i, l in enumerate(RP.LEVELS) if l['title'] == "Fermat's Last Theorem"][0]
os.environ['SHOP'] = '0x40'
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
check('claude proves FLT', gb.has('LEVEL CLEAR') or gb.has('PERFECT'), gb)
gb.tick(300); gb.shot('/home/claude/nng2/shots/flt_claude.png')
gb.tick(400); check('claude is the only way there is: PERFECT', gb.has('PERFECT') and not gb.has('Try without'), gb)
check('  and saved so, without the mark of a shop tactic', gb.p.memory[0, 0xA010 + 13 + FLT] == 100 and gb.p.memory[0, 0xA310 + FLT] == 1, gb)

os.environ['SHOP'] = '0x3F'
drive2.CUR_WORLD[0] = RP.LEVELS[30]['world']
gb = gb_with_progress(30); goto_level(gb, 30)
avail = gb_avail(30) + ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?']
P = Player(gb); P.level_start()
Rf, _ = RP.run_given(30)           # (rewriting one by one)
for a in Rf.actions[:3]: P.do(a[:-1], avail, a[-1], None); gb.tick(40)
check('step list shows the rewrites, without numbers', sum(r.startswith('rw [pow_two]') for r in gb.text()) == 3, gb)
gb.shot('/home/claude/nng2/shots/steps_list.png')
P.choose_tactic(avail, 'ring'); gb.tick(400)
check('ring after 3 steps clears', gb.has('LEVEL CLEAR'), gb)
gb.tick(300)
check('a shop tactic: said once, half the score', gb.has('Try without ring') and gb.has('0/'), gb)
gb.shot('/home/claude/nng2/shots/style_shop.png')
print('ALL OK' if ok else 'SOME FAILED')
