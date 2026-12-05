"""Pretty printer: kernel terms back to Lean-like text (notation, numerals, hidden implicits)."""
from . import level as L
from .expr import *
from .kernel import get_app_fn_args

PREC_ARROW = 25


def pp(el, e, prec=0, names=None):
    return _pp(el, e, prec, list(names or []), 0)


def _fresh(names, n):
    if n in ('_', 'a') and False: pass
    base = n if n and n != '_' else 'x'
    if base not in names: return base
    i = 1
    while '%s_%d' % (base, i) in names: i += 1
    return '%s_%d' % (base, i)


def _name_of_fvar(el, f):
    v = el.tc.lctx.get(f.a)
    return v[0] if v else str(f.a)


def _infix_of(el, fname):
    for tok, alts in el.s.notations.infix.items():
        for assoc, p, fn in alts:
            if fn == fname: return tok, assoc, p
    return None


def _prefix_of(el, fname):
    for tok, alts in el.s.notations.prefix.items():
        for p, fn in alts:
            if fn == fname: return tok, p
    return None


def _explicit_args(el, f, args):
    """drop implicit arguments according to the function's type"""
    try:
        t = el.m.infer(f)
    except Exception:
        return args
    out = []
    for a in args:
        t = el.m.inst(t)
        if t.k != 'pi':
            try: t = el.m.whnf(t)
            except Exception: pass
        if t.k == 'pi':
            if t.b == BI_DEFAULT: out.append(a)
            t = inst1(t.d, a)
        else:
            out.append(a)
    return out


def _pp(el, e, prec, names, depth):
    if depth > 60: return '…'
    k = e.k
    par = lambda s, p: '(' + s + ')' if p < prec else s
    if k == 'bvar': return names[-1 - e.a] if e.a < len(names) else '#%d' % e.a
    if k == 'fvar': return _name_of_fvar(el, e)
    if k == 'mvar':
        d = el.m.mdecls.get(e.a, {})
        return '?' + (d.get('name') or 'm')
    if k == 'lit': return str(e.a)
    if k == 'sort':
        l = L.simp(el.m.inst_level(e.a))
        if l == L.ZERO: return 'Prop'
        b, n = L.to_offset(l)
        if b == L.ZERO and n == 1: return 'Type'
        if n >= 1:
            inner = L.show(_dec(l))
            return par('Type ' + (inner if ' ' not in inner else '(' + inner + ')'), 1024)
        s = L.show(l)
        return par('Sort ' + (s if ' ' not in s else '(' + s + ')'), 1024)
    if k == 'const':
        return _short(el, e.a)
    if k == 'proj':
        return _pp(el, e.c, 1024, names, depth + 1) + '.' + str(e.b + 1)
    if k == 'lam':
        bs = []
        while e.k == 'lam':
            n = _fresh(names, e.a)
            bs.append('(%s : %s)' % (n, _pp(el, e.c, 0, names, depth + 1)) if e.b == BI_DEFAULT else '{%s : %s}' % (n, _pp(el, e.c, 0, names, depth + 1)))
            names = names + [n]
            e = e.d
        return par('fun %s => %s' % (' '.join(bs), _pp(el, e, 0, names, depth + 1)), 0)
    if k == 'pi':
        if not has_loose_bvar(e.d, 0):
            a = _pp(el, e.c, PREC_ARROW + 1, names, depth + 1)
            b = _pp(el, e.d, PREC_ARROW, names + ['_'], depth + 1)
            return par('%s → %s' % (a, b), PREC_ARROW)
        groups = []
        while e.k == 'pi' and has_loose_bvar(e.d, 0):
            n = _fresh(names, e.a)
            ty = _pp(el, e.c, 0, names, depth + 1)
            if groups and groups[-1][1] == ty and groups[-1][2] == e.b: groups[-1][0].append(n)
            else: groups.append(([n], ty, e.b))
            names = names + [n]
            e = e.d
        bs = []
        for ns, ty, bi in groups:
            bs.append(('{%s : %s}' if bi == BI_IMPLICIT else '(%s : %s)') % (' '.join(ns), ty))
        if len(groups) == 1 and groups[0][2] == BI_DEFAULT:
            s = '∀ %s : %s, %s' % (' '.join(groups[0][0]), groups[0][1], _pp(el, e, 0, names, depth + 1))
        else:
            s = '∀ %s, %s' % (' '.join(bs), _pp(el, e, 0, names, depth + 1))
        return par(s, 0)
    if k == 'let':
        n = _fresh(names, e.a)
        return par('let %s := %s; %s' % (n, _pp(el, e.c, 0, names, depth + 1), _pp(el, e.d, 0, names + [n], depth + 1)), 0)
    if k == 'app':
        f, args = get_app_fn_args(e)
        if f.k == 'const':
            fn = f.a
            # numerals T.ofNat n
            if fn.endswith('.ofNat') and len(args) == 1 and args[0].k == 'lit': return str(args[0].a)
            if fn == 'Exists' and len(args) == 2 and args[1].k == 'lam':
                lmb = args[1]
                n = _fresh(names, lmb.a)
                return par('∃ %s, %s' % (n, _pp(el, lmb.d, 0, names + [n], depth + 1)), 0)
            ex = _explicit_args(el, f, args)
            inf = _infix_of(el, fn)
            if inf and len(ex) == 2:
                tok, assoc, p = inf
                lp = p if assoc == 'infixl' else p + 1
                rp = p if assoc == 'infixr' else p + 1
                return par('%s %s %s' % (_pp(el, ex[0], lp, names, depth + 1), tok, _pp(el, ex[1], rp, names, depth + 1)), p)
            pre = _prefix_of(el, fn)
            if pre and len(ex) == 1:
                tok, p = pre
                return par('%s%s' % (tok, _pp(el, ex[0], p, names, depth + 1)), p)
            if not ex: return _short(el, fn)
            return par(' '.join([_short(el, fn)] + [_pp(el, a, 1024, names, depth + 1) for a in ex]), 1023)
        if f.k == 'lam':
            return par(' '.join([_pp(el, f, 1024, names, depth + 1)] + [_pp(el, a, 1024, names, depth + 1) for a in args]), 1023)
        ex = _explicit_args(el, f, args) if f.k == 'fvar' else args
        if not ex: return _pp(el, f, prec, names, depth + 1)
        return par(' '.join([_pp(el, f, 1024, names, depth + 1)] + [_pp(el, a, 1024, names, depth + 1) for a in ex]), 1023)
    return '?'


def _dec(l):
    b, n = L.to_offset(l)
    for _ in range(n - 1): b = L.succ(b)
    return b


def _short(el, n):
    """shortest name that resolves to n in the current scope"""
    parts = n.split('.')
    for i in range(len(parts) - 1, -1, -1):
        cand = '.'.join(parts[i:])
        if el.lookup_local(cand) is None and el.s.resolve_const(cand) == n: return cand
    return n


def pp_decl(el, d, full=False):
    t = pp(el, d.type)
    kw = {'thm': 'theorem', 'defn': 'def', 'axiom': 'axiom', 'induct': 'inductive', 'ctor': 'constructor',
          'rec': 'recursor', 'quot': 'axiom'}.get(d.kind, d.kind)
    s = '%s : %s' % (d.name, t)
    if full: s = kw + ' ' + s
    return s
