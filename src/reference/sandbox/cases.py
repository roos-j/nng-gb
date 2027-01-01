"""induction and cases (with index generalization, substitution and constructor equations)."""
from . import level as L
from .expr import *
from .kernel import get_app_fn_args, KernelError
from .meta import ElabError
from .tactic import TacticError, close_with, replace_hyp, sort_level


def _target_fvar(st, g, stx):
    """the major premise: a hypothesis name or a term (generalized into a new local)"""
    if stx[0] == 'ident':
        for f in reversed(st.ctx(g)):
            if st.lname(f) == stx[1]: return g, f
    e, _ = st.elab_in(g, stx, None)
    # generalize the term: g := (fun x => ?ng) e  where ?ng : T[x]
    t = st.m.infer(e)
    el = st.el
    f = el.tc.mk_local('x', t)
    from .rewrite import kabstract
    abst, _ = kabstract(st, st.gtype(g), e)
    ng = st.new_goal(st.ctx(g) + [f], inst1(abst, f), st.tags.get(g.a))
    close_with(st, g, app(el.mk_binding([f], ng, 'lam'), e))
    return ng, f


def elim(st, g, x, use_ih, alt_names, generalizing=()):
    """eliminate fvar x in goal g using I.rec. Returns list of (ctor, new goal)."""
    m, el = st.m, st.el
    env = el.env
    xt = m.whnf(st.ltype(x))
    I, iargs = get_app_fn_args(xt)
    if I.k != 'const' or env.find(I.a) is None or env.get(I.a).kind != 'induct':
        raise TacticError('%s: %s is not of an inductive type' % ('induction' if use_ih else 'cases', st.lname(x)))
    ind = env.get(I.a)
    rec = env.get(I.a + '.rec')
    if rec.nmotives != 1 and use_ih:
        raise TacticError('induction on mutual or nested types is not supported here; use cases or a recursive function')
    params = iargs[:ind.nparams]
    idx = iargs[ind.nparams:]
    # indices must be distinct local variables (else generalize with equations first)
    if idx and not (all(a.k == 'fvar' for a in idx) and len({a.a for a in idx}) == len(idx)
                    and not any(find(p, lambda y: y.k == 'fvar' and y.a in {a.a for a in idx}) for p in params)):
        return elim_general(st, g, x, use_ih, alt_names, generalizing)
    # revert dependencies of x (and of the indices), plus generalized variables
    gen = [st.find_hyp(g, n) for n in generalizing]
    targets = list(idx) + [x]
    ctx = st.ctx(g)
    tids = {t.a for t in targets}
    deps = []
    for f in ctx:
        if f.a in tids: continue
        if f in gen or any(st._depends(f, t) for t in targets) or any(st._depends(f, d) for d in deps):
            if ctx.index(f) > min(ctx.index(t) for t in targets if t in ctx) or f in gen:
                deps.append(f)
    keep = [f for f in ctx if f.a not in tids and f not in deps]
    goal_t = el.mk_binding(deps, st.gtype(g), 'pi')
    motive = el.mk_binding(targets, goal_t, 'lam')
    # universe of the motive
    s = m.whnf(m.infer(st.gtype(g)))
    lvl = s.a if s.k == 'sort' else m.new_lmvar()
    if len(rec.lparams) == len(ind.lparams) + 1:
        rlevels = [lvl] + list(I.b)
    else:
        if not m.is_prop(st.gtype(g)):
            raise TacticError('%s: %s can only eliminate into Prop' % ('induction' if use_ih else 'cases', I.a))
        rlevels = list(I.b)
    rec_c = const(rec.name, rlevels)
    rt = m.whnf(m.infer(apps(rec_c, *params)))
    rt = m.whnf(inst1(rt.d, motive))
    results = []
    minors = []
    for ci, cname in enumerate(ind.ctors):
        c = env.get(cname)
        mt = m.inst(rt.c)
        # binders of the minor premise: fields then ihs
        bs = []
        t = mt
        short = cname.split('.')[-1]
        given = alt_names.names if isinstance(alt_names, _Flat) else list(alt_names.get(short, []))
        fields = []
        ihs = []
        k = 0
        while t.k == 'pi':          # binders of the minor premise are syntactic (fields, then ihs)
            is_field = k < c.nfields
            # names given in `| ctor names =>` go to the explicit fields, then to the hypotheses
            take = given and (t.b == BI_DEFAULT if is_field else use_ih)
            gn = given.pop(0) if take else None
            if is_field:
                n = gn if gn not in (None, '_') else st.fresh_name(g, (t.a if t.a not in ('a',) else 'a') + ('' if take else '✝'))
            else:
                n = gn if gn not in (None, '_') else (_ih_name(st, fields, t) if use_ih else '_ih')
            f = el.tc.mk_local(n, head_beta(m.inst(t.c)), None, t.b)
            (fields if is_field else ihs).append(f)
            bs.append(f)
            t = inst1(t.d, f)
            k += 1
        if given and not isinstance(alt_names, _Flat): raise TacticError('too many names at alternative %s' % short)
        # t = motive applied: beta reduce to goal_t[x := c ...]
        concl = head_beta(m.inst(t))
        # reintroduce reverted hypotheses with their names
        vis = fields + (ihs if use_ih else [])
        ng = st.new_goal(keep + vis, concl, short)
        cur = ng
        remap = {}
        for d in deps:
            f2, cur = st.intro1(cur, st.lname(d))
            remap[d.a] = f2
        minors.append(el.mk_binding(bs, ng, 'lam'))
        results.append((short, cur, fields, remap))
        rt = m.whnf(inst1(rt.d, minors[-1]))
    pf = apps(rec_c, *params, motive, *minors, *idx, x, *deps)
    close_with(st, g, pf)
    return results


