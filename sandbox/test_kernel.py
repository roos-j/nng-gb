import sys; sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))); from paths import ROOT
from sandbox.expr import *
from sandbox import level as L
from sandbox.kernel import Env, TypeChecker, KernelError

env = Env()
u, v = L.param('u'), L.param('v')
N = const('Nat')
# Nat
env.add_inductive([], 0, [('Nat', TYPE, [('Nat.zero', N), ('Nat.succ', pi('n', N, N))])])
# Bool
B = const('Bool')
env.add_inductive([], 0, [('Bool', TYPE, [('Bool.false', B), ('Bool.true', B)])])
# Eq.{u} {α : Sort u} (a : α) : α → Prop ; refl : Eq a a
env.add_inductive(['u'], 2, [('Eq', pi('α', sort(u), pi('a', bvar(0), pi('b', bvar(1), PROP)), BI_IMPLICIT),
    [('Eq.refl', pi('α', sort(u), pi('a', bvar(0), apps(const('Eq', [u]), bvar(1), bvar(0), bvar(0))), BI_IMPLICIT))])])
print(env.get('Nat.rec').type)
print(env.get('Eq.rec').type, env.get('Eq.rec').k, env.get('Eq.rec').lparams)

# Nat.add by recursion on the second argument
add_v = lam('n', N, lam('m', N, apps(const('Nat.rec', [L.succ(L.ZERO)]), lam('_', N, N), bvar(1),
        lam('k', N, lam('ih', N, app(const('Nat.succ'), bvar(0)))), bvar(0))))
env.add_definition('Nat.add', [], pi('n', N, pi('m', N, N)), add_v)
tc = TypeChecker(env)
e = apps(const('Nat.add'), lit(2), lit(3))
print('whnf add 2 3 =', tc.whnf(e))
two = app(const('Nat.succ'), app(const('Nat.succ'), const('Nat.zero')))
# unary add via recursor (without nat-lit fast path because args are ctor terms but reduce_nat handles succ)
print('2+2 defeq 4:', tc.is_def_eq(apps(const('Nat.add'), two, two), lit(4)))
print('2+2 defeq 5:', tc.is_def_eq(apps(const('Nat.add'), two, two), lit(5)))
# theorem: 2 + 2 = 4 := rfl
eq = lambda a, b: apps(const('Eq', [L.succ(L.ZERO)]), N, a, b)
refl = lambda a: apps(const('Eq.refl', [L.succ(L.ZERO)]), N, a)
env.add_definition('two_add_two', [], eq(apps(const('Nat.add'), lit(2), lit(2)), lit(4)), refl(lit(4)), 'thm')
try:
    env.add_definition('bad', [], eq(lit(2), lit(5)), refl(lit(2)), 'thm'); print('BAD accepted')
except KernelError as ex: print('rejected bad:', str(ex)[:40])
# big nat
env.add_definition('Nat.mul', [], pi('n', N, pi('m', N, N)), lam('n', N, lam('m', N, apps(const('Nat.rec', [L.succ(L.ZERO)]), lam('_', N, N), lit(0),
        lam('k', N, lam('ih', N, apps(const('Nat.add'), bvar(0), bvar(3)))), bvar(0)))))
env.add_definition('Nat.pow', [], pi('n', N, pi('m', N, N)), lam('n', N, lam('m', N, apps(const('Nat.rec', [L.succ(L.ZERO)]), lam('_', N, N), lit(1),
        lam('k', N, lam('ih', N, apps(const('Nat.mul'), bvar(0), bvar(3)))), bvar(0)))))
env.add_definition('pow_big', [], eq(apps(const('Nat.pow'), lit(2), lit(64)), lit(2**64)), refl(lit(2**64)), 'thm')
print('2^64 ok')
# mutual Even/Odd
env.add_inductive([], 0, [
  ('Even', pi('n', N, PROP), [('Even.zero', app(const('Even'), lit(0))),
       ('Even.succ', pi('n', N, pi('h', app(const('Odd'), bvar(0)), app(const('Even'), app(const('Nat.succ'), bvar(1))))))]),
  ('Odd', pi('n', N, PROP), [('Odd.succ', pi('n', N, pi('h', app(const('Even'), bvar(0)), app(const('Odd'), app(const('Nat.succ'), bvar(1))))))])])
print('Even.rec:', env.get('Even.rec').type)
# non-positive rejected
try:
    env.add_inductive([], 0, [('Bad', TYPE, [('Bad.mk', pi('f', pi('x', const('Bad'), N), const('Bad')))])]); print('BAD positivity accepted')
except KernelError as ex: print('rejected:', ex)
# universe too big
try:
    env.add_inductive([], 0, [('Big', TYPE, [('Big.mk', pi('x', TYPE, const('Big')))])]); print('BAD universe accepted')
