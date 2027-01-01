"""rw / rewrite / nth_rewrite and unfold (Lean semantics: kabstract, motive, Eq.mpr)."""
from .expr import *
from .kernel import get_app_fn_args, KernelError
from .meta import ElabError
from .tactic import TacticError, replace_hyp, close_with


def kabstract(st, e, pat, occ=None):
    """abstract instances of pat in e (bvar 0 at depth 0). The first instance that unifies fixes
    the pattern's metavariables. occ: only the n-th instance (counted independently per match)."""
    m = st.m
    count = [0]
    found = [False]
    pf = get_app_fn(pat)
    pn = get_app_num_args(pat)

    def candidate(x):
        if x.lbr: return False
        if pf.k == 'mvar': return False
        f = get_app_fn(x)
        if f.k != pf.k: return False
        if f.k == 'const' and f.a != pf.a: return False
        if f.k == 'fvar' and f.a != pf.a: return False
        return get_app_num_args(x) == pn

    def go(x, depth):
        # as Lean's kabstract: the node itself first, then what is in it, from left to right
        k = x.k
        if candidate(x):
            if occ is None:
                if m.unify(x, pat):
                    found[0] = True
                    return bvar(depth)
            else:
                s0 = m.save()
                if m.unify(x, pat):
                    count[0] += 1
                    if count[0] == occ:
                        found[0] = True
                        return bvar(depth)
                m.restore(s0)
        if k == 'app':
            nf, na = go(x.a, depth), go(x.b, depth)
            y = app(nf, na) if (nf is not x.a or na is not x.b) else x
        elif k in ('lam', 'pi'):
            nc, nd = go(x.c, depth), go(x.d, depth + 1)
            y = mk(k, x.a, x.b, nc, nd) if (nc is not x.c or nd is not x.d) else x
        elif k == 'let':
            nb, nc, nd = go(x.b, depth), go(x.c, depth), go(x.d, depth + 1)
            y = let(x.a, nb, nc, nd) if (nb is not x.b or nc is not x.c or nd is not x.d) else x
        elif k == 'proj':
            nc = go(x.c, depth)
            y = proj(x.a, x.b, nc) if nc is not x.c else x
        else:
            y = x
        return y

    m.reducible_only += 1
    try:
        r = go(m.inst(e), 0)
    finally:
        m.reducible_only -= 1
    return r, found[0]


def rewrite_once(st, g, rev, rstx, loc, occ):
    m = st.m
    el = st.el
    st.set_locals(g)
    # equation lemma for a definition name: rw [f]
    if rstx[0] == 'ident':
        c = el.s.resolve_const(rstx[1]) if el.lookup_local(rstx[1]) is None else None
        if c is not None and el.env.get(c).kind == 'defn':
            from .eqns import eq_lemmas
            errs = []
            for eqn in eq_lemmas(el.s, c):
                s0 = m.save(); gs = list(st.goals)
                try:
                    return rewrite_once(st, g, rev, ('ident', eqn), loc, occ)
                except ElabError as ex:
                    errs.append(str(ex)); m.restore(s0); st.goals = gs
            raise TacticError('rw [%s]: no equation of %s applies' % (rstx[1], rstx[1]))
    n0 = set(m.mdecls)
    h, _ = st.elab_in(g, rstx, None, allow_new_goals=True)
    ht = m.infer(h)
    # instantiate leading ∀ with fresh metavariables
    newgoals = []
    t = ht
    args = []
    while True:
        t = m.inst(t)
        if t.k != 'pi':
            w = m.whnf(t)
            if w.k != 'pi' or get_app_fn(t) in (const('Eq'), const('Iff')): break
            f0 = get_app_fn(t)
            if f0.k == 'const' and f0.a in ('Eq', 'Iff'): break
            t = w
        mv = m.new_mvar(t.c, st.ctx(g))
        args.append((mv, has_loose_bvar(t.d, 0)))
        t = inst1(t.d, mv)
    heq = apps(h, *[a for a, _ in args])
    f, eargs = get_app_fn_args(t)
    if f.k == 'const' and f.a == 'Iff':
        # propext
        heq = apps(const('propext'), eargs[0], eargs[1], heq)
        a, b = eargs[0], eargs[1]
        alpha = PROP
        lvl = [__import__('sandbox.level', fromlist=['x']).succ(__import__('sandbox.level', fromlist=['x']).ZERO)]
    elif f.k == 'const' and f.a == 'Eq':
        alpha, a, b = eargs
        lvl = f.b
    else:
        raise TacticError('rw: equality or iff proof expected\n  %s' % el.show(t))
    if rev:
        heq = apps(const('Eq.symm', lvl), alpha, a, b, heq)
        a, b = b, a
    if get_app_fn(m.inst(a)).k == 'mvar':
        raise TacticError('motive is not type correct: pattern is a metavariable\n  %s' % el.show(a))
    target = st.ltype(loc) if loc is not None else st.gtype(g)
    abst, found = kabstract(st, target, a, occ)
    if not found:
        raise TacticError("did not find instance of the pattern in the target expression\n  %s" % el.show(m.inst(a)))
    a = m.inst(a); b = m.inst(b); heq = m.inst(heq); alpha = m.inst(alpha)
    # motive := fun x => target[x]
    from . import level as L
    motive = lam('x', alpha, abst)
    try:
        mt = m.infer(motive)
    except ElabError as ex:
        raise TacticError('motive is not type correct')
    new_t = m.inst(inst1(abst, b))
    # new goals for premises of the rewrite rule (non-dependent, unassigned)
    for mv, dep in args:
        if not m.is_assigned(mv):
            m.mdecls[mv.a]['kind'] = 'synthetic'
            newgoals.append(mv)
    for i in m.unassigned_mvars(h):
        if i not in n0 and mvar(i) not in newgoals: newgoals.append(mvar(i))
    u = m.new_lmvar()
    ct = m.whnf(m.infer(target))
    usort = ct.a if ct.k == 'sort' else u
    congr = apps(const('congrArg', [lvl[0], L.succ(usort)]), alpha, sort(usort), a, b, motive, heq)
    if loc is None:
        ng = st.new_goal(st.ctx(g), new_t, st.tags.get(g.a))
        close_with(st, g, apps(const('Eq.mpr', [usort]), target, new_t, congr, ng))
        g2 = ng
    else:
        pf = apps(const('Eq.mp', [usort]), target, new_t, congr, loc)
        g2 = replace_hyp(st, g, loc, new_t, pf)
    return g2, newgoals


