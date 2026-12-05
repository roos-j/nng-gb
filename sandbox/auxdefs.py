"""Auxiliary definitions generated for each inductive type (as Lean's elaborator does):
I.casesOn, I.below and I.brecOn (used for structural recursion)."""
from . import level as L
from .expr import *
from .kernel import TypeChecker, KernelError, get_app_fn_args


def add_aux_defs(s, name):
    env = s.env
    ind = env.get(name)
    rec = env.get(name + '.rec')
    try:
        add_cases_on(env, ind, rec)
    except KernelError as ex:
        s.msg('warning', 'no casesOn for %s: %s' % (name, ex))
    if rec.nmotives == 1 and len(rec.lparams) == len(ind.lparams) + 1 and \
            'PProd' in env and 'PUnit' in env and not getattr(ind, 'nnested', 0):
        try:
            add_below(env, ind, rec)
            add_brec_on(env, ind, rec)
        except KernelError as ex:
            s.msg('warning', 'no brecOn for %s: %s' % (name, ex))
    try:
        add_no_confusion(env, ind)
    except KernelError as ex:
        s.msg('warning', 'no noConfusion for %s: %s' % (name, ex))


def _open_rec(tc, rec, levels):
    """instantiate the recursor type: returns (params, motives, minors, indices, major, result)"""
    t = instantiate_lparams(rec.type, rec.lparams, levels)
    def take(n):
        nonlocal t
        out = []
        for _ in range(n):
            t = tc.whnf(t)
            f = tc.mk_local(t.a, t.c, None, t.b); out.append(f); t = inst1(t.d, f)
        return out
    ps = take(rec.nparams); ms = take(rec.nmotives); mins = take(rec.nminors)
    idx = take(rec.nindices); maj = take(1)[0]
    return ps, ms, mins, idx, maj, t


def _fields_and_ihs(tc, minor_type):
    """split a minor premise type into (binders, conclusion); ih binders are the ones whose
    type mentions a motive application"""
    bs = []
    t = minor_type
    while True:
        t = tc.whnf(t)
        if t.k != 'pi': break
        f = tc.mk_local(t.a, t.c, None, t.b); bs.append(f); t = inst1(t.d, f)
    return bs, t


def add_cases_on(env, ind, rec):
    tc = TypeChecker(env, rec.lparams)
    levels = [L.param(p) for p in rec.lparams]
    ps, ms, mins, idx, maj, res = _open_rec(tc, rec, levels)
    me = ms[0] if True else None
    # which motive belongs to this type: the result motive
    target_motive = get_app_fn(res)
    mi = [m.a for m in ms].index(target_motive.a)
    # minors of the constructors of this type (in order of ind.ctors)
    my_minors, new_minors, minor_vals = [], [], []
    k = 0
    for j, mn in enumerate(mins):
        bs, concl = _fields_and_ihs(tc, tc.local_type(mn))
        cm = get_app_fn(concl)
        if cm.a != target_motive.a:
            # minor of another type of a mutual/nested block: constant PUnit result
            minor_vals.append(None)
            continue
        c = env.get(ind.ctors[len(my_minors)])
        fields = bs[:c.nfields]
        nm = tc.mk_local(tc.lctx[mn.a][0], tc.mk_pi(fields, concl))
        my_minors.append(mn); new_minors.append(nm)
        minor_vals.append(tc.mk_lam(bs, apps(nm, *fields)))
    if any(v is None for v in minor_vals) or len(ms) != 1:
        if 'PUnit' not in env: raise KernelError('casesOn for mutual types needs PUnit')
        u = levels[0]
        motive_args = []
        for j, m in enumerate(ms):
            if j == mi: motive_args.append(m); continue
            mt = tc.local_type(m)
            xs = []
            t = mt
            while True:
                t = tc.whnf(t)
                if t.k != 'pi': break
                f = tc.mk_local(t.a, t.c, None, t.b); xs.append(f); t = inst1(t.d, f)
            motive_args.append(tc.mk_lam(xs, const('PUnit', [u])))
        for j, mn in enumerate(mins):
            if minor_vals[j] is None:
                bs, concl = _fields_and_ihs(tc, instantiate_motives(tc, tc.local_type(mn), ms, motive_args))
                minor_vals[j] = tc.mk_lam(bs, const('PUnit.unit', [u]))
    else:
        motive_args = ms
    body = apps(const(rec.name, levels), *ps, *motive_args, *minor_vals, *idx, maj)
    val = tc.mk_lam(ps + [ms[mi]] + idx + [maj] + new_minors, body)
    typ = tc.mk_pi(ps + [ms[mi]] + idx + [maj] + new_minors, res)
    env.add_definition(ind.name + '.casesOn', rec.lparams, typ, val, 'defn')


