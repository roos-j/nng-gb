"""Kernel expressions (locally nameless: de Bruijn bound vars, named free vars)."""
from . import level as L

BI_DEFAULT, BI_IMPLICIT, BI_INST, BI_STRICT = 0, 1, 2, 3


class Expr:
    __slots__ = ('k', 'a', 'b', 'c', 'd', 'lbr', 'h', 'fv', 'lp')

    def __init__(self, k, a=None, b=None, c=None, d=None):
        self.k, self.a, self.b, self.c, self.d = k, a, b, c, d
        if k == 'bvar': lbr, fv, lp = a + 1, False, False
        elif k == 'fvar': lbr, fv, lp = 0, True, False
        elif k == 'sort': lbr, fv, lp = 0, False, bool(L.params_of(a))
        elif k == 'const': lbr, fv, lp = 0, False, any(L.params_of(x) for x in b)
        elif k == 'lit': lbr, fv, lp = 0, False, False
        elif k == 'app': lbr, fv, lp = max(a.lbr, b.lbr), a.fv or b.fv, a.lp or b.lp
        elif k in ('lam', 'pi'):       # a=name b=binfo c=type d=body
            lbr, fv, lp = max(c.lbr, d.lbr - 1, 0), c.fv or d.fv, c.lp or d.lp
        elif k == 'let':               # a=name b=type c=value d=body
            lbr, fv, lp = max(b.lbr, c.lbr, d.lbr - 1, 0), b.fv or c.fv or d.fv, b.lp or c.lp or d.lp
        elif k == 'proj':              # a=struct name b=idx c=expr
            lbr, fv, lp = c.lbr, c.fv, c.lp
        elif k == 'mvar':              # elaborator only
            lbr, fv, lp = 0, True, False
        else: raise ValueError(k)
        self.lbr, self.fv, self.lp = lbr, fv, lp
        def hh(x): return x.h if isinstance(x, Expr) else hash(x)
        if k in ('lam', 'pi'): self.h = hash((k, c.h, d.h))
        elif k == 'let': self.h = hash((k, b.h, c.h, d.h))
        else: self.h = hash((k, hh(a), hh(b), hh(c)))

    def __hash__(self): return self.h

    def __eq__(self, o):            # structural (binder names/infos ignored), pointer-fast via interning
        if self is o: return True
        if not isinstance(o, Expr) or self.k != o.k: return False
        k = self.k
        if k in ('lam', 'pi'): return self.c == o.c and self.d == o.d
        if k == 'let': return self.b == o.b and self.c == o.c and self.d == o.d
        return self.a == o.a and self.b == o.b and self.c == o.c

    def __repr__(self): return show(self)


_intern = {}


def mk(k, a=None, b=None, c=None, d=None):
    key = (k, a if not isinstance(a, Expr) else id(a), b if not isinstance(b, Expr) else id(b),
           c if not isinstance(c, Expr) else id(c), d if not isinstance(d, Expr) else id(d))
    e = _intern.get(key)
    if e is None:
        e = Expr(k, a, b, c, d)
        _intern[key] = e
    return e


def bvar(i): return mk('bvar', i)
def fvar(n): return mk('fvar', n)
def sort(l): return mk('sort', l)
def const(n, ls=()): return mk('const', n, tuple(ls))
def app(f, x): return mk('app', f, x)
def lam(n, t, body, bi=BI_DEFAULT): return mk('lam', n, bi, t, body)
def pi(n, t, body, bi=BI_DEFAULT): return mk('pi', n, bi, t, body)
def let(n, t, v, body): return mk('let', n, t, v, body)
def lit(n): return mk('lit', n)
def proj(s, i, e): return mk('proj', s, i, e)
def mvar(n): return mk('mvar', n)

PROP = sort(L.ZERO)
TYPE = sort(L.succ(L.ZERO))


def apps(f, *xs):
    for x in xs: f = app(f, x)
    return f


def get_app_fn(e):
    while e.k == 'app': e = e.a
    return e


def get_app_args(e):
    args = []
    while e.k == 'app': args.append(e.b); e = e.a
    args.reverse()
    return args


def get_app_fn_args(e):
    args = []
    while e.k == 'app': args.append(e.b); e = e.a
    args.reverse()
    return e, args


