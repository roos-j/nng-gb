"""Quotient types: Quot, Quot.mk, Quot.lift, Quot.ind (reduction is in kernel.reduce_quot)."""
from . import level as L
from .expr import *
from .kernel import Decl, KernelError


def add_quot(env):
    if env.quot_init: return
    if 'Eq' not in env: raise KernelError('quotients need Eq')
    u, v = L.param('u'), L.param('v')
    Su, Sv = sort(u), sort(v)
    # r : α → α → Prop  (α is bvar 0 at the point of use)
    def rel(a): return pi('a', a, pi('b', lift(a, 1), PROP))
    # Quot.{u} : {α : Sort u} → (α → α → Prop) → Sort u
    quot_t = pi('α', Su, pi('r', rel(bvar(0)), Su), BI_IMPLICIT)
    # Quot.mk.{u} : {α : Sort u} → (r : α → α → Prop) → α → @Quot α r
    mk_t = pi('α', Su, pi('r', rel(bvar(0)), pi('a', bvar(1), apps(const('Quot', [u]), bvar(2), bvar(1)))), BI_IMPLICIT)
    # Quot.lift.{u,v} : {α : Sort u} → {r : α → α → Prop} → {β : Sort v} → (f : α → β)
    #     → (∀ a b, r a b → f a = f b) → @Quot α r → β
    # context: α=b?, build with de Bruijn carefully
    a, r, b, f = 'α', 'r', 'β', 'f'
    # under α r β f: α=bvar3 r=bvar2 β=bvar1 f=bvar0
    h_t = pi('a', bvar(3), pi('b', bvar(4),
             pi('h', apps(bvar(4), bvar(1), bvar(0)),
                apps(const('Eq', [v]), bvar(4), app(bvar(3), bvar(2)), app(bvar(3), bvar(1))))))
    lift_t = pi(a, Su, pi(r, rel(bvar(0)), pi(b, Sv, pi(f, pi('x', bvar(2), bvar(1)),
             pi('h', h_t, pi('q', apps(const('Quot', [u]), bvar(4), bvar(3)), bvar(3)))),
             BI_IMPLICIT), BI_IMPLICIT), BI_IMPLICIT)
    # Quot.ind.{u} : {α : Sort u} → {r : α → α → Prop} → {β : @Quot α r → Prop}
    #     → (mk : ∀ a, β (Quot.mk r a)) → ∀ q, β q
    beta_t = pi('q', apps(const('Quot', [u]), bvar(1), bvar(0)), PROP)
    # under α r β: α=2 r=1 β=0
    mk_prem = pi('a', bvar(2), app(bvar(1), apps(const('Quot.mk', [u]), bvar(3), bvar(2), bvar(0))))
    ind_t = pi(a, Su, pi(r, rel(bvar(0)), pi(b, beta_t,
            pi('mk', mk_prem, pi('q', apps(const('Quot', [u]), bvar(3), bvar(2)), app(bvar(2), bvar(0)))),
            BI_IMPLICIT), BI_IMPLICIT), BI_IMPLICIT)
    from .kernel import TypeChecker
    for name, lps, t in (('Quot', ['u'], quot_t), ('Quot.mk', ['u'], mk_t),
                         ('Quot.lift', ['u', 'v'], lift_t), ('Quot.ind', ['u'], ind_t)):
        tc = TypeChecker(env, lps)
        tc.ensure_sort(tc.infer(t))
        env.add_raw(Decl('quot', name, lps, t))
    env.quot_init = True