def instantiate_motives(tc, t, ms, vals):
    """replace motive fvars by values in a type (beta reducing)"""
    def go(x):
        f, args = get_app_fn_args(x)
        if f.k == 'fvar':
            for m, v in zip(ms, vals):
                if m.a == f.a and v is not m:
                    r = v
                    for a in args:
                        r = inst1(r.d, go(a)) if r.k == 'lam' else app(r, go(a))
                    return r
        return None
    return replace(t, go)


def add_below(env, ind, rec):
    """I.below {params} (motive) (indices) (t) : Sort (max 1 u)"""
    u = rec.lparams[0]
    ilv = [L.param(p) for p in ind.lparams]
    U = L.param(u)
    big = L.lmax(L.succ(L.ZERO), U)
    tc = TypeChecker(env, rec.lparams)
    rec_levels = [L.succ(big)] + ilv
    ps, ms, mins, idx, maj, res = _open_rec(tc, rec, [U] + ilv)
    motive = ms[0]
    # recursor at level succ(max 1 u) with constant motive Sort (max 1 u)
    t = instantiate_lparams(rec.type, rec.lparams, rec_levels)
    for p in ps: t = tc.whnf(t); t = inst1(t.d, p)
    t = tc.whnf(t)
    mt = t.c
    xs = []
    q = mt
    while True:
        q = tc.whnf(q)
        if q.k != 'pi': break
        f = tc.mk_local(q.a, q.c, None, q.b); xs.append(f); q = inst1(q.d, f)
    const_motive = tc.mk_lam(xs, sort(big))
    t = inst1(t.d, const_motive)
    minor_vals = []
    for c in ind.ctors:
        t = tc.whnf(t)
        bs, concl = _fields_and_ihs(tc, t.c)
        cd = env.get(c)
        fields, ihs = bs[:cd.nfields], bs[cd.nfields:]
        # recursive fields are those with an ih (in order)
        rec_fields = [f for f in fields if _is_rec_field(tc, f, ind.name)]
        if len(rec_fields) != len(ihs): raise KernelError('reflexive inductive types are not supported for recursion')
        acc = const('PUnit', [big])
        for f, ih in reversed(list(zip(rec_fields, ihs))):
            fty = tc.whnf(tc.local_type(f))
            fidx = get_app_args(fty)[ind.nparams:]
            comp = apps(const('PProd', [U, big]), apps(motive, *fidx, f), ih)
            acc = apps(const('PProd', [big, big]), comp, acc)
        mv = tc.mk_lam(bs, acc)
        minor_vals.append(mv)
        t = inst1(t.d, mv)
    body = apps(const(rec.name, rec_levels), *ps, const_motive, *minor_vals, *idx, maj)
    ps_i = [_implicit(tc, p) for p in ps]
    val = tc.mk_lam(ps_i + [motive] + idx + [maj], instantiate_fvars(body, ps, ps_i))
    typ = tc.mk_pi(ps_i + [motive] + idx + [maj], sort(big))
    env.add_definition(ind.name + '.below', rec.lparams, typ, val, 'defn')


def _implicit(tc, f):
    n, t, v, bi = tc.lctx[f.a]
    tc.lctx[f.a] = (n, t, v, BI_IMPLICIT)
    return f


def instantiate_fvars(e, old, new):
    m = {o.a: n for o, n in zip(old, new)}
    return replace(e, lambda x: m.get(x.a) if x.k == 'fvar' else None)


def _is_rec_field(tc, f, iname):
    t = tc.whnf(tc.local_type(f))
    while t.k == 'pi':
        x = tc.mk_local(t.a, t.c); t = tc.whnf(inst1(t.d, x))
    h = get_app_fn(t)
    return h.k == 'const' and h.a == iname


