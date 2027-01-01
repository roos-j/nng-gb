"""Lean 4 kernel type theory: environment, type inference, reduction, definitional equality.

Independent implementation of the rules of Lean 4's kernel: universes with imax,
dependent functions, let, inductive families with recursors (incl. K-like
reduction and structure eta for the major premise), projections, quotients,
proof irrelevance, eta for functions and structures, unit-like types, and native
arithmetic on Nat literals."""
import itertools
from . import level as L
from .expr import *


class KernelError(Exception):
    pass


class Decl:
    """kind: axiom defn thm opaque quot induct ctor rec"""
    def __init__(self, kind, name, lparams, type, value=None, **kw):
        self.kind, self.name, self.lparams, self.type, self.value = kind, name, tuple(lparams), type, value
        self.height = 0
        self.__dict__.update(kw)

    def __repr__(self): return '<%s %s>' % (self.kind, self.name)


NAT_BIN = ('Nat.add', 'Nat.sub', 'Nat.mul', 'Nat.div', 'Nat.mod', 'Nat.gcd', 'Nat.beq', 'Nat.ble',
           'Nat.land', 'Nat.lor', 'Nat.xor', 'Nat.shiftLeft', 'Nat.shiftRight', 'Nat.pow')
NAT_LIMIT_BITS = 2048


def _gcd(a, b):
    while b: a, b = b, a % b
    return a


def nat_op(name, a, b):
    if name == 'Nat.add': return a + b
    if name == 'Nat.sub': return max(a - b, 0)
    if name == 'Nat.mul': return a * b
    if name == 'Nat.div': return a // b if b else 0
    if name == 'Nat.mod': return a % b if b else a
    if name == 'Nat.gcd': return _gcd(a, b)
    if name == 'Nat.beq': return a == b
    if name == 'Nat.ble': return a <= b
    if name == 'Nat.land': return a & b
    if name == 'Nat.lor': return a | b
    if name == 'Nat.xor': return a ^ b
    if name == 'Nat.shiftLeft':
        if b > NAT_LIMIT_BITS: raise KernelError('number too large')
        return a << b
    if name == 'Nat.shiftRight': return a >> b
    if name == 'Nat.pow':
        if a > 1 and b * a.bit_length() > NAT_LIMIT_BITS + 64: raise KernelError('number too large')
        return a ** b


class Env:
    def __init__(self):
        self.decls = {}
        self.quot_init = False

    def get(self, n):
        d = self.decls.get(n)
        if d is None: raise KernelError('unknown constant ' + n)
        return d

    def find(self, n): return self.decls.get(n)

    def __contains__(self, n): return n in self.decls

    def add_raw(self, d):
        if d.name in self.decls: raise KernelError('already declared: ' + d.name)
        self.decls[d.name] = d

    # ------------------------------------------------------------ adding declarations (checked)
    def _check_lparams(self, lps):
        if len(set(lps)) != len(lps): raise KernelError('duplicate universe parameter')

    def _check_closed(self, e, what):
        if e.lbr or e.fv: raise KernelError(what + ' has free variables')

    def add_axiom(self, name, lparams, type):
        self._check_lparams(lparams)
        self._check_closed(type, 'type')
        tc = TypeChecker(self, lparams)
        tc.ensure_sort(tc.infer(type))
        self.add_raw(Decl('axiom', name, lparams, type))

    def add_definition(self, name, lparams, type, value, kind='defn'):
        """kind: defn | thm | opaque"""
        self._check_lparams(lparams)
        self._check_closed(type, 'type'); self._check_closed(value, 'value')
        if name in self.decls: raise KernelError('already declared: ' + name)
        tc = TypeChecker(self, lparams)
        s = tc.ensure_sort(tc.infer(type))
        if kind == 'thm' and not L.is_zero(s.a): raise KernelError('theorem type is not a proposition')
        vt = tc.infer(value)
        if not tc.is_def_eq(vt, type):
            raise KernelError('type mismatch: value has type\n  %s\nbut is expected to have type\n  %s' % (show(vt), show(type)))
        d = Decl(kind, name, lparams, type, value)
        if kind == 'defn':
            d.height = 1 + max([self.decls[c].height for c in consts_of(value)
                                if c in self.decls and self.decls[c].kind == 'defn'] + [0])
        self.add_raw(d)

    def add_quot(self):
        from .quot import add_quot
        add_quot(self)

    def add_inductive(self, lparams, nparams, types, is_unsafe=False):
        from .inductive import add_inductive
        add_inductive(self, lparams, nparams, types)


