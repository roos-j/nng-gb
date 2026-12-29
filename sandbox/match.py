"""`match`, definitions by pattern matching, and structural recursion (via I.brecOn)."""
from . import level as L
from .expr import *
from .kernel import get_app_fn_args, KernelError
from .meta import ElabError
from .tactic import TState, TacticError, close_with
from .cases import elim


# ------------------------------------------------------------ patterns
def to_pat(el, stx, ty):
    """syntax -> ('var', n) | ('wild',) | ('ctor', name, [pats])  (ty: type of the scrutinee or None)"""
    k = stx[0]
    if k == 'hole': return ('wild',)
    if k == 'paren': return to_pat(el, stx[1], ty)
    if k == 'num':
        n = stx[1]
        p = ('ctor', 'Nat.zero', [])
        for _ in range(n): p = ('ctor', 'Nat.succ', [p])
        return p
    if k == 'binop' and stx[1] == '+' and stx[3][0] == 'num':
        p = to_pat(el, stx[2], ty)
        for _ in range(stx[3][1]): p = ('ctor', 'Nat.succ', [p])
        return p
    if k == 'ident':
        c = ctor_name(el, stx[1], ty)
        if c is not None: return ('ctor', c, [])
        if '.' in stx[1]: raise ElabError('invalid pattern %s' % stx[1])
        return ('var', stx[1])
    if k == 'app' and stx[1][0] == 'ident':
        c = ctor_name(el, stx[1][1], ty)
        if c is None: raise ElabError('invalid pattern: %s is not a constructor' % stx[1][1])
        return ('ctor', c, [('stx', a) for a in stx[2]])
    if k == 'anon':
        return ('anon', stx[1])
    raise ElabError('invalid pattern')


def ctor_name(el, n, ty):
    cands = []
    if ty is not None:
        h = get_app_fn(el.m.whnf(ty))
        if h.k == 'const':
            cands.append(h.a + '.' + n)
    c = el.s.resolve_const(n)
    if c is not None: cands.append(c)
    for c in cands:
        d = el.env.find(c)
        if d is not None and d.kind == 'ctor':
            if ty is not None:
                h = get_app_fn(el.m.whnf(ty))
                if h.k == 'const' and d.induct != h.a: continue
            return c
    return None


# ------------------------------------------------------------ compilation
class Row:
    def __init__(self, pats, rhs, binds, no=0):
        self.pats, self.rhs, self.binds, self.no = pats, rhs, binds, no


def compile_match(el, st, g, vars_, rows):
    """vars_: the scrutinee locals (fvars); row binds map pattern names to fvars or constructor apps"""
    m = el.m
    if not rows:
        raise ElabError('missing cases:\n' + st.show_goal(g))
    if not vars_:
        st.alts_used.add(rows[0].no)
        leaf(el, st, g, rows[0])
        return
    v = vars_[0]
    vty = st.ltype(v)
    pats = []
    for r in rows:
        p = r.pats[0]
        if p[0] == 'stx': p = to_pat(el, p[1], vty)
        if p[0] == 'anon': p = anon_pat(el, p[1], vty)
        pats.append(p)
    if all(p[0] in ('var', 'wild') for p in pats):
        nrows = [Row(r.pats[1:], r.rhs, r.binds + ([(p[1], v)] if p[0] == 'var' else []), r.no)
                 for r, p in zip(rows, pats)]
        compile_match(el, st, g, vars_[1:], nrows)
        return
    res = elim(st, g, v, False, {})
    I = get_app_fn(m.whnf(vty))
    ind = el.env.get(I.a)
    for short, gc, fields, remap in res:
        cname = _match_ctor(ind, short)
        rm = lambda f: remap.get(f.a, f) if not isinstance(f, tuple) else (f[0], f[1], [remap.get(x.a, x) for x in f[2]])
        rest = [rm(x) for x in vars_[1:]]
        nrows = []
        for r, p in zip(rows, pats):
            binds = [(n, rm(ref)) for n, ref in r.binds]
            if p[0] == 'ctor':
                if p[1] != cname: continue
                sub = list(p[2])
                cd = el.env.get(cname)
                if len(sub) > cd.nfields: raise ElabError('too many arguments in pattern for %s' % cname)
                sub = [('wild',)] * (cd.nfields - len(sub)) + sub   # leading implicit fields
                nrows.append(Row(sub + r.pats[1:], r.rhs, binds, r.no))
            else:
                b = binds + ([(p[1], ('ctor_app', cname, list(fields)))] if p[0] == 'var' else [])
                nrows.append(Row([('wild',)] * len(fields) + r.pats[1:], r.rhs, b, r.no))
        compile_match(el, st, gc, list(fields) + rest, nrows)


