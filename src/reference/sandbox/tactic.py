"""Tactic framework: goals are metavariables; tactics assign them with proof terms."""
from . import level as L
from .expr import *
from .kernel import get_app_fn_args, KernelError
from .meta import ElabError


class TacticError(ElabError):
    pass


class TState:
    def __init__(self, el, goals):
        self.el = el
        self.m = el.m
        self.goals = goals
        self.tags = {}      # goal id -> case tag

    # ------------------------------------------------------------ goal helpers
    def main(self):
        self.goals = [g for g in self.goals if not self.m.is_assigned(g)]
        if not self.goals: raise TacticError('no goals to be proved')
        return self.goals[0]

    def gtype(self, g): return self.m.inst(self.m.mtype(g.a))

    def ctx(self, g): return self.m.mctx(g.a)

    def lname(self, f): return self.el.tc.lctx[f.a][0]

    def ltype(self, f): return self.m.inst(self.el.tc.lctx[f.a][1])

    def set_locals(self, g):
        self.el.locals = [(self.lname(f), f) for f in self.ctx(g)]

    def new_goal(self, ctx, type, tag=None):
        g = self.m.new_mvar(type, ctx, 'synthetic')
        if tag: self.tags[g.a] = tag
        return g

    def assign(self, g, v):
        self.m.assign(g, v)

    def replace_main(self, new):
        g = self.goals[0]
        self.goals = new + self.goals[1:]

    def find_hyp(self, g, name):
        for f in reversed(self.ctx(g)):
            if self.lname(f) == name: return f
        raise TacticError('unknown hypothesis %r' % name)

    def show_goal(self, g):
        el = self.el
        lines = []
        for f in self.ctx(g):
            n, t, v, _ = el.tc.lctx[f.a]
            lines.append('%s : %s' % (n, el.show(t)))
        lines.append('⊢ ' + el.show(self.gtype(g)))
        return '\n'.join(lines)

    def show_state(self):
        gs = [g for g in self.goals if not self.m.is_assigned(g)]
        if not gs: return 'no goals'
        out = []
        for i, g in enumerate(gs):
            tag = self.tags.get(g.a)
            hdr = ('case %s\n' % tag) if tag else ''
            out.append(hdr + self.show_goal(g))
        return '\n\n'.join(out)

    # ------------------------------------------------------------ elaboration in a goal
    def elab_in(self, g, stx, expected=None, allow_new_goals=False):
        el = self.el
        self.set_locals(g)
        n0 = set(self.m.mdecls)
        np, nt = len(el.pending_nums), len(el.pending_tacs)
        e = el.elab_check(stx, expected) if expected is not None else el.elab(stx, None)
        el.synthesize()
        e = self.m.inst(e)
        new = [i for i in self.m.unassigned_mvars(e) if i not in n0]
        newg = []
        for i in new:
            d = self.m.mdecls[i]
            if d['kind'] == 'synthetic' or allow_new_goals:
                newg.append(mvar(i))
            else:
                raise TacticError("don't know how to synthesize placeholder\n%s" % self._ph(i))
        return e, newg

    def _ph(self, i):
        d = self.m.mdecls[i]
        el = self.el
        return el.show_ctx(d['ctx']) + '⊢ ' + el.show(d['type'])

    # ------------------------------------------------------------ primitive operations
    def intro1(self, g, name=None):
        t = self.gtype(g)
        if t.k not in ('pi', 'let'):
            t = self.m.whnf(t)
            if t.k not in ('pi', 'let'): raise TacticError('intro: no binder to introduce in\n  %s' % self.el.show(self.gtype(g)))
        el = self.el
        if t.k == 'pi':
            n = name or (t.a if t.a not in ('a', '_') or True else 'h')
            if name is None: n = self.fresh_name(g, t.a if t.a != 'a' else 'a')
            f = el.tc.mk_local(n, head_beta(t.c), None, t.b)
            body = head_beta(inst1(t.d, f))
        else:
            n = name or t.a
            f = el.tc.mk_local(n, t.b, t.c)
            body = inst1(t.d, f)
        ng = self.new_goal(self.ctx(g) + [f], body, self.tags.get(g.a))
        self.assign(g, self.el.mk_binding([f], ng, 'lam'))
        return f, ng

    def name_goal(self, mv, n):
        """a premise's name is the name of its goal, for `case`"""
        if n not in ('a', '_') and '✝' not in n: self.tags[mv.a] = n

    def fresh_name(self, g, base):
        used = {self.lname(f) for f in self.ctx(g)}
        if base not in used: return base
        i = 1
        while '%s_%d' % (base, i) in used: i += 1
        return '%s_%d' % (base, i)

    def revert(self, g, fvars):
        """revert fvars and everything depending on them; returns (new goal, reverted list)"""
        ctx = self.ctx(g)
        ids = {f.a for f in fvars}
        rev = []
        for f in ctx:
            if f.a in ids:
                rev.append(f); continue
            if rev and any(self._depends(f, r) for r in rev):
                rev.append(f)
        # goal type too
        keep = [f for f in ctx if f not in rev]
        t = self.el.mk_binding(rev, self.gtype(g), 'pi')
        ng = self.new_goal(keep, t, self.tags.get(g.a))
        self.assign(g, apps(ng, *[f for f in rev if self.el.tc.lctx[f.a][2] is None]))
        return ng, rev

    def _depends(self, f, r):
        t = self.ltype(f)
        v = self.el.tc.lctx[f.a][2]
        hit = lambda e: find(self.m.inst(e), lambda x: x.k == 'fvar' and x.a == r.a)
        return hit(t) or (v is not None and hit(v))

    def clear(self, g, f):
        ctx = [x for x in self.ctx(g) if x.a != f.a]
        for x in ctx:
            if self._depends(x, f): raise TacticError('cannot clear %s' % self.lname(f))
        if find(self.gtype(g), lambda x: x.k == 'fvar' and x.a == f.a): raise TacticError('cannot clear %s' % self.lname(f))
        ng = self.new_goal(ctx, self.gtype(g), self.tags.get(g.a))
        self.assign(g, ng)
        return ng


