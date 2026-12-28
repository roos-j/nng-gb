"""Proof engine for the Game Boy Natural Number Game (Python mirror of the C engine).

Expressions are prefix byte lists. Terms and propositions share one token space.
"""
import re

# ---------------------------------------------------------------- tokens
ZERO, SUCC, ADD, MUL, POW, PRED = 1, 2, 3, 4, 5, 6
EQ, NE, LE, OR, AND, IMP, FALSE, TRUE, ISZERO, EX, ALL = 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17
DVD, PRIME, FACT = 18, 19, 20
LT = 22             # a < b, notation for succ a ≤ b (21 is ¬ while typing)
NUM0 = 0x80
ML = 64            # max expression length (C must match)
MAXG = 5           # max goals
MAXH = 10           # max hypotheses per goal
UNARY = {SUCC, PRED, ISZERO, PRIME, FACT}
BINARY = {ADD, MUL, POW, EQ, NE, LE, OR, AND, IMP, EX, ALL, DVD, LT}
TERM_HEADS = {ZERO, SUCC, ADD, MUL, POW, PRED, FACT}

def isvar(t): return 0x61 <= t <= 0x7A
def ismeta(t): return 0x41 <= t <= 0x5A
def isnum(t): return t > NUM0
def is_term_head(t): return t in TERM_HEADS or isvar(t) or isnum(t) or ismeta(t) or t == 95
def isnuml(t): return 0x20 <= t < 0x40        # the second byte of a number from 96 on
def num_toks(n):
    """0; 1..95: one byte; to 1023: two (engine.h)"""
    if n > 1023: raise ValueError(f'{n}: too large')
    return [ZERO] if n == 0 else [NUM0 + n] if n < 96 else [0xE0 | n >> 5, 0x20 | n & 31]
def num_val(e, i=0): return e[i] - NUM0 if e[i] < 0xE0 else (e[i] & 31) << 5 | e[i + 1] & 31
def arity(t):
    if t in UNARY: return 1
    if t in BINARY: return 2
    return 0

def tlen(b, i=0):
    need, j = 1, i
    while need:
        need += arity(b[j]) - 1; j += 2 if b[j] >= 0xE0 else 1
    return j - i

def sub(b, i): return b[i:i + tlen(b, i)]

def children(b, i):
    """positions of children of node at i"""
    a = arity(b[i]); out = []; j = i + 1
    for _ in range(a):
        out.append(j); j += tlen(b, j)
    return out

# ---------------------------------------------------------------- parser
TOK = re.compile(r"\s*(succ|pred|is_zero|prime|True|False|ℕ|[a-z]\w*|\d+|[-+*^=()≠≤<∨∧→∃∀,:_∣!¬]|←|⊢)")
def tokenize(s):
    out = []; i = 0
    while i < len(s):
        m = TOK.match(s, i)
        if not m:
            if s[i].isspace(): i += 1; continue
            raise ValueError(f'bad char {s[i]!r} in {s!r}')
        out.append(m.group(1)); i = m.end()
    return out

class Parser:
    def __init__(self, s, metas_ok=False):
        self.t = tokenize(s); self.p = 0; self.s = s; self.metas = 0
    def peek(self, k=0): return self.t[self.p + k] if self.p + k < len(self.t) else None
    def eat(self, x=None):
        t = self.t[self.p]; assert x is None or t == x, (self.s, t, x); self.p += 1; return t
    def prop(self):          # → lowest, right assoc
        if self.peek() in ('∃', '∀'):
            b = EX if self.eat() == '∃' else ALL
            v = self.eat(); self.eat(',')
            return [b, ord(v)] + self.prop()
        l = self.orp()
        if self.peek() == '→':
            self.eat(); return [IMP] + l + self.prop()
        return l
    def orp(self):
        l = self.andp()
        if self.peek() == '∨':
            self.eat(); return [OR] + l + self.orp()
        return l
    def andp(self):
        l = self.rel()
        if self.peek() == '∧':
            self.eat(); return [AND] + l + self.andp()
        return l
    def rel(self):
        if self.peek() in ('∃', '∀'): return self.prop()
        if self.peek() == '¬':
            self.eat(); return [IMP] + self.rel() + [FALSE]
        if self.peek() == 'prime':
            self.eat(); return [PRIME] + self.app()
        l = self.add()
        op = self.peek()
        if op in ('=', '≠', '≤', '<', '∣'):
            self.eat(); r = self.add()
            return [{'=': EQ, '≠': NE, '≤': LE, '<': LT, '∣': DVD}[op]] + l + r
        return l
    def add(self):
        e = self.mul()
        while self.peek() == '+':
            self.eat(); e = [ADD] + e + self.mul()
        return e
    def mul(self):
        e = self.pw()
        while self.peek() == '*':
            self.eat(); e = [MUL] + e + self.pw()
        return e
    def pw(self):
        b = self.app()
        if self.peek() == '^':
            self.eat(); return [POW] + b + self.pw()
        return b
    def app(self):
        t = self.peek()
        if t in ('succ', 'pred', 'is_zero'):
            self.eat(); return [{'succ': SUCC, 'pred': PRED, 'is_zero': ISZERO}[t]] + self.app()
        e = self.atom()
        while self.peek() == '!':
            self.eat(); e = [FACT] + e
        return e
    def atom(self):
        t = self.eat()
        if t == '(':
            e = self.prop()
            if self.peek() == ':':      # type ascription (2 : ℕ)
                self.eat(); self.eat('ℕ')
            self.eat(')'); return e
        if t == 'True': return [TRUE]
        if t == 'False': return [FALSE]
        if t == '_':
            return [ord('_')]                                  # placeholder (HOLE)
        if t.isdigit():
            return num_toks(int(t))
        assert len(t) == 1 and t.isalpha(), (self.s, t)
        return [ord(t)]

