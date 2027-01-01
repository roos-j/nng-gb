"""Things real NNG accepts or rejects, checked against the GB engine (Python spec)."""
from src.reference.engine import replay as RP, lean as L
from src.reference.engine.eng import *

def level(key_w, num):
    return [i for i, l in enumerate(RP.LEVELS) if l['wkey'] == key_w and l['num'] == num][0]

def run(idx, lines):
    R = RP.Replay(idx)
    for ln in lines: R.step(ln)
    return R

def expect(idx, setup, line, ok):
    R = run(idx, setup)
    try:
        R.step(line); got = True
    except TacticError as e:
        got = False; err = str(e)
    status = 'ok ' if got == ok else 'BAD'
    print(f"{status} {RP.LEVELS[idx]['wkey'][:6]} {RP.LEVELS[idx]['num']:2}  {line:40} -> {'accepted' if got else 'rejected: ' + err}")
    return got == ok

imp4 = level('Implication', 4); pre4 = ['rw [four_eq_succ_three] at h', 'rw [←succ_eq_add_one] at h']
imp3 = level('Implication', 3)
alg5 = level('Algorithm', 5)
tut6 = level('Tutorial', 6); tut8 = level('Tutorial', 8)
tut3 = level('Tutorial', 3)
add1 = level('Addition', 1)
le1 = level('LessOrEqual', 1); le3 = level('LessOrEqual', 3); imp5 = level('Implication', 5)
cases = [
    (imp4, pre4, 'exact succ_inj', False),
    (imp4, pre4, 'exact succ_inj h', False),
    (imp4, pre4, 'exact succ_inj _ _ h', True),
    (imp4, pre4, 'exact succ_inj x 3 h', True),
    (imp4, pre4, 'exact succ_inj x 4 h', False),
    (imp4, pre4, 'apply succ_inj', True),
    (imp4, pre4, 'apply succ_inj at h', True),
    (imp3, [], 'exact h2', False),
    (imp3, [], 'exact h2 h1', True),
    (imp3, [], 'apply h2', True),
    (alg5, [], 'rw [← pred_succ]', False),
    (alg5, [], 'rw [← pred_succ a]', True),
    (tut3, [], 'rfl', False),
    (le1, ['use 0', 'symm'], 'exact add_zero', False),
    (le1, ['use 0', 'symm'], 'exact add_zero x', True),
    (le1, ['use 0', 'symm'], 'exact add_zero _', True),
    (imp5, ['apply succ_inj'], 'exact h', False),
    (imp5, ['apply succ_inj', 'rw [succ_eq_add_one]'], 'exact h', True),   # 4 and S 3 are definitionally equal
    (le3, ['use 1'], 'exact succ_eq_add_one x', True),
    (le3, ['use 1'], 'exact succ_eq_add_one', False),
]
good = sum(expect(*c) for c in cases)
# rewriting order: Tutorial 6 rw [add_zero c] rewrites c + 0, plain rw rewrites b + 0
R = run(tut6, ['rw [add_zero c]']); print('   tut6 rw [add_zero c] ->', show(R.goals[0].target))
R = run(tut6, ['rw [add_zero]']); print('   tut6 rw [add_zero]   ->', show(R.goals[0].target))
R = run(tut8, ['rw [two_eq_succ_one]']); print('   tut8 rw [two_eq_succ_one] ->', show(R.goals[0].target))
R = run(tut8, ['nth_rewrite 2 [two_eq_succ_one]']); print('   tut8 nth_rewrite 2       ->', show(R.goals[0].target))
print(good, '/', len(cases), 'as expected')
