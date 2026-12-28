"""tauto, decide, simp, and the game's by_cases, contrapose, strong_induction, apply ... at. They build proof terms from theorems of the Prelude, without the
elaborator (on the Game Boy that is what takes the time)."""
from . import level as L
from .expr import *
from .kernel import get_app_fn_args
from .meta import ElabError
from .tactic import TacticError, replace_hyp, close_with, sort_level

TRUE, FALSE = const('True'), const('False')
def not_(p): return app(const('Not'), p)


def view(st, t):
    """a proposition as tauto sees it: (kind, parts)"""
    t = st.m.inst(t)
    f, a = get_app_fn_args(t)
    if f.k == 'const':
        if f.a == 'Not': return 'not', a[0]
        if f.a == 'Ne': return 'not', apps(const('Eq', f.b), *a)
        if f.a in ('And', 'Or', 'Iff', 'True', 'False'): return (f.a, *a)
        if f.a == 'Eq': return ('Eq', f.b, *a)
    if t.k == 'pi' and not has_loose_bvar(t.d, 0) and st.m.is_prop(t.c):
        return ('not', t.c) if t.d == FALSE else ('imp', t.c, t.d)
    return ('atom',)


# ======================================================================== numbers
OPS = {'MyNat.add': ('MyNat.ofNat_add', 'Nat.add', lambda a, b: a + b), 'MyNat.mul': ('MyNat.ofNat_mul', 'Nat.mul', lambda a, b: a * b),
       'MyNat.pow': ('MyNat.ofNat_pow', 'Nat.pow', lambda a, b: a ** b)}
MN = const('MyNat')
L1 = L.succ(L.ZERO)
def num(n): return app(const('MyNat.ofNat'), lit(n))


def value(st, e):
    """a number without variables: (n, a proof of e = n or None if it says n itself)"""
    e = st.m.inst(e)
    f, a = get_app_fn_args(e)
    if f.k != 'const': return None
    if f.a == 'MyNat.zero': return 0, apps(const('Eq.refl', [L1]), MN, num(0))
    if f.a == 'MyNat.ofNat' and a[0].k == 'lit': return a[0].a, None
    if f.a == 'MyNat.succ':
        r = value(st, a[0])
        if r is None: return None
        n, p = r
        # succ (ofNat n) is ofNat (n + 1) by definition
        q = apps(const('Eq.refl', [L1]), MN, num(n + 1))
        if p is not None: q = apps(const('congrArg', [L1, L1]), MN, MN, a[0], num(n), const('MyNat.succ'), p)
        return n + 1, q
    if f.a in OPS and len(a) == 2:
        x, y = value(st, a[0]), value(st, a[1])
        if x is None or y is None: return None
        thm, _, op = OPS[f.a]
        if f.a == 'MyNat.pow' and y[0] > 64: return None
        n = op(x[0], y[0])
        if n.bit_length() > 200: return None
        q = apps(const(thm), lit(x[0]), lit(y[0]))
        for (z, p), i in ((y, 1), (x, 0)):
            if p is None: continue
            # e = f x y: one side after the other
            if i == 1: fn, l, r = app(f, num(x[0])), a[1], num(z)
            else: fn, l, r = lam('x', MN, apps(f, bvar(0), a[1])), a[0], num(z)
            c = apps(const('congrArg', [L1, L1]), MN, MN, l, r, fn, p)
            left = apps(f, num(x[0]) if i == 1 else a[0], a[1]); mid = apps(f, num(x[0]), num(y[0])) if i == 1 else apps(f, num(x[0]), a[1])
            q = apps(const('Eq.trans', [L1]), MN, left, mid, num(n), c, q)
        return n, q
    return None


