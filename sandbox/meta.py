"""Metavariables, instantiation and unification for the elaborator.

The elaborator's terms may contain expression metavariables ('mvar') and level
metavariables (('lmvar', id) inside levels). Unification is first-order plus
Miller patterns, with lazy delta reduction; the kernel re-checks everything."""
import itertools
from . import level as L
from .expr import *
from .kernel import TypeChecker, KernelError, Decl, get_app_fn_args, NAT_BIN


def nat_closed(e):
    if e.k == 'lit': return True
    f, args = get_app_fn_args(e)
    return f.k == 'const' and (f.a == 'Nat.zero' or f.a == 'Nat.succ' or f.a in NAT_BIN) and all(nat_closed(a) for a in args)


class ElabError(Exception):
    pass


_ids = itertools.count(1)


def lmvar(i): return ('lmvar', i)


def level_has_mvar(l):
    k = l[0]
    if k == 'lmvar': return True
    if k == 'succ': return level_has_mvar(l[1])
    if k in ('max', 'imax'): return level_has_mvar(l[1]) or level_has_mvar(l[2])
    return False


class MTC(TypeChecker):
    """kernel type checker that also understands (instantiated) metavariables"""
    def __init__(self, env, meta, lparams=()):
        super().__init__(env, lparams)
        self.meta = meta

    def infer(self, e, infer_only=False):
        if e.k == 'mvar':
            return self.meta.mtype(e.a)
        return super().infer(e, True)

    def check_level(self, l): pass

    def is_def_eq(self, t, s):
        return self.meta.unify(t, s)


class MState:
    """snapshot for backtracking"""
    __slots__ = ('ea', 'la', 'nm')

    def __init__(self, ea, la, nm):
        self.ea, self.la, self.nm = ea, la, nm


