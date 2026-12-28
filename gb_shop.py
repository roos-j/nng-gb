"""GB-side checks of the shop tactics and the shop itself."""
import os, sys; sys.path.insert(0, '/home/claude/nng2')
os.environ['SHOP'] = '0x3F'
from debug_at import *

SHOP = ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?']

def setup(idx, nact):
    drive2.CUR_WORLD[0] = RP.LEVELS[idx]['world']
    gb = gb_with_progress(idx); goto_level(gb, idx)
    avail = gb_avail(idx)
    P = Player(gb); P.level_start()
    Rf, _ = RP.run_level(idx)
    for a in Rf.actions[:nact]: P.do(a[:-1], avail, a[-1], None); gb.tick(30)
    return gb, P, avail + SHOP, Rf

def msg(gb): gb.tick(60); return gb.text()[14].strip()
def screen(gb): return ''.join(gb.text()).replace(' ', '')

ok = True
def check(name, cond, gb):
    global ok
    print(('PASS ' if cond else 'FAIL ') + name)
    if not cond: ok = False; gb.show() if hasattr(gb, 'show') else print('\n'.join(gb.text()))

def run(gb, P, avail, name, loc=None, wait=200):
    P.choose_tactic(avail, name)
    if loc is not None: P.choose_index(loc)
    gb.tick(wait)

gb, P, avail, Rf = setup(30, 0)
run(gb, P, avail, 'ring')
check('ring proves add_sq', gb.has('LEVEL CLEAR'), gb)
gb.tick(300)
check('no PERFECT / bonus with a shop tactic', not gb.has('PERFECT') and gb.has('Try without autom'), gb)
gb.shot('/home/claude/nng2/shots/shop_clear.png')

gb, P, avail, Rf = setup(27, 0)
run(gb, P, avail, 'ring')
check('ring fails on pow_add (symbolic exponent)', 'sides differ' in msg(gb) and gb.has('A:tactic'), gb)

gb, P, avail, Rf = setup(4, 0)
run(gb, P, avail, 'ring')
check('ring proves a+(b+0)+(c+0)=a+b+c', gb.has('LEVEL CLEAR'), gb)

gb, P, avail, Rf = setup(7, 0)
run(gb, P, avail, 'norm_num')
check('norm_num proves 2+2=4', gb.has('LEVEL CLEAR'), gb)

gb, P, avail, Rf = setup(0, 0)
run(gb, P, avail, 'exfalso')
check('exfalso makes the goal False', gb.has('⊢ False'), gb)

i_bc = [a[0] for a in RP.run_level(100)[0].actions].index('by_cases')
gb, P, avail, Rf = setup(100, i_bc + 2)
hyps = [r for r in gb.text() if r.startswith('h4')]
run(gb, P, avail, 'norm_num', loc=None, wait=10)
# where? menu: goal, then the hypotheses in order; h4 is the last one
names = [r.split(':')[0].strip() for r in gb.text()[2:13] if ':' in r]
for _ in range(30):
    if gb.text()[13].startswith('where'): break
    gb.tick(4)
gb.press('up', 12); gb.press('a', 12); gb.tick(100)
for _ in range(10): gb.press('up', 8)
check('norm_num at h4: ¬ n ≤ p becomes p + 1 ≤ n', ':p+1≤n' in screen(gb), gb)
gb.shot('/home/claude/nng2/shots/shop_pushneg.png')

gb, P, avail, Rf = setup(34, 0)
t0 = gb.p.frame_count if hasattr(gb.p, 'frame_count') else 0
run(gb, P, avail, 'apply?', wait=10)
for k in range(200):
    gb.tick(10)
    if not gb.has('searching'): break
print('apply? took about', 10 * k, 'frames')
check('apply? shows what it finds and the goal after it', gb.has('Try apply') and gb.has('►h2') and gb.has('⊢ x=7'), gb)
gb.press('b', 40); check('  B: nothing has happened', gb.has('A:tactic') and gb.has('⊢ y=') and gb.text()[17].split()[-1] == '0', gb)
run(gb, P, avail, 'apply?', wait=400); gb.press('a', 60); check('  A: it is applied', gb.has('A:tactic') and gb.has('⊢ x=7') and gb.text()[17].split()[-1] == '1', gb)
gb.press('b', 60); check('  and can be undone', gb.has('⊢ y='), gb)
gb.shot('/home/claude/nng2/shots/shop_applyq.png')

gb, P, avail, Rf = setup(35, 2)
run(gb, P, avail, 'exact?', wait=10)
for k in range(400):
    gb.tick(10)
    if not gb.has('searching'): break
print('exact? took about', 10 * k, 'frames')
check('exact? asks', gb.has('Try exact'), gb); gb.press('a', 200)
check('exact? closes x = 3 from h : S x = S 3', gb.has('LEVEL CLEAR'), gb)

gb, P, avail, Rf = setup(27, 0)
run(gb, P, avail, 'exact?', wait=10)
for k in range(600):
    gb.tick(10)
    if not gb.has('searching'): break
print('failing exact? took about', 10 * k, 'frames')
check('exact? reports failure on pow_add', 'found nothing' in msg(gb), gb)
print('ALL OK' if ok else 'SOME FAILED')