def eq_num(st, args):
    """a = b of numbers: ('yes', proof) or ('no', a proof of its negation) or None"""
    ty = st.m.inst(args[0])
    if ty == const('Nat'):
        a, b = st.m.whnf(args[1]), st.m.whnf(args[2])
        if a.k != 'lit' or b.k != 'lit': return None
        if a.a == b.a: return 'yes', apps(const('Eq.refl', [L1]), ty, args[1])
        return 'no', apps(const('Nat.ne_of_beq'), args[1], args[2], apps(const('Eq.refl', [L1]), const('Bool'), const('Bool.false')))
    if ty != MN: return None
    x, y = value(st, args[1]), value(st, args[2])
    if x is None or y is None: return None
    refl = lambda e, n, p: p if p is not None else apps(const('Eq.refl', [L1]), MN, e)
    p, q = refl(args[1], *x), refl(args[2], *y)
    X, Y = num(x[0]), num(y[0])
    qs = apps(const('Eq.symm', [L1]), MN, args[2], Y, q)
    if x[0] == y[0]: return 'yes', apps(const('Eq.trans', [L1]), MN, args[1], Y, args[2], p, qs)
    ne = apps(const('MyNat.ofNat_ne'), lit(x[0]), lit(y[0]), apps(const('Eq.refl', [L1]), const('Bool'), const('Bool.false')))
    if x[1] is None and y[1] is None: return 'no', ne
    ps = apps(const('Eq.symm', [L1]), MN, args[1], X, p)
    h = bvar(0)
    chain = apps(const('Eq.trans', [L1]), MN, X, args[1], Y, ps, apps(const('Eq.trans', [L1]), MN, args[1], args[2], Y, h, q))
    return 'no', lam('h', apps(const('Eq', [L1]), MN, args[1], args[2]), app(ne, chain))


def t_decide(st, tac):
    g = st.main(); t = st.gtype(g); v = view(st, t)
    if v[0] == 'Eq':
        r = eq_num(st, v[2:])
        if r and r[0] == 'yes': close_with(st, g, r[1]); st.replace_main([]); return
    if v[0] == 'not':
        w = view(st, v[1])
        if w[0] == 'Eq':
            r = eq_num(st, w[2:])
            if r and r[0] == 'no': close_with(st, g, r[1]); st.replace_main([]); return
    if v[0] == 'True': close_with(st, g, const('True.intro')); st.replace_main([]); return
    raise TacticError('decide failed: = and ≠ between numbers without variables only\n  %s' % st.el.show(t))