def get_app_num_args(e):
    n = 0
    while e.k == 'app': n += 1; e = e.a
    return n


# ---------------------------------------------------------------- substitution
def lift(e, n, s=0):
    """add n to loose bvars >= s"""
    if n == 0 or e.lbr <= s: return e
    k = e.k
    if k == 'bvar': return bvar(e.a + n) if e.a >= s else e
    if k == 'app': return app(lift(e.a, n, s), lift(e.b, n, s))
    if k in ('lam', 'pi'): return mk(k, e.a, e.b, lift(e.c, n, s), lift(e.d, n, s + 1))
    if k == 'let': return let(e.a, lift(e.b, n, s), lift(e.c, n, s), lift(e.d, n, s + 1))
    if k == 'proj': return proj(e.a, e.b, lift(e.c, n, s))
    return e


def instantiate(e, subst, s=0):
    """replace bvar s+i by subst[-1-i] ... i.e. instantiate(body, [v]) replaces bvar 0 by v.
    subst is a list; bvar(s + j) for j < len(subst) gets subst[len-1-j] lifted by s."""
    n = len(subst)
    if n == 0 or e.lbr <= s: return e
    k = e.k
    if k == 'bvar':
        i = e.a
        if i < s: return e
        if i - s < n: return lift(subst[n - 1 - (i - s)], s)
        return bvar(i - n)
    if k == 'app': return app(instantiate(e.a, subst, s), instantiate(e.b, subst, s))
    if k in ('lam', 'pi'): return mk(k, e.a, e.b, instantiate(e.c, subst, s), instantiate(e.d, subst, s + 1))
    if k == 'let': return let(e.a, instantiate(e.b, subst, s), instantiate(e.c, subst, s), instantiate(e.d, subst, s + 1))
    if k == 'proj': return proj(e.a, e.b, instantiate(e.c, subst, s))
    return e


def inst1(body, v): return instantiate(body, [v])


def abstract(e, fvars, s=0):
    """replace fvars[i] by bvar so that the last fvar becomes bvar 0 (at depth s)"""
    if not e.fv or not fvars: return e
    k = e.k
    if k == 'fvar':
        n = len(fvars)
        for i in range(n - 1, -1, -1):
            if fvars[i] is e or fvars[i].a == e.a: return bvar(s + n - 1 - i)
        return e
    if k == 'app': return app(abstract(e.a, fvars, s), abstract(e.b, fvars, s))
    if k in ('lam', 'pi'): return mk(k, e.a, e.b, abstract(e.c, fvars, s), abstract(e.d, fvars, s + 1))
    if k == 'let': return let(e.a, abstract(e.b, fvars, s), abstract(e.c, fvars, s), abstract(e.d, fvars, s + 1))
    if k == 'proj': return proj(e.a, e.b, abstract(e.c, fvars, s))
    return e


def instantiate_lparams(e, ps, ls):
    if not e.lp or not ps: return e
    k = e.k
    if k == 'sort': return sort(L.instantiate(e.a, ps, ls))
    if k == 'const': return const(e.a, [L.instantiate(x, ps, ls) for x in e.b])
    if k == 'app': return app(instantiate_lparams(e.a, ps, ls), instantiate_lparams(e.b, ps, ls))
    if k in ('lam', 'pi'): return mk(k, e.a, e.b, instantiate_lparams(e.c, ps, ls), instantiate_lparams(e.d, ps, ls))
    if k == 'let': return let(e.a, instantiate_lparams(e.b, ps, ls), instantiate_lparams(e.c, ps, ls), instantiate_lparams(e.d, ps, ls))
    if k == 'proj': return proj(e.a, e.b, instantiate_lparams(e.c, ps, ls))
    return e


def has_loose_bvar(e, i):
    if e.lbr <= i: return False
    k = e.k
    if k == 'bvar': return e.a == i
    if k == 'app': return has_loose_bvar(e.a, i) or has_loose_bvar(e.b, i)
    if k in ('lam', 'pi'): return has_loose_bvar(e.c, i) or has_loose_bvar(e.d, i + 1)
    if k == 'let': return has_loose_bvar(e.b, i) or has_loose_bvar(e.c, i) or has_loose_bvar(e.d, i + 1)
    if k == 'proj': return has_loose_bvar(e.c, i)
    return False