except KernelError as ex: print('rejected:', str(ex)[:60])
# And: structure-like, large elim; Or: Prop only elim
env.add_inductive([], 2, [('And', pi('a', PROP, pi('b', PROP, PROP)), [('And.intro', pi('a', PROP, pi('b', PROP, pi('l', bvar(1), pi('r', bvar(1), apps(const('And'), bvar(3), bvar(2)))))))])])
env.add_inductive([], 2, [('Or', pi('a', PROP, pi('b', PROP, PROP)), [('Or.inl', pi('a', PROP, pi('b', PROP, pi('h', bvar(1), apps(const('Or'), bvar(2), bvar(1)))))),
    ('Or.inr', pi('a', PROP, pi('b', PROP, pi('h', bvar(0), apps(const('Or'), bvar(2), bvar(1))))))])])
print('And.rec lparams', env.get('And.rec').lparams, 'Or.rec lparams', env.get('Or.rec').lparams)
# Exists: Prop, one ctor with data field not in indices -> Prop only
env.add_inductive(['u'], 2, [('Exists', pi('α', sort(u), pi('p', pi('x', bvar(0), PROP), PROP), BI_IMPLICIT),
    [('Exists.intro', pi('α', sort(u), pi('p', pi('x', bvar(0), PROP), pi('w', bvar(1), pi('h', app(bvar(1), bvar(0)), apps(const('Exists', [u]), bvar(3), bvar(2))))), BI_IMPLICIT))])])
print('Exists.rec lparams', env.get('Exists.rec').lparams)
# Quot
env.add_quot(); print('quot ok')
# Prod structure eta: (p.1, p.2) == p
env.add_inductive(['u', 'v'], 2, [('Prod', pi('α', sort(L.succ(u)), pi('β', sort(L.succ(v)), sort(L.lmax(L.succ(u), L.succ(v))))),
   [('Prod.mk', pi('α', sort(L.succ(u)), pi('β', sort(L.succ(v)), pi('fst', bvar(1), pi('snd', bvar(1), apps(const('Prod', [u, v]), bvar(3), bvar(2)))), BI_IMPLICIT), BI_IMPLICIT))])])
tc = TypeChecker(env)
p = tc.mk_local('p', apps(const('Prod', [L.ZERO, L.ZERO]), N, N))
mkp = apps(const('Prod.mk', [L.ZERO, L.ZERO]), N, N, proj('Prod', 0, p), proj('Prod', 1, p))
print('struct eta:', tc.is_def_eq(mkp, p))
f = tc.mk_local('f', pi('x', N, N))
print('fun eta:', tc.is_def_eq(lam('x', N, app(f, bvar(0))), f))
h1 = tc.mk_local('h1', eq(lit(1), lit(1))); h2 = tc.mk_local('h2', eq(lit(1), lit(1)))
print('proof irrel:', tc.is_def_eq(h1, h2))
print('ALL DONE')
# List and a nested Tree
env.add_inductive(['u'], 1, [('List', pi('α', sort(L.succ(u)), sort(L.succ(u))),
  [('List.nil', pi('α', sort(L.succ(u)), app(const('List', [u]), bvar(0)), BI_IMPLICIT)),
   ('List.cons', pi('α', sort(L.succ(u)), pi('h', bvar(0), pi('t', app(const('List', [u]), bvar(1)), app(const('List', [u]), bvar(2)))), BI_IMPLICIT))])])
T = const('Tree')
env.add_inductive([], 0, [('Tree', TYPE, [('Tree.node', pi('cs', app(const('List', [L.ZERO]), T), T))])])
print('Tree.rec:', env.get('Tree.rec').type)
print('Tree.rec_1:', env.get('Tree.rec_1').type)
# size : Tree → Nat via recursors: size (node cs) = 1 + sum sizes
one = L.succ(L.ZERO)
mot1 = lam('t', T, N); mot2 = lam('l', app(const('List', [L.ZERO]), T), N)
size = lam('t', T, apps(const('Tree.rec', [one]), mot1, mot2,
        lam('cs', app(const('List', [L.ZERO]), T), lam('ih', N, app(const('Nat.succ'), bvar(0)))),
        lit(0),
        lam('h', T, lam('t', app(const('List', [L.ZERO]), T), lam('ih1', N, lam('ih2', N, apps(const('Nat.add'), bvar(1), bvar(0)))))),
        bvar(0)))
env.add_definition('Tree.size', [], pi('t', T, N), size)
tc = TypeChecker(env)
leaf = app(const('Tree.node'), app(const('List.nil', [L.ZERO]), T))
t2 = app(const('Tree.node'), apps(const('List.cons', [L.ZERO]), T, leaf, apps(const('List.cons', [L.ZERO]), T, leaf, app(const('List.nil', [L.ZERO]), T))))
print('size t2 =', tc.whnf(app(const('Tree.size'), t2)))
# quotient reduction
tc = TypeChecker(env)
r = lam('a', N, lam('b', N, eq(a := lit(0), lit(0))))
q = apps(const('Quot.mk', [one]), N, r, lit(5))
lifted = apps(const('Quot.lift', [one, one]), N, r, N, lam('x', N, app(const('Nat.succ'), bvar(0))), const('dummy_h'), q)
print('Quot.lift reduces:', tc.whnf_core(lifted))
print('ALL DONE 2')
