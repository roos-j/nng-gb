"""simp, as in Lean (Python mirror of src/gb/simp.c). It rewrites with the theorems the original game marks with @[simp] and with those that are
given, from the innermost parts outwards, everywhere (under quantifiers too), until nothing changes. A theorem or hypothesis works as
    ... a = b    a becomes b (reversed: b becomes a)         ... P        P becomes True         ... a != b, not P      the statement becomes False
    P and Q      both
Premises must simplify to True. A theorem that only swaps things (add_comm) is used if the result is smaller in Lean's order."""
from src.reference.engine.eng import *

MARKED, MARKED_POW = ['add_zero', 'zero_add'], ['pow_zero', 'pow_succ', 'pow_one', 'one_pow', 'pow_pow']
# what the shop's simp packs add, once proved: theorems that are marked in Mathlib; and those that hold in both directions there (iff), of
# which ours is P → Q: P becomes Q
PACKS = [['mul_one', 'one_mul', 'mul_zero', 'zero_mul', 'zero_le', 'le_refl', 'le_succ_self', 'lt_succ_self', 'succ_ne_zero', 'zero_ne_succ', 'le_zero', 'mul_eq_zero'],
         ['dvd_refl', 'dvd_zero', 'dvd_mul_right', 'fact_zero', 'eq_zero_of_zero_dvd', 'dvd_one']]
IFF = ('le_zero', 'mul_eq_zero', 'eq_zero_of_zero_dvd', 'dvd_one')
MAXSTEPS, MAXDEPTH = 300, 2

class Rule:
    def __init__(self, pre, l, r): self.pre, self.l, self.r = pre, l, r; self.perm = l != r and is_perm(l, r)
def is_perm(a, b):
    if len(a) != len(b): return False
    m = {}
    for x, y in zip(a, b):
        if ismeta(x) != ismeta(y): return False
        if not ismeta(x):
            if x != y: return False
        elif m.setdefault(x, y) != y: return False
    return len(set(m.values())) == len(m)
def metas_in(e): return {x for x in e if ismeta(x)}

def rules(stmt, rev, pre=(), n=()):
    """stmt with metavariables (capital letters) -> rules"""
    t = stmt[0]
    if t == ALL:
        used = metas_in(stmt); m = next(c for c in range(0x5A, 0x40, -1) if c not in used and c not in n and all(c not in p for p in pre))
        return rules(msub(stmt[2:], stmt[1], m), rev, pre, n + (m,))
    if t == IMP:
        p = sub(stmt, 1); q = stmt[1 + len(p):]
        if q == [FALSE]: return [] if rev or p[0] == NE else mk(n, pre, p, [FALSE])          # (not a != b: no use)
        return rules(q, rev, pre + (p,), n)
    if t == AND:
        p = sub(stmt, 1); return rules(p, rev, pre, n) + rules(stmt[1 + len(p):], rev, pre, n)
    if t == NE: return [] if rev else mk(n, pre, [EQ] + stmt[1:], [FALSE])
    if t == EQ:
        l, r = eq_sides(stmt)
        if rev: l, r = r, l
        return mk(n, pre, l, r)
    return [] if rev else mk(n, pre, stmt, [TRUE])
def mk(n, pre, l, r):
    ok = metas_in(l)
    if any(m not in ok for m in n): return []
    if not (metas_in(r) <= ok and all(metas_in(p) <= ok for p in pre)): return []      # something the left side does not determine
    return [Rule(pre, l, r)]
def msub(e, v, m):
    out = []; i = 0
    while i < len(e):
        if e[i] in (EX, ALL) and e[i + 1] == v: s = sub(e, i); out += s; i += len(s); continue
        out.append(m if e[i] == v else e[i]); i += 1
    return out

# ---- Lean's order for swapping theorems (Lean.Meta.acLt): variables as they were introduced, bound ones later, then terms
HEAD = {ADD: 1, MUL: 2, POW: 3, FACT: 4, PRED: 5, SUCC: 6}
def lt(a, b, order):
    if a[0] in order: return order[a[0]] < order[b[0]] if b[0] in order else True
    if b[0] in order: return False
    if a == b: return False
    for j in children(b, 0):
        if not lt(sub(b, j), a, order): return True
    for j in children(a, 0):
        if not lt(sub(a, j), b, order): return False
    ha, hb = HEAD.get(a[0], 9), HEAD.get(b[0], 9)
    if ha != hb: return ha < hb
    if ha == 9: return num(a) < num(b)
    for i, j in zip(children(a, 0), children(b, 0)):
        x, y = sub(a, i), sub(b, j)
        if lt(x, y, order): return True
        if lt(y, x, order): return False
    return False
def num(e): return 0 if e[0] == ZERO else num_val(e)

