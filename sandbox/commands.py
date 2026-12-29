"""Commands: declarations, scopes, notation, queries."""
from . import level as L
from .expr import *
from .kernel import KernelError, TypeChecker, get_app_fn_args
from .meta import ElabError
from .elab import Elab, BI
from . import syntax as S


def run_command(s, cmd):
    k = cmd[0]
    if k in ('def', 'theorem', 'example'): return cmd_def(s, cmd)
    if k == 'axiom': return cmd_axiom(s, cmd)
    if k == 'inductive': return cmd_inductive(s, cmd)
    if k == 'structure': return cmd_structure(s, cmd)
    if k == 'universe':
        for u in cmd[1]:
            if u not in s.universes: s.universes.append(u)
        return
    if k == 'variable':
        for names, t, bi in cmd[1]:
            for n in names: s.variables.append((n, t, bi))
        return
    if k in ('namespace', 'section'):
        s.ns.append((k, cmd[1]))
        s.scopes.append((list(s.universes), list(s.variables), list(s.opened), s.notations.copy()))
        return
    if k == 'end':
        if not s.ns: raise ElabError('end without namespace/section')
        kind, n = s.ns[-1]
        if (cmd[1] or None) != (n or None):
            raise ElabError('invalid end, expected %s' % (('end ' + n) if n else 'end'))
        s.ns.pop()
        u, v, o, nt = s.scopes.pop()
        s.universes[:], s.variables[:], s.opened[:] = u, v, o
        # notation declared inside a section stays (Lean scopes it; keep it simple: keep)
        return
    if k == 'open':
        for n in cmd[1]:
            if not any(d.startswith(n + '.') for d in s.env.decls):
                raise ElabError('unknown namespace %r' % n)
            s.opened.append(n)
        return
    if k == 'import': return cmd_import(s, cmd[1])
    if k == 'notation':
        _, kind, prec, tok, fn = cmd
        if s.resolve_const(fn) is None: raise ElabError('unknown function %r' % fn)
        fn = s.resolve_const(fn)
        if kind == 'prefix':
            s.notations.prefix.setdefault(tok, [])
            if all(f != fn for _, f in s.notations.prefix[tok]): s.notations.prefix[tok].append((prec, fn))
        else:
            s.notations.infix.setdefault(tok, [])
            lst = s.notations.infix[tok]
            if lst and lst[0][1] != prec: raise ElabError('notation %r already has precedence %d' % (tok, lst[0][1]))
            if all(f != fn for _, _, f in lst): lst.append((kind, prec, fn))
        return
    if k in ('#check', '#reduce', '#eval', '#print', '#axioms'): return cmd_query(s, cmd)
    if k == 'init_quot':
        s.env.add_quot(); return
    raise ElabError('unknown command %s' % k)


def cmd_import(s, name):
    if name in s.imported: return
    if s.loader is None: raise ElabError('cannot import %s' % name)
    src = s.loader(name)
    if src is None: raise ElabError('unknown file %s' % name)
    s.imported.add(name)
    saved = (s.ns, s.opened, s.universes, s.variables)
    s.ns, s.opened, s.universes, s.variables = [], [], [], []
    nerr = sum(1 for m in s.messages if m[0] == 'error')
    s.run(src)
    s.ns, s.opened, s.universes, s.variables = saved
    if sum(1 for m in s.messages if m[0] == 'error') > nerr:
        raise ElabError('errors in imported file %s' % name)


# ------------------------------------------------------------ variables used by a declaration
def stx_idents(stx, acc):
    if isinstance(stx, tuple):
        if stx and stx[0] == 'ident': acc.add(stx[1].split('.')[0])
        for x in stx: stx_idents(x, acc)
    elif isinstance(stx, list):
        for x in stx: stx_idents(x, acc)
    return acc