def _same(st, a, b):
    if st.m.has_mvar(a) or st.m.has_mvar(b): return False
    st.m.reducible_only += 1
    try: return st.m.unify(a, b)
    finally: st.m.reducible_only -= 1


def rw_tac(st, tac):
    _, rules, loc, nth, plain = tac
    g = st.main()
    side = []
    for rev, rstx in rules:
        if loc:
            for hn in loc:
                h = st.find_hyp(g, hn) if hn != '⊢' else None
                g, new = rewrite_once(st, g, rev, rstx, h, nth)
                side += new
        else:
            g, new = rewrite_once(st, g, rev, rstx, None, nth)
            side += new
    st.replace_main([g] + side)
    if plain or 'Game' in st.el.s.imported: return
    # rw tries rfl (with reducible transparency: syntactic up to instances)
    t = st.m.inst(st.gtype(g))
    f, args = get_app_fn_args(t)
    if f.k == 'const' and f.a in ('Eq', 'Iff') and len(args) >= 2 and (st.m.inst(args[-2]) == st.m.inst(args[-1]) or _same(st, *args[-2:])):
        pf = apps(const('Eq.refl', f.b), args[0], args[1]) if f.a == 'Eq' else app(const('Iff.refl'), args[0])
        close_with(st, g, pf)
        st.goals = [x for x in st.goals if x is not g]


def unfold_tac(st, tac):
    _, names, loc = tac
    from .eqns import eq_lemmas
    g = st.main()
    el = st.el
    for n in names:
        c = el.s.resolve_const(n)
        if c is None: raise TacticError('unknown constant %s' % n)
        progress = False
        for _ in range(64):
            done = True
            for eqn in eq_lemmas(el.s, c):
                s0 = st.m.save(); gs = list(st.goals)
                try:
                    h = st.find_hyp(g, loc[0]) if loc else None
                    g, new = rewrite_once(st, g, False, ('ident', eqn), h, None)
                    st.replace_main([g] + new)
                    done = False; progress = True
                    break
                except ElabError:
                    st.m.restore(s0); st.goals = gs
            if done: break
        if not progress:
            # plain delta: replace constant by its value
            d = el.env.get(c)
            def dl(x):
                f, args = get_app_fn_args(x)
                if f.k == 'const' and f.a == c:
                    v = instantiate_lparams(d.value, d.lparams, f.b)
                    return st.m.beta(v, args)
                return None
            if loc:
                h = st.find_hyp(g, loc[0])
                nt = replace(st.ltype(h), dl)
                if nt == st.ltype(h): raise TacticError('unfold: %s does not occur' % n)
                g = replace_hyp(st, g, h, nt, h)
            else:
                nt = replace(st.gtype(g), dl)
                if nt == st.gtype(g): raise TacticError('unfold: %s does not occur' % n)
                ng = st.new_goal(st.ctx(g), nt, st.tags.get(g.a))
                close_with(st, g, ng); g = ng
            st.replace_main([g])