def add_brec_on(env, ind, rec):
    """I.brecOn {params} {motive} (indices) (t) (F : ∀ idx t, I.below motive idx t → motive idx t) : motive idx t"""
    u = rec.lparams[0]
    ilv = [L.param(p) for p in ind.lparams]
    U = L.param(u)
    big = L.lmax(L.succ(L.ZERO), U)
    tc = TypeChecker(env, rec.lparams)
    ps, ms, mins, idx, maj, res = _open_rec(tc, rec, [U] + ilv)
    motive = ms[0]
    below = lambda *a: apps(const(ind.name + '.below', [U] + ilv), *ps, motive, *a)
    # F
    xs = [tc.mk_local(tc.lctx[i.a][0], tc.lctx[i.a][1]) for i in idx]
    xs = []
    t = tc.local_type(motive)
    while True:
        t = tc.whnf(t)
        if t.k != 'pi': break
        f = tc.mk_local(t.a, t.c, None, t.b); xs.append(f); t = inst1(t.d, f)
    Ft = tc.mk_pi(xs, pi('f', below(*xs), lift(apps(motive, *xs), 1)))
    F = tc.mk_local('F', Ft)
    lvl = big
    rec_levels = [lvl] + ilv
    # motive' idx t := PProd (motive idx t) (below idx t)
    ys = []
    t = tc.local_type(motive)
    while True:
        t = tc.whnf(t)
        if t.k != 'pi': break
        f = tc.mk_local(t.a, t.c, None, t.b); ys.append(f); t = inst1(t.d, f)
    motive2 = tc.mk_lam(ys, apps(const('PProd', [U, big]), apps(motive, *ys), below(*ys)))
    t = instantiate_lparams(rec.type, rec.lparams, rec_levels)
    for p in ps: t = tc.whnf(t); t = inst1(t.d, p)
    t = tc.whnf(t); t = inst1(t.d, motive2)
    minor_vals = []
    for c in ind.ctors:
        t = tc.whnf(t)
        bs, concl = _fields_and_ihs(tc, t.c)
        cd = env.get(c)
        fields, ihs = bs[:cd.nfields], bs[cd.nfields:]
        rec_fields = [f for f in fields if _is_rec_field(tc, f, ind.name)]
        b = const('PUnit.unit', [big])
        for f, ih in reversed(list(zip(rec_fields, ihs))):
            fty = tc.whnf(tc.local_type(f))
            fidx = get_app_args(fty)[ind.nparams:]
            comp_t = apps(const('PProd', [U, big]), apps(motive, *fidx, f), below(*fidx, f))
            rest_t = tc.infer(b)
            b = apps(const('PProd.mk', [big, big]), comp_t, rest_t, ih, b)
        cidx = get_app_args(concl)[1:-1] if False else None
        capp = apps(const(c, ilv), *ps, *fields)
        cty = tc.whnf(tc.infer(capp))
        cidx = get_app_args(cty)[ind.nparams:]
        pair = apps(const('PProd.mk', [U, big]), apps(motive, *cidx, capp), below(*cidx, capp),
                    apps(F, *cidx, capp, b), b)
        mv = tc.mk_lam(bs, pair)
        minor_vals.append(mv)
        t = inst1(t.d, mv)
    body = apps(const(rec.name, rec_levels), *ps, motive2, *minor_vals, *idx, maj)
    body = proj('PProd', 0, body)
    ps_i = [_implicit(tc, p) for p in ps]
    m_i = _implicit(tc, motive)
    allv = ps + [motive]
    newv = ps_i + [m_i]
    val = tc.mk_lam(newv + idx + [maj, F], instantiate_fvars(body, allv, newv))
    typ = tc.mk_pi(newv + idx + [maj, F], instantiate_fvars(apps(motive, *idx, maj), allv, newv))
    # F's type mentions motive/params: rebuild F over the new fvars
    env.add_definition(ind.name + '.brecOn', rec.lparams, instantiate_fvars(typ, allv, newv),
                       instantiate_fvars(val, allv, newv), 'defn')