# ======================================================================== tauto
class Tauto:
    """a tableau: from the hypotheses (proof, statement) a proof of False. Everything that does not branch first; each hypothesis is used up once"""
    def __init__(self, st): self.st, self.steps = st, 0

    def same(self, a, b):
        if a == b: return True
        m = self.st.m
        if get_app_fn(a) != get_app_fn(b) or get_app_fn(a).k != 'const': return False
        s0 = m.save(); m.reducible_only += 1
        try: ok = m.unify(a, b)
        finally: m.reducible_only -= 1
        if not ok: m.restore(s0)
        return ok

    def fit(self, h, t, p):
        """h : t proves p as it stands, or turned round (a = b for b = a)"""
        if self.same(t, p): return h
        f, a = get_app_fn_args(t); g, b = get_app_fn_args(p)
        if f.k == g.k == 'const' and f.a == g.a == 'Eq' and self.same(a[1], b[2]) and self.same(a[2], b[1]): return apps(const('Eq.symm', f.b), *a, h)
        return None

    def local(self, name, t): return self.st.el.tc.mk_local(name, t)
    def bind(self, f, t, body): return lam('h', t, abstract(body, [f]))

    def clash(self, h, t):
        """h : t contradicts itself"""
        st = self.st; v = view(st, t)
        if v[0] == 'False': return h
        if v[0] == 'not':
            w = view(st, v[1])
            if w[0] == 'True': return app(h, const('True.intro'))
            if w[0] == 'Eq':
                if self.same(w[3], w[4]): return app(h, apps(const('Eq.refl', w[1]), w[2], w[3]))
                r = eq_num(st, w[2:])
                if r and r[0] == 'yes': return app(h, r[1])
        if v[0] == 'Eq':
            r = eq_num(st, v[2:])
            if r and r[0] == 'no': return app(r[1], h)
            from .tactic import no_confusion_false
            a, b = get_app_fn(st.m.inst(v[3])), get_app_fn(st.m.inst(v[4]))
            if a.k == b.k == 'const' and (a.a.endswith('.succ') or b.a.endswith('.succ')): return no_confusion_false(st, list(v[2:]), h)
        return None

    def against(self, hyps, h, t):
        """h : t contradicts one of the others"""
        st = self.st; v = view(st, t)
        for h2, t2 in hyps:
            w = view(st, t2)
            p = self.fit(h2, t2, v[1]) if v[0] == 'not' else None
            if p is not None: return app(h, p)
            p = self.fit(h, t, w[1]) if w[0] == 'not' else None
            if p is not None: return app(h2, p)
        return None

    def false(self, new, hyps, branch):
        """new: not looked at yet; hyps: done, for comparing; branch: what splits, kept for later"""
        st = self.st
        self.steps += 1
        if self.steps > 200: raise TacticError('tauto: too many cases')
        new, hyps, branch = list(new), list(hyps), list(branch)
        while new:
            h, t = new.pop(0)
            t = st.m.inst(t)
            r = self.clash(h, t) or self.against(hyps, h, t)
            if r is not None: return r
            v = view(st, t); k = v[0]
            if k == 'And':
                new = [(apps(const('And.left'), v[1], v[2], h), v[1]), (apps(const('And.right'), v[1], v[2], h), v[2])] + new; continue
            if k == 'Iff':
                new = [(apps(const('Iff.mp'), v[1], v[2], h), pi('a', v[1], v[2])), (apps(const('Iff.mpr'), v[1], v[2], h), pi('a', v[2], v[1]))] + new; continue
            if k == 'True': continue
            if k == 'not':
                w = view(st, v[1])
                if w[0] == 'not': new.insert(0, (apps(const('Classical.byContradiction'), w[1], h), w[1])); continue
                if w[0] == 'Or':
                    a, b = w[1], w[2]
                    new = [(lam('h', a, app(h, apps(const('Or.inl'), a, b, bvar(0)))), not_(a)), (lam('h', b, app(h, apps(const('Or.inr'), a, b, bvar(0)))), not_(b))] + new; continue
                if w[0] == 'imp':
                    a, b = w[1], w[2]
                    new = [(apps(const('Tauto.not_imp'), a, b, h), a), (lam('h', b, app(h, lam('x', a, bvar(1)))), not_(b))] + new; continue
                if w[0] in ('And', 'Iff'): branch.append((h, t))
            if k in ('Or', 'imp'): branch.append((h, t))
            hyps.append((h, t))
        # one that is settled on one side first: it does not really split
        order = sorted(range(len(branch)), key=lambda i: 0 if self.unit(branch[i], hyps) else 1)
        if not order: raise TacticError('tauto failed')
        h, t = branch.pop(order[0]); v = view(st, t)
        hyps = [x for x in hyps if x[0] is not h]
        def side(p):
            f = self.local('h', p); return self.bind(f, p, self.false([(f, p)], hyps, branch))
        if v[0] == 'Or': return apps(const('Or.elim'), v[1], v[2], FALSE, h, side(v[1]), side(v[2]))
        if v[0] == 'imp': return apps(const('Tauto.imp'), v[1], v[2], FALSE, h, side(not_(v[1])), side(v[2]))
        w = view(st, v[1])
        if w[0] == 'And': return apps(const('Tauto.not_and'), w[1], w[2], FALSE, h, side(not_(w[1])), side(not_(w[2])))
        a, b = w[1], w[2]                     # not (a iff b): not (a -> b and b -> a)
        p, q = pi('a', a, b), pi('a', b, a)
        h2 = lam('h', apps(const('And'), p, q), app(h, apps(const('Iff.intro'), a, b, apps(const('And.left'), p, q, bvar(0)), apps(const('And.right'), p, q, bvar(0)))))
        return apps(const('Tauto.not_and'), p, q, FALSE, h2, side(not_(p)), side(not_(q)))

    def unit(self, x, hyps):
        st = self.st; v = view(st, x[1]); neg = lambda p: any((lambda w: w[0] == 'not' and w[1] == p)(view(st, t)) for _, t in hyps); pos = lambda p: any(t == p for _, t in hyps)
        if v[0] == 'Or': return neg(v[1]) or neg(v[2])
        if v[0] == 'imp': return pos(v[1]) or neg(v[2])
        if v[0] == 'not':
            w = view(st, v[1]); return w[0] == 'And' and (pos(w[1]) or pos(w[2]))
        return False

    def prove(self, hyps, t):
        """without the excluded middle as long as that goes"""
        st = self.st; t = st.m.inst(t); v = view(st, t)
        if v[0] == 'True': return const('True.intro')
        for h, p in hyps:
            q = self.fit(h, p, t)
            if q is not None: return q
        if v[0] == 'And': return apps(const('And.intro'), v[1], v[2], self.prove(hyps, v[1]), self.prove(hyps, v[2]))
        if v[0] == 'Iff': return apps(const('Iff.intro'), v[1], v[2], self.prove(hyps, pi('a', v[1], v[2])), self.prove(hyps, pi('a', v[2], v[1])))
        if v[0] in ('imp', 'not'):
            f = self.local('h', v[1]); r = self.prove(hyps + [(f, v[1])], v[2] if v[0] == 'imp' else FALSE); return self.bind(f, v[1], r)
        if v[0] == 'Eq':
            if self.same(v[3], v[4]): return apps(const('Eq.refl', v[1]), v[2], v[3])
            r = eq_num(st, v[2:])
            if r and r[0] == 'yes': return r[1]
        if v[0] == 'False': return self.false(hyps, [], [])
        f = self.local('h', not_(t))
        return apps(const('Classical.byContradiction'), t, self.bind(f, not_(t), self.false([(f, not_(t))] + hyps, [], [])))