# ======================================================================== running
def run_tactic_block(el, mv, tac):
    """run a `by` block on goal mv"""
    st = TState(el, [mv])
    saved = list(el.locals)
    try:
        run(st, tac)
    finally:
        el.locals = saved
    rest = [g for g in st.goals if not el.m.is_assigned(g)]
    if rest:
        raise TacticError('unsolved goals\n' + st.show_state())


def run(st, tac):
    k = tac[0]
    f = TACTICS.get(k)
    if f is None: raise TacticError('unknown tactic %s' % k)
    f(st, tac)


def t_seq(st, tac):
    for t in tac[1]: run(st, t)


def t_intro_then(st, tac):
    _, names, inner = tac
    g = st.main()
    for n in names:
        f, g = st.intro1(g, n)
    st.replace_main([g])
    run(st, inner)


def t_intro(st, tac):
    names = tac[1]
    g = st.main()
    if not names:
        if tac[0] == 'intros':
            while True:
                if st.gtype(g).k not in ('pi', 'let'): break       # (not unfolded, as in Lean: ≠ and ¬ stay)
                f, g = st.intro1(g)
        else:
            f, g = st.intro1(g)
    for n in names:
        if isinstance(n, tuple):
            # intro ⟨a, b, ...⟩: introduce, then destructure (nested to the right)
            f, g = st.intro1(g, 'h✝')
            st.replace_main([g])
            from .cases import elim
            ps = list(n[1])
            while ps:
                res = elim(st, g, f, False, {})
                if len(res) != 1: raise TacticError('intro ⟨...⟩: type must have one constructor')
                tag, g, fields, _ = res[0]
                for fv, pn in zip(fields, ps):
                    nn, t, v, bi = st.el.tc.lctx[fv.a]
                    st.el.tc.lctx[fv.a] = (pn, t, v, bi)
                if len(ps) > len(fields) and fields:
                    ps = ps[len(fields) - 1:]
                    f = fields[-1]
                else:
                    ps = []
            st.goals[0] = g
            continue
        f, g = st.intro1(g, None if n == '_' else n)
    st.replace_main([g])