def add_no_confusion(env, ind):
    """I.noConfusionType and I.noConfusion for types without indices whose constructor fields
    do not depend on each other (equations between fields are then plain Eq)."""
    if ind.nindices or 'Eq' not in env or (ind.name + '.casesOn') not in env: return
    cases = env.get(ind.name + '.casesOn')
    if len(cases.lparams) != len(ind.lparams) + 1: return     # needs large elimination
    vn = 'v'; i = 1
    while vn in ind.lparams: vn = 'v_%d' % i; i += 1
    tc = TypeChecker(env, [vn] + list(ind.lparams))
    ilv = [L.param(p) for p in ind.lparams]
    V = L.param(vn)
    # parameters
    t = ind.type
    ps = []
    for _ in range(ind.nparams):
        t = tc.whnf(t); f = tc.mk_local(t.a, t.c, None, BI_IMPLICIT); ps.append(f); t = inst1(t.d, f)
    Isort = tc.whnf(t).a                    # I params : Sort s
    It = apps(const(ind.name, ilv), *ps)
    P = tc.mk_local('P', sort(V))
    x = tc.mk_local('x', It); y = tc.mk_local('y', It)
    # constructor fields (must be non-dependent)
    def fields_of(c, tag):
        cd = env.get(c)
        ct = instantiate_lparams(cd.type, cd.lparams, ilv)
        for p in ps: ct = tc.whnf(ct); ct = inst1(ct.d, p)
        fs = []
        for _ in range(cd.nfields):
            ct = tc.whnf(ct)
            if has_loose_bvar(ct.d, 0) and _field_dep(ct.d): raise KernelError('dependent fields')
            f = tc.mk_local(ct.a + tag, ct.c); fs.append(f); ct = inst1(ct.d, f)
        return fs
    def eq(a, b):
        ty = tc.infer(a)
        s = tc.whnf(tc.infer(ty))
        return apps(const('Eq', [s.a]), ty, a, b)
    sv = L.succ(V)
    cases_c = lambda lvl: const(ind.name + '.casesOn', [lvl] + ilv)
    try:
        minors_x = []
        for c in ind.ctors:
            fx = fields_of(c, '_1')
            minors_y = []
            for c2 in ind.ctors:
                fy = fields_of(c2, '_2')
                if c2 == c:
                    eqs = [eq(a, b) for a, b in zip(fx, fy)]
                    body = P
                    hyp = P
                    for e in reversed(eqs): hyp = pi('h', e, lift(hyp, 1))
                    body = pi('k', hyp, lift(P, 1))
                else:
                    body = P
                minors_y.append(tc.mk_lam(fy, body))
            inner = apps(cases_c(sv), *ps, lam('_', It, sort(V)), y, *minors_y)
            minors_x.append(tc.mk_lam(fx, inner))
    except KernelError:
        return
    nct_val = tc.mk_lam(ps + [P, x, y], apps(cases_c(sv), *ps, lam('_', It, sort(V)), x, *minors_x))
    nct_ty = tc.mk_pi(ps + [P, x, y], sort(V))
    env.add_definition(ind.name + '.noConfusionType', [vn] + list(ind.lparams), nct_ty, nct_val, 'defn')
    nct = lambda a, b: apps(const(ind.name + '.noConfusionType', [V] + ilv), *ps, P, a, b)
    # noConfusion {ps} {P} {x y} (h : x = y) : noConfusionType P x y
    h = tc.mk_local('h', eq(x, y))
    xx = tc.mk_local('x', It)
    diag_minors = []
    for c in ind.ctors:
        fs = fields_of(c, '')
        k = tc.mk_local('k', _hyp_of(tc, fs, P, eq))
        refls = []
        for f in fs:
            ty = tc.infer(f); s = tc.whnf(tc.infer(ty))
            refls.append(apps(const('Eq.refl', [s.a]), ty, f))
        diag_minors.append(tc.mk_lam(fs, tc.mk_lam([k], apps(k, *refls))))
    diag = apps(cases_c(V), *ps, tc.mk_lam([xx], nct(xx, xx)), x, *diag_minors)
    yy = tc.mk_local('y', It)
    hh = tc.mk_local('h', eq(x, yy))
    motive = tc.mk_lam([yy, hh], nct(x, yy))
    val = apps(const('Eq.rec', [V, Isort]), It, x, motive, diag, y, h)
    Pi_ = tc.mk_local('P', sort(V), None, BI_IMPLICIT)
    xi = tc.mk_local('x', It, None, BI_IMPLICIT); yi = tc.mk_local('y', It, None, BI_IMPLICIT)
    from .kernel import TypeChecker as _TC
    def rn(e): return replace(e, lambda z: {P.a: Pi_, x.a: xi, y.a: yi}.get(z.a) if z.k == 'fvar' else None)
    hi = tc.mk_local('h', rn(eq(x, y)))
    full_val = tc.mk_lam(ps + [Pi_, xi, yi, hi], rn(replace(val, lambda z: hi if z.k == 'fvar' and z.a == h.a else None)))
    full_ty = tc.mk_pi(ps + [Pi_, xi, yi, hi], rn(nct(x, y)))
    env.add_definition(ind.name + '.noConfusion', [vn] + list(ind.lparams), full_ty, full_val, 'defn')


def _field_dep(body):
    return True


def _hyp_of(tc, fs, P, eq):
    eqs = [eq(f, f) for f in fs]
    hyp = P
    for e in reversed(eqs): hyp = pi('h', e, lift(hyp, 1))
    return hyp