def t_tauto(st, tac):
    g = st.main(); m = st.m
    hyps = [(f, st.ltype(f)) for f in st.ctx(g) if m.is_prop(st.ltype(f))]
    try: e = Tauto(st).prove(hyps, st.gtype(g))
    except RecursionError: raise TacticError('tauto: too deep')
    close_with(st, g, e); st.replace_main([])


# ======================================================================== simp
SIMP_SET = ['eq_self', 'ne_self', 'and_true', 'true_and', 'and_false', 'false_and', 'or_true', 'true_or', 'or_false', 'false_or', 'not_true', 'not_false',
            'MyNat.add_zero', 'MyNat.zero_add', 'Nat.add_zero', 'Nat.zero_add']
HEAD = {'add': 1, 'mul': 2, 'pow': 3, 'fact': 4, 'pred': 5, 'succ': 6}          # as in simp.py


class Rule:
    """thm (levels to be instantiated) : ∀ ..., l = r; perm: r is l with its variables in other places, sw the pair to compare"""
    def __init__(self, e, t, rev): self.e, self.t, self.rev = e, t, rev


class Simp:
    def __init__(self, st, g): self.st, self.m, self.g, self.n = st, st.m, g, 0; self.order = {f.a: i for i, f in enumerate(st.ctx(g))}

    def rule(self, e, rev):
        t = self.m.inst(self.m.infer(e)); n = 0; b = t
        while b.k == 'pi' and not (view(self.st, b)[0] == 'not'):
            n += 1; b = b.d
        f, a = get_app_fn_args(b)
        r = Rule(e, t, rev); r.n = n; r.kind = 'prop'; l = b; rh = None
        if f.k == 'const' and f.a in ('Eq', 'Iff') and len(a) >= 2: r.kind = f.a; l, rh = a[-2:]
        elif rev: raise TacticError('simp: an equation is needed after ←')
        if rev: l, rh = rh, l
        if r.kind == 'prop':
            v = view(self.st, b)
            if v[0] == 'not': r.kind = 'neg'; l = v[1]
        r.head = get_app_fn(l); r.l, r.r = l, rh
        r.sw = swap(l, rh) if rh is not None else None
        return r

    def match(self, r, e):
        """e = right side: (new, proof) or None"""
        h = get_app_fn(e)
        if h.k != r.head.k or (h.k in ('const', 'fvar') and h.a != r.head.a): return None
        m = self.m; s0 = m.save()
        if not level_mvars(r.e):                  # the usual case: compare the parts, without the unifier
            b = {}
            if not fits(r.l, e, b) or len(b) < r.n: return None
            args = [b[r.n - 1 - i] for i in range(r.n)]; p = apps(r.e, *args); t = r.t
            for x in args: t = inst1(t.d, x)
            new = {'prop': TRUE, 'neg': FALSE}.get(r.kind) or instantiate(r.r, args)
            return self.made(r, e, new, p, t, s0)
        p, t = r.e, r.t; ms = []
        for _ in range(r.n):
            x = m.new_mvar(t.c, self.st.ctx(self.g)); ms.append(x); p = app(p, x); t = inst1(t.d, x)
        f, a = get_app_fn_args(m.inst(t))
        if r.kind == 'prop': l, new = t, TRUE
        elif r.kind == 'neg': l, new = view(self.st, t)[1], FALSE
        else: l, new = (a[-1], a[-2]) if r.rev else (a[-2], a[-1])
        m.reducible_only += 1
        try: ok = m.unify(e, l)
        finally: m.reducible_only -= 1
        if not ok or not all(m.is_assigned(x) for x in ms): m.restore(s0); return None
        return self.made(r, e, m.inst(new), m.inst(p), m.inst(t), s0)

    def made(self, r, e, new, p, t, s0):
        m = self.m; f, a = get_app_fn_args(t)
        if new == e or r.sw is not None and not self.less(m.inst(sub_at(new, r.sw)), m.inst(sub_at(e, r.sw))): m.restore(s0); return None
        if r.kind == 'prop': p = apps(const('eq_true'), e, p)
        elif r.kind == 'neg': p = apps(const('eq_false'), e, p)
        else:
            if r.kind == 'Iff': p = apps(const('propext'), a[0], a[1], p); ty, lv = PROP, [L1]
            else: ty, lv = a[0], f.b
            if r.rev: p = apps(const('Eq.symm', lv), ty, m.inst(a[-2]), m.inst(a[-1]), p)
        return new, m.inst(p)

    def less(self, a, b):
        """Lean's order for swapping theorems (lt in simp.py)"""
        a, b = self.m.inst(a), self.m.inst(b)
        if a.k == 'fvar': return self.order.get(a.a, 99) < self.order.get(b.a, 99) if b.k == 'fvar' else True
        if b.k == 'fvar' or a == b: return False
        fa, xa = get_app_fn_args(a); fb, xb = get_app_fn_args(b)
        ha = HEAD.get(fa.a.split('.')[-1], 9) if fa.k == 'const' else 9; hb = HEAD.get(fb.a.split('.')[-1], 9) if fb.k == 'const' else 9
        if ha == 9: xa = []
        if hb == 9: xb = []
        for y in xb:
            if not self.less(y, a): return True
        for x in xa:
            if not self.less(x, b): return False
        if ha != hb: return ha < hb
        if ha == 9:
            va, vb = value(self.st, a), value(self.st, b); return bool(va and vb) and va[0] < vb[0]
        for x, y in zip(xa, xb):
            if self.less(x, y): return True
            if self.less(y, x): return False
        return False

    def go(self, e):
        """(e', a proof of e = e', or None if nothing changed)"""
        self.n += 1
        if self.n > 1500: raise TacticError('simp: too many steps')
        pf = None; new = e
        if e.k == 'app':
            f, args = get_app_fn_args(e); cur = f; ft = self.m.infer(f); cp = None; old = f
            for a in args:
                ft = ft if ft.k == 'pi' else self.m.whnf(ft)
                dep = has_loose_bvar(ft.d, 0) or a.k == 'sort' or a.lbr
                a2, p = (a, None) if dep else self.go(a)
                # old a = cur a2
                if cp is None and p is not None:
                    A, B = ft.c, ft.d; cp = apps(const('congrArg', [self.lv(A), self.lv(B)]), A, B, a, a2, cur, p)
                elif cp is not None:
                    A, B = ft.c, ft.d
                    if p is None: p = apps(const('Eq.refl', [self.lv(A)]), A, a)
                    cp = apps(const('congr', [self.lv(A), self.lv(B)]), A, B, old, cur, a, a2, cp, p)
                old, cur = app(old, a), app(cur, a2); ft = inst1(ft.d, a2)
            new, pf = cur, cp
        for r in self.rules:
            x = self.match(r, new)
            if x is None: continue
            y, p = x
            pf = self.trans(e, new, y, pf, p)
            z, q = self.go(y)
            return z, self.trans(e, y, z, pf, q)
        return new, pf

    def lv(self, t): return self.m.inst_level(self.m.whnf(self.m.infer(t)).a)
    def trans(self, a, b, c, p, q):
        if p is None: return q
        if q is None: return p
        t = self.m.infer(a); return apps(const('Eq.trans', [self.lv(t)]), t, a, b, c, p, q)