def lower_loose(e, s, n):
    """lower loose bvars >= s by n (caller ensures bvars in [s-n, s) are absent)"""
    if e.lbr <= s: return e
    k = e.k
    if k == 'bvar': return bvar(e.a - n) if e.a >= s else e
    if k == 'app': return app(lower_loose(e.a, s, n), lower_loose(e.b, s, n))
    if k in ('lam', 'pi'): return mk(k, e.a, e.b, lower_loose(e.c, s, n), lower_loose(e.d, s + 1, n))
    if k == 'let': return let(e.a, lower_loose(e.b, s, n), lower_loose(e.c, s, n), lower_loose(e.d, s + 1, n))
    if k == 'proj': return proj(e.a, e.b, lower_loose(e.c, s, n))
    return e


def find(e, pred):
    """does some subterm satisfy pred (pred(e) gets the subterm)"""
    if pred(e): return True
    k = e.k
    if k == 'app': return find(e.a, pred) or find(e.b, pred)
    if k in ('lam', 'pi'): return find(e.c, pred) or find(e.d, pred)
    if k == 'let': return find(e.b, pred) or find(e.c, pred) or find(e.d, pred)
    if k == 'proj': return find(e.c, pred)
    return False


def replace(e, f):
    """f(e) returns a replacement or None to recurse"""
    r = f(e)
    if r is not None: return r
    k = e.k
    if k == 'app': return app(replace(e.a, f), replace(e.b, f))
    if k in ('lam', 'pi'): return mk(k, e.a, e.b, replace(e.c, f), replace(e.d, f))
    if k == 'let': return let(e.a, replace(e.b, f), replace(e.c, f), replace(e.d, f))
    if k == 'proj': return proj(e.a, e.b, replace(e.c, f))
    return e


def has_const(e, names):
    return find(e, lambda x: x.k == 'const' and x.a in names)


# ---------------------------------------------------------------- display
def show(e, names=None, depth=0):
    names = names or []
    k = e.k
    if depth > 40: return '…'
    if k == 'bvar': return names[-1 - e.a] if e.a < len(names) else '#%d' % e.a
    if k == 'fvar': return str(e.a)
    if k == 'mvar': return '?' + str(e.a)
    if k == 'sort':
        l = L.simp(e.a)
        if l == L.ZERO: return 'Prop'
        b, n = L.to_offset(l)
        if b == L.ZERO and n == 1: return 'Type'
        if n >= 1: return 'Type %s' % L.show(L.of_nat(n - 1) if b == L.ZERO else _pred(l))
        return 'Sort %s' % L.show(l)
    if k == 'const': return e.a
    if k == 'lit': return str(e.a)
    if k == 'app':
        f, args = get_app_fn_args(e)
        return '(' + ' '.join([show(f, names, depth + 1)] + [show(x, names, depth + 1) for x in args]) + ')'
    if k == 'lam': return '(fun %s => %s)' % (e.a, show(e.d, names + [e.a], depth + 1))
    if k == 'pi':
        if not has_loose_bvar(e.d, 0): return '(%s -> %s)' % (show(e.c, names, depth + 1), show(e.d, names + ['_'], depth + 1))
        br = '{}' if e.b == BI_IMPLICIT else '()'
        return '(%s%s : %s%s -> %s)' % (br[0], e.a, show(e.c, names, depth + 1), br[1], show(e.d, names + [e.a], depth + 1))
    if k == 'let': return '(let %s := %s; %s)' % (e.a, show(e.c, names, depth + 1), show(e.d, names + [e.a], depth + 1))
    if k == 'proj': return '%s.%d' % (show(e.c, names, depth + 1), e.b + 1)
    return '?'


def _pred(l):
    b, n = L.to_offset(l)
    for _ in range(n - 1): b = L.succ(b)
    return b


def head_beta(e):
    """reduce beta-redexes at the head (and under leading binders' bodies of pis: no)"""
    while True:
        f, args = get_app_fn_args(e)
        if f.k != 'lam' or not args: return e
        i = 0
        while f.k == 'lam' and i < len(args): f = f.d; i += 1
        e = apps(instantiate(f, args[:i]), *args[i:])
