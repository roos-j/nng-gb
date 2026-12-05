"""Nested inductive occurrences (e.g. `List Tree` inside Tree).

As in Lean 4: every nested occurrence `J Ds` (J an existing inductive whose
parameters Ds mention the types being declared) is replaced by an auxiliary type
in a mutual block, J's constructors are copied for it, the mutual block is
checked and its recursors generated, then everything is translated back so that
the auxiliary types become `J Ds` again. Recursors of the auxiliary types are
named `I.rec_1`, `I.rec_2`, ..."""
from . import level as L
from .expr import *
from .kernel import Decl, KernelError, TypeChecker


def elim_nested(env, lparams, nparams, types):
    names = [t[0] for t in types]
    nameset = set(names)
    tc = TypeChecker(env, lparams)
    levels = [L.param(p) for p in lparams]
    # parameters as free variables (from the first type)
    t = types[0][1]
    params = []
    for _ in range(nparams):
        t = tc.whnf(t)
        if t.k != 'pi': return None
        fv = tc.mk_local(t.a, t.c, None, t.b); params.append(fv); t = inst1(t.d, fv)

    aux = []          # list of dict(name, J, Jlevels, Ds_abs (closed over params), type, ctors)
    aux_key = {}

    def is_nested(x):
        f, args = get_app_fn_args(x)
        if f.k != 'const' or f.a in nameset: return None
        d = env.find(f.a)
        if d is None or d.kind != 'induct' or len(args) < d.nparams: return None
        Ds = args[:d.nparams]
        if not any(has_const(D, nameset | set(a['name'] for a in aux)) for D in Ds): return None
        if any(D.lbr for D in Ds):
            raise KernelError('invalid nested inductive datatype %s: nested occurrence parameters cannot contain local variables' % f.a)
        return f, d, Ds, args[d.nparams:]

    def replace_all(e):
        def go(x):
            r = is_nested(x)
            if r is None: return None
            f, d, Ds, rest = r
            Ds = [replace_all(D) for D in Ds]
            key = (f.a, tuple(f.b), tuple(abstract(D, params) for D in Ds))
            if key not in aux_key:
                k = len(aux) + 1
                an = '%s._nested_%d' % (names[0], k)
                aux_key[key] = an
                jt = instantiate_lparams(d.type, d.lparams, f.b)
                for D in Ds:
                    jt = tc.whnf(jt); jt = inst1(jt.d, D)
                entry = dict(name=an, J=f.a, Jlevels=list(f.b), Ds_abs=[abstract(D, params) for D in Ds],
                             type=tc.mk_pi(params, jt), ctors=[], Jd=d)
                aux.append(entry)
                ctors = []
                for c in d.ctors:
                    cd = env.get(c)
                    ct = instantiate_lparams(cd.type, cd.lparams, f.b)
                    for D in Ds:
                        ct = tc.whnf(ct); ct = inst1(ct.d, D)
                    ct = replace_all(ct)
                    ctors.append((an + '.' + c.split('.')[-1], tc.mk_pi(params, ct), c))
                entry['ctors'] = ctors
            an = aux_key[key]
            return apps(const(an, levels), *params, *[replace_all(x) for x in rest])
        return replace(e, go)

    new_types = []
    found = False
    for name, ty, ctors in types:
        nc = []
        for cname, ct in ctors:
            c = ct
            for k in range(nparams):
                c = tc.whnf(c)
                if c.k != 'pi': return None
                c = inst1(c.d, params[k])
            c2 = replace_all(c)
            if c2 is not c: found = True
            nc.append((cname, tc.mk_pi(params, c2)))
        new_types.append((name, ty, nc))
    if not aux: return None
    all_types = new_types + [(a['name'], a['type'], [(cn, ct) for cn, ct, _ in a['ctors']]) for a in aux]
    aux_by_name = {a['name']: a for a in aux}
    aux_ctor = {cn: (a, jc) for a in aux for cn, _, jc in a['ctors']}
    n_user = len(types)
    rec_rename = {a['name'] + '.rec': '%s.rec_%d' % (names[0], i + 1) for i, a in enumerate(aux)}

    def back(e):
        def go(x):
            f, args = get_app_fn_args(x)
            if f.k != 'const': return None
            if f.a in aux_by_name or f.a in aux_ctor:
                if len(args) < nparams: raise KernelError('unexpected partial auxiliary type')
                ps = [back(a) for a in args[:nparams]]
                rest = [back(a) for a in args[nparams:]]
                if f.a in aux_by_name:
                    a = aux_by_name[f.a]
                    Ds = [instantiate(D, ps) for D in a['Ds_abs']]
                    return apps(const(a['J'], a['Jlevels_inst'](f.b)), *Ds, *rest)
                a, jc = aux_ctor[f.a]
                Ds = [instantiate(D, ps) for D in a['Ds_abs']]
                return apps(const(jc, a['Jlevels_inst'](f.b)), *Ds, *rest)
            if f.a in rec_rename:
                return apps(const(rec_rename[f.a], f.b), *[back(a) for a in args])
            return None
        return replace(e, go)

    for a in aux:
        a['Jlevels_inst'] = (lambda a: lambda ls: [L.instantiate(l, lparams, ls) for l in a['Jlevels']])(a)

    def restore(env, ai, added_decls):
        # user types and constructors (original types), recursors translated back
        for i, (name, ty, ctors) in enumerate(types):
            d = added_decls[name]
            env.add_raw(Decl('induct', name, lparams, ty, nparams=nparams, nindices=d.nindices,
                             all=list(names), ctors=[c for c, _ in ctors], is_rec=True,
                             nnested=len(aux), is_reflexive=False))
            for cidx, (cname, ct) in enumerate(ctors):
                cd = added_decls[cname]
                env.add_raw(Decl('ctor', cname, lparams, ct, induct=name, cidx=cidx,
                                 nparams=nparams, nfields=cd.nfields))
        for i, (name, _, _) in enumerate(all_types):
            rd = added_decls[name + '.rec']
            rname = name + '.rec' if i < n_user else rec_rename[name + '.rec']
            rules = {}
            for cn, (nf, rhs) in rd.rules.items():
                key = aux_ctor[cn][1] if cn in aux_ctor else cn
                rules[key] = (nf, back(rhs))
            major = name if i < n_user else aux_by_name[name]['J']
            env.add_raw(Decl('rec', rname, rd.lparams, back(rd.type), all=list(names),
                             nparams=rd.nparams, nindices=rd.nindices, nmotives=rd.nmotives,
                             nminors=rd.nminors, rules=rules, k=rd.k, major_induct=major))

    return all_types, restore