def _ih_name(st, fields, t):
    # name the ih after the recursive field it belongs to
    for f in reversed(fields):
        if find(t.c, lambda y: y.k == 'fvar' and y.a == f.a):
            return st.lname(f) + '_ih' if st.lname(f) not in ('a',) else 'ih'
    return 'ih'


def elim_general(st, g, x, use_ih, alt_names, generalizing):
    """indices that are not distinct variables: generalize them with equations, eliminate,
    then solve the equations (substitution, constructor clash, injection)."""
    m, el = st.m, st.el
    if use_ih: raise TacticError('induction: an index of the type is not a variable (use cases)')
    xt = m.whnf(st.ltype(x))
    I, iargs = get_app_fn_args(xt)
    ind = el.env.get(I.a)
    params, idx = iargs[:ind.nparams], iargs[ind.nparams:]
    # new locals j_i for the indices, x' : I params js, equations j_i = idx_i, x' ≍ x (only when no dependency)
    t = m.whnf(m.infer(apps(const(I.a, I.b), *params)))
    js = []
    for a in idx:
        jf = el.tc.mk_local('i', t.c)
        js.append(jf)
        t = m.whnf(inst1(t.d, jf))
    x2 = el.tc.mk_local(st.lname(x), apps(const(I.a, I.b), *params, *js))
    eqs = []
    for jf, a in zip(js, idx):
        ty = m.infer(a)
        lv = m.whnf(m.infer(ty))
        eqs.append(el.tc.mk_local('h', apps(const('Eq', [lv.a if lv.k == 'sort' else m.new_lmvar()]), ty, jf, a)))
    # goal: ∀ js x', js = idx → T   (T must not mention x itself for this simple scheme)
    if find(st.gtype(g), lambda y: y.k == 'fvar' and y.a == x.a):
        raise TacticError('cases: dependent elimination with non-variable indices is not supported')
    inner = el.mk_binding(eqs, st.gtype(g), 'pi')
    ng0 = st.new_goal(st.ctx(g) + js + [x2], inner, st.tags.get(g.a))
    # g := (fun js x' => ?ng0) idx x  refl...
    refls = []
    for a in idx:
        ty = m.infer(a)
        lv = m.whnf(m.infer(ty))
        refls.append(apps(const('Eq.refl', [lv.a if lv.k == 'sort' else m.new_lmvar()]), ty, a))
    close_with(st, g, apps(el.mk_binding(js + [x2], ng0, 'lam'), *idx, x, *refls))
    res = elim(st, ng0, x2, use_ih, alt_names, generalizing)
    out = []
    for tag, gg, flds, remap in res:
        # introduce and solve equations
        cur = gg
        dead = False
        for _ in eqs:
            h, cur = st.intro1(cur, '_eq')
            r = solve_eq(st, cur, h)
            if r is None: dead = True; break
            cur = r
        if not dead: out.append((tag, cur, flds, remap))
    return out