def parse_prop(s):
    p = Parser(s); e = p.prop(); assert p.p == len(p.t), (s, p.t[p.p:]); return e

def parse_term(s):
    p = Parser(s); e = p.add(); assert p.p == len(p.t), (s, p.t[p.p:]); return e

def parse_statement(s):
    """'name (a b : ℕ) (h : P) : Q'  -> (name, vars, hyps[(n,prop)], goal)"""
    s = s.strip()
    name = None
    m = re.match(r'([a-z][\w.]*)\s', s)
    if m and not s.startswith('('):
        name = m.group(1); s = s[m.end():]
    vars_, hyps = [], []
    while True:
        m2 = re.match(r'([a-z]\w*)\s+', s)
        if m2 and not s.startswith('('):
            vars_.append(m2.group(1)); s = s[m2.end():]; continue
        if not s.startswith('('): break
        depth = 0
        for i, c in enumerate(s):
            depth += c == '('; depth -= c == ')'
            if depth == 0: break
        inner = s[1:i]; s = s[i + 1:].strip()
        names, ty = inner.split(':', 1)
        ty = ty.strip()
        if ty == 'ℕ': vars_ += names.split()
        else:
            for n in names.split(): hyps.append((n, parse_prop(ty)))
    assert s.startswith(':'), s
    return name, vars_, hyps, parse_prop(s[1:])

# ---------------------------------------------------------------- printer
def show(e, i=0, hl=None):
    """returns string. hl: set of positions to highlight -> wrapped in [ ]"""
    out = []
    def atomic(j):
        t = e[j]; return t == ZERO or isnum(t) or isvar(t) or t in (TRUE, FALSE)
    def pr(j, ctx, right):
        t = e[j]; start = len(out)
        if t == ZERO: out.append('0'); r = j + 1
        elif isnum(t): out.append(str(num_val(e, j))); r = j + tlen(e, j)
        elif isvar(t): out.append(chr(t)); r = j + 1
        elif ismeta(t): out.append('?' + chr(t + 32)); r = j + 1
        elif t == 95: out.append('_'); r = j + 1
        elif t == TRUE: out.append('True'); r = j + 1
        elif t == FALSE: out.append('False'); r = j + 1
        elif t == FACT:
            r = pr(j + 1, 100, 1); out.append('!')
        elif t in (SUCC, PRED, ISZERO, PRIME):
            par = ctx > 90
            if par: out.append('(')
            out.append({SUCC: 'S ', PRED: 'pred ', ISZERO: 'is_zero ', PRIME: 'prime '}[t])
            r = pr(j + 1, 100, 1)
            if par: out.append(')')
        elif t in (EX, ALL):
            par = ctx > 0 and right != 1          # right: bit 0 the right operand, bit 1 more follows without a bracket
            if par: out.append('(')
            out.append(('∃' if t == EX else '∀') + chr(e[j + 1]) + ', ')
            r = pr(j + 2, 0, 1)
            if par: out.append(')')
        elif t == IMP and e[j + 1 + tlen(e, j + 1)] == FALSE:          # ¬P, as Lean writes it
            par = ctx > 40
            if par: out.append('(')
            out.append('¬'); r = pr(j + 1, 40, 1 if par else 1 | (right & 2)) + 1
            if par: out.append(')')
        else:
            prec, sym, assoc = {ADD: (65, '+', 'l'), MUL: (70, '*', 'l'), POW: (75, '^', 'r'),
                                EQ: (50, '=', 'n'), NE: (50, '≠', 'n'), LE: (50, '≤', 'n'), LT: (50, '<', 'n'), DVD: (50, '∣', 'n'),
                                AND: (35, '∧', 'r'), OR: (30, '∨', 'r'), IMP: (25, '→', 'r')}[t]
            if assoc == 'l': par = ctx > prec or (ctx == prec and right & 1)
            elif assoc == 'r': par = ctx > prec or (ctx == prec and not right & 1)
            else: par = ctx >= prec
            if par: out.append('(')
            r = pr(j + 1, prec, 2)
            out.append(sym if t in (MUL, POW) else ' ' + sym + ' ')
            r = pr(r, prec, 1 if par else 1 | (right & 2))
            if par: out.append(')')
        if hl and j in hl:
            out.insert(start, '['); out.append(']')
        return r
    pr(i, 0, 0)
    return ''.join(out)

