"""Lean-faithful term elaboration and tactics for the GB Natural Number Game.

A proof term is a tree:  ('hyp', name, args) | ('lem', name, args) | ('hole',)
args are proof terms or ('nat', expr) where expr may contain HOLE tokens (written _).
Types are prefix byte lists (eng.py). Bound variables of ∀ are lowercase letters;
metavariables are uppercase tokens 'A'..'Z' allocated per tactic call.
"""
from eng import *

HOLE = ord('_')

class LeanError(TacticError):
    pass

class Elab:
    def __init__(self, used=()):
        self.sub = {}
        self.next = 0
        self.nat_metas = []      # metas created for number inputs / binders
        self.proof_holes = []    # list of types (unsolved proof obligations, in order)

    def copy(self):
        e = Elab(); e.sub = dict(self.sub); e.next = self.next
        e.nat_metas = list(self.nat_metas); e.proof_holes = [list(p) for p in self.proof_holes]
        return e

    def restore(self, o):
        self.sub, self.next, self.nat_metas, self.proof_holes = o.sub, o.next, o.nat_metas, o.proof_holes

    def fresh(self):
        if self.next >= 26: raise LeanError('too many placeholders')
        t = 0x41 + self.next; self.next += 1
        return t

    # -------------------------------------------------- substitution
    def inst(self, e):
        out = []
        for t in e:
            if ismeta(t) and t in self.sub: out += self.inst(self.sub[t])
            else: out.append(t)
        return out

    def unassigned(self, e):
        return [t for t in self.inst(e) if ismeta(t)]

    # -------------------------------------------------- one-step unfolding (definitional)
    def unfold(self, e, i):
        """returns new expr for subterm at i unfolded one step, or None"""
        t = e[i]
        if isnum(t):
            return [SUCC] + num_toks(num_val(e, i) - 1)
        if t == NE:
            a, b = children(e, i)
            return [IMP, EQ] + sub(e, a) + sub(e, b) + [FALSE]
        if t == LE:
            a, b = children(e, i)
            l, r = sub(e, a), sub(e, b)
            used = free_vars(l) | free_vars(r)
            bv = next(c for c in range(ord('c'), ord('z') + 1) if c not in used)
            return [EX, bv, EQ] + r + [ADD] + l + [bv]
        if t == LT:
            a, b = children(e, i)
            return [LE, SUCC] + sub(e, a) + sub(e, b)
        if t == DVD:
            a, b = children(e, i)
            return unfold_dvd(sub(e, a), sub(e, b))
        if t == PRIME:
            return unfold_prime(sub(e, i + 1))
        if t == PRED:
            x = e[i + 1]
            if x == SUCC: return sub(e, i + 2)
            if isnum(x): return num_toks(num_val(e, i + 1) - 1)
            if x == ZERO: return [NUM0 + 7]          # pred 0 := 7 (37 in NNG; GB writes 37 as 7)
        if t == ISZERO:
            x = e[i + 1]
            if x == ZERO: return [TRUE]
            if x == SUCC or isnum(x): return [FALSE]
        return None

    # -------------------------------------------------- unification
    def unify(self, a, b, unfold=True):
        save = self.copy()
        ok = self._u(a, 0, b, 0, {}, {}, unfold)
        if not ok: self.restore(save)
        return ok

    def _u(self, a, i, b, j, ma, mb, unfold):
        ta, tb = a[i], b[j]
        # dereference assigned metas
        if ismeta(ta) and ta in self.sub: return self._u(self.sub[ta], 0, b, j, ma, mb, unfold)
        if ismeta(tb) and tb in self.sub: return self._u(a, i, self.sub[tb], 0, ma, mb, unfold)
        if ismeta(ta) or ismeta(tb):
            if ismeta(ta) and ismeta(tb) and ta == tb: return True
            m, other, oi, mm = (ta, b, j, mb) if ismeta(ta) else (tb, a, i, ma)
            val = self.inst(sub(other, oi))
            if m in val: return False
            if not is_term_head(val[0]): return False
            if free_vars(val) & set(mm.keys()): return False      # would capture a bound variable
            self.sub[m] = val
            return True
        if isnum(ta) and isnum(tb): return sub(a, i) == sub(b, j)
        if isvar(ta) and isvar(tb):
            if ta in ma or tb in mb: return ma.get(ta) == tb and mb.get(tb) == ta
            return ta == tb
        if ta == tb and not isvar(ta):
            if ta in (EX, ALL):
                ma2 = dict(ma); mb2 = dict(mb); ma2[a[i + 1]] = b[j + 1]; mb2[b[j + 1]] = a[i + 1]
                return self._u(a, i + 2, b, j + 2, ma2, mb2, unfold)
            for ca, cb in zip(children(a, i), children(b, j)):
                if not self._u(a, ca, b, cb, ma, mb, unfold): return False
            return True
        if not unfold: return False
        ua = self.unfold(a, i)
        if ua is not None and self._u(ua, 0, b, j, ma, mb, unfold): return True
        ub = self.unfold(b, j)
        if ub is not None and self._u(a, i, ub, 0, ma, mb, unfold): return True
        return False

    # -------------------------------------------------- elaboration
    def nat_arg(self, expr):
        out = []
        for t in expr:
            if t == HOLE:
                m = self.fresh(); self.nat_metas.append(m); out.append(m)
            else: out.append(t)
        return out

    def peel(self, ty):
        """view a type as a binder: ('nat', var, body) | ('prf', premise, result) | None"""
        ty = self.inst(ty)
        if ty[0] == ALL: return ('nat', ty[1], ty[2:])
        if ty[0] == IMP:
            a = sub(ty, 1); return ('prf', a, ty[1 + len(a):])
        if ty[0] == NE: return ('prf', [EQ] + ty[1:], [FALSE])
        return None

    def elab(self, term, ctx):
        """ctx: Replay-like object with .goal (Goal) and lemmas dict. returns type"""
        kind = term[0]
        if kind == 'hole':
            raise LeanError('placeholder cannot head a term')
        if kind == 'hyp':
            ty = list(ctx.goal.hyp(term[1])[1])
        else:
            L = ctx.lemmas[term[1]]
            ty = lemma_type(L)
        for arg in term[2]:
            b = self.peel(ty)
            if b is None: raise LeanError('function expected')
            if b[0] == 'nat':
                m = self.fresh(); self.nat_metas.append(m)
                ty = subst(b[2], b[1], [m])             # capture-free: bound variable becomes a metavariable
                if arg[0] == 'nat': self.sub[m] = self.nat_arg(arg[1])
                elif arg[0] != 'hole': raise LeanError('application type mismatch: a number was expected')
            else:
                prem = b[1]
                if arg[0] == 'hole':
                    self.proof_holes.append(prem)
                elif arg[0] == 'nat':
                    raise LeanError('application type mismatch: a proof was expected')
                else:
                    at = self.elab(arg, ctx)
                    if not self.unify(prem, at):
                        raise LeanError('application type mismatch')
                ty = b[2]
            if len(self.inst(ty)) > ML: raise LeanError('too long')
        return ty