def sort_level(st, t):
    s = st.m.whnf(st.m.infer(t))
    return st.m.inst_level(s.a) if s.k == 'sort' else st.m.new_lmvar()


def close_with(st, g, e):
    # unify the types too: this solves universe metavariables of hand-built proof terms
    try:
        st.m.unify(st.m.infer(e), st.gtype(g))
    except ElabError:
        pass
    st.assign(g, e)


def t_exact(st, tac):
    g = st.main()
    e, new = st.elab_in(g, tac[1][0], st.gtype(g))
    if new:
        raise TacticError("don't know how to synthesize placeholder\n" + st._ph(new[0].a))
    close_with(st, g, e)
    st.replace_main([])


def t_refine(st, tac):
    g = st.main()
    e, new = st.elab_in(g, tac[1][0], st.gtype(g))
    close_with(st, g, e)
    for mv in new:                                  # ?a is the goal's name
        if st.m.mdecls[mv.a]['name']: st.tags[mv.a] = st.m.mdecls[mv.a]['name']
    st.replace_main(new)


def t_apply(st, tac):
    if len(tac) > 2 and tac[2]:
        from .auto import apply_at
        for hn in tac[2]: apply_at(st, tac[1][0], hn)
        return
    g = st.main()
    el = st.el
    st.set_locals(g)
    n0 = set(st.m.mdecls)
    e, _ = st.elab_in(g, tac[1][0], None, allow_new_goals=True)
    et = st.m.infer(e)
    target = st.gtype(g)
    # try with increasing numbers of new arguments
    tele = []
    t = et
    for _ in range(64):
        t = st.m.inst(t)
        if t.k != 'pi':
            w = st.m.whnf(t)
            if w.k != 'pi': break
            t = w
        tele.append(t)
        t = t.d
    ntarget = 0
    tt = target
    while True:
        w = st.m.whnf(tt) if tt.k != 'pi' else tt
        if w.k != 'pi': break
        ntarget += 1; tt = w.d
    order = list(range(max(0, len(tele) - ntarget), len(tele) + 1))
    order += [i for i in range(0, max(0, len(tele) - ntarget))]
    for n in order:
        s0 = st.m.save()
        st.set_locals(g)
        args = []
        t = et
        ok = True
        for i in range(n):
            t = st.m.inst(t)
            if t.k != 'pi': t = st.m.whnf(t)
            if t.k != 'pi': ok = False; break
            mv = st.m.new_mvar(t.c, st.ctx(g), 'natural')
            args.append((mv, t.b, t.a, has_loose_bvar(t.d, 0)))
            t = inst1(t.d, mv)
        if ok and st.m.unify(t, target):
            val = apps(e, *[a[0] for a in args])
            close_with(st, g, val)
            # new goals: non-dependent explicit first, then the rest that remain unassigned
            newg = []
            later = []
            for mv, bi, ty, dep in args:
                if st.m.is_assigned(mv): continue
                st.m.mdecls[mv.a]['kind'] = 'synthetic'; st.name_goal(mv, ty)
                (later if dep else newg).append(mv)
            for i in st.m.unassigned_mvars(e):
                if i not in n0 and mvar(i) not in newg + later:
                    later.append(mvar(i))
            st.replace_main(newg + later)
            return
        st.m.restore(s0)
    raise TacticError('apply failed to unify\n  %s\nwith\n  %s' % (el.show(et), el.show(target)))