def level_mvars(e):
    from .meta import level_has_mvar
    return bool(find(e, lambda x: x.k == 'const' and any(level_has_mvar(l) for l in x.b)))
def fits(p, e, b):
    """e is p with something in the places of its variables"""
    if p.k == 'bvar': return b.setdefault(p.a, e) == e
    if p.k == 'app': return e.k == 'app' and fits(p.a, e.a, b) and fits(p.b, e.b, b)
    return p == e


def swap(l, r):
    """r is l with some variables in other places: the path to the first that differs, or None"""
    pairs = {}; path = []
    def walk(x, y, p):
        if x.k == 'bvar' and y.k == 'bvar':
            if pairs.setdefault(x.a, y.a) != y.a: return False
            if x.a != y.a and not path: path.append(p)
            return True
        if x.k == 'app' and y.k == 'app': return walk(x.a, y.a, p + (0,)) and walk(x.b, y.b, p + (1,))
        return x == y
    if not walk(l, r, ()) or len(set(pairs.values())) != len(pairs) or not path: return None
    return path[0]
def sub_at(e, p):
    for i in p: e = e.b if i else e.a
    return e


def simp_run(st, given, marked, loc):
    m, el = st.m, st.el; g = st.main()
    for hn in loc or ['⊢']:
        s = Simp(st, g); st.set_locals(g); s.rules = []
        for rev, stx in given:
            if stx[0] != 'ident' and stx[0] != 'app' and stx[0] != 'paren': raise TacticError('simp: a theorem or hypothesis is needed')
            e, _ = st.elab_in(g, stx, None, allow_new_goals=True) if stx[0] != 'ident' else (el.resolve(stx[1])[0], None)
            s.rules.append(s.rule(e, rev))
        for n in marked:
            if n in el.env: s.rules.append(s.rule(el.mk_const(n), False))
        h = None if hn == '⊢' else st.find_hyp(g, hn)
        t = m.inst(st.gtype(g) if h is None else st.ltype(h))
        t2, p = s.go(t)
        if p is None: raise TacticError('simp made no progress')
        p = m.inst(p)
        if h is None:
            if t2 == TRUE: close_with(st, g, apps(const('of_eq_true'), t, p)); g = None; break
            ng = st.new_goal(st.ctx(g), t2, st.tags.get(g.a))
            close_with(st, g, apps(const('Eq.mpr', [L.ZERO]), t, t2, p, ng)); g = ng
        else:
            pr = apps(const('Eq.mp', [L.ZERO]), t, t2, p, h)
            if t2 == FALSE: close_with(st, g, apps(const('False.elim', [sort_level(st, st.gtype(g))]), st.gtype(g), pr)); g = None; break
            g = replace_hyp(st, g, h, t2, pr)
    st.replace_main([g] if g is not None else [])