def pmatch(p, e):
    """one-way: the capital letters of p"""
    b = {}; bv = []; i = j = 0
    while i < len(p):
        x = p[i]
        if ismeta(x):
            s = sub(e, j)
            if not is_term_head(s[0]) or any(c in s for _, c in bv): return None
            if b.setdefault(x, s) != s: return None
            i += 1; j += len(s); continue
        y = e[j]
        if x in (EX, ALL) and x == y: bv.append((p[i + 1], e[j + 1])); i += 2; j += 2; continue
        if isvar(x) or isvar(y):
            mx = next((c for a, c in reversed(bv) if a == x), None); back = next((a for a, c in reversed(bv) if c == y), None)
            if (mx if mx is not None else x) != y or (mx is None) != (back is None): return None
        elif x != y: return None
        i += 1; j += 1
    return b
def fill(p, b):
    out = []
    for x in p: out += b[x] if x in b else [x]
    return out

class Loop(Exception): pass
class S:
    def __init__(self, rs, order, steps=None): self.rs, self.order0, self.n = rs, order, 0
    def norm(self, e, depth=0):
        """right to left through the prefix form: every part comes after what it is made of; after a change, the new part again"""
        e = list(e); i = len(e) - 1
        while i >= 0:
            if i and e[i - 1] in (EX, ALL) and self.isbinder(e, i): i -= 1; continue
            s = sub(e, i); self.cur = e; r = self.logic(s)
            if r is None: r = self.rewrite(s, depth, self.scope(e, i))
            if r is not None:
                self.n += 1
                if self.n > MAXSTEPS: raise Loop()
                e[i:i + len(s)] = r
                if len(e) > ML: raise TacticError('too long')
                i += len(r)
            i -= 1
        return e
    @staticmethod
    def isbinder(e, i): return True
    def scope(self, e, i):
        o = dict(self.order0); j = 0
        while j < i:
            if e[j] in (EX, ALL) and j + tlen(e, j) > i and j + 1 < i: o[e[j + 1]] = 100 + len(o); j += 2
            else: j += 1
        return o
    def rewrite(self, s, depth, order):
        ne = s[0] == NE
        if ne: s = [EQ] + s[1:]
        for r in self.rs:
            if r.l[0] != s[0] and not ismeta(r.l[0]): continue
            b = pmatch(r.l, s)
            if b is None: continue
            out = fill(r.r, b)
            if r.perm:                     # smaller as a whole just when the first of the parts that change places is
                x, y = next((x, y) for x, y in zip(r.l, r.r) if x != y)
                if not lt(b[y], b[x], order): continue
            if out == s: continue
            if r.pre:
                if depth >= MAXDEPTH or any(t in p for p in r.pre for t in (EX, ALL)): continue
                if any(self.norm(fill(p, b), depth + 1) != [TRUE] for p in r.pre): continue
            return {FALSE: [TRUE], TRUE: [FALSE]}.get(out[0], None) if ne else out
        return None
    def logic(self, e):
        t = e[0]
        if t in (EQ, NE):
            l, r = eq_sides(e)
            if l == r: return [TRUE] if t == EQ else [FALSE]
            if l[0] == r[0] == SUCC: return [t] + l[1:] + r[1:]
            if t == EQ:
                for x, y in ((l, r), (r, l)):
                    if x == [TRUE]: return y
                    if x == [FALSE]: return [IMP] + y + [FALSE]
            return None
        if t in (AND, OR):
            l = sub(e, 1); r = e[1 + len(l):]; unit, zero = (TRUE, FALSE) if t == AND else (FALSE, TRUE)
            if l == [unit]: return r
            if r == [unit]: return l
            if l == [zero] or r == [zero]: return [zero]
            if l == r: return l
            if neg_of(l, r): return [FALSE] if t == AND else [TRUE]
            return None
        if t == IMP:
            l = sub(e, 1); r = e[1 + len(l):]
            if l == [FALSE] or r == [TRUE] or l == r: return [TRUE]
            if l == [TRUE]: return r
            if r == [FALSE]:
                h = l[0]
                if h == NE: return [EQ] + l[1:]
                if h == IMP:
                    p = sub(l, 1); q = l[1 + len(p):]
                    return p if q == [FALSE] else [AND] + p + neg(q)
                if h == OR: p = sub(l, 1); return [AND] + neg(p) + neg(l[1 + len(p):])
                if h == AND: p = sub(l, 1); return [IMP] + p + neg(l[1 + len(p):])
                if h in (EX, ALL): return [ALL if h == EX else EX, l[1]] + neg(l[2:])
            if r == neg(l) or l == neg(r): return r
            if l[0] == EX:
                v, b = l[1], l[2:]
                if v in r:                     # the letter is taken there
                    c = next(c for c in range(97, 123) if c not in self.order0 and c not in self.cur); b = [c if x == v else x for x in b]; v = c
                return [ALL, v, IMP] + b + r
            if l[0] == AND: p = sub(l, 1); return [IMP] + p + [IMP] + l[1 + len(p):] + r
            return None
        if t in (EX, ALL):
            v, b = e[1], e[2:]
            if v not in b: return b
            if t == EX:
                if b[0] == EQ and exact_eq(b, v): return [TRUE]
                if b[0] == AND:
                    l = sub(b, 1); r = b[1 + len(l):]
                    a = exact_eq(l, v)
                    if a: return subst(r, v, a)
                    a = exact_eq(r, v)
                    if a: return subst(l, v, a)
                    if v not in l: return [AND] + l + [EX, v] + r
                    if v not in r: return [AND, EX, v] + l + r
                if b[0] == OR and (exact_eq(sub(b, 1), v) or exact_eq(b[1 + tlen(b, 1):], v)): return [TRUE]
            elif b[0] == NE and exact_eq([EQ] + b[1:], v): return [FALSE]
            elif b[0] == IMP:
                l = sub(b, 1); a = exact_eq(l, v)
                if a: return subst(b[1 + len(l):], v, a)
        return None