def t_exists(st, tac):
    for w in tac[1]:
        g = st.main()
        t = st.m.whnf(st.gtype(g))
        I, args = get_app_fn_args(t)
        if I.k != 'const': raise TacticError('exists: goal is not an inductive type')
        d = st.el.env.get(I.a)
        if len(d.ctors) != 1: raise TacticError('exists: goal must have exactly one constructor')
        c = st.el.env.get(d.ctors[0])
        ct = st.m.infer(apps(const(c.name, I.b), *args[:d.nparams]))
        ct = st.m.whnf(ct)
        wv, new = st.elab_in(g, w, ct.c)
        rest = inst1(ct.d, wv)
        rest = st.m.whnf(rest)
        if rest.k != 'pi': raise TacticError('exists: too many witnesses')
        ng = st.new_goal(st.ctx(g), head_beta(st.m.inst(rest.c)))
        close_with(st, g, apps(const(c.name, I.b), *args[:d.nparams], wv, ng))
        st.replace_main([ng])
    if tac[0] == 'use' and 'Game' in st.el.s.imported: return
    # Lean's `exists` finishes with `trivial`; Mathlib's `use` with `rfl`: try both, silently
    g = st.goals[0] if st.goals else None
    if g is not None and not st.m.is_assigned(g):
        s0 = st.m.save()
        try:
            t_trivial(st, ('trivial',))
        except ElabError:
            st.m.restore(s0)


def t_rfl(st, tac):
    g = st.main()
    t = st.m.whnf_core(st.gtype(g))
    t0 = st.gtype(g)
    for tt in (t0, t, st.m.whnf(t0)):
        f, args = get_app_fn_args(tt)
        if f.k == 'const' and f.a in ('Eq', 'Iff', 'HEq') and len(args) >= 2:
            a, b = args[-2], args[-1]
            if not st.m.unify(a, b):
                raise TacticError('The rfl tactic failed:\n  %s\nis not definitionally equal to\n  %s'
                                  % (st.el.show(a), st.el.show(b)))
            if f.a == 'Eq':
                pf = apps(const('Eq.refl', f.b), args[0], a)
            elif f.a == 'Iff':
                pf = app(const('Iff.refl'), a)
            else:
                pf = apps(const('HEq.refl', f.b), args[0], a)
            close_with(st, g, pf)
            st.replace_main([])
            return
    raise TacticError('The rfl tactic failed: goal is not an equality')


def t_symm(st, tac):
    loc = tac[1]
    g = st.main()
    if loc:
        for hn in loc:
            h = st.find_hyp(g, hn)
            ht = st.m.whnf(st.ltype(h))
            f, args = get_app_fn_args(ht)
            if f.k != 'const' or f.a not in ('Eq', 'Iff', 'Ne'): raise TacticError('symm: not an equality')
            new = apps(const(f.a + '.symm', f.b), *([args[0]] if f.a != 'Iff' else []), *args[-2:], h)
            g = replace_hyp(st, g, h, st.m.infer(new), new)
        st.replace_main([g])
        return
    t = st.gtype(g)
    for tt in (t, st.m.whnf(t)):
        f, args = get_app_fn_args(tt)
        if f.k == 'const' and f.a in ('Eq', 'Iff', 'Ne'):
            if f.a == 'Iff':
                ng = st.new_goal(st.ctx(g), apps(f, args[1], args[0]))
                close_with(st, g, apps(const('Iff.symm'), args[1], args[0], ng))
            else:
                ng = st.new_goal(st.ctx(g), apps(f, args[0], args[2], args[1]))
                close_with(st, g, apps(const(f.a + '.symm', f.b), args[0], args[2], args[1], ng))
            st.replace_main([ng])
            return
    raise TacticError('symm: goal is not a symmetric relation')


def replace_hyp(st, g, h, newtype, proof):
    """g with hypothesis h replaced by a new one of type newtype proved by proof"""
    el = st.el
    name = st.lname(h)
    ctx = st.ctx(g)
    i = ctx.index(h)
    after = ctx[i + 1:]
    deps = [f for f in after if st._depends(f, h)] or []
    if deps or find(st.gtype(g), lambda x: x.k == 'fvar' and x.a == h.a):
        # keep the old one; add the new one with the same name (old becomes shadowed)
        nf = el.tc.mk_local(name, newtype)
        ng = st.new_goal(ctx + [nf], st.gtype(g), st.tags.get(g.a))
        st.assign(g, app(el.mk_binding([nf], ng, 'lam'), proof))
        return ng
    nf = el.tc.mk_local(name, newtype)
    newctx = ctx[:i] + after + [nf]
    newctx = ctx[:i] + [nf] + after
    ng = st.new_goal(newctx, st.gtype(g), st.tags.get(g.a))
    st.assign(g, app(el.mk_binding([nf], ng, 'lam'), proof))
    return ng