def lemma_type(L):
    """closed Lean type of a lemma: ∀ binders over its variables (lowercase) then the statement"""
    prop = list(L.prop)
    # bound variables use private tokens 0x18+k so they can never capture a player's variable
    names = [0x18 + k for k in range(len(L.vars))]
    for k, v in enumerate(names):
        prop = [v if t == 0x41 + k else t for t in prop]
    for v in reversed(names): prop = [ALL, v] + prop
    return prop

def binders_and_concl(E, ty):
    """full telescope: list of binders, conclusion"""
    bs = []
    while True:
        b = E.peel(ty)
        if b is None: return bs, E.inst(ty)
        bs.append(b); ty = b[2]

def count_arrows(E, ty):
    n = 0
    while True:
        b = E.peel(ty)
        if b is None or b[0] == 'nat': return n
        n += 1; ty = b[2]

def check_nat_metas(E, *exprs):
    left = set()
    for m in E.nat_metas:
        if E.inst([m]) == [m]: left.add(m)
    for e in exprs:
        left |= set(E.unassigned(e))
    if left: raise LeanError("don't know how to synthesize placeholder")

# ---------------------------------------------------------------- tactics
def t_exact(ctx, term):
    g = ctx.goal; E = Elab()
    ty = E.elab(term, ctx)
    if E.proof_holes: raise LeanError("don't know how to synthesize placeholder")
    if not E.unify(ty, g.target): raise LeanError('type mismatch')
    check_nat_metas(E)
    return []

def t_apply(ctx, term):
    g = ctx.goal; E = Elab()
    ty = E.elab(term, ctx)
    holes0 = list(E.proof_holes)
    bs, _ = binders_and_concl(E, ty)
    n = len(bs); tc = count_arrows(E, g.target)
    for i in range(max(0, n - tc), n + 1):
        F = E.copy()
        t2 = ty; new = []
        for k in range(i):
            b = F.peel(t2)
            if b[0] == 'nat':
                m = F.fresh(); F.nat_metas.append(m); t2 = subst(b[2], b[1], [m])
            else:
                new.append(b[1]); t2 = b[2]
        if F.unify(t2, g.target):
            goals_t = [F.inst(p) for p in F.proof_holes] + [F.inst(p) for p in new]
            check_nat_metas(F, *goals_t)
            out = []
            for p in goals_t:
                ng = g.copy(); ng.target = p; out.append(ng)
            return out
    raise LeanError('apply failed: could not unify the conclusion with the goal')