# ---------------------------------------------------------------- free vars / binders
def free_vars(e, i=0, bound=()):
    t = e[i]
    if isvar(t): return set() if t in bound else {t}
    if t in (EX, ALL):
        return free_vars(e, i + 2, bound + (e[i + 1],))
    s = set()
    for c in children(e, i): s |= free_vars(e, c, bound)
    return s

def bound_at(e):
    """list: for each position, tuple of vars bound in scope; and set of binder-var slots"""
    scope = [()] * len(e); slots = set()
    def walk(i, b):
        scope[i] = b; t = e[i]
        if t in (EX, ALL):
            slots.add(i + 1); scope[i + 1] = b
            walk(i + 2, b + (e[i + 1],)); return
        for c in children(e, i): walk(c, b)
    walk(0, ())
    return scope, slots

def avoid_capture(e, v, rep):
    """quantifiers around v whose variable occurs in rep get another letter"""
    e = list(e)
    for i in range(len(e)):
        if e[i] in (EX, ALL) and e[i + 1] != v and e[i + 1] in rep:
            w, end = e[i + 1], i + tlen(e, i)
            if v in e[i + 2:end]:
                c = next(c for c in range(97, 123) if c not in e and c not in rep)
                e[i + 1:end] = [c if x == w else x for x in e[i + 1:end]]
    return e
def subst(e, v, rep):
    """replace free occurrences of var v"""
    e = avoid_capture(e, v, rep)
    out = []
    def walk(i, shadow):
        t = e[i]
        if t == v and not shadow:
            out.extend(rep); return
        if t in (EX, ALL):
            out.append(t); out.append(e[i + 1]); walk(i + 2, shadow or e[i + 1] == v); return
        if isnum(t): out.extend(sub(e, i)); return
        out.append(t)
        for c in children(e, i): walk(c, shadow)
    walk(0, False)
    return out

# ---------------------------------------------------------------- matching
def match(p, pi, t, ti, metas, bind, pbv=None, tbv=()):
    """match pattern p at pi against t at ti. metas: set of meta var tokens.
    bind: dict meta->subterm list. pbv: dict pattern-bound-var -> term-bound-var."""
    pbv = pbv or {}
    tok = p[pi]
    if isvar(tok) or ismeta(tok):
        if tok in pbv:
            return t[ti] == pbv[tok]
        if ismeta(tok):
            st = sub(t, ti)
            if not is_term_head(t[ti]): return False
            if free_vars(st) & set(tbv): return False
            if tok in bind: return bind[tok] == st
            bind[tok] = st; return True
        return t[ti] == tok
    if tok != t[ti]: return False
    if isnum(tok): return sub(p, pi) == sub(t, ti)
    if tok in (EX, ALL):
        npbv = dict(pbv); npbv[p[pi + 1]] = t[ti + 1]
        return match(p, pi + 2, t, ti + 2, metas, bind, npbv, tbv + (t[ti + 1],))
    pc = children(p, pi); tc = children(t, ti)
    for a, b in zip(pc, tc):
        if not match(p, a, t, b, metas, bind, pbv, tbv): return False
    return True