def used_variables(s, stxs):
    names = set()
    for x in stxs: stx_idents(x, names)
    used = []
    changed = True
    while changed:
        changed = False
        for v in s.variables:
            if v[0] in names and v not in used:
                used.append(v); changed = True
                stx_idents(v[1], names)
    return [v for v in s.variables if v in used]


def binders_with_vars(s, binders, stxs):
    vs = used_variables(s, [binders] + list(stxs))
    bound = {n for names, _, _ in binders for n in names}
    return [([n], t, bi) for n, t, bi in vs if n not in bound] + list(binders)


# ------------------------------------------------------------ def / theorem / example
def cmd_def(s, cmd):
    kind, name, binders, tstx, vstx = cmd
    full = s.full(name) if name else '_example'
    if name and full in s.env: raise ElabError('%s has already been declared' % full)
    binders = binders_with_vars(s, binders, [tstx] if kind == 'theorem' else [tstx, vstx])        # (as in Lean: a proof does not bring in variables)
    el = Elab(s)
    fvs = el.elab_binders(binders)
    ty = el.elab_type(tstx) if tstx is not None else None
    if ty is not None: el.synthesize(); ty = el.m.inst(ty)         # the statement is settled before the proof: no numeral waits for it
    recursive = name is not None and _mentions(vstx, name, full)
    if recursive:
        if ty is None: raise ElabError('recursive definitions need a type')
        from .match import elab_recursive
        val = elab_recursive(el, full, name, fvs, ty, vstx)
    else:
        if kind == 'theorem' and ty is None: raise ElabError('theorem needs a type')
        val = el.elab_check(vstx, ty)
        if ty is None: ty = el.m.infer(val)
        el.synthesize()
    val = el.finalize(val); ty = el.finalize(ty)
    vt = el.mk_binding(fvs, val, 'lam'); tt = el.mk_binding(fvs, ty, 'pi')
    tt, vt = el.level_mvars_to_params([tt, vt])
    lps = [p for p in el.lparams if p in L.params_of_expr(tt) | L.params_of_expr(vt)] if hasattr(L, 'params_of_expr') else el.lparams
    lps = order_lparams(el.lparams, tt, vt)
    if kind == 'example':
        # check in the kernel without adding
        tc = TypeChecker(s.env, lps)
        tc.ensure_sort(tc.infer(tt))
        if not tc.is_def_eq(tc.infer(vt), tt): raise KernelError('example: type mismatch')
        if uses_sorry(vt): s.msg('warning', 'example: declaration uses sorry')
        return
    s.env.add_definition(full, lps, tt, vt, 'thm' if kind == 'theorem' else 'defn')
    if uses_sorry(vt): s.msg('warning', '%s: declaration uses sorry' % full)
    if kind == 'def' and vstx[0] == 'match_fun':
        gen_equations(s, full, binders, vstx[1])
    s.msg('ok', full)