def compile_alts(el, st, g, vars_, alts, what):
    rows = [Row([('stx', p) for p in pats], rhs, [], i) for i, (pats, rhs) in enumerate(alts)]
    if any(len(r.pats) != len(vars_) for r in rows): raise ElabError(what + 'wrong number of patterns')
    st.alts_used = set()
    compile_match(el, st, g, vars_, rows)
    for i in range(len(rows)):
        if i not in st.alts_used: raise ElabError('redundant alternative: number %d is never reached' % (i + 1))


def _match_ctor(ind, short):
    for c in ind.ctors:
        if c.split('.')[-1] == short: return c
    return None


def anon_pat(el, args, ty):
    t = el.m.whnf(ty)
    I = get_app_fn(t)
    d = el.env.find(I.a) if I.k == 'const' else None
    if d is None or d.kind != 'induct' or len(d.ctors) != 1: raise ElabError('invalid ⟨...⟩ pattern')
    c = el.env.get(d.ctors[0])
    args = list(args)
    if len(args) > c.nfields and c.nfields: args = args[:c.nfields - 1] + [('anon', args[c.nfields - 1:])]
    return ('ctor', c.name, [('stx', a) for a in args])


def leaf(el, st, g, row):
    """elaborate the right-hand side; pattern variables become names in the goal context
    (fvars are renamed, constructor applications become let-bound locals)"""
    m = el.m
    for n, ref in row.binds:
        if isinstance(ref, tuple):
            _, cname, fs = ref
            c = el.mk_const(cname)
            ct = m.infer(c)
            args = []
            cd = el.env.get(cname)
            vt = None
            st.set_locals(g)
            for i in range(cd.nparams + cd.nfields):
                ct = m.whnf(ct)
                a = el.new_mvar(ct.c) if i < cd.nparams else fs[i - cd.nparams]
                args.append(a); ct = inst1(ct.d, a)
            val = apps(c, *args)
            vt = m.infer(val)
            loc = el.tc.mk_local(n, vt, val)
            ng = st.new_goal(st.ctx(g) + [loc], st.gtype(g), st.tags.get(g.a))
            close_with(st, g, el.mk_binding([loc], ng, 'lam'))
            g = ng
        else:
            nn, t, v, bi = el.tc.lctx[ref.a]
            el.tc.lctx[ref.a] = (n, t, v, bi)
    st.set_locals(g)
    e = el.elab_check(row.rhs, st.gtype(g))
    e = m.inst(e)
    e = replace_rec_calls(el, st, g, e)
    close_with(st, g, e)


def elab_match(el, stx, expected):
    _, discrs, alts = stx
    m = el.m
    if expected is None:
        expected = el.new_type_mvar()
    g = el.new_mvar(expected, 'synthetic')
    root = g
    st = TState(el, [g])
    saved = list(el.locals)
    names = []
    for d in discrs:
        if d[0] == 'ident' and el.lookup_local(d[1]) is not None:
            # generalize the variable (it stays usable in the branches, unrefined, as in Lean),
            # together with the locals whose types depend on it
            y = el.lookup_local(d[1])
            g, z = generalize_var(el, st, g, y)
            names.append(z); continue
        e = el.elab(d, None)
        t = m.infer(e)
        from .rewrite import kabstract
        f = el.tc.mk_local('x%d' % len(names), t)
        st.set_locals(g)
        abst, _ = kabstract(st, st.gtype(g), e)
        ng = st.new_goal(st.ctx(g) + [f], inst1(abst, f))
        close_with(st, g, app(el.mk_binding([f], ng, 'lam'), e))
        g = ng
        names.append(f)
    try:
        compile_alts(el, st, g, names, alts, 'match: ')
    finally:
        el.locals = saved
    return m.inst(root)


def generalize_var(el, st, g, y):
    m = el.m
    ctx = st.ctx(g)
    if y not in ctx: return g, y
    i = ctx.index(y)
    deps = []
    for f in ctx[i + 1:]:
        if st._depends(f, y) or any(st._depends(f, d) for d in deps): deps.append(f)
    sub = {}
    n, yt, _, bi = el.tc.lctx[y.a]
    z = el.tc.mk_local(n, yt, None, bi)
    sub[y.a] = z
    news = [z]
    for d in deps:
        dn, dt, dv, dbi = el.tc.lctx[d.a]
        dt2 = replace(m.inst(dt), lambda x: sub.get(x.a) if x.k == 'fvar' else None)
        d2 = el.tc.mk_local(dn, dt2, None, dbi)
        sub[d.a] = d2
        news.append(d2)
    t2 = replace(st.gtype(g), lambda x: sub.get(x.a) if x.k == 'fvar' else None)
    ng = st.new_goal(ctx + news, t2, st.tags.get(g.a))
    close_with(st, g, apps(el.mk_binding(news, ng, 'lam'), y, *deps))
    st._root = getattr(st, '_root', g)
    return ng, z