def neg(p):
    if p[0] == EQ: return [NE] + p[1:]
    return [IMP] + list(p) + [FALSE]
def neg_of(a, b): return a == neg(b) or b == neg(a)
def exact_eq(p, v):
    """p is v = a or a = v, without v in a: a"""
    if p[0] != EQ: return None
    l, r = eq_sides(p)
    if l == [v] and v not in r: return r
    if r == [v] and v not in l: return l
    return None

def apart(e, names):
    """quantifiers get letters that no variable has"""
    e = list(e)
    for i in range(len(e)):
        if e[i] in (EX, ALL) and (e[i + 1] in names):
            c = next(c for c in range(ord('a'), ord('z') + 1) if c not in names and c not in e); end = i + tlen(e, i); v = e[i + 1]
            for j in range(i + 1, end):
                if e[j] == v: e[j] = c
    return e

def pack(names, lemmas):
    """what tac_simp's marked takes, for these theorems of the packs"""
    out = []
    for n in names:
        p = list(lemmas[n].prop)
        if n in IFF: l = sub(p, 1); out.append((l, p[1 + len(l):]))
        else: out.append(p)
    return out
def tac_simp_all(g, marked=()):
    """Lean's simp_all: every hypothesis with all the others, then the goal, again and again until nothing changes"""
    names = [ord(v) if isinstance(v, str) else v for v in g.vars]; order = {v: i for i, v in enumerate(names)}
    base = []
    for st in marked: base += mk((), (), *st) if isinstance(st, tuple) else rules(list(st), False)
    hs = [apart(h[1], names) for h in g.hyps]; t = apart(g.target, names); old = (list(hs), t); mod = True; rounds = 0
    def run(e, skip):
        rs = []
        for j in reversed(range(len(hs))):
            if j != skip and hs[j] != [TRUE]: rs += rules(list(hs[j]), False)
        try: return apart(S(rs + base, order).norm(e), names)
        except Loop: raise TacticError('simp loops')
    while mod:
        mod = False; rounds += 1
        if rounds > 12: raise TacticError('simp loops')
        for i in range(len(hs)):
            e = run(hs[i], i)
            if e == [FALSE]: return []
            if e != hs[i]: hs[i] = e; mod = True
        e = run(t, None)
        if e == [TRUE]: return []
        if e != t: t = e; mod = True
    if (hs, t) == old and [TRUE] not in hs: raise TacticError('no progress')
    g.hyps[:] = [[h[0], e] for h, e in zip(g.hyps, hs) if e != [TRUE]]; g.target = t
    return [g]
def tac_simp(g, given, loc, marked=()):
    """given: (statement with metavariables, reversed) in order; loc: None or the name of a hypothesis"""
    rs = []
    for st, rev in reversed(given): rs += rules(list(st), rev)            # the last one is tried first
    for st in marked:                                                     # a pair: used as P ↔ Q
        rs += mk((), (), *st) if isinstance(st, tuple) else rules(list(st), False)
    h = None if loc is None else next(h for h in g.hyps if h[0] == loc)
    names = [ord(v) if isinstance(v, str) else v for v in g.vars]
    e0 = list(h[1] if h else g.target)
    try: e = S(rs, {v: i for i, v in enumerate(names)}).norm(apart(e0, names))
    except Loop: raise TacticError('simp loops')
    if e == apart(e0, names) and e != ([TRUE] if h is None else [FALSE]): raise TacticError('no progress')
    if h is None:
        if e == [TRUE]: return []
        g.target = e; return [g]
    if e == [FALSE]: return []
    h[1] = e; return [g]