def gen_equations(s, full, binders, alts):
    """f.eq_i : ∀ binders vars, f binders pats = rhs   (proved by rfl; skipped if not definitional)"""
    names = []
    bnames = [n for ns, _, _ in binders for n in ns]
    for i, (pats, rhs) in enumerate(alts):
        counter = [0]
        vars_ = []
        def conv(p):
            k = p[0]
            if k == 'hole':
                counter[0] += 1
                n = 'x✝%d' % counter[0]
                vars_.append(n)
                return ('ident', n)
            if k == 'ident':
                c = s.resolve_const(p[1])
                if c is not None and s.env.get(c).kind == 'ctor': return p
                if p[1] not in vars_: vars_.append(p[1])
                return p
            if k == 'app': return ('app', p[1], [conv(a) for a in p[2]])
            if k == 'paren': return ('paren', conv(p[1]))
            if k == 'binop': return ('binop', p[1], conv(p[2]), conv(p[3]))
            if k == 'anon': return ('anon', [conv(a) for a in p[1]])
            return p
        tpats = [conv(p) for p in pats]
        lhs = ('app', ('ident', full), [('ident', b) for b in bnames] + tpats)
        stmt = ('binop', '=', lhs, rhs)
        if vars_: stmt = ('pi', [(vars_, None, 'default')], stmt)
        en = '%s.eq_%d' % (full, i + 1)
        try:
            el = Elab(s)
            fvs = el.elab_binders(binders)
            ty = el.elab_type(stmt)
            el.synthesize()
            ty = el.finalize(ty)
            tt = el.mk_binding(fvs, ty, 'pi')
            tt, = el.level_mvars_to_params([tt])
            lps = order_lparams(el.lparams, tt)
            # proof: fun xs => Eq.refl lhs
            tc = TypeChecker(s.env, lps)
            t = tt
            xs = []
            while t.k == 'pi':
                f = tc.mk_local(t.a, t.c, None, t.b); xs.append(f); t = inst1(t.d, f)
            fn, eargs = get_app_fn_args(t)
            pf = tc.mk_lam(xs, apps(const('Eq.refl', fn.b), eargs[0], eargs[1]))
            s.env.add_definition(en, lps, tt, pf, 'thm')
            names.append(en)
        except (ElabError, KernelError) as ex:
            import os
            if os.environ.get('SBDEBUG'): print('eqn', en, 'failed:', ex)
            continue
    if names: s.eqns[full] = names


def uses_sorry(e): return has_const(e, {'sorryAx'})


def order_lparams(lps, *es):
    used = set()
    for e in es:
        find(e, lambda x: (x.k == 'sort' and used.update(L.params_of(x.a))) or
             (x.k == 'const' and [used.update(L.params_of(l)) for l in x.b] and False))
    return [p for p in lps if p in used]


def _mentions(stx, name, full):
    acc = set()
    def go(x):
        if isinstance(x, tuple):
            if x and x[0] == 'ident' and (x[1] == name or x[1] == full or x[1].startswith(name + '.')): acc.add(1)
            for y in x: go(y)
        elif isinstance(x, list):
            for y in x: go(y)
    go(stx)
    return bool(acc)


def cmd_axiom(s, cmd):
    _, name, binders, tstx = cmd
    full = s.full(name)
    binders = binders_with_vars(s, binders, [tstx])
    el = Elab(s)
    fvs = el.elab_binders(binders)
    ty = el.elab_type(tstx)
    el.synthesize()
    ty = el.finalize(ty)
    tt = el.mk_binding(fvs, ty, 'pi')
    tt, = el.level_mvars_to_params([tt])
    s.env.add_axiom(full, order_lparams(el.lparams, tt), tt)
    s.msg('ok', full)