def consts_of(e, acc=None):
    if acc is None: acc = set()
    find(e, lambda x: (x.k == 'const' and acc.add(x.a)) and False)
    return acc


_fresh = itertools.count(1)


class TypeChecker:
    def __init__(self, env, lparams=()):
        self.env = env
        self.lparams = tuple(lparams)
        self.lctx = {}            # fvar id -> (name, type, value)
        self.infer_cache = {}
        self.whnf_cache = {}
        self.whnf_core_cache = {}
        self.eq_cache = set()

    # ------------------------------------------------------------ local context
    def mk_local(self, name, type, value=None, bi=BI_DEFAULT):
        i = '%s.%d' % (name, next(_fresh))
        self.lctx[i] = (name, type, value, bi)
        return fvar(i)

    def local_type(self, f):
        try: return self.lctx[f.a][1]
        except KeyError: raise KernelError('unknown free variable ' + str(f.a))

    def local_value(self, f): return self.lctx[f.a][2] if f.a in self.lctx else None

    def mk_pi(self, fvars, body):
        return self._close(fvars, body, 'pi')

    def mk_lam(self, fvars, body):
        return self._close(fvars, body, 'lam')

    def _close(self, fvars, body, k):
        r = abstract(body, fvars)
        for i in range(len(fvars) - 1, -1, -1):
            n, t, v, bi = self.lctx[fvars[i].a]
            t = abstract(t, fvars[:i])
            if v is not None: r = let(n, t, abstract(v, fvars[:i]), r)
            else: r = mk(k, n, bi, t, r)
        return r

    # ------------------------------------------------------------ inference
    def check_level(self, l):
        for p in L.params_of(l):
            if p not in self.lparams: raise KernelError('undeclared universe parameter ' + p)

    def infer(self, e, infer_only=False):
        key = (e, infer_only)
        r = self.infer_cache.get(key)
        if r is not None: return r
        k = e.k
        if k == 'bvar': raise KernelError('unexpected bound variable')
        elif k == 'fvar': r = self.local_type(e)
        elif k == 'mvar': raise KernelError('unexpected metavariable')
        elif k == 'sort':
            if not infer_only: self.check_level(e.a)
            r = sort(L.succ(e.a))
        elif k == 'const': r = self.infer_const(e, infer_only)
        elif k == 'lit':
            if 'Nat' not in self.env: raise KernelError('Nat literals need Nat')
            r = const('Nat')
        elif k == 'app': r = self.infer_app(e, infer_only)
        elif k == 'lam': r = self.infer_lambda(e, infer_only)
        elif k == 'pi': r = self.infer_pi(e, infer_only)
        elif k == 'let': r = self.infer_let(e, infer_only)
        elif k == 'proj': r = self.infer_proj(e, infer_only)
        self.infer_cache[key] = r
        return r

    def infer_const(self, e, infer_only):
        d = self.env.get(e.a)
        if len(d.lparams) != len(e.b):
            raise KernelError('incorrect number of universe levels for ' + e.a)
        if not infer_only:
            for l in e.b: self.check_level(l)
        return instantiate_lparams(d.type, d.lparams, e.b)

    def infer_app(self, e, infer_only):
        f, args = get_app_fn_args(e)
        ft = self.infer(f, infer_only)
        j = 0
        for i, a in enumerate(args):
            if ft.k == 'pi':
                pass
            else:
                ft = instantiate(ft, args[j:i][::-1][::-1]) if False else instantiate(ft, list(args[j:i]))
                j = i
                ft = self.ensure_pi(ft)
            if not infer_only:
                at = self.infer(a, False)
                dom = instantiate(ft.c, list(args[j:i]))
                if not self.is_def_eq(at, dom):
                    raise KernelError('application type mismatch: argument\n  %s\nhas type\n  %s\nbut is expected to have type\n  %s'
                                      % (show(a), show(at), show(dom)))
            ft = ft.d
        return instantiate(ft, list(args[j:]))

    def infer_lambda(self, e, infer_only):
        fvars = []
        while e.k == 'lam':
            d = instantiate(e.c, fvars[::-1][::-1]) if False else instantiate(e.c, list(fvars))
            if not infer_only: self.ensure_sort(self.infer(d))
            fvars.append(self.mk_local(e.a, d, None, e.b))
            e = e.d
        body = instantiate(e, list(fvars))
        t = self.infer(body, infer_only)
        return self.mk_pi(fvars, t)

    def infer_pi(self, e, infer_only):
        fvars, us = [], []
        while e.k == 'pi':
            d = instantiate(e.c, list(fvars))
            s = self.ensure_sort(self.infer(d, infer_only))
            us.append(s.a)
            fvars.append(self.mk_local(e.a, d, None, e.b))
            e = e.d
        body = instantiate(e, list(fvars))
        r = self.ensure_sort(self.infer(body, infer_only)).a
        for u in reversed(us): r = L.imax(u, r)
        return sort(r)

    def infer_let(self, e, infer_only):
        fvars = []
        while e.k == 'let':
            t = instantiate(e.b, list(fvars)); v = instantiate(e.c, list(fvars))
            if not infer_only:
                self.ensure_sort(self.infer(t))
                vt = self.infer(v)
                if not self.is_def_eq(vt, t): raise KernelError('let value type mismatch')
            fvars.append(self.mk_local(e.a, t, v))
            e = e.d
        body = instantiate(e, list(fvars))
        r = self.infer(body, infer_only)
        # the let-variables are zeta-expanded in the result type
        return instantiate(abstract(r, fvars), [self.local_value(f) for f in fvars]) if r.fv else r

    def infer_proj(self, e, infer_only):
        st = self.whnf(self.infer(e.c, infer_only))
        I, args = get_app_fn_args(st)
        if I.k != 'const': raise KernelError('invalid projection: not a structure')
        d = self.env.get(I.a)
        if d.kind != 'induct' or len(d.ctors) != 1 or d.nindices != 0 or I.a != e.a:
            raise KernelError('invalid projection')
        c = self.env.get(d.ctors[0])
        ct = instantiate_lparams(c.type, c.lparams, I.b)
        for i in range(d.nparams):
            ct = self.whnf(ct)
            if ct.k != 'pi': raise KernelError('invalid projection')
            ct = inst1(ct.d, args[i])
        is_prop_struct = self.is_prop(st)
        for i in range(e.b):
            ct = self.whnf(ct)
            if ct.k != 'pi': raise KernelError('invalid projection index')
            ct = inst1(ct.d, proj(e.a, i, e.c))
        ct = self.whnf(ct)
        if ct.k != 'pi': raise KernelError('invalid projection index')
        if is_prop_struct and not self.is_prop(ct.c):
            raise KernelError('invalid projection: data from a proof')
        return ct.c

    def ensure_sort(self, t):
        if t.k == 'sort': return t
        t2 = self.whnf(t)
        if t2.k == 'sort': return t2
        raise KernelError('type expected, got\n  %s' % show(t))

    def ensure_pi(self, t):
        if t.k == 'pi': return t
        t2 = self.whnf(t)
        if t2.k == 'pi': return t2
        raise KernelError('function expected, got\n  %s' % show(t))

    def is_prop(self, t):
        """is the type t a proposition (t : Prop)"""
        s = self.whnf(self.infer(t, True))
        return s.k == 'sort' and L.is_zero(s.a)

    def is_proof(self, e):
        return self.is_prop(self.infer(e, True))

    # ------------------------------------------------------------ reduction
    def whnf_core(self, e, cheap_proj=False):
        k = e.k
        if k in ('bvar', 'sort', 'mvar', 'pi', 'lam', 'lit', 'const'): return e
        if k == 'fvar':
            v = self.local_value(e)
            return self.whnf_core(v, cheap_proj) if v is not None else e
        r = self.whnf_core_cache.get((e, cheap_proj))
        if r is not None: return r
        if k == 'let':
            r = self.whnf_core(inst1(e.d, e.c), cheap_proj)
        elif k == 'proj':
            c = self.whnf_core(e.c, cheap_proj) if cheap_proj else self.whnf(e.c)
            r2 = self.proj_core(c, e.b)
            r = self.whnf_core(r2, cheap_proj) if r2 is not None else (e if c is e.c else proj(e.a, e.b, c))
        else:   # app
            f0, args = get_app_fn_args(e)
            f = self.whnf_core(f0, cheap_proj)
            if f.k == 'lam':
                n = 0
                while f.k == 'lam' and n < len(args): f = f.d; n += 1
                r = self.whnf_core(apps(instantiate(f, args[:n]), *args[n:]), cheap_proj)
            elif f is f0:
                red = self.reduce_rec(e)
                if red is None: red = self.reduce_quot(e)
                r = self.whnf_core(red, cheap_proj) if red is not None else e
            else:
                r = self.whnf_core(apps(f, *args), cheap_proj)
        self.whnf_core_cache[(e, cheap_proj)] = r
        return r

    def proj_core(self, c, idx):
        if c.k == 'lit': c = self.lit_to_ctor(c)
        f, args = get_app_fn_args(c)
        if f.k != 'const': return None
        d = self.env.find(f.a)
        if d is None or d.kind != 'ctor': return None
        if d.nparams + idx < len(args): return args[d.nparams + idx]
        return None

    def lit_to_ctor(self, e):
        if e.a == 0: return const('Nat.zero')
        return app(const('Nat.succ'), lit(e.a - 1))

    def whnf(self, e):
        k = e.k
        if k in ('bvar', 'sort', 'mvar', 'pi', 'lam', 'lit'): return e
        r = self.whnf_cache.get(e)
        if r is not None: return r
        t = e
        while True:
            t1 = self.whnf_core(t)
            v = self.reduce_nat(t1)
            if v is not None: t = v; break
            u = self.unfold_definition(t1)
            if u is None: t = t1; break
            t = u
        self.whnf_cache[e] = t
        return t

    def delta_decl(self, e):
        f = get_app_fn(e)
        if f.k != 'const': return None
        d = self.env.find(f.a)
        if d is None or d.kind not in ('defn', 'thm'): return None
        if len(d.lparams) != len(f.b): return None
        return d

    def unfold_definition(self, e):
        f, args = get_app_fn_args(e)
        if f.k != 'const': return None
        d = self.env.find(f.a)
        if d is None or d.kind not in ('defn', 'thm') or len(d.lparams) != len(f.b): return None
        return apps(instantiate_lparams(d.value, d.lparams, f.b), *args)

    # nat literal arithmetic
    def reduce_nat(self, e):
        if e.k == 'lit': return None
        f, args = get_app_fn_args(e)
        if f.k != 'const': return None
        n = f.a
        if n == 'Nat.succ' and len(args) == 1:
            a = self.whnf(args[0])
            if a.k == 'lit': return lit(a.a + 1)
            if a == const('Nat.zero'): return lit(1)
            return None
        if n == 'Nat.log2' and len(args) == 1:
            a = self.whnf(args[0])
            if a.k == 'lit': return lit(max(a.a.bit_length() - 1, 0))
            return None
        if n in NAT_BIN and len(args) == 2 and n in self.env:
            a = self.whnf(args[0])
            if a.k != 'lit':
                if a == const('Nat.zero'): a = lit(0)
                else: return None
            b = self.whnf(args[1])
            if b.k != 'lit':
                if b == const('Nat.zero'): b = lit(0)
                else: return None
            v = nat_op(n, a.a, b.a)
            if isinstance(v, bool): return const('Bool.true' if v else 'Bool.false')
            if v.bit_length() > NAT_LIMIT_BITS: raise KernelError('number too large')
            return lit(v)
        return None

    # iota reduction for recursors
    def reduce_rec(self, e):
        f, args = get_app_fn_args(e)
        if f.k != 'const': return None
        d = self.env.find(f.a)
        if d is None or d.kind != 'rec': return None
        major_idx = d.nparams + d.nmotives + d.nminors + d.nindices
        if major_idx >= len(args): return None
        major = args[major_idx]
        if d.k:
            major = self.to_ctor_when_k(d, args, major)
        major = self.whnf(major)
        if major.k == 'lit': major = self.lit_to_ctor(major)
        else: major = self.to_ctor_when_structure(d, major)
        mf, margs = get_app_fn_args(major)
        if mf.k != 'const': return None
        rule = d.rules.get(mf.a)
        if rule is None: return None
        nfields, rhs = rule
        if nfields > len(margs): return None
        if len(f.b) != len(d.lparams): return None
        rhs = instantiate_lparams(rhs, d.lparams, f.b)
        rhs = apps(rhs, *args[:d.nparams + d.nmotives + d.nminors])
        rhs = apps(rhs, *margs[len(margs) - nfields:])
        return apps(rhs, *args[major_idx + 1:])

    def to_ctor_when_k(self, d, args, major):
        """K-like: replace the major premise by the unique nullary constructor if types agree"""
        mt = self.whnf(self.infer(major, True))
        I, iargs = get_app_fn_args(mt)
        if I.k != 'const' or I.a != d.major_induct: return major
        ind = self.env.get(I.a)
        ctor = self.env.get(ind.ctors[0])
        c = apps(const(ctor.name, I.b), *iargs[:ind.nparams])
        ct = self.infer(c, True)
        if not self.is_def_eq(mt, ct): return major
        return c

    def to_ctor_when_structure(self, d, major):
        ind = self.env.get(d.major_induct)
        if not is_structure_like(self.env, ind): return major
        f = get_app_fn(major)
        if f.k == 'const':
            fd = self.env.find(f.a)
            if fd is not None and fd.kind == 'ctor': return major
        mt = self.whnf(self.infer(major, True))
        I, iargs = get_app_fn_args(mt)
        if I.k != 'const' or I.a != ind.name: return major
        if self.is_prop(mt): return major        # no eta for Prop structures here
        ctor = self.env.get(ind.ctors[0])
        r = apps(const(ctor.name, I.b), *iargs[:ind.nparams])
        for i in range(ctor.nfields): r = app(r, proj(ind.name, i, major))
        return r

    def reduce_quot(self, e):
        f, args = get_app_fn_args(e)
        if f.k != 'const' or f.a not in ('Quot.lift', 'Quot.ind'): return None
        d = self.env.find(f.a)
        if d is None or d.kind != 'quot': return None
        mk_pos, arg_pos = (5, 3) if f.a == 'Quot.lift' else (4, 3)
        if len(args) <= mk_pos: return None
        mk_ = self.whnf(args[mk_pos])
        mf, margs = get_app_fn_args(mk_)
        if mf.k != 'const' or mf.a != 'Quot.mk' or len(margs) != 3: return None
        return apps(app(args[arg_pos], margs[2]), *args[mk_pos + 1:])

    # ------------------------------------------------------------ definitional equality
    def is_def_eq(self, t, s):
        if t is s: return True
        key = (t, s)
        if key in self.eq_cache: return True
        r = self.is_def_eq_core(t, s)
        if r: self.eq_cache.add(key)
        return r

    def quick(self, t, s):
        if t == s: return True
        if t.k == s.k:
            if t.k == 'sort': return L.equiv(t.a, s.a)
            if t.k in ('lam', 'pi'): return self.def_eq_binding(t, s)
            if t.k == 'lit': return t.a == s.a
        return None

    def def_eq_binding(self, t, s):
        fvars = []
        k = t.k
        while t.k == k and s.k == k:
            td = instantiate(t.c, list(fvars)); sd = instantiate(s.c, list(fvars))
            if not (td is sd or self.is_def_eq(td, sd)): return False
            fvars.append(self.mk_local(t.a, td, None, t.b))
            t, s = t.d, s.d
        return self.is_def_eq(instantiate(t, list(fvars)), instantiate(s, list(fvars)))

    def is_def_eq_core(self, t, s):
        r = self.quick(t, s)
        if r is not None: return r
        # proof irrelevance
        if not (t.k in ('sort', 'pi') or s.k in ('sort', 'pi')):
            try:
                tt = self.infer(t, True)
                if self.is_prop(tt):
                    return self.is_def_eq(tt, self.infer(s, True))
            except KernelError:
                pass
        t1, s1 = self.whnf_core(t, True), self.whnf_core(s, True)
        if t1 is not t or s1 is not s:
            r = self.quick(t1, s1)
            if r is not None: return r
        t, s = t1, s1
        r = self.lazy_delta(t, s)
        if r is not None: return r[0]
        t, s = r_t, r_s = self._ld_t, self._ld_s
        if t.k == 'const' and s.k == 'const' and t.a == s.a and len(t.b) == len(s.b) \
                and all(L.equiv(a, b) for a, b in zip(t.b, s.b)): return True
        if t.k == 'fvar' and s.k == 'fvar' and t.a == s.a: return True
        if t.k == 'proj' and s.k == 'proj' and t.b == s.b and self.lazy_proj_eq(t, s): return True
        # full whnf_core (with projections) and retry
        t2, s2 = self.whnf_core(t), self.whnf_core(s)
        if t2 is not t or s2 is not s: return self.is_def_eq(t2, s2)
        if self.def_eq_app(t, s): return True
        if self.try_eta(t, s) or self.try_eta(s, t): return True
        if self.try_eta_struct(t, s) or self.try_eta_struct(s, t): return True
        if self.def_eq_unit_like(t, s): return True
        return False

    def lazy_proj_eq(self, t, s):
        return self.is_def_eq(t.c, s.c)

    def def_eq_app(self, t, s):
        if t.k != 'app' or s.k != 'app': return False
        tf, ta = get_app_fn_args(t)
        sf, sa = get_app_fn_args(s)
        if len(ta) != len(sa) or not self.is_def_eq(tf, sf): return False
        return all(self.is_def_eq(a, b) for a, b in zip(ta, sa))

    def lazy_delta(self, t, s):
        """returns (bool,) when decided, else None with self._ld_t/_ld_s set"""
        while True:
            # nat literal handling
            if t.k == 'lit' and s.k == 'lit': return (t.a == s.a,)
            nt, ns = self.reduce_nat(t), self.reduce_nat(s)
            if nt is not None or ns is not None:
                return (self.is_def_eq(nt or t, ns or s),)
            r = self.nat_succ_eq(t, s)
            if r is not None: return r
            dt, ds = self.delta_decl(t), self.delta_decl(s)
            if dt is None and ds is None: break
            if dt is not None and ds is None:
                # try unfolding s's projection head first? just unfold t
                t = self.whnf_core(self.unfold_definition(t), True)
            elif ds is not None and dt is None:
                s = self.whnf_core(self.unfold_definition(s), True)
            else:
                ht = dt.height if dt.kind == 'defn' else 0
                hs = ds.height if ds.kind == 'defn' else 0
                if ht > hs: t = self.whnf_core(self.unfold_definition(t), True)
                elif hs > ht: s = self.whnf_core(self.unfold_definition(s), True)
                else:
                    if t.k == 'app' and s.k == 'app' and dt is ds:
                        tf, ta = get_app_fn_args(t); sf, sa = get_app_fn_args(s)
                        if len(ta) == len(sa) and all(L.equiv(a, b) for a, b in zip(tf.b, sf.b)) \
                                and all(self.is_def_eq(a, b) for a, b in zip(ta, sa)):
                            return (True,)
                    t = self.whnf_core(self.unfold_definition(t), True)
                    s = self.whnf_core(self.unfold_definition(s), True)
            r = self.quick(t, s)
            if r is not None: return (r,)
        self._ld_t, self._ld_s = t, s
        return None

    def nat_succ_eq(self, t, s):
        return self.nat_succ_eq_meta(t, s, lambda a, b: self.is_def_eq(a, b), wrap=True)

    def nat_succ_eq_meta(self, t, s, eqf, wrap=False):
        def as_succ(x):
            if x.k == 'lit' and x.a > 0: return lit(x.a - 1)
            f, a = get_app_fn_args(x)
            if f.k == 'const' and f.a == 'Nat.succ' and len(a) == 1: return a[0]
            return None
        def is_zero(x):
            return (x.k == 'lit' and x.a == 0) or x == const('Nat.zero')
        if (t.k == 'lit' or s.k == 'lit'):
            if is_zero(t) and is_zero(s): return (True,) if wrap else True
            pt, ps = as_succ(t), as_succ(s)
            if pt is not None and ps is not None:
                r = eqf(pt, ps)
                return (r,) if wrap else r
        return None

    def try_eta(self, t, s):
        """t is a lambda, s is not: s =?= fun x => s x"""
        if t.k != 'lam' or s.k == 'lam': return False
        st = self.whnf(self.infer(s, True))
        if st.k != 'pi': return False
        return self.is_def_eq(t, lam(st.a, st.c, app(lift(s, 1), bvar(0)), st.b))

    def try_eta_struct(self, t, s):
        """s is a constructor application of a structure-like type; t is not"""
        f, args = get_app_fn_args(s)
        if f.k != 'const': return False
        c = self.env.find(f.a)
        if c is None or c.kind != 'ctor' or len(args) != c.nparams + c.nfields: return False
        ind = self.env.get(c.induct)
        if not is_structure_like(self.env, ind): return False
        if not self.is_def_eq(self.infer(t, True), self.infer(s, True)): return False
        for i in range(c.nfields):
            if not self.is_def_eq(proj(ind.name, i, t), args[c.nparams + i]): return False
        return True

    def def_eq_unit_like(self, t, s):
        tt = self.whnf(self.infer(t, True))
        I = get_app_fn(tt)
        if I.k != 'const': return False
        d = self.env.find(I.a)
        if d is None or d.kind != 'induct' or d.is_rec or len(d.ctors) != 1 or d.nindices: return False
        if self.env.get(d.ctors[0]).nfields != 0: return False
        return self.is_def_eq(tt, self.infer(s, True))


def is_structure_like(env, ind):
    return ind.kind == 'induct' and len(ind.ctors) == 1 and ind.nindices == 0 and not ind.is_rec