def t_constructor(st, tac):
    g = st.main()
    t = st.m.whnf(st.gtype(g))
    I, args = get_app_fn_args(t)
    if I.k != 'const': raise TacticError('constructor: goal is not an inductive type')
    d = st.el.env.find(I.a)
    if d is None or d.kind != 'induct': raise TacticError('constructor: goal is not an inductive type')
    for c in d.ctors:
        s0 = st.m.save()
        try:
            apply_const(st, g, const(c, I.b))
            return
        except ElabError:
            st.m.restore(s0)
    raise TacticError('constructor: no constructor applies')


def apply_const(st, g, c):
    st.set_locals(g)
    t_apply_expr(st, g, c)


def t_apply_expr(st, g, e):
    """apply an elaborated term"""
    et = st.m.infer(e)
    target = st.gtype(g)
    args = []
    t = et
    while True:
        s0 = st.m.save()
        if st.m.unify(t, target):
            close_with(st, g, apps(e, *[a for a, _ in args]))
            newg = [a for a, dep in args if not st.m.is_assigned(a) and not dep]
            newg += [a for a, dep in args if not st.m.is_assigned(a) and dep]
            for a in newg: st.m.mdecls[a.a]['kind'] = 'synthetic'
            st.replace_main(newg)
            return
        st.m.restore(s0)
        t = st.m.inst(t)
        if t.k != 'pi': t = st.m.whnf(t)
        if t.k != 'pi': raise TacticError('apply failed')
        mv = st.m.new_mvar(t.c, st.ctx(g))
        args.append((mv, has_loose_bvar(t.d, 0))); st.name_goal(mv, t.a)
        t = inst1(t.d, mv)


def t_left_right(st, tac):
    g = st.main()
    t = st.m.whnf(st.gtype(g))
    I, args = get_app_fn_args(t)
    if I.k != 'const': raise TacticError('%s: goal is not an inductive type' % tac[0])
    d = st.el.env.get(I.a)
    if len(d.ctors) != 2: raise TacticError('%s: goal must be an inductive type with two constructors' % tac[0])
    c = d.ctors[0 if tac[0] == 'left' else 1]
    apply_const(st, g, const(c, I.b))


def t_exfalso(st, tac):
    g = st.main()
    ng = st.new_goal(st.ctx(g), const('False'))
    close_with(st, g, apps(const('False.elim', [sort_level(st, st.gtype(g))]), st.gtype(g), ng))
    st.replace_main([ng])


def t_assumption(st, tac):
    g = st.main()
    for h in reversed(st.ctx(g)):
        s0 = st.m.save()
        if st.m.unify(st.ltype(h), st.gtype(g)):
            close_with(st, g, h); st.replace_main([]); return
        st.m.restore(s0)
    raise TacticError('assumption: no matching hypothesis')


def t_contradiction(st, tac):
    g = st.main()
    hs = st.ctx(g)
    goal = st.gtype(g)
    for h in hs:
        t = st.m.whnf(st.ltype(h))
        if t == const('False'):
            close_with(st, g, apps(const('False.elim', [sort_level(st, goal)]), goal, h)); st.replace_main([]); return
        # h : a ≠ a
        f, args = get_app_fn_args(st.ltype(h))
        if f.k == 'const' and f.a == 'Ne' and st.m.unify(args[1], args[2]):
            pf = app(h, apps(const('Eq.refl', f.b), args[0], args[1]))
            close_with(st, g, apps(const('False.elim', [sort_level(st, goal)]), goal, pf)); st.replace_main([]); return
        # constructor mismatch c1 .. = c2 ..
        if f.k == 'const' and f.a == 'Eq':
            pf = no_confusion_false(st, args, h)
            if pf is not None:
                close_with(st, g, apps(const('False.elim', [sort_level(st, goal)]), goal, pf)); st.replace_main([]); return
    for h in hs:
        for h2 in hs:
            t = st.m.whnf(st.ltype(h))
            if t.k == 'pi' and t.d == const('False') and st.m.unify(t.c, st.ltype(h2)):
                close_with(st, g, apps(const('False.elim', [sort_level(st, goal)]), goal, app(h, h2)))
                st.replace_main([]); return
    raise TacticError('contradiction: no contradiction found')