# ------------------------------------------------------------ inductive
def cmd_inductive(s, cmd):
    _, name, binders, tstx, ctors = cmd
    full = s.full(name)
    binders = binders_with_vars(s, binders, [tstx] + [c for c in ctors])
    el = Elab(s)
    params = el.elab_binders(binders)
    auto_u = None
    if tstx is not None: ty = el.elab_type(tstx)
    else:
        auto_u = el.m.new_lmvar(); ty = sort(auto_u)
    el.synthesize()
    ind_ty = el.mk_binding(params, el.m.inst(ty), 'pi')
    # the inductive itself as a local while elaborating constructors
    I = el.tc.mk_local(name, el.m.inst(ind_ty))
    el.locals.insert(0, (name, I))
    el.locals.insert(0, (full, I))
    cts = []
    for cname, cbs, cty in ctors:
        n0 = len(el.locals)
        cf = el.elab_binders(cbs)
        if cty is not None: rt = el.elab_type(cty)
        else: rt = apps(I, *params)
        el.synthesize()
        t = el.mk_binding(cf, el.m.inst(rt), 'pi')
        el.pop_locals(len(el.locals) - n0)
        cts.append((full + '.' + cname, t))
    if auto_u is not None and el.m.inst_level(auto_u)[0] == 'lmvar':
        # no result type given: the smallest universe that fits all fields (at least Type)
        lv = L.succ(L.ZERO)
        for _, ct in cts:
            t = el.m.inst(ct)
            while True:
                t = el.m.whnf(t)
                if t.k != 'pi': break
                ds = el.m.whnf(el.m.infer(t.c))
                if ds.k == 'sort' and not L.params_of(el.m.inst_level(ds.a)) & {'?%d' % auto_u[1]}:
                    lv = L.lmax(lv, el.m.inst_level(ds.a))
                f = el.tc.mk_local(t.a, t.c)
                t = inst1(t.d, f)
        el.m.lassign[auto_u[1]] = L.simp(lv)
        ind_ty = el.m.inst(ind_ty)
        I_type = ind_ty
    # close over parameters (implicit in constructors), replace the local by the constant
    tt = el.finalize(ind_ty)
    all_e = [tt] + [el.finalize(el.mk_binding(params, t, 'pi')) for _, t in cts]
    all_e = el.level_mvars_to_params(all_e)
    lps = order_lparams(el.lparams, *all_e)
    levels = [L.param(p) for p in lps]
    Ic = const(full, levels)
    def fix(e): return replace(e, lambda x: Ic if x.k == 'fvar' and x.a == I.a else None)
    tt = fix(all_e[0])
    ctor_types = []
    for (cn, _), ct in zip(cts, all_e[1:]):
        ct = fix(ct)
        # parameters become implicit in constructor types (promoted indices keep their binder)
        ctor_types.append((cn, implicit_prefix(ct, len(params))))
    nparams = len(params) + promotable_indices(tt, len(params), ctor_types)
    s.env.add_inductive(lps, nparams, [(full, tt, ctor_types)])
    from .auxdefs import add_aux_defs
    add_aux_defs(s, full)
    s.msg('ok', full)


def promotable_indices(tt, np, ctors):
    """Lean promotes leading indices to parameters when every constructor takes a binder
    for it (right after the parameters) and returns exactly that binder at that position."""
    # count indices
    t = tt; k = 0
    while t.k == 'pi': k += 1; t = t.d
    nidx = k - np
    if nidx <= 0 or not ctors: return 0
    best = nidx
    for _, ct in ctors:
        # skip params
        t = ct
        for _ in range(np):
            if t.k != 'pi': return 0
            t = t.d
        # binders after params
        bs = []
        while t.k == 'pi': bs.append(t); t = t.d
        args = get_app_args(t)[np:]
        nb = len(bs)
        j = 0
        while j < best and j < nb and j < len(args):
            # binder j (de Bruijn index nb-1-j at the result) must be the j-th index argument
            if not (args[j].k == 'bvar' and args[j].a == nb - 1 - j): break
            j += 1
        best = min(best, j)
    # a promoted index may not be the last index of a type with no other indices? keep at least
    # one index only if Lean would; Lean promotes as many as possible
    return best


def implicit_prefix(t, n):
    if n == 0 or t.k != 'pi': return t
    return pi(t.a, t.c, implicit_prefix(t.d, n - 1), BI_IMPLICIT)