def instantiate(p, bind, metas):
    out = []
    for i, t in enumerate(p):
        if ismeta(t):
            if t not in bind: return None
            out += bind[t]
        else: out.append(t)
    return out

def unbound_metas(p, bind, metas):
    seen = []
    for i, t in enumerate(p):
        if ismeta(t) and t not in bind and t not in seen:
            seen.append(t)
    return seen

def eq_sides(e):
    l = tlen(e, 1); return e[1:1 + l], e[1 + l:]

def premises(e):
    """decompose P1 -> P2 -> ... -> C ; ≠ counts as (= -> False). returns list of (prems, concl) views"""
    views = [([], e)]
    prems = []; cur = e
    while True:
        if cur[0] == IMP:
            a = sub(cur, 1); b = cur[1 + len(a):]
        elif cur[0] == NE:
            a = [EQ] + cur[1:]; b = [FALSE]
        else: break
        prems = prems + [a]; cur = b
        views.append((prems, cur))
    return views

def strip_all(e, metas):
    metas = set(metas); k = 0
    while e[0] == ALL:
        m = 0x5A - k; k += 1        # Z, Y, ... for ∀-vars of hypotheses
        metas.add(m); e = subst(e[2:], e[1], [m])
    return e, metas

# ---------------------------------------------------------------- definitions
def pick_bv(used, start):
    for c in list(range(ord(start), ord('z') + 1)) + list(range(ord('a'), ord(start))):
        if c not in used: return c
    raise TacticError('no fresh variable')

def unfold_dvd(a, b, bv=None):
    """a ∣ b  :=  ∃ c, b = a * c"""
    if bv is None: bv = pick_bv(free_vars(a) | free_vars(b), 'c')
    return [EX, bv, EQ] + b + [MUL] + a + [bv]

def unfold_prime(p):
    """prime p  :=  2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p"""
    bv = pick_bv(free_vars(p), 'a')
    return [AND, LE, NUM0 + 2] + p + [ALL, bv, IMP, DVD, bv] + p + [OR, EQ, bv, NUM0 + 1, EQ, bv] + p

# ---------------------------------------------------------------- state
class Goal:
    def __init__(self, vars_, hyps, target):
        self.vars = list(vars_); self.hyps = [list(h) for h in hyps]; self.target = list(target)
    def copy(self): return Goal(self.vars, [[n, list(p)] for n, p in self.hyps], self.target)
    def hyp(self, name):
        for h in self.hyps:
            if h[0] == name: return h
        raise TacticError(f'no hypothesis {name}')
    def taken(self):
        s = {ord(v) for v in self.vars}
        for _, p in self.hyps: s |= free_vars(p)
        s |= free_vars(self.target)
        return s
    def fresh_var(self, start='d'):
        tk = self.taken()
        order = [chr(c) for c in range(ord(start), ord('z') + 1)] + [chr(c) for c in range(ord('a'), ord(start))]
        for c in order:
            if ord(c) not in tk: return c
        raise TacticError('no fresh variable')
    def fresh_hyp(self, base='h'):
        names = {h[0] for h in self.hyps}
        if base not in names: return base
        for k in range(2, 11):
            if base + str(k) not in names: return base + str(k)
        raise TacticError('max. 10 hypotheses')
    def __repr__(self):
        return ' '.join(self.vars) + ' | ' + '; '.join(f'{n}: {show(p)}' for n, p in self.hyps) + ' ⊢ ' + show(self.target)

class TacticError(Exception): pass

class Lemma:
    def __init__(self, name, stmt, intro=0):
        """stmt like '(a b : ℕ) (h : P) : Q'"""
        self.name = name
        _, vars_, hyps, goal = parse_statement(stmt)
        self.vars = vars_
        prop = goal
        for _, hp in reversed(hyps): prop = [IMP] + hp + prop
        for k, v in enumerate(vars_): prop = subst(prop, ord(v), [0x41 + k])
        self.prop = prop
        self.intro = intro

def rule_of(lemma=None, hyp=None):
    """(prop, metas, var_order)"""
    if lemma is not None:
        metas = {0x41 + k for k in range(len(lemma.vars))}
        p, metas = strip_all(lemma.prop, metas)
        return p, metas, [0x41 + k for k in range(len(lemma.vars))]
    p, metas = strip_all(hyp, set())
    order = []; e = hyp; k = 0
    while e[0] == ALL: order.append(0x5A - k); k += 1; e = e[2:]
    return p, metas, order