def ctor_nf(m, e):
    """e with a constructor (or a numeral) in front, if there is one: a + 2 is succ (a + 1). Anything else stays as it is written"""
    e = m.inst(e)
    f, args = get_app_fn_args(e)
    if f.k == 'const' and f.a in ('Nat.add', 'MyNat.add') and len(args) == 2:
        S = f.a[:-3]
        n = m.tc.reduce_nat(e)
        if n is not None: return n
        b = ctor_nf(m, args[1])
        if b.k == 'lit': return ctor_nf(m, args[0]) if b.a == 0 else app(const(S + 'succ'), app(app(f, args[0]), lit(b.a - 1)) if b.a > 1 else args[0])
        bf, ba = get_app_fn_args(b)
        if bf == const(S + 'zero'): return ctor_nf(m, args[0])
        if bf == const(S + 'succ'): return app(const(S + 'succ'), args[0] if ba[0] == const(S + 'zero') else app(app(f, args[0]), ba[0]))
        return e
    if f.k == 'const' and f.a == 'Nat.succ':
        n = m.tc.reduce_nat(e)
        return n if n is not None else e
    if f.k == 'const' and m.env.find(f.a) and m.env.get(f.a).kind == 'ctor': return e
    w = m.whnf(e)
    wf = get_app_fn(w)
    return w if w.k in ('lit', 'fvar', 'mvar', 'lam', 'sort', 'pi') or wf.k == 'const' and m.env.find(wf.a) and m.env.get(wf.a).kind in ('ctor', 'induct') else e


def solve_eq(st, g, h):
    """h : a = b. Returns the new goal, or None if the goal was closed (constructor clash)."""
    m = st.m
    ht = m.inst(st.ltype(h))
    f, args = get_app_fn_args(ht)
    a, b = ctor_nf(m, args[1]), ctor_nf(m, args[2])
    el = st.el
    if a != args[1] or b != args[2]:                # the equation with its sides as they are now (or substituting would begin again, over and over)
        g = replace_hyp(st, g, h, apps(f, args[0], a, b), h)
        h = st.find_hyp(g, st.lname(h)); args = [args[0], a, b]; ht = apps(f, *args)
    if b.k == 'fvar' and not find(a, lambda y: y.k == 'fvar' and y.a == b.a):
        return subst(st, g, h, b)
    if a.k == 'fvar' and not find(b, lambda y: y.k == 'fvar' and y.a == a.a):
        lv = f.b
        hs = apps(const('Eq.symm', lv), args[0], args[1], args[2], h)
        g2 = replace_hyp(st, g, h, apps(f, args[0], args[2], args[1]), hs)
        return subst(st, g2, st.find_hyp(g2, st.lname(h)), a)
    if m.unify(a, b):
        return st.clear(g, h)
    # constructor clash or injection via noConfusion
    from .tactic import no_confusion_false
    pf = no_confusion_false(st, args, h)
    if pf is not None:
        close_with(st, g, apps(const('False.elim', [sort_level(st, st.gtype(g))]), st.gtype(g), pf))
        return None
    fa, aa = get_app_fn_args(a); fb, ba = get_app_fn_args(b)
    if a.k == 'lit' and a.a > 0: fa, aa = const('Nat.succ'), [lit(a.a - 1)]
    if b.k == 'lit' and b.a > 0: fb, ba = const('Nat.succ'), [lit(b.a - 1)]
    if fa.k == 'const' and fa == fb and el.env.find(fa.a) and el.env.get(fa.a).kind == 'ctor':
        inj = injection(st, g, h, fa, aa, ba)
        if inj is not False: return inj             # (None: that closed the goal)
    raise TacticError('cases: could not solve the index equation\n  %s' % el.show(ht))


