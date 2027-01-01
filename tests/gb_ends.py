"""The screen after a level says everything once; decide fails when it cannot settle the goal."""
import sys, os; from paths import ROOT
from tests.debug_at import *
ok = True
def check(name, c, gb):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c: print('\n'.join(gb.text()))
SHOPT = ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?', 'claude']
def play(i, k=None, last=None):
    os.environ['SHOP'] = '0x7F'; drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']
    gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); av = gb_avail(i) + SHOPT
    R, _ = RP.run_level(i)
    for a in R.actions[:k]: P.do(a[:-1], av, a[-1], None); gb.tick(40)
    if last: P.choose_tactic(av, last); gb.tick(60)
    return gb, P, av
def end(gb, name): gb.tick(600); gb.shot(f'/tmp/end_{name}.png'); return ' '.join(gb.text())
gb, P, av = play(8); t = end(gb, 'perfect')
check('perfect: ten coins per star, no tip', 'PERFECT!' in t and 'For full' not in t and ' 100 ' in t and ' 20 ' in t and 'zero_add' in t, gb)
gb, P, av = play(8, 0, 'claude'); t = end(gb, 'shop')
check('shop tactic: said once', t.count('Try without claude') == 1 and '0/' in t and 'PERFECT' not in t and ' 25 ' in t, gb)
gb, P, av = play(42, 0, 'decide'); t = end(gb, 'style')
check('decide before Algorithm World is automation, too', 'Try without decide' in t and 'PERFECT' not in t and ' 50 ' in t, gb)
check('no total, no difficulty', 'Total' not in t and 'Diff' not in t, gb)
gb, P, av = play(8, 0); s0 = gb.text(); P.choose_tactic(av, 'decide'); gb.tick(60)
check('decide on 0 + n = n: fails, no step', gb.has('decide failed') and not gb.has('1 decide'), gb); gb.shot('/tmp/end_decide.png')
gb, P, av = play(81, 0, 'decide'); t = end(gb, 'decide_ok'); check('decide where it is taught', 'PERFECT' in t and 'Try without' not in t, gb)
# the last level before Fermat's Last Theorem: no medal yet; with Fermat: the medal
F = next(i for i, l in enumerate(RP.LEVELS) if l['title'] == "Fermat's Last Theorem")
for i in (F - 1, F):
    os.environ['SHOP'] = '0x7F'; drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']
    gb = gb_with_progress(i); gb.p.memory[0, 0xA010 + 13 + F] = 0      # (not read yet)
    goto_level(gb, i); P = Player(gb); P.level_start(); P.choose_tactic(gb_avail(i) + SHOPT, 'claude'); gb.tick(500); gb.press('a', 300)
    check('Fermat proved: the Power medal' if i == F else 'Fermat still open: no medal, on to the last level', gb.has('Power medal') if i == F else 'FLT' in gb.hud()[0] or 'Fermat' in gb.hud()[0], gb)
print('ALL OK' if ok else 'SOME FAILED')