def t_simp(st, tac): simp_run(st, tac[1], SIMP_SET, tac[2])
AC = ['MyNat.add_assoc', 'MyNat.add_left_comm', 'MyNat.add_comm', 'Nat.add_assoc', 'Nat.add_left_comm', 'Nat.add_comm']
def t_simp_add(st, tac): simp_run(st, [], AC + ['eq_self'], tac[1])


# ======================================================================== by_cases, contrapose, strong_induction, apply ... at
def t_by_cases(st, tac):
    _, name, stx = tac; g = st.main(); st.set_locals(g)
    p = st.el.elab_type(stx); st.el.synthesize(); p = st.m.inst(p); t = st.gtype(g); out, args = [], []
    for q, tag in ((p, 'pos'), (not_(p), 'neg')):
        f = st.el.tc.mk_local(name, q); ng = st.new_goal(st.ctx(g) + [f], t, tag); out.append(ng); args.append(st.el.mk_binding([f], ng, 'lam'))
    close_with(st, g, apps(const('Or.elim'), p, not_(p), t, app(const('Classical.em'), p), *args)); st.replace_main(out)


def t_contrapose(st, tac):
    """h : P, goal Q  ->  h : not Q, goal not P; not (not A) is A"""
    g = st.main(); el = st.el; h = st.find_hyp(g, tac[1]); ht, t = st.ltype(h), st.gtype(g)
    vh, vt = view(st, ht), view(st, t)
    newh, newt = vt[1] if vt[0] == 'not' else not_(t), vh[1] if vh[0] == 'not' else not_(ht)
    ctx = [f for f in st.ctx(g) if f.a != h.a]
    if any(st._depends(f, h) for f in ctx): raise TacticError('contrapose: something depends on %s' % tac[1])
    f = el.tc.mk_local(tac[1], newh); ng = st.new_goal(ctx + [f], newt)
    inner = app(h, ng) if vh[0] == 'not' else app(ng, h)          # : False
    fn = el.mk_binding([f], inner, 'lam')
    close_with(st, g, fn if vt[0] == 'not' else apps(const('Classical.byContradiction'), t, fn)); st.replace_main([ng])