# ---------------------------------------------------------------- tactics
def tac_rfl(g):
    if g.target[0] == EQ:
        l, r = eq_sides(g.target)
        if l == r: return []
    raise TacticError('rfl failed')

def rw_candidates(expr, lhs, metas):
    """all positions where lhs matches (independently). returns list of (pos, bind)"""
    scope, slots = bound_at(expr)
    out = []
    for i in range(len(expr)):
        if i in slots: continue
        b = {}
        if match(lhs, 0, expr, i, metas, b, None, scope[i]):
            out.append((i, b))
    return out

def rw_instances(expr, lhs, metas):
    """distinct instantiations in order of first appearance: list of (inst_lhs, bind, firstpos)"""
    seen = []
    for pos, b in rw_candidates(expr, lhs, metas):
        il = instantiate(lhs, b, metas)
        if all(il != s[0] for s in seen): seen.append((il, b, pos))
    return seen

def replace_all(expr, pat, rep):
    """replace all non-overlapping occurrences (prefix order) of exact subterm pat (not binder slots,
    not containing bound vars)"""
    scope, slots = bound_at(expr)
    out = []; i = 0; n = 0
    fv = free_vars(pat) if pat and arity(pat[0]) >= 0 else set()
    while i < len(expr):
        if i not in slots and expr[i:i + len(pat)] == pat and tlen(expr, i) == len(pat) \
                and not (fv & set(scope[i])):
            out += rep; i += len(pat); n += 1
        else:
            out.append(expr[i]); i += 1
    return out, n

def do_rw(g, rule, rev, loc, choice, one=False, prompt=None):
    """rule=(prop, metas). loc: None=goal or hyp name. choice: index into all matching positions.
    one=False rewrites every copy of the chosen instance (Lean's rw); one=True only that occurrence."""
    prop, metas = rule[0], rule[1]
    if prop[0] != EQ: raise TacticError('rw needs an equation')
    l, r = eq_sides(prop)
    if rev: l, r = r, l
    expr = g.target if loc is None else g.hyp(loc)[1]
    cands = rw_candidates(expr, l, metas)
    if not cands: raise TacticError('did not find instance of the pattern')
    if choice >= len(cands): raise TacticError('occurrence out of range')
    pos, b = cands[choice]
    b = dict(b)
    ub = unbound_metas(r, b, metas)
    if ub:
        if not prompt: raise TacticError('unbound')
        b.update(prompt(ub))
    ir = instantiate(r, b, metas)
    if one:
        new = expr[:pos] + ir + expr[pos + tlen(expr, pos):]
    else:
        new, n = replace_all(expr, sub(expr, pos), ir)
    if len(new) > ML: raise TacticError('too long')
    if loc is None: g.target = new
    else: g.hyp(loc)[1] = new
    return [g]

def try_close_with(g, rule):
    """exact: rule matches target fully, or its premises are all hypotheses."""
    prop, metas = rule[0], rule[1]
    for prems, concl in premises(prop):
        b = {}
        if not match(concl, 0, g.target, 0, metas, b): continue
        ok = True
        for pr in prems:
            found = False
            for _, hp in g.hyps:
                b2 = dict(b)
                if match(pr, 0, hp, 0, metas, b2):
                    b = b2; found = True; break
            if not found: ok = False; break
        if ok: return True
    return False

def tac_exact(g, rule):
    if try_close_with(g, rule): return []
    raise TacticError('exact failed')

def tac_apply_goal(g, rule, prompt=None):
    prop, metas = rule[0], rule[1]
    for prems, concl in premises(prop):
        b = {}
        if match(concl, 0, g.target, 0, metas, b):
            new = []
            ub = []
            for pr in prems:
                for m in unbound_metas(pr, b, metas):
                    if m not in ub: ub.append(m)
            if ub:
                if not prompt: raise TacticError('unbound')
                b.update(prompt(ub))
            for pr in prems:
                ng = g.copy(); ng.target = instantiate(pr, b, metas); new.append(ng)
            return new
    raise TacticError('apply failed')

def tac_apply_at(g, rule, hname, prompt=None):
    prop, metas = rule[0], rule[1]
    h = g.hyp(hname)
    views = premises(prop)
    if len(views) < 2: raise TacticError('not an implication')
    prems, _ = views[1]
    b = {}
    if not match(prems[0], 0, h[1], 0, metas, b): raise TacticError('apply at failed')
    rest = views[1][1]
    # rebuild remaining implication chain from the original (keeps ≠ form where possible)
    rest = tail_after_first(prop)
    ub = unbound_metas(rest, b, metas)
    if ub:
        if not prompt: raise TacticError('unbound')
        b.update(prompt(ub))
    h[1] = instantiate(rest, b, metas)
    return [g]