def t_apply_at(ctx, term, hname):
    """Mathlib: forallMetaTelescopeReducingUntilDefEq -- introduce binders until one matches h;
    h becomes the remaining type; earlier proof binders become new goals."""
    g = ctx.goal; E = Elab()
    h = g.hyp(hname)
    ty = E.elab(term, ctx)
    t2 = ty; earlier = []; found = False
    while True:
        b = E.peel(t2)
        if b is None: break
        if b[0] == 'nat':
            m = E.fresh(); E.nat_metas.append(m); t2 = subst(b[2], b[1], [m])
        else:
            t2 = b[2]
            if E.unify(b[1], h[1]): found = True; break
            earlier.append(b[1])
    if not found: raise LeanError('apply at: no argument of the right type')
    concl = E.inst(t2)
    goals_t = [E.inst(p) for p in E.proof_holes] + [E.inst(p) for p in earlier]
    check_nat_metas(E, concl, *goals_t)
    old = g.copy(); h[1] = concl          # the side goals keep h as it was: the new one rests on them
    out = [g]
    for p in goals_t:
        ng = old.copy(); ng.target = p; out.append(ng)
    return out

def _rewrite(ctx, term, rev, hname, nth):
    g = ctx.goal; E = Elab()
    ty = E.elab(term, ctx)
    t2 = ty; side = []
    while True:
        b = E.peel(t2)
        if b is None: break
        if b[0] == 'nat':
            m = E.fresh(); E.nat_metas.append(m); t2 = subst(b[2], b[1], [m])
        else:
            side.append(b[1]); t2 = b[2]
    t2 = E.inst(t2)
    if t2[0] != EQ: raise LeanError('equality or iff proof expected')
    l, r = eq_sides(t2)
    if rev: l, r = r, l
    if ismeta(l[0]) and len(l) == 1: raise LeanError('motive is not type correct (pattern is a metavariable)')
    expr = g.target if hname is None else g.hyp(hname)[1]
    scope, slots = bound_at(expr)
    count = 0; pos = None
    for i in range(len(expr)):
        if i in slots: continue
        st = sub(expr, i)
        if free_vars(st) & set(scope[i]): continue
        if expr[i] != l[0]: continue
        save = E.copy()
        if E.unify(l, st, unfold=False):
            count += 1
            if nth is None or count == nth: pos = i; break
            E.restore(save)
    if pos is None: raise LeanError('did not find instance of the pattern in the target expression')
    li, ri = E.inst(l), E.inst(r)
    check_nat_metas(E, ri, *[E.inst(p) for p in side + E.proof_holes])
    if nth is None:
        new, _n = replace_all(expr, li, ri)
    else:
        new = expr[:pos] + ri + expr[pos + tlen(expr, pos):]
    if len(new) > ML: raise LeanError('too long')
    old = g.copy()                        # the side goals keep the hypothesis as it was
    if hname is None: g.target = new
    else: g.hyp(hname)[1] = new
    out = [g]
    for p in E.proof_holes + side:
        ng = old.copy(); ng.target = E.inst(p); out.append(ng)
    return out

def t_rw(ctx, term, rev, hname): return _rewrite(ctx, term, rev, hname, None)
def t_nth(ctx, n, term, rev, hname): return _rewrite(ctx, term, rev, hname, n)

def t_have_term(ctx, term):
    g = ctx.goal; E = Elab()
    ty = E.elab(term, ctx)
    if E.proof_holes: raise LeanError("don't know how to synthesize placeholder")
    check_nat_metas(E, ty)
    if len(g.hyps) >= MAXH: raise TacticError('max. 10 hypotheses')
    name = have_name(g)
    g.hyps.append([name, E.inst(ty)])
    return [g], name

def t_specialize(ctx, term):
    g = ctx.goal; E = Elab()
    ty = E.elab(term, ctx)
    if E.proof_holes: raise LeanError("don't know how to synthesize placeholder")
    check_nat_metas(E, ty)
    g.hyp(term[1])[1] = E.inst(ty)
    return [g]

def t_trivial(ctx):
    g = ctx.goal
    if g.target == [TRUE]: return []
    if g.target[0] == EQ:
        l, r = eq_sides(g.target)
        if l == r: return []
    for _, h in g.hyps:
        if Elab().unify(h, g.target): return []
    try:
        return tac_decide(g) if False else _decide_close(g)
    except TacticError:
        raise LeanError('trivial failed')

def _decide_close(g):
    t = g.target
    if t[0] in (EQ, NE):
        l, r = eq_sides(t)
        a, b = closed_val(l), closed_val(r)
        if a is not None and b is not None and (a == b) == (t[0] == EQ): return []
    raise TacticError('no')

def t_decide(ctx):
    """the original's own decide never fails (it does nothing then); here, as in plain Lean, it does"""
    try: return _decide_close(ctx.goal)
    except TacticError: raise LeanError('decide failed')