def subst(st, g, h, v):
    """h : a = v with v a variable: eliminate v (cases on h)"""
    res = elim(st, g, h, False, {})
    return res[0][1]


def injection(st, g, h, c, aa, ba, solve=True, names=()):
    """h : c xs = c ys  ->  equations xs_i = ys_i (via I.noConfusion)"""
    m, el = st.m, st.el
    cd = el.env.get(c.a)
    nc = cd.induct + '.noConfusion'
    if nc not in el.env: return False
    nf = cd.nfields
    xs, ys = aa[len(aa) - nf:], ba[len(ba) - nf:]
    cur = g
    goal = st.gtype(g)
    eqts = []
    for x, y in zip(xs, ys):
        ty = m.infer(x)
        lv = m.whnf(m.infer(ty))
        eqts.append(apps(const('Eq', [lv.a]), ty, x, y))
    # noConfusion h : (xs = ys → P) → P  with P := goal
    ng = st.new_goal(st.ctx(g), el.mk_binding([], _arrows(eqts, goal), 'pi'), st.tags.get(g.a))
    ht = m.whnf(st.ltype(h))
    I, iargs = get_app_fn_args(m.whnf(get_app_args(ht)[0]))
    if I.k != 'const': return False                       # (constructors still missing an argument)
    s = m.whnf(m.infer(goal))
    pf = apps(const(nc, [s.a] + list(I.b)), *iargs, goal, get_app_args(ht)[1], get_app_args(ht)[2], h, ng)
    close_with(st, g, pf)
    cur = ng
    names = list(names)
    for _ in eqts:
        hh, cur = st.intro1(cur, names.pop(0) if names else ('_eq' if solve else 'a_eq✝'))
        if not solve: continue
        r = solve_eq(st, cur, hh)
        if r is None: return None
        cur = r
    return cur


def _arrows(ts, concl):
    r = concl
    for t in reversed(ts): r = pi('h', t, lift(r, 1))
    return r


class _Flat:
    """names in a row, for one constructor after the other (elim takes from the list)"""
    def __init__(self, names): self.names = names
    def get(self, short, default): return self


def induction_tac(st, tac):
    _, tstx, gen, alts, flat = tac
    _run(st, tstx, gen, alts, True, flat)


def cases_tac(st, tac):
    _, tstx, gen, alts, flat = tac
    _run(st, tstx, gen, alts, False, flat)


def _run(st, tstx, gen, alts, use_ih, flat=None):
    g = st.main()
    g, x = _target_fvar(st, g, tstx)
    alt_names = {c: names for c, names, _ in alts}
    if not alts and st.m.inst(st.ltype(x)) == const('MyNat') and 'MyNat.induction_on' in st.el.env:
        from .auto import eliminate
        st.replace_main(eliminate(st, g, x, 'MyNat.induction_on' if use_ih else 'MyNat.cases_on', flat or [], gen)); return
    if any(st.find_hyp(g, n) == x for n in gen): raise TacticError('%s: the variable itself cannot be generalized' % st.lname(x))
    if len(alt_names) < len(alts): raise TacticError('an alternative appears twice')
    if flat: alt_names = _Flat(flat)
    res = elim(st, g, x, use_ih, alt_names, gen)
    if alts:
        known = {r[0] for r in res}
        for c, _, _ in alts:
            if c not in known:
                raise TacticError('invalid alternative name %r' % c)
        newg = []
        for tag, gg, _, _ in res:
            body = [b for c, _, b in alts if c == tag]
            if not body:
                newg.append(gg); continue
            from .tactic import t_focus
            rest = st.goals
            st.goals = [gg]
            t_focus(st, ('focus', body[0]))
            st.goals = rest
        st.replace_main(newg)
    else:
        st.replace_main([r[1] for r in res])