def tail_after_first(prop):
    if prop[0] == IMP: return prop[1 + tlen(prop, 1):]
    if prop[0] == NE: return [FALSE]
    raise TacticError('not an implication')

def tac_intro(g):
    t = g.target
    name = g.fresh_hyp('h')
    if t[0] == ALL:
        v = t[1]; g.target = [FALSE]; c = ord(g.fresh_var(chr(v))) if v in g.taken() else v
        g.vars.append(chr(c)); g.target = subst(t[2:], v, [c])
    elif t[0] == IMP:
        a = sub(t, 1); g.hyps.append([name, a]); g.target = t[1 + len(a):]
    elif t[0] == NE:
        g.hyps.append([name, [EQ] + t[1:]]); g.target = [FALSE]
    else: raise TacticError('nothing to intro')
    return [g], name

def tac_symm(g, loc):
    e = g.target if loc is None else g.hyp(loc)[1]
    if e[0] not in (EQ, NE): raise TacticError('symm needs = or ≠')
    l, r = eq_sides(e); new = [e[0]] + r + l
    if loc is None: g.target = new
    else: g.hyp(loc)[1] = new
    return [g]

def tac_induction(g, v, gen=None):
    vt = ord(v)
    if v not in g.vars: raise TacticError('not a variable')
    d = g.fresh_var('d')
    hd = 'h' + d
    dep = lambda p: vt in free_vars(p) or (gen and ord(gen) in free_vars(p))
    rev = [h for h in g.hyps if dep(h[1])]
    keep = [h for h in g.hyps if not dep(h[1])]
    motive = g.target
    for n, p in reversed(rev): motive = [IMP] + p + motive
    if gen: motive = [ALL, ord(gen)] + motive
    vars_ = [x for x in g.vars]
    base = Goal(vars_, keep + [[n, subst(p, vt, [ZERO])] for n, p in rev], subst(g.target, vt, [ZERO]))
    base.vars.remove(v)
    svars = [d if x == v else x for x in g.vars]
    ih = subst(motive, vt, [ord(d)])
    step = Goal(svars, keep + [[hd, ih]] + [[n, subst(p, vt, [SUCC, ord(d)])] for n, p in rev],
                subst(g.target, vt, [SUCC, ord(d)]))
    for x in (base, step):
        if len(x.target) > ML or any(len(p) > ML for _, p in x.hyps): raise TacticError('too long')
        if len(x.hyps) > MAXH: raise TacticError('max. 10 hypotheses')
    return [base, step], (d, hd)

def tac_strong_induction(g, v):
    """strong_induction n with n ih: one goal, ih : ∀ m, m < n → (hyps about n →) P m"""
    vt = ord(v)
    if v not in g.vars: raise TacticError('not a variable')
    if len(g.hyps) >= MAXH: raise TacticError('max. 10 hypotheses')
    motive = g.target
    for n, p in reversed([h for h in g.hyps if vt in free_vars(h[1])]): motive = [IMP] + p + motive
    used = set(motive) | {vt}
    bv = pick_bv(used, 'm')
    ih = [ALL, bv, IMP, LT, bv, vt] + subst(motive, vt, [bv])
    if len(ih) > ML: raise TacticError('too long')
    name = g.fresh_hyp('ih')
    g.hyps.append([name, ih])
    return [g], name

def tac_cases_var(g, v):
    vt = ord(v)
    d = g.fresh_var('d')
    g0 = Goal([x for x in g.vars if x != v], [[n, subst(p, vt, [ZERO])] for n, p in g.hyps], subst(g.target, vt, [ZERO]))
    g1 = Goal([d if x == v else x for x in g.vars], [[n, subst(p, vt, [SUCC, ord(d)])] for n, p in g.hyps],
              subst(g.target, vt, [SUCC, ord(d)]))
    return [g0, g1], (d,)