def no_confusion_false(st, args, h):
    """h : c1 xs = c2 ys with different constructors: proof of False via I.noConfusion"""
    from .cases import ctor_nf
    a, b = ctor_nf(st.m, args[1]), ctor_nf(st.m, args[2])
    fa, fb = get_app_fn(a), get_app_fn(b)
    env = st.el.env
    if a.k == 'lit': fa = const('Nat.zero' if a.a == 0 else 'Nat.succ')
    if b.k == 'lit': fb = const('Nat.zero' if b.a == 0 else 'Nat.succ')
    if a.k == 'lit' and b.k == 'lit' and a.a and b.a and a.a != b.a and min(a.a, b.a) <= 20:        # 1 = 2: one after the other
        el = st.el; x, y = lit(a.a - 1), lit(b.a - 1)
        f = el.tc.mk_local('e', apps(const('Eq', [L.succ(L.ZERO)]), const('Nat'), x, y))
        q = no_confusion_false(st, [const('Nat'), x, y], f)
        return q and apps(const('Nat.noConfusion', [L.ZERO]), const('False'), args[1], args[2], h, el.mk_binding([f], q, 'lam'))
    if fa.k != 'const' or fb.k != 'const' or fa.a == fb.a: return None
    da, db = env.find(fa.a), env.find(fb.a)
    if not da or not db or da.kind != 'ctor' or db.kind != 'ctor' or da.induct != db.induct: return None
    nc = da.induct + '.noConfusion'
    if nc not in env: return None
    try:
        e = apps(const(nc, [L.ZERO] + list(get_app_fn(st.m.whnf(args[0])).b)),
                 *get_app_args(st.m.whnf(args[0])), const('False'), args[1], args[2], h)
        st.m.infer(e)
        return e
    except (ElabError, KernelError):
        return None


def t_trivial(st, tac):
    g = st.main()
    for attempt in (lambda: t_rfl(st, ('rfl',)), lambda: t_assumption(st, ('assumption',)),
                    lambda: t_exact(st, ('exact', [('ident', 'True.intro')]))):
        s0 = st.m.save()
        gs = list(st.goals)
        try:
            attempt(); return
        except ElabError:
            st.m.restore(s0); st.goals = gs
    # And: split and trivial both
    t = st.m.whnf(st.gtype(g))
    if get_app_fn(t) == const('And'):
        s0 = st.m.save(); gs = list(st.goals)
        try:
            t_constructor(st, ('constructor',)); t_trivial(st, tac); t_trivial(st, tac); return
        except ElabError:
            st.m.restore(s0); st.goals = gs
    raise TacticError('trivial failed')


def t_have(st, tac):
    _, name, tstx, vstx = tac
    g = st.main()
    el = st.el
    ty = None
    if tstx is not None:
        st.set_locals(g)
        ty = el.elab_type(tstx)
        el.synthesize()
        ty = st.m.inst(ty)
    if vstx is not None:
        v, new = st.elab_in(g, vstx, ty)
        if ty is None: ty = st.m.infer(v)
        f = el.tc.mk_local(name, ty)
        ng = st.new_goal(st.ctx(g) + [f], st.gtype(g), st.tags.get(g.a))
        close_with(st, g, app(el.mk_binding([f], ng, 'lam'), v))
        st.replace_main(new + [ng])
    else:
        if ty is None: raise TacticError('have: needs a type or a value')
        pg = st.new_goal(st.ctx(g), ty)
        f = el.tc.mk_local(name, ty)
        ng = st.new_goal(st.ctx(g) + [f], st.gtype(g), st.tags.get(g.a))
        close_with(st, g, app(el.mk_binding([f], ng, 'lam'), pg))
        st.replace_main([pg, ng])