class Meta:
    def __init__(self, env, lparams=()):
        self.env = env
        self.tc = MTC(env, self, lparams)
        self.mdecls = {}        # id -> dict(type, ctx(list of fvars), kind)
        self.eassign = {}       # id -> expr
        self.lassign = {}       # id -> level
        self.delayed = {}       # id -> (fvars, target mvar): ?d xs stands for (fun fvars => ?target) xs
        self.reducible_only = 0 # >0: do not unfold definitions (rw's pattern matching, like Lean's instances transparency)
        self.postponed_levels = []

    # ------------------------------------------------------------ state
    def save(self): return MState(dict(self.eassign), dict(self.lassign), (len(self.postponed_levels), dict(self.delayed)))

    def restore(self, s):
        self.eassign, self.lassign = dict(s.ea), dict(s.la)
        del self.postponed_levels[s.nm[0]:]
        self.delayed = dict(s.nm[1])

    # ------------------------------------------------------------ creation
    def new_mvar(self, type, ctx, kind='natural', name=None):
        i = 'm%d' % next(_ids)
        self.mdecls[i] = dict(type=type, ctx=list(ctx), kind=kind, name=name)
        return mvar(i)

    def new_lmvar(self): return lmvar(next(_ids))

    def mtype(self, i): return self.inst(self.mdecls[i]['type'])

    def mctx(self, i): return self.mdecls[i]['ctx']

    def is_assigned(self, m): return m.a in self.eassign

    # ------------------------------------------------------------ instantiation
    def inst_level(self, l):
        k = l[0]
        if k == 'lmvar':
            v = self.lassign.get(l[1])
            return self.inst_level(v) if v is not None else l
        if k == 'succ': return L.succ(self.inst_level(l[1]))
        if k in ('max', 'imax'): return (k, self.inst_level(l[1]), self.inst_level(l[2]))
        return l

    def inst(self, e):
        """instantiate assigned metavariables (and beta-reduce their heads)"""
        if not (e.fv or e.lp or _has_lmvar_expr(e)): return e
        k = e.k
        if k == 'mvar' and e.a in self.delayed and e.a not in self.eassign:
            lv = self.expand_delayed(e.a)
            return lv if lv is not None else e
        if k == 'mvar':
            v = self.eassign.get(e.a)
            if v is None: return e
            v2 = self.inst(v)
            if v2 is not v: self.eassign[e.a] = v2
            return v2
        if k == 'sort': return sort(self.inst_level(e.a))
        if k == 'const': return const(e.a, [self.inst_level(l) for l in e.b])
        if k == 'app' or (k == 'mvar' and e.a in self.delayed):
            f, args = get_app_fn_args(e)
            if f.k == 'mvar' and f.a in self.eassign:
                fv = self.inst(f)
                return self.beta(fv, [self.inst(a) for a in args])
            if f.k == 'mvar' and f.a in self.delayed:
                lv = self.expand_delayed(f.a)
                if lv is not None:
                    return self.beta(lv, [self.inst(a) for a in args])
                return apps(f, *[self.inst(a) for a in args])
            if k == 'mvar': return e
            return apps(self.inst(f), *[self.inst(a) for a in args])
        if k in ('lam', 'pi'): return mk(k, e.a, e.b, self.inst(e.c), self.inst(e.d))
        if k == 'let': return let(e.a, self.inst(e.b), self.inst(e.c), self.inst(e.d))
        if k == 'proj': return proj(e.a, e.b, self.inst(e.c))
        return e

    def expand_delayed(self, i):
        """the lambda a delayed mvar stands for, once its target is fully assigned"""
        fvars, tgt = self.delayed[i]
        v = self.inst(tgt)
        if self.unassigned_mvars(v): return None
        lamv = abstract(v, fvars)
        for j in range(len(fvars) - 1, -1, -1):
            n, ty, _, bi = self.tc.lctx[fvars[j].a]
            lamv = lam(n, abstract(self.inst(ty), fvars[:j]), lamv, bi)
        return lamv

    def beta(self, f, args):
        i = 0
        while f.k == 'lam' and i < len(args): f = f.d; i += 1
        return apps(instantiate(f, args[:i]), *args[i:])

    def has_mvar(self, e):
        e = self.inst(e)
        return find(e, lambda x: x.k == 'mvar' or (x.k in ('sort', 'const') and _lvl_mvar_in(x)))

    def unassigned_mvars(self, e, seen=None):
        e = self.inst(e)
        acc = []
        seen = seen if seen is not None else set()
        def visit(x):
            if x.k == 'mvar' and x.a not in seen:
                seen.add(x.a)
                if x.a in self.delayed:
                    for i in self.unassigned_mvars(self.delayed[x.a][1], seen):
                        if i not in acc: acc.append(i)
                elif x.a not in acc: acc.append(x.a)
            return False
        find(e, visit)
        return acc

    # ------------------------------------------------------------ reduction / inference
    def whnf(self, e): return self.tc.whnf(self.inst(e))

    def whnf_core(self, e): return self.tc.whnf_core(self.inst(e))

    def infer(self, e):
        e = self.inst(e)
        try:
            return self.inst(self.tc.infer(e, True))
        except KernelError as ex:
            raise ElabError(str(ex))

    def is_prop(self, t):
        try: s = self.whnf(self.infer(t))
        except ElabError: return False
        return s.k == 'sort' and not level_has_mvar(self.inst_level(s.a)) and L.is_zero(self.inst_level(s.a))

    def is_proof(self, e):
        try: return self.is_prop(self.infer(e))
        except ElabError: return False

    # ------------------------------------------------------------ levels
    def unify_level(self, a, b):
        a, b = self.inst_level(a), self.inst_level(b)
        if a == b: return True
        if a[0] == 'lmvar':
            if _lvl_occurs(a[1], b): return False
            self.lassign[a[1]] = b; return True
        if b[0] == 'lmvar':
            if _lvl_occurs(b[1], a): return False
            self.lassign[b[1]] = a; return True
        if a[0] == 'succ' and b[0] == 'succ': return self.unify_level(a[1], b[1])
        if not level_has_mvar(a) and not level_has_mvar(b): return L.equiv(a, b)
        if a[0] == b[0] and a[0] in ('max', 'imax'):
            s = self.save()
            if self.unify_level(a[1], b[1]) and self.unify_level(a[2], b[2]): return True
            self.restore(s)
        # postpone hard constraints (checked at the end)
        self.postponed_levels.append((a, b))
        return True

    def solve_postponed_levels(self):
        changed = True
        while changed and self.postponed_levels:
            changed = False
            rest = []
            for a, b in self.postponed_levels:
                a, b = self.inst_level(a), self.inst_level(b)
                if not level_has_mvar(a) and not level_has_mvar(b):
                    if not L.equiv(a, b): raise ElabError('universe level mismatch: %s =?= %s' % (L.show(a), L.show(b)))
                    changed = True
                elif a[0] == 'lmvar' or b[0] == 'lmvar':
                    self.unify_level(a, b); changed = True
                else: rest.append((a, b))
            self.postponed_levels = rest

    # ------------------------------------------------------------ unification
    def unify(self, t, s):
        s0 = self.save()
        try:
            if self._unify(self.inst(t), self.inst(s)): return True
        except RecursionError:
            pass
        except KernelError:
            pass
        self.restore(s0)
        return False

    def _unify(self, t, s, depth=0):
        if depth > 400: return False
        if t == s and not self.has_mvar(t): return True
        if t is s: return True
        tf, sf = get_app_fn(t), get_app_fn(s)
        tm = tf.k == 'mvar' and tf.a not in self.eassign and tf.a not in self.delayed
        sm = sf.k == 'mvar' and sf.a not in self.eassign and sf.a not in self.delayed
        if tm and sm and tf.a == sf.a and t == s: return True
        if tm and self.assign_pattern(t, s): return True
        if sm and self.assign_pattern(s, t): return True
        if tm or sm:
            # first-order approximation: ?m a1..an =?= g b1..bn
            if tm and not sm and self.fo_approx(t, s, depth): return True
            if sm and not tm and self.fo_approx(s, t, depth): return True
            if tm and sm:
                if self.fo_approx(t, s, depth): return True
            if self.reducible_only: return False
            # stuck: try reducing the other side
            if tm and not sm:
                s2 = self.whnf(s)
                if s2 is not s: return self._unify(t, s2, depth + 1)
            if sm and not tm:
                t2 = self.whnf(t)
                if t2 is not t: return self._unify(t2, s, depth + 1)
            return False
        k = t.k
        if k == s.k:
            if k == 'sort': return self.unify_level(t.a, s.a)
            if k in ('lam', 'pi'):
                ctx = []
                while t.k == k and s.k == k:
                    td, sd = instantiate(t.c, ctx), instantiate(s.c, ctx)
                    if not self._unify(self.inst(td), self.inst(sd), depth + 1): return False
                    ctx.append(self.tc.mk_local(t.a, self.inst(td), None, t.b))
                    t, s = t.d, s.d
                return self._unify(self.inst(instantiate(t, ctx)), self.inst(instantiate(s, ctx)), depth + 1)
            if k == 'lit': return t.a == s.a
        # proof irrelevance
        if t.k not in ('sort', 'pi', 'lam') and s.k not in ('sort', 'pi', 'lam'):
            try:
                tt = self.infer(t)
                if self.is_prop(tt):
                    st = self.infer(s)
                    return self._unify(tt, st, depth + 1)
            except ElabError:
                pass
        # same head constant application: try arguments first
        if t.k in ('app', 'const') and s.k in ('app', 'const'):
            tf, ta = get_app_fn_args(t); sf, sa = get_app_fn_args(s)
            if tf.k == 'const' and sf.k == 'const' and tf.a == sf.a and len(ta) == len(sa):
                st0 = self.save()
                if all(self.unify_level(a, b) for a, b in zip(tf.b, sf.b)) and \
                        all(self._unify(self.inst(a), self.inst(b), depth + 1) for a, b in zip(ta, sa)):
                    return True
                self.restore(st0)
            if tf.k == 'fvar' and sf.k == 'fvar' and tf.a == sf.a and len(ta) == len(sa):
                st0 = self.save()
                if all(self._unify(self.inst(a), self.inst(b), depth + 1) for a, b in zip(ta, sa)): return True
                self.restore(st0)
        # whnf_core (beta, iota, proj, let)
        t1, s1 = self.tc.whnf_core(t), self.tc.whnf_core(s)
        if t1 is not t or s1 is not s: return self._unify(self.inst(t1), self.inst(s1), depth + 1)
        # nat literals
        def value(e):                                     # (without unfolding, only what is built of numerals has a value)
            return None if self.reducible_only and not nat_closed(e) else self.tc.reduce_nat(e)
        n1, n2 = value(t), value(s)
        if n1 is not None or n2 is not None: return self._unify(n1 or t, n2 or s, depth + 1)
        r = self.tc.nat_succ_eq_meta(t, s, lambda a, b: self._unify(self.inst(a), self.inst(b), depth + 1))
        if r is not None: return r
        pt, ps = self.nat_pred(t), self.nat_pred(s)               # n + 1 and succ n
        if pt is not None and ps is not None: return self._unify(self.inst(pt), self.inst(ps), depth + 1)
        # lazy delta
        dt, ds = self.tc.delta_decl(t), self.tc.delta_decl(s)
        if self.reducible_only:
            # numerals (T.ofNat) are reducible, like Lean's OfNat instances; nothing else unfolds
            if dt is not None and not dt.name.endswith('.ofNat'): dt = None
            if ds is not None and not ds.name.endswith('.ofNat'): ds = None
        if self.reducible_only and (dt is not None or ds is not None):
            # a numeral: evaluate it fully (its definition is a recursor application)
            if dt is not None: return self._unify(self.tc.whnf(t), s, depth + 1)
            return self._unify(t, self.tc.whnf(s), depth + 1)
        if dt is not None or ds is not None:
            ht = (dt.height if dt.kind == 'defn' else 0) if dt else -1
            hs = (ds.height if ds.kind == 'defn' else 0) if ds else -1
            if ht >= hs and dt is not None:
                if ht == hs: return self._unify(self.tc.unfold_definition(t), self.tc.unfold_definition(s), depth + 1)
                return self._unify(self.tc.unfold_definition(t), s, depth + 1)
            return self._unify(t, self.tc.unfold_definition(s), depth + 1)
        if t.k == 'const' and s.k == 'const':
            return t.a == s.a and all(self.unify_level(a, b) for a, b in zip(t.b, s.b))
        if t.k == 'fvar' and s.k == 'fvar': return t.a == s.a
        if t.k == 'proj' and s.k == 'proj': return t.b == s.b and self._unify(t.c, s.c, depth + 1)
        if t.k == 'app' and s.k == 'app':
            tf, ta = get_app_fn_args(t); sf, sa = get_app_fn_args(s)
            if len(ta) == len(sa) and self._unify(tf, sf, depth + 1) and \
                    all(self._unify(self.inst(a), self.inst(b), depth + 1) for a, b in zip(ta, sa)):
                return True
        # eta
        if t.k == 'lam' and s.k != 'lam': return self.eta(t, s, depth)
        if s.k == 'lam' and t.k != 'lam': return self.eta(s, t, depth)
        # structure eta and unit-like
        try:
            if self.tc.try_eta_struct(t, s) or self.tc.try_eta_struct(s, t): return True
            if self.tc.def_eq_unit_like(t, s): return True
        except (KernelError, ElabError):
            pass
        return False

    def nat_pred(self, x):
        if x.k == 'lit': return lit(x.a - 1) if x.a else None
        f, a = get_app_fn_args(x)
        if f.k != 'const': return None
        if f.a == 'Nat.succ' and len(a) == 1: return a[0]
        if f.a == 'Nat.add' and len(a) == 2:
            n = self.inst(a[1])                                      # (only n + a numeral, as in Lean: a + succ b is no offset)
            if n.k == 'lit' and n.a: return a[0] if n.a == 1 else apps(f, a[0], lit(n.a - 1))
        return None

    def eta(self, t, s, depth):
        st = self.whnf(self.infer(s))
        if st.k != 'pi': return False
        return self._unify(t, lam(st.a, st.c, app(lift(s, 1), bvar(0)), st.b), depth + 1)

    def fo_approx(self, t, s, depth):
        tf, ta = get_app_fn_args(t); sf, sa = get_app_fn_args(s)
        if not ta or len(sa) < len(ta): return False
        st0 = self.save()
        k = len(sa) - len(ta)
        if self._unify(tf, apps(sf, *sa[:k]), depth + 1) and \
                all(self._unify(self.inst(a), self.inst(b), depth + 1) for a, b in zip(ta, sa[k:])):
            return True
        self.restore(st0)
        return False

    def assign_pattern(self, t, s):
        """?m x1..xn := s when xi are distinct fvars (Miller pattern)"""
        m, args = get_app_fn_args(t)
        ctx = self.mctx(m.a)
        ctx_ids = {f.a for f in ctx}
        if any(a.k != 'fvar' for a in args): return False
        ids = [a.a for a in args]
        if len(set(ids)) != len(ids) or any(i in ctx_ids for i in ids): return False
        s = self.inst(s)
        # occurs check and scope check
        bad = []
        def chk(x):
            if x.k == 'mvar':
                if x.a == m.a: bad.append(1)
                return False
            if x.k == 'fvar' and x.a not in ctx_ids and x.a not in ids:
                v = self.tc.lctx.get(x.a)
                if v is None or v[2] is None: bad.append(1)
            return False
        find(s, chk)
        if bad: return False
        val = abstract(s, list(args))
        for a in reversed(args):
            n, ty, _, bi = self.tc.lctx[a.a]
            val = lam(n, abstract(self.inst(ty), list(args[:args.index(a)])), val, bi)
        # the assigned value must have the mvar's type
        self.eassign[m.a] = val
        try:
            vt = self.infer(val)
            if not self._unify(self.inst(vt), self.mtype(m.a)):
                del self.eassign[m.a]; return False
        except ElabError:
            del self.eassign[m.a]; return False
        return True

    def assign(self, m, v):
        self.eassign[m.a] = v


def _lvl_occurs(i, l):
    k = l[0]
    if k == 'lmvar': return l[1] == i
    if k == 'succ': return _lvl_occurs(i, l[1])
    if k in ('max', 'imax'): return _lvl_occurs(i, l[1]) or _lvl_occurs(i, l[2])
    return False


def _lvl_mvar_in(x):
    if x.k == 'sort': return level_has_mvar(x.a)
    return any(level_has_mvar(l) for l in x.b)


def _has_lmvar_expr(e):
    return e.lp