def tac_cases_hyp(g, hname):
    idx = [h[0] for h in g.hyps].index(hname)
    p = g.hyps[idx][1]
    if p[0] == FALSE: return [], ()
    if p[0] == OR:
        a = sub(p, 1); b = p[1 + len(a):]
        g1 = g.copy(); g1.hyps[idx][1] = a
        g2 = g.copy(); g2.hyps[idx][1] = b
        return [g1, g2], ()
    if p[0] in (LE, LT, DVD):
        l, r = eq_sides(p)
        if p[0] == LT: l = [SUCC] + l
        bv = pick_bv(free_vars(p), 'c')       # the witness name must not capture a variable of p
        p = [EX, bv, EQ] + r + [MUL if p[0] == DVD else ADD] + l + [bv]
    if p[0] == PRIME:
        p = unfold_prime(p[1:])
    if len(p) > ML: raise TacticError('too long')
    if p[0] == EX:
        bv = chr(p[1]); body = p[2:]
        gg = g.copy(); del gg.hyps[idx]
        c = bv if ord(bv) not in g.taken() else g.fresh_var(bv)
        gg.vars.append(c)
        hn = 'h' + c
        names = {h[0] for h in gg.hyps}
        if hn in names: hn = gg.fresh_hyp(hn)
        gg.hyps.insert(idx, [hn, subst(body, ord(bv), [ord(c)])])
        return [gg], (c, hn)
    if p[0] == AND:
        a = sub(p, 1); b = p[1 + len(a):]
        gg = g.copy(); del gg.hyps[idx]
        names = {h[0] for h in gg.hyps}
        ln, rn = hname[:2] + 'l', hname[:2] + 'r'
        if ln in names or rn in names:          # nested ∧: fall back to fresh names
            ln = gg.fresh_hyp('h'); names.add(ln)
            rn = next(n for n in ['h'] + ['h' + str(k) for k in range(2, 11)] if n not in names)
        gg.hyps.insert(idx, [rn, b]); gg.hyps.insert(idx, [ln, a])
        if len(gg.hyps) > MAXH: raise TacticError('max. 10 hypotheses')
        return [gg], (ln, rn)
    raise TacticError('cannot do cases on this')

def tac_use(g, term):
    t = g.target
    if t[0] in (LE, LT):
        l, r = eq_sides(t); g.target = [EQ] + r + [ADD] + ([SUCC] if t[0] == LT else []) + l + term
    elif t[0] == DVD:
        l, r = eq_sides(t); g.target = [EQ] + r + [MUL] + l + term
    elif t[0] == EX:
        g.target = subst(t[2:], t[1], term)
    else: raise TacticError('use needs ∃, ≤, < or ∣')
    if len(g.target) > ML: raise TacticError('too long')
    return [g]

def tac_constructor(g):
    t = g.target
    if t[0] == PRIME: t = unfold_prime(t[1:])
    if t[0] != AND: raise TacticError('goal is not ∧')
    a = sub(t, 1); g1, g2 = g.copy(), g.copy(); g1.target = a; g2.target = t[1 + len(a):]
    return [g1, g2]

def tac_left(g, right=False):
    t = g.target
    if t[0] != OR: raise TacticError('goal is not ∨')
    a = sub(t, 1); g.target = t[1 + len(a):] if right else a
    return [g]

def neg(p):
    if p[0] == EQ: return [NE] + p[1:]
    if p[0] == NE: return [EQ] + p[1:]
    raise TacticError('contrapose: only = and ≠')

def tac_contrapose(g, hname):
    h = g.hyp(hname)
    a, b = h[1], g.target
    h[1] = neg(b); g.target = neg(a)
    return [g]

def have_name(g):
    names = {h[0] for h in g.hyps}
    for k in range(2, 11):
        if 'h' + str(k) not in names: return 'h' + str(k)
    raise TacticError('max. 10 hypotheses')

def tac_have_prop(g, prop):
    if len(g.hyps) >= MAXH: raise TacticError('max. 10 hypotheses')
    name = have_name(g)
    g1 = g.copy(); g1.target = list(prop)
    g2 = g.copy(); g2.hyps.append([name, list(prop)])
    return [g1, g2], name

def tac_have_lemma(g, rule, vals):
    prop, metas, order = rule
    b = {m: vals[m] for m in vals}
    inst = instantiate(prop, b, metas)
    if inst is None: raise TacticError('unbound')
    if len(g.hyps) >= MAXH: raise TacticError('max. 10 hypotheses')
    name = have_name(g)
    g.hyps.append([name, inst])
    return [g], name

