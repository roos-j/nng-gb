"""Equation lemmas `f.eq_1`, `f.eq_2`, ... used by `rw [f]` and `unfold f`.

Definitions by pattern matching register one equation per alternative when they are
compiled (see match.py); other definitions get `f.eq_1 : ∀ xs, f xs = body` on demand."""
from . import level as L
from .expr import *
from .kernel import TypeChecker


def eq_lemmas(s, c):
    if c in s.eqns: return s.eqns[c]
    d = s.env.get(c)
    name = c + '.eq_1'
    if name not in s.env:
        tc = TypeChecker(s.env, d.lparams)
        xs = []
        v = d.value
        t = d.type
        while v.k == 'lam' and t.k == 'pi':
            f = tc.mk_local(v.a, v.c, None, v.b)
            xs.append(f)
            v = inst1(v.d, f); t = inst1(t.d, f)
        levels = [L.param(p) for p in d.lparams]
        lhs = apps(const(c, levels), *xs)
        s_ = tc.whnf(tc.infer(t))
        u = s_.a
        stmt = tc.mk_pi(xs, apps(const('Eq', [u]), t, lhs, v))
        pf = tc.mk_lam(xs, apps(const('Eq.refl', [u]), t, lhs))
        s.env.add_definition(name, d.lparams, stmt, pf, 'thm')
    s.eqns[c] = [name]
    return s.eqns[c]