def _root(st, g, expected, el):
    # the outermost goal of this match (first created) holds the whole term
    return st._root if hasattr(st, '_root') else g


def elab_match_vars(el, fvs, alts, expected):
    g = el.new_mvar(expected, 'synthetic')
    st = TState(el, [g])
    saved = list(el.locals)
    try:
        compile_alts(el, st, g, list(fvs), alts, '')
    finally:
        el.locals = saved
    return el.m.inst(g)


def elab_match_fun(el, stx, expected):
    """fun | p1 => e1 | ... (one or more arguments)"""
    alts = stx[1]
    if expected is None: raise ElabError('fun | ...: expected type must be known')
    n = len(alts[0][0])
    fvs = []
    t = el.m.inst(expected)
    for i in range(n):
        t = el.m.whnf(t)
        if t.k != 'pi': raise ElabError('too many patterns')
        f = el.push_local('x%d' % (len(el.locals)), t.c, None, t.b)
        fvs.append(f)
        t = inst1(t.d, f)
    body = elab_match_vars(el, fvs, alts, t)
    r = el.mk_binding(fvs, body, 'lam')
    el.pop_locals(n)
    return r


# ------------------------------------------------------------ structural recursion
def replace_rec_calls(el, st, g, e):
    info = getattr(el, 'rec_info', None)
    if info is None: return e
    f = info['f']
    if not find(e, lambda x: x.k == 'fvar' and x.a == f.a): return e
    m = el.m
    try:
        below = st.find_hyp(g, '_below')
    except ElabError:
        raise ElabError('fail to show termination: recursive call outside of the recursion')

    def go(x):
        h, args = get_app_fn_args(x)
        if h.k == 'fvar' and h.a == f.a:
            n = info['arity']
            if len(args) < n:
                raise ElabError('fail to show termination: partial application of %s' % info['name'])
            args = [replace(a, go) for a in args]
            i = info['i']
            for j in range(i):
                if args[j] != info['fixed'][j] and m.inst(args[j]) != info['fixed'][j]:
                    raise ElabError('fail to show termination: argument %d of %s changes in a recursive call' % (j + 1, info['name']))
            y = m.inst(args[i])
            p = search_below(el, below, st.ltype(below), info['motive'], y, 0)
            if p is None:
                raise ElabError('fail to show termination for %s: the argument %s is not structurally smaller'
                                % (info['name'], el.show(y)))
            return apps(p, *args[i + 1:n], *args[n:])
        return None
    return replace(e, go)


def search_below(el, p, T, motive, y, depth):
    """find a component `motive y` inside the below structure p : T"""
    m = el.m
    if depth > 16: return None
    T = m.inst(T)
    f, args = get_app_fn_args(T)
    if f == motive and len(args) == 1:
        s0 = m.save()
        if m.unify(args[0], y): return p
        m.restore(s0)
        return None
    W = m.whnf(T)
    h, args = get_app_fn_args(W)
    if h.k == 'const' and h.a == 'PProd' and len(args) == 2:
        r = search_below(el, proj('PProd', 0, p), args[0], motive, y, depth + 1)
        if r is not None: return r
        return search_below(el, proj('PProd', 1, p), args[1], motive, y, depth + 1)
    return None


def elab_recursive(el, full, name, fvs, ty, vstx):
    """definition whose body refers to itself: compile with I.brecOn on some argument"""
    m = el.m
    # all arguments: binders plus (for `| ...` equations) the remaining arrows of the type
    extra = []
    t = m.inst(ty)
    match_fun = vstx[0] == 'match_fun'
    if match_fun:
        npat = len(vstx[1][0][0])
        for i in range(npat):
            t = m.whnf(t)
            if t.k != 'pi': raise ElabError('too many patterns')
            f = el.push_local(t.a if t.a not in ('a', 'a✝') else 'x✝%d' % i, t.c, None, t.b)
            extra.append(f)
            t = inst1(t.d, f)
    xs = list(fvs) + extra
    R = t
    errors = []
    for i, x in enumerate(xs):
        xt = m.whnf(el.tc.lctx[x.a][1])
        I, iargs = get_app_fn_args(xt)
        if I.k != 'const' or (I.a + '.brecOn') not in el.env: continue
        ind = el.env.get(I.a)
        if ind.nindices: continue
        s0 = m.save()
        np, nt = len(el.pending_nums), len(el.pending_tacs)
        try:
            v = try_rec_arg(el, full, name, xs, i, I, iargs[:ind.nparams], R, vstx, len(fvs))
            el.pop_locals(len(extra))
            return v
        except ElabError as ex:
            errors.append(str(ex))
            m.restore(s0)
            del el.pending_nums[np:]; del el.pending_tacs[nt:]
    el.pop_locals(len(extra))
    raise ElabError('fail to show termination for %s\n%s' % (name, errors[-1] if errors else
                    'no argument of an inductive type to recurse on'))