def t_show(st, tac):
    # first goal that unifies (Lean's show can select)
    for i, g in enumerate(st.goals):
        if st.m.is_assigned(g): continue
        st.set_locals(g)
        s0 = st.m.save()
        ty = st.el.elab_type(tac[1])
        st.el.synthesize()
        if st.m.unify(ty, st.gtype(g)):
            ng = st.new_goal(st.ctx(g), st.m.inst(ty), st.tags.get(g.a))
            close_with(st, g, ng)
            st.goals = [ng] + st.goals[:i] + st.goals[i + 1:]
            return
        st.m.restore(s0)
    raise TacticError('show: type mismatch')


def t_change(st, tac):
    _, tstx, loc = tac
    g = st.main()
    st.set_locals(g)
    ty = st.el.elab_type(tstx)
    st.el.synthesize()
    if loc:
        h = st.find_hyp(g, loc[0])
        if not st.m.unify(ty, st.ltype(h)): raise TacticError('change: type mismatch')
        ng = replace_hyp(st, g, h, st.m.inst(ty), h)
        st.replace_main([ng]); return
    if not st.m.unify(ty, st.gtype(g)): raise TacticError('change: type mismatch')
    ng = st.new_goal(st.ctx(g), st.m.inst(ty), st.tags.get(g.a))
    close_with(st, g, ng)
    st.replace_main([ng])


def t_specialize(st, tac):
    g = st.main()
    stx = tac[1][0]
    head = stx[1] if stx[0] == 'app' else stx
    if head[0] != 'ident': raise TacticError('specialize: expected h args')
    h = st.find_hyp(g, head[1])
    e, new = st.elab_in(g, stx, None)
    ng = replace_hyp(st, g, h, st.m.infer(e), e)
    st.replace_main([ng] + new)


def t_revert(st, tac):
    g = st.main()
    hs = [st.find_hyp(g, n) for n in tac[1]]
    ng, _ = st.revert(g, hs)
    st.replace_main([ng])


def t_clear(st, tac):
    g = st.main()
    for n in tac[1]: g = st.clear(g, st.find_hyp(g, n))
    st.replace_main([g])


def t_sorry(st, tac):
    g = st.main()
    if 'sorryAx' not in st.el.env: raise TacticError('sorry needs sorryAx')
    close_with(st, g, apps(const('sorryAx', [sort_level(st, st.gtype(g))]), st.gtype(g)))
    st.replace_main([])


def t_focus(st, tac):
    g = st.main()
    rest = st.goals[1:]
    st.goals = [g]
    run(st, tac[1])
    left = [x for x in st.goals if not st.m.is_assigned(x)]
    if left: raise TacticError('unsolved goals\n' + st.show_state())
    st.goals = rest


def t_case(st, tac):
    _, tag, names, body = tac
    for i, g in enumerate(st.goals):
        if st.m.is_assigned(g): continue
        t = st.tags.get(g.a, '')
        if t == tag or t.endswith('.' + tag):
            st.goals = [g] + st.goals[:i] + st.goals[i + 1:]
            if names: rename_last(st, names)
            t_focus(st, ('focus', body))
            return
    raise TacticError('case: no goal with tag %s' % tag)


def rename_last(st, names):
    g = st.goals[0]
    ctx = list(st.ctx(g))
    # rename the most recent inaccessible hypotheses
    ctx = [f for f in ctx if '✝' in st.lname(f)]
    if len(ctx) < len(names): raise TacticError('case: too many names')
    for f, n in zip(ctx[-len(names):], names):
        nn, t, v, bi = st.el.tc.lctx[f.a]
        st.el.tc.lctx[f.a] = (n, t, v, bi)


def t_try(st, tac):
    s0 = st.m.save(); gs = list(st.goals)
    try:
        run(st, tac[1])
    except ElabError:
        st.m.restore(s0); st.goals = gs


def t_repeat(st, tac):
    for _ in range(200):
        s0 = st.m.save(); gs = list(st.goals)
        if not [g for g in st.goals if not st.m.is_assigned(g)]: return
        try:
            run(st, tac[1])
        except ElabError:
            st.m.restore(s0); st.goals = gs
            return