MINORS = {'MyNat.induction_on': [[], ['d', 'ih']], 'MyNat.cases_on': [[], ['d']], 'MyNat.strong_rec': [['n', 'ih']]}      # what each case brings


def beta_all(e):
    def go(x):
        if x.k == 'app' and get_app_fn(x).k == 'lam': return beta_all(head_beta(x))
        return None
    return replace(e, go)


def eliminate(st, g, x, thm, names, gen):
    """the goal through thm : {P : MyNat -> Prop} (n) (cases ...) : P n. What depends on x goes along"""
    el, m = st.el, st.m; ctx = st.ctx(g); gens = [st.find_hyp(g, n) for n in gen]; deps = []
    for f in ctx:
        if f.a != x.a and (f in gens or st._depends(f, x) or any(st._depends(f, d) for d in deps)): deps.append(f)
    keep = [f for f in ctx if f.a != x.a and f not in deps]
    motive = el.mk_binding([x], el.mk_binding(deps, st.gtype(g), 'pi'), 'lam')
    e = apps(const(thm), motive, x); t = m.infer(e); out = []; names = list(names)
    for bs in MINORS[thm]:
        t = m.inst(t); c = beta_all(t.c); fs = []
        for b in bs:
            n = names.pop(0) if names else None
            f = el.tc.mk_local(n or st.fresh_name(g, b), c.c); fs.append(f); c = inst1(c.d, f)
        ng = st.new_goal(keep + fs, c); cur = ng
        for d in deps: _, cur = st.intro1(cur, st.lname(d))
        e = app(e, el.mk_binding(fs, ng, 'lam')); out.append(cur); t = t.d
    close_with(st, g, apps(e, *deps)); return out


def t_strong(st, tac):
    g = st.main(); x = st.find_hyp(g, tac[1])
    if st.m.inst(st.ltype(x)) != MN or 'MyNat.strong_rec' not in st.el.env: raise TacticError('strong_induction: a number of the game is needed')
    st.replace_main(eliminate(st, g, x, 'MyNat.strong_rec', tac[2] or [tac[1]], []))


def apply_at(st, stx, hn):
    """h : P and f : ... → P → Q: h : Q"""
    g = st.main(); m = st.m; h = st.find_hyp(g, hn); ht = st.ltype(h); st.set_locals(g); n0 = set(m.mdecls)
    e, _ = st.elab_in(g, stx, None, allow_new_goals=True); t = m.inst(m.infer(e)); ms = []
    for _ in range(12):
        t = m.inst(t)
        if t.k != 'pi': t = m.whnf(t)
        if t.k != 'pi': break
        x = m.new_mvar(t.c, st.ctx(g)); s0 = m.save(); dep = has_loose_bvar(t.d, 0)
        if not dep and m.is_prop(m.inst(t.c)) and m.unify(m.inst(t.c), ht):
            pf = m.inst(app(e, h)); nt = m.inst(inst1(t.d, h))
            new = []
            for y in ms:
                if not m.is_assigned(y): m.mdecls[y.a]['kind'] = 'synthetic'; new.append(y)
            st.replace_main([replace_hyp(st, g, h, nt, pf)] + new); return
        m.restore(s0); ms.append(x); e = app(e, x); t = inst1(t.d, x)
    raise TacticError('apply ... at: no premise of\n  %s\nis\n  %s' % (st.el.show(m.infer(e)), st.el.show(ht)))