# ------------------------------------------------------------ structure
def cmd_structure(s, cmd):
    _, name, binders, tstx, cname, fields = cmd
    full = s.full(name)
    if not fields and False: pass
    # constructor binders: one per field
    cbs = [([fn], ft, 'default') for fn, ft in fields]
    cmd_inductive(s, ('inductive', name, binders, tstx, [(cname, cbs, None)]))
    s.messages.pop()   # the 'ok' of the inductive
    ind = s.env.get(full)
    ctor = s.env.get(ind.ctors[0])
    s.structs[full] = (ctor.name, [fn for fn, _ in fields])
    # projection functions  S.f {params} (self : S params) : T
    np = ind.nparams
    levels = [L.param(p) for p in ind.lparams]
    for idx, (fn, _) in enumerate(fields):
        tc = TypeChecker(s.env, ind.lparams)
        ps = []
        t = ind.type
        for i in range(np):
            t = tc.whnf(t)
            f = tc.mk_local(t.a, t.c, None, BI_IMPLICIT); ps.append(f); t = inst1(t.d, f)
        selfv = tc.mk_local('self', apps(const(full, levels), *ps))
        ct = instantiate_lparams(ctor.type, ctor.lparams, levels)
        for f in ps: ct = tc.whnf(ct); ct = inst1(ct.d, f)
        for j in range(idx):
            ct = tc.whnf(ct); ct = inst1(ct.d, proj(full, j, selfv))
        ct = tc.whnf(ct)
        fty = ct.c
        val = tc.mk_lam(ps + [selfv], proj(full, idx, selfv))
        typ = tc.mk_pi(ps + [selfv], fty)
        s.env.add_definition(full + '.' + fn, list(ind.lparams), typ, val, 'defn')
    s.msg('ok', full)


# ------------------------------------------------------------ queries
AXIOMS = ['propext', 'sorryAx', 'Classical.choice', 'Quot.sound']        # the Prelude's, in the order in which they are listed


def axioms_of(env, name):
    """what a constant rests on: its own axioms in the order of the environment"""
    out, todo, seen = set(), [name], set()
    while todo:
        n = todo.pop()
        if n in seen: continue
        seen.add(n); d = env.find(n)
        if d is None: continue
        if d.kind == 'axiom': out.add(n)
        for e in [d.type] + ([d.value] if d.value is not None else []) + ([rhs for _, rhs in d.rules.values()] if d.kind == 'rec' else []):
            find(e, lambda x: x.k == 'const' and x.a not in seen and todo.append(x.a) and False)
        if d.kind == 'induct': todo += d.ctors
    return [n for n in AXIOMS if n in out] + [n for n in env.decls if n in out and n not in AXIOMS]


def cmd_query(s, cmd):
    k, stx = cmd
    el = Elab(s)
    if k == '#axioms':
        c = s.resolve_const(stx[1])
        if c is None: raise ElabError('unknown constant %s' % stx[1])
        ax = axioms_of(s.env, c)
        s.msg('info', "'%s' " % c + ('depends on axioms: [%s]' % ', '.join(ax) if ax else 'does not depend on any axioms'))
        return
    if k == '#print':
        if stx[0] != 'ident': raise ElabError('#print expects a name')
        c = s.resolve_const(stx[1])
        if c is None: raise ElabError('unknown constant %s' % stx[1])
        d = s.env.get(c)
        from .pretty import pp_decl
        s.msg('info', pp_decl(el, d, full=True))
        return
    if k == '#check' and stx[0] == 'ident':
        c = s.resolve_const(stx[1])
        if c is not None and el.lookup_local(stx[1]) is None:
            from .pretty import pp_decl
            s.msg('info', pp_decl(el, s.env.get(c)))
            return
    e = el.elab(stx, None)
    el.synthesize()
    e = el.m.inst(e)
    if k == '#check':
        s.msg('info', '%s : %s' % (el.show(e), el.show(el.m.infer(e))))
        return
    e = el.finalize(e)
    tc = TypeChecker(s.env, el.lparams)
    tc.infer(e)
    r = normalize(tc, e)
    s.msg('info', el.show(r))


def normalize(tc, e, depth=0):
    if depth > 200: return e
    e = tc.whnf(e)
    k = e.k
    if k == 'app':
        f, args = get_app_fn_args(e)
        return apps(normalize(tc, f, depth + 1) if f.k != 'const' else f, *[normalize(tc, a, depth + 1) for a in args])
    if k in ('lam', 'pi'):
        x = tc.mk_local(e.a, e.c, None, e.b)
        b = normalize(tc, inst1(e.d, x), depth + 1)
        return tc._close([x], b, k) if True else None
    return e