# ---- tauto: propositional validity with simple atom facts
def atom_key(p):
    if p[0] == EQ:
        l, r = eq_sides(p)
        a, b = sorted([tuple(l), tuple(r)])
        return (EQ,) + a + (255,) + b
    if p[0] == LT: return (LE, SUCC) + tuple(p[1:])
    return tuple(p)

def closed_val(t, i=0):
    """value of closed numeral term made of 0/succ/numerals/+,*,^ ; None if has vars"""
    x = t[i]
    if x == ZERO: return 0
    if isnum(x): return num_val(t, i)
    if isvar(x): return None
    if x == SUCC:
        v = closed_val(t, i + 1); return None if v is None or v > 60000 else v + 1
    if x == PRED:
        v = closed_val(t, i + 1); return None if v is None else max(v - 1, 0)
    if x == FACT:
        v = closed_val(t, i + 1); return None if v is None or v > 8 else __import__('math').factorial(v)
    if x in (ADD, MUL, POW):
        a, b = children(t, i)
        u, w = closed_val(t, a), closed_val(t, b)
        if u is None or w is None: return None
        r = u + w if x == ADD else u * w if x == MUL else 60001 if u > 1 and w > 15 else u ** w
        return None if r > 60000 else r                        # too large to say anything
    return None

def head_kind(t):
    """'0', 's', or None (unknown) after viewing numerals as succ chains"""
    x = t[0]
    if x == ZERO: return '0'
    if x == SUCC or isnum(x): return 's'
    return None

def atom_forced(p):
    """all that tauto knows about numbers, as in the original: a = a, and which numerals are different. It does not calculate,
    and it knows nothing about ≤"""
    if p[0] == EQ:
        l, r = eq_sides(p)
        if l == r: return True
        if all(isnum(x) or isnuml(x) or x in (ZERO, SUCC) for x in l + r): return closed_val(l) == closed_val(r)
    if p[0] == TRUE: return True
    if p[0] == FALSE: return False
    return None

def collect_atoms(p, out):
    t = p[0]
    if t in (IMP, OR, AND):
        a = sub(p, 1); collect_atoms(a, out); collect_atoms(p[1 + len(a):], out)
    elif t == NE: collect_atoms([EQ] + p[1:], out)
    elif t in (TRUE, FALSE): pass
    else:
        k = atom_key(p)
        if k not in out: out[k] = p

def evalp(p, val):
    t = p[0]
    if t == IMP:
        a = sub(p, 1); return (not evalp(a, val)) or evalp(p[1 + len(a):], val)
    if t == OR:
        a = sub(p, 1); return evalp(a, val) or evalp(p[1 + len(a):], val)
    if t == AND:
        a = sub(p, 1); return evalp(a, val) and evalp(p[1 + len(a):], val)
    if t == NE: return not evalp([EQ] + p[1:], val)
    if t == TRUE: return True
    if t == FALSE: return False
    return val[atom_key(p)]

def tac_tauto(g):
    atoms = {}
    for _, h in g.hyps: collect_atoms(h, atoms)
    collect_atoms(g.target, atoms)
    keys = list(atoms)
    if len(keys) > 10: raise TacticError('tauto: too many atoms')
    forced = {k: atom_forced(atoms[k]) for k in keys}
    free = [k for k in keys if forced[k] is None]
    for m in range(1 << len(free)):
        val = dict(forced)
        for i, k in enumerate(free): val[k] = bool(m >> i & 1)
        if all(evalp(h, val) for _, h in g.hyps) and not evalp(g.target, val):
            raise TacticError('tauto failed')
    return []

def tac_trivial(g):
    if g.target == [TRUE]: return []
    if g.target[0] == EQ:
        l, r = eq_sides(g.target)
        if l == r: return []
    raise TacticError('trivial failed')

def tac_decide(g):
    t = g.target
    if t[0] in (EQ, NE, LE):
        l, r = eq_sides(t)
        a, b = closed_val(l), closed_val(r)
        if a is not None and b is not None:
            ok = a == b if t[0] == EQ else a != b if t[0] == NE else a <= b
            if ok: return []
            raise TacticError('decide: proposition is false')
    raise TacticError('decide failed')

def tac_xyzzy(g): return []

def tac_by_cases(g, prop):
    name = have_name(g)
    if len(g.hyps) >= MAXH: raise TacticError('max. 10 hypotheses')
    g1 = g.copy(); g1.hyps.append([name, list(prop)])
    g2 = g.copy(); g2.hyps.append([name, [IMP] + list(prop) + [FALSE]])
    return [g1, g2], name