def try_rec_arg(el, full, name, xs, i, I, params, R, vstx, nbind):
    m = el.m
    tc = el.tc
    after = xs[i + 1:]
    x = xs[i]
    # motive := fun x => Π after, R
    mot_body = el.mk_binding(after, R, 'pi')
    motive = el.mk_binding([x], mot_body, 'lam')
    s = m.whnf(m.infer(mot_body))
    u = s.a if s.k == 'sort' else m.new_lmvar()
    brec = const(I.a + '.brecOn', [u] + list(I.b))
    below_c = const(I.a + '.below', [u] + list(I.b))
    # the function itself as a local (for recursive calls)
    ftype = el.mk_binding(xs, R, 'pi')
    f = tc.mk_local(name, ftype)
    el.rec_fn = (name, f)
    el.rec_info = dict(f=f, name=name, i=i, arity=len(xs), fixed=xs[:i], motive=motive)
    # goal for F : (x' : I) → below motive x' → motive x'
    before = xs[:i]
    xname = tc.lctx[x.a][0]
    x2 = tc.mk_local(xname, tc.lctx[x.a][1])
    bl = tc.mk_local('_below', apps(below_c, *params, motive, x2))
    after2 = []
    sub = {x.a: x2}
    for a in after:
        n, at, _, bi = tc.lctx[a.a]
        at = replace(m.inst(at), lambda y: sub.get(y.a) if y.k == 'fvar' else None)
        a2 = tc.mk_local(n, at, None, bi)
        sub[a.a] = a2
        after2.append(a2)
    R2 = replace(m.inst(R), lambda y: sub.get(y.a) if y.k == 'fvar' else None)
    ctx = [y for _, y in el.locals if y.a not in {z.a for z in xs}] + before + [x2, bl] + after2
    g = m.new_mvar(R2, ctx, 'synthetic')
    st = TState(el, [g])
    saved = list(el.locals)
    try:
        st.set_locals(g)
        if vstx[0] == 'match_fun':
            alts = vstx[1]
            mvars = [sub.get(y.a, y) for y in xs[nbind:]]
            compile_alts(el, st, g, mvars, alts, '')
        else:
            e = el.elab_check(vstx, R2)
            el.synthesize()
            e = replace_rec_calls(el, st, g, m.inst(e))
            close_with(st, g, e)
        el.synthesize()
    finally:
        el.locals = saved
        el.rec_fn = None
        el.rec_info = None
    body = m.inst(g)
    F = el.mk_binding([x2, bl], el.mk_binding(after2, body, 'lam'), 'lam')
    val = apps(brec, *params, motive, x, F)
    # value as a function of the arguments after x is given by the motive (eta)
    if find(val, lambda y: y.k == 'fvar' and y.a == f.a):
        raise ElabError('fail to show termination: recursive call could not be eliminated')
    # the result is relative to the binders xs[:nbind] (the caller abstracts them)
    if i >= nbind: v = el.mk_binding(xs[nbind:i + 1], val, 'lam')
    else: v = _reabstract(el, val, xs, i, nbind)
    record_equations(el, full, name, xs, nbind, vstx)
    return v


def _reabstract(el, val, xs, i, nbind):
    # val : Π after, R  where after = xs[i+1:]; binders xs[:nbind] are abstracted by the caller.
    # extra arguments xs[nbind:] are lambdas: fun extra => val (xs[i+1:nbind]) extra
    extra = xs[nbind:]
    mid = xs[i + 1:nbind]
    body = apps(val, *mid, *extra)
    # mid binders are abstracted by the caller, but val expects them as arguments after x:
    return el.mk_binding(extra, body, 'lam')


def record_equations(el, full, name, xs, nbind, vstx):
    """remember the alternatives; the equation lemmas are proved after the definition is added"""
    el.s.pending_eqns = (full, name, nbind, vstx)
