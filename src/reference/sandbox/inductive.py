"""Inductive families: checking (params, indices, universes, strict positivity),
mutual blocks, nested occurrences (via auxiliary mutual types), elimination level
and recursor generation with computation rules."""
from . import level as L
from .expr import *
from .kernel import Decl, KernelError, TypeChecker


def add_inductive(env, lparams, nparams, types):
    """types: list of (name, type, [(ctor_name, ctor_type), ...])"""
    from .nested import elim_nested
    res = elim_nested(env, lparams, nparams, types)
    if res is None:
        AddInductive(env, lparams, nparams, types).run()
    else:
        aux_types, restore = res
        AddInductive(env, lparams, nparams, aux_types, n_user=len(types), restore=restore).run()


class AddInductive:
    def __init__(self, env, lparams, nparams, types, n_user=None, restore=None):
        self.env, self.lparams, self.nparams, self.types = env, list(lparams), nparams, types
        self.n_user = len(types) if n_user is None else n_user
        self.restore = restore
        self.names = [t[0] for t in types]
        self.tc = TypeChecker(env, lparams)
        self.levels = [L.param(p) for p in lparams]

    def err(self, msg): raise KernelError(msg)

    def run(self):
        env = self.env
        if len(set(self.lparams)) != len(self.lparams): self.err('duplicate universe parameter')
        names = self.names + [c for t in self.types for c, _ in t[2]]
        if len(set(names)) != len(names): self.err('duplicate names in inductive declaration')
        for n in names:
            if n in env: self.err('already declared: ' + n)
        added = []
        try:
            self.check_types()
            self.declare_types(added)
            self.check_ctors()
            self.declare_ctors(added)
            self.init_elim_level()
            self.init_k()
            self.mk_rec_infos()
            self.declare_recursors(added)
            if self.restore is not None:
                for n in added: del env.decls[n]
                self.restore(env, self, added_decls={d.name: d for d in self._all_decls})
        except Exception:
            for n in added: env.decls.pop(n, None)
            raise

    # ------------------------------------------------------------ types
    def check_types(self):
        tc = self.tc
        self.params = None
        self.nindices = []
        self.result_level = None
        for name, ty, _ in self.types:
            ty0 = ty
            if ty.lbr or ty.fv: self.err('type of %s has free variables' % name)
            tc.ensure_sort(tc.infer(ty))
            i = 0
            fvs = []
            t = ty
            while True:
                t = tc.whnf(t)
                if t.k != 'pi': break
                if i < self.nparams:
                    if self.params is None or len(self.params) <= i:
                        if self.params is None: self.params = []
                        fv = tc.mk_local(t.a, t.c, None, t.b)
                        self.params.append(fv)
                    else:
                        if not tc.is_def_eq(t.c, tc.local_type(self.params[i])):
                            self.err('parameters of all inductive types must match')
                        fv = self.params[i]
                    t = inst1(t.d, fv)
                else:
                    fv = tc.mk_local(t.a, t.c, None, t.b)
                    t = inst1(t.d, fv)
                i += 1
            if i < self.nparams: self.err('number of parameters mismatch in inductive datatype declaration')
            if self.params is None: self.params = []
            if t.k != 'sort': self.err('invalid inductive type: resultant type is not a sort')
            if self.result_level is None: self.result_level = t.a
            elif not L.equiv(self.result_level, t.a): self.err('mutually inductive types must live in the same universe')
            self.nindices.append(i - self.nparams)
        self.is_not_zero = L.geq(self.result_level, L.succ(L.ZERO))
        self.impredicative = L.is_zero(self.result_level)

    def ind_const(self, i): return const(self.names[i], self.levels)

    def declare_types(self, added):
        is_rec = self.is_rec()
        for i, (name, ty, ctors) in enumerate(self.types):
            d = Decl('induct', name, self.lparams, ty, nparams=self.nparams, nindices=self.nindices[i],
                     all=list(self.names), ctors=[c for c, _ in ctors], is_rec=is_rec,
                     nnested=0, is_reflexive=False)
            self.env.add_raw(d); added.append(name)

    def is_rec(self):
        for _, _, ctors in self.types:
            for _, ct in ctors:
                if has_const(ct, set(self.names)):
                    # occurrence after the parameters in a binder domain
                    t = ct
                    while t.k == 'pi':
                        if has_const(t.c, set(self.names)): return True
                        t = t.d
        return False

    # ------------------------------------------------------------ constructors
    def is_valid_ind_app(self, t, i=None):
        """t = I_i params idx... with exactly our params; returns the index i or None"""
        f, args = get_app_fn_args(t)
        if f.k != 'const' or f.a not in self.names: return None
        j = self.names.index(f.a)
        if i is not None and j != i: return None
        if len(f.b) != len(self.levels) or any(not L.equiv(a, b) for a, b in zip(f.b, self.levels)): return None
        if len(args) != self.nparams + self.nindices[j]: return None
        for k in range(self.nparams):
            if args[k] != self.params[k]: return None
        for a in args[self.nparams:]:
            if self.has_ind_occ(a): return None
        return j

    def has_ind_occ(self, t):
        return has_const(t, set(self.names))

    def is_rec_arg(self, t):
        """field type ∀ xs, I idx ; returns the type index or None"""
        t = self.tc.whnf(t)
        while t.k == 'pi':
            fv = self.tc.mk_local(t.a, t.c, None, t.b)
            t = self.tc.whnf(inst1(t.d, fv))
        return self.is_valid_ind_app(t)

    def check_positivity(self, t, cname, idx):
        t = self.tc.whnf(t)
        if not self.has_ind_occ(t): return
        if t.k == 'pi':
            if self.has_ind_occ(t.c):
                self.err('arg #%d of %s has a non positive occurrence of the datatypes being declared' % (idx + 1, cname))
            fv = self.tc.mk_local(t.a, t.c, None, t.b)
            self.check_positivity(inst1(t.d, fv), cname, idx)
            return
        if self.is_valid_ind_app(t) is None:
            self.err('arg #%d of %s has a non valid occurrence of the datatypes being declared' % (idx + 1, cname))

    def check_ctors(self):
        tc = self.tc
        for i, (name, _, ctors) in enumerate(self.types):
            for cname, ct in ctors:
                if ct.lbr or ct.fv: self.err('constructor type has free variables')
                tc.ensure_sort(tc.infer(ct))
                t = ct
                k = 0
                while True:
                    t = tc.whnf(t)
                    if t.k != 'pi': break
                    if k < self.nparams:
                        if not tc.is_def_eq(t.c, tc.local_type(self.params[k])):
                            self.err('arg #%d of %s does not match inductive datatype parameters' % (k + 1, cname))
                        t = inst1(t.d, self.params[k])
                    else:
                        s = tc.ensure_sort(tc.infer(t.c))
                        if not (self.impredicative or L.geq(self.result_level, s.a)):
                            self.err('universe level of type_of(arg #%d) of %s is too big for the corresponding inductive datatype'
                                     % (k + 1, cname))
                        self.check_positivity(t.c, cname, k)
                        fv = tc.mk_local(t.a, t.c, None, t.b)
                        t = inst1(t.d, fv)
                    k += 1
                if k < self.nparams: self.err('constructor %s has too few parameters' % cname)
                if self.is_valid_ind_app(t, i) is None:
                    self.err('invalid return type for %s' % cname)

    def declare_ctors(self, added):
        for i, (name, _, ctors) in enumerate(self.types):
            for cidx, (cname, ct) in enumerate(ctors):
                n = 0
                t = ct
                while t.k == 'pi': n += 1; t = t.d
                self.env.add_raw(Decl('ctor', cname, self.lparams, ct, induct=name, cidx=cidx,
                                      nparams=self.nparams, nfields=n - self.nparams))
                added.append(cname)

    # ------------------------------------------------------------ elimination
    def elim_only_at_zero(self):
        if self.is_not_zero: return False
        if len(self.types) > 1: return True
        ctors = self.types[0][2]
        if len(ctors) == 0: return False
        if len(ctors) > 1: return True
        # one constructor: every field must be a proof or appear in the result indices
        tc = self.tc
        t = ctors[0][1]
        fields = []
        k = 0
        while True:
            t = tc.whnf(t)
            if t.k != 'pi': break
            if k < self.nparams: t = inst1(t.d, self.params[k])
            else:
                fv = tc.mk_local(t.a, t.c, None, t.b)
                fields.append(fv)
                t = inst1(t.d, fv)
            k += 1
        res_args = get_app_args(t)[self.nparams:]
        for fv in fields:
            if not tc.is_prop(tc.local_type(fv)) and fv not in res_args: return True
        return False

    def init_elim_level(self):
        if self.elim_only_at_zero():
            self.elim_level = L.ZERO
            self.rec_lparams = list(self.lparams)
        else:
            u = 'u'; i = 1
            while u in self.lparams: u = 'u_%d' % i; i += 1
            self.elim_level = L.param(u)
            self.rec_lparams = [u] + list(self.lparams)

    def init_k(self):
        self.K = False
        if len(self.types) == 1 and L.is_zero(self.result_level) and len(self.types[0][2]) == 1:
            t = self.types[0][2][0][1]
            k = 0
            while t.k == 'pi': k += 1; t = t.d
            self.K = (k == self.nparams)

    # ------------------------------------------------------------ recursors
    def mk_rec_infos(self):
        tc = self.tc
        self.motives = []
        self.info = []      # per type: (indices fvars, major fvar)
        for i, (name, ty, _) in enumerate(self.types):
            t = ty
            for k in range(self.nparams):
                t = tc.whnf(t); t = inst1(t.d, self.params[k])
            idx = []
            while True:
                t = tc.whnf(t)
                if t.k != 'pi': break
                fv = tc.mk_local(t.a, t.c, None, t.b)
                idx.append(fv); t = inst1(t.d, fv)
            major = tc.mk_local('t', apps(self.ind_const(i), *self.params, *idx), None, BI_DEFAULT)
            self.info.append((idx, major))
            mt = tc.mk_pi(idx + [major], sort(self.elim_level))
            mname = 'motive' if len(self.types) == 1 else 'motive_%d' % (i + 1)
            self.motives.append(tc.mk_local(mname, mt, None, BI_IMPLICIT))
        # minor premises
        self.minors = []      # (type index, ctor name, fields, minor fvar, rec field info)
        for i, (name, _, ctors) in enumerate(self.types):
            for cname, ct in ctors:
                t = ct
                for k in range(self.nparams):
                    t = tc.whnf(t); t = inst1(t.d, self.params[k])
                fields = []
                while True:
                    t = tc.whnf(t)
                    if t.k != 'pi': break
                    fv = tc.mk_local(t.a, t.c, None, t.b)
                    fields.append(fv); t = inst1(t.d, fv)
                res_idx = get_app_args(t)[self.nparams:]
                ihs = []
                recs = []
                for fv in fields:
                    ft = tc.whnf(tc.local_type(fv))
                    xs = []
                    while ft.k == 'pi':
                        x = tc.mk_local(ft.a, ft.c, None, ft.b)
                        xs.append(x); ft = tc.whnf(inst1(ft.d, x))
                    j = self.is_valid_ind_app(ft)
                    if j is None: continue
                    it_idx = get_app_args(ft)[self.nparams:]
                    ih_t = tc.mk_pi(xs, apps(self.motives[j], *it_idx, apps(fv, *xs)))
                    ih = tc.mk_local(fv_name(tc, fv) + '_ih', ih_t)
                    ihs.append(ih)
                    recs.append((fv, xs, j, it_idx))
                c_app = apps(const(cname, self.levels), *self.params, *fields)
                minor_t = tc.mk_pi(fields + ihs, apps(self.motives[i], *res_idx, c_app))
                mn = tc.mk_local(cname.split('.')[-1], minor_t)
                self.minors.append((i, cname, fields, mn, recs))

    def rec_name(self, i): return self.names[i] + '.rec'

    def declare_recursors(self, added):
        tc = self.tc
        # as in Lean, parameters and indices are implicit arguments of recursors
        for f in self.params + [x for idx, _ in self.info for x in idx]:
            n, t, v, bi = tc.lctx[f.a]
            tc.lctx[f.a] = (n, t, v, BI_IMPLICIT)
        rec_levels = [L.param(p) for p in self.rec_lparams]
        minors = [m[3] for m in self.minors]
        self._all_decls = []
        for i in range(len(self.types)):
            idx, major = self.info[i]
            rec_t = tc.mk_pi(self.params + self.motives + minors + idx + [major],
                             apps(self.motives[i], *idx, major))
            rules = {}
            for (ti, cname, fields, mn, recs) in self.minors:
                if ti != i: continue
                ih_vals = []
                for (fv, xs, j, it_idx) in recs:
                    v = apps(const(self.rec_name(j), rec_levels), *self.params, *self.motives, *minors, *it_idx, apps(fv, *xs))
                    ih_vals.append(tc.mk_lam(xs, v))
                rhs = tc.mk_lam(self.params + self.motives + minors + fields, apps(mn, *fields, *ih_vals))
                rules[cname] = (len(fields), rhs)
            d = Decl('rec', self.rec_name(i), self.rec_lparams, rec_t, all=list(self.names),
                     nparams=self.nparams, nindices=self.nindices[i], nmotives=len(self.types),
                     nminors=len(minors), rules=rules, k=self.K, major_induct=self.names[i])
            # sanity: the recursor type must be well formed
            TypeChecker(self.env, self.rec_lparams).ensure_sort(TypeChecker(self.env, self.rec_lparams).infer(rec_t))
            self.env.add_raw(d); added.append(d.name)
        self._all_decls = [self.env.decls[n] for n in added]


def fv_name(tc, fv): return tc.lctx[fv.a][0]