def t_first(st, tac):
    errs = []
    for alt in tac[1]:
        s0 = st.m.save(); gs = list(st.goals)
        try:
            run(st, alt); return
        except ElabError as ex:
            errs.append(str(ex)); st.m.restore(s0); st.goals = gs
    raise TacticError('first: all alternatives failed\n' + (errs[-1] if errs else ''))


def t_all_goals_then(st, tac):
    _, t1, t2 = tac
    g = st.main()
    rest = st.goals[1:]
    st.goals = [g]
    run(st, t1)
    produced = [x for x in st.goals if not st.m.is_assigned(x)]
    out = []
    for x in produced:
        st.goals = [x]
        run(st, t2)
        out += [y for y in st.goals if not st.m.is_assigned(y)]
    st.goals = out + rest


def t_injection(st, tac):
    g = st.main()
    _, stx, names = tac
    if stx[0] != 'ident': raise TacticError('injection: expected a hypothesis')
    h = st.find_hyp(g, stx[1])
    from .cases import injection, ctor_nf
    ht = st.m.whnf(st.ltype(h))
    f, args = get_app_fn_args(ht)
    if f.k != 'const' or f.a != 'Eq': raise TacticError('injection: equality expected')
    pf = no_confusion_false(st, args, h)
    if pf is not None: close_with(st, g, apps(const('False.elim', [sort_level(st, st.gtype(g))]), st.gtype(g), pf)); st.replace_main([]); return
    a, b = ctor_nf(st.m, args[1]), ctor_nf(st.m, args[2])
    fa, aa = get_app_fn_args(a); fb, ba = get_app_fn_args(b)
    if a.k == 'lit' and a.a > 0: fa, aa = const('Nat.succ'), [lit(a.a - 1)]
    if b.k == 'lit' and b.a > 0: fb, ba = const('Nat.succ'), [lit(b.a - 1)]
    if fa.k != 'const' or fa != fb: raise TacticError('injection: not the same constructor on both sides')
    r = injection(st, g, h, fa, aa, ba, solve=False, names=names)
    if r is False: raise TacticError('injection: no noConfusion')
    st.replace_main([r] if r is not None else [])
    if r is not None: t_try(st, ('try', ('assumption',)))


def t_unfold(st, tac):
    from .rewrite import unfold_tac
    unfold_tac(st, tac)


def t_rw(st, tac):
    from .rewrite import rw_tac
    rw_tac(st, tac)


def t_induction(st, tac):
    from .cases import induction_tac
    induction_tac(st, tac)


def t_cases(st, tac):
    from .cases import cases_tac
    cases_tac(st, tac)


def auto(n):
    def f(st, tac):
        from . import auto as A
        getattr(A, n)(st, tac)
    return f


TACTICS = {
    'tauto': auto('t_tauto'), 'decide': auto('t_decide'), 'simp': auto('t_simp'), 'simp_add': auto('t_simp_add'), 'by_cases': auto('t_by_cases'),
    'contrapose': auto('t_contrapose'), 'strong_induction': auto('t_strong'),
    'seq': t_seq, 'intro_then': t_intro_then, 'intro': t_intro, 'intros': t_intro, 'exact': t_exact,
    'refine': t_refine, 'apply': t_apply, 'exists': t_exists, 'use': t_exists, 'rfl': t_rfl, 'symm': t_symm,
    'constructor': t_constructor, 'left': t_left_right, 'right': t_left_right, 'exfalso': t_exfalso,
    'assumption': t_assumption, 'contradiction': t_contradiction, 'trivial': t_trivial, 'have': t_have,
    'show': t_show, 'change': t_change, 'specialize': t_specialize, 'revert': t_revert, 'clear': t_clear,
    'sorry': t_sorry, 'focus': t_focus, 'case': t_case, 'try': t_try, 'repeat': t_repeat, 'first': t_first,
    'all_goals_then': t_all_goals_then, 'injection': t_injection, 'unfold': t_unfold, 'rw': t_rw, 'induction': t_induction, 'cases': t_cases,
}
