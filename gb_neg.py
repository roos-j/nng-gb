"""GB-side checks that term tactics follow Lean (NNG) semantics."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
from eng import NUM0

def setup(idx, nact):
    gb = gb_with_progress(idx); goto_level(gb, idx)
    avail = gb_avail(idx)
    P = Player(gb); P.level_start()
    Rf, _ = RP.run_level(idx)
    for a in Rf.actions[:nact]: P.do(a[:-1], avail, a[-1], None); gb.tick(30)
    return gb, P, avail, Rf

def msg(gb): gb.tick(60); return gb.text()[14].strip()

ok = True
def check(name, cond, gb):
    global ok
    print(('PASS ' if cond else 'FAIL ') + name)
    if not cond: ok = False; gb.show()

# Implication 4: goal x = 3 with h : S x = S 3 (after the two rw)
gb, P, avail, Rf = setup(35, 2)
cx = Rf.actions[3][2]; vs = Rf.actions[3][-1]
P.do(('exact', (1, []), cx), avail, vs, None)
check('exact succ_inj is rejected', msg(gb) != '' and gb.has('A:tactic'), gb)
gb, P, avail, Rf = setup(35, 2)
P.choose_tactic(avail, 'exact'); P.cursor_to(1, cx['nrules']); gb.press('start', 60); gb.press('b', 60)
check('succ_inj: first input must be a number (so succ_inj h is impossible)', gb.has('input: a number'), gb)
gb, P, avail, Rf = setup(35, 2)
P.do(('exact', (1, [('_',), ('_',), ('p', (0, []))]), cx), avail, vs, None)
gb.tick(200)
check('exact succ_inj _ _ h is accepted', gb.has('LEVEL CLEAR'), gb)

gb, P, avail, Rf = setup(35, 2)
P.do(('exact', (1, [('n', [ord('x')]), ('n', [NUM0 + 3]), ('p', (0, []))]), cx), avail, vs, None)
gb.tick(200)
check('exact succ_inj x 3 h is accepted', gb.has('LEVEL CLEAR'), gb)

gb, P, avail, Rf = setup(35, 2)
P.do(('exact', (1, [('n', [ord('x')]), ('n', [NUM0 + 4]), ('p', (0, []))]), cx), avail, vs, None)
check('exact succ_inj x 4 h is rejected', msg(gb) != '', gb)
P.do(('apply', (1, []), 0, cx), avail, vs, None)
check('apply succ_inj works', msg(gb) == '' and gb.has('⊢ S x=S 3'), gb)
# a number input offers the hypotheses: picking h gives succ_inj _ _ h
gb, P, avail, Rf = setup(35, 2)
P.choose_tactic(avail, 'exact'); P.cursor_to(1, cx['nrules']); gb.press('start', 60)
check('number input offers hypotheses', gb.has('a number...'), gb)
gb.press('down', 8); gb.press('a', 40)
check('picking h fills succ_inj _ _ h', gb.has('succ_inj _ _ h'), gb)
gb.press('a', 30); gb.tick(200)
check('succ_inj _ _ h via hypothesis pick solves the level', gb.has('LEVEL CLEAR'), gb)
gb.tick(400); gb.shot('/home/claude/nng2/shots/coin_tip.png')
print('ALL OK' if ok else 'SOME FAILED')

# repeat rw [add_zero] in Tutorial 6
gb, P, avail, Rf = setup(5, 0)
P.choose_tactic(avail, 'repeat')
drive2.move(gb, 0, avail.index('rw')); gb.press('a', 20)
gb.press('a', 60)
check('repeat rw [add_zero]', msg(gb) == '' and 'a+b+c=a+b+c' in ''.join(gb.text()[2:4]).replace(' ', ''), gb)
print('ALL OK' if ok else 'SOME FAILED')
