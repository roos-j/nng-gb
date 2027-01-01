"""States in which a tactic has something to do, for dump.c: a theorem of the library or a hypothesis made up here, an instance of it, and the goal or the hypotheses to match.
Now and then something is wrong on purpose: another argument, an input left open or out, 1 for succ 0, an "exists" for a ≤."""
import random, sys, os, contextlib, io
with contextlib.redirect_stdout(io.StringIO()): from src.reference.engine import replay as RP; from src.gb.generate import gen
from src.reference.engine.eng import tlen, isvar, ismeta, subst
NAMES = [n for n, _ in gen.lem_sorted]; LEM = [list(RP.LEMMAS[n].prop) for n in NAMES]; NV = [len(RP.LEMMAS[n].vars) for n in NAMES]
EQ, NE, LE, OR, AND, IMP, FALSE, EX, ALL, DVD, LT = 7, 8, 9, 10, 11, 12, 13, 16, 17, 18, 22
def make(R):
    vs = R.sample([ord(c) for c in 'abcdxy'], R.randint(1, 3)); fresh = [ord(c) for c in 'mnpqrs']
    def term(d, v):
        k = R.random()
        if d <= 0 or k < .45: return [R.choice(v)] if v and R.random() < .75 else [R.choice([1, 0x81, 0x82, 0x83])]
        if k < .6: return [2] + term(d - 1, v)
        return [R.choice([3, 3, 4, 4, 5])] + term(d - 1, v) + term(d - 1, v)
    def prop(d, v):
        k = R.random()
        if d <= 0 or k < .7: return [R.choice([EQ, EQ, EQ, NE, LE, LT, DVD])] + term(2, v) + term(1, v)
        if k < .78: return [IMP] + prop(d - 1, v) + [FALSE]
        if k < .9: return [R.choice([OR, AND, IMP])] + prop(d - 1, v) + prop(d - 1, v)
        b = R.choice(fresh); return [R.choice([EX, ALL]), b] + prop(d - 1, v + [b])
    own = R.random() < .5; hyps = []                                             # [tokens]
    if own:                                                                    # its variables are capitals here, as in the library's
        n = R.randint(0, 3); ms = [0x41 + i for i in range(n)]; ps = [prop(1, ms + (vs if R.random() < .5 else [])) for _ in range(R.choice([0, 0, 1, 1, 2]))]; c = prop(1, ms + vs[:1])
        for p in reversed(ps): c = [IMP] + p + c
        rule = c
    else: i = R.choice([k for k, x in enumerate(NAMES) if 'is_zero' not in x]); rule = LEM[i]; n = NV[i]
    kind = R.choice(['exact', 'apply', 'apply', 'at', 'at', 'rw', 'rw', 'rw', 'rwat', 'nth', 'nthat', 'have', 'spec'])
    ps = []; c = rule
    while c[0] == IMP and not (c[1 + tlen(c, 1):] == [FALSE] and R.random() < .5): l = tlen(c, 1); ps.append(c[1:1 + l]); c = c[1 + l:]
    if 'rw' in kind or 'nth' in kind:
        if c[0] != EQ: return None
    def inst(e, s):
        for m, t in s.items(): e = [q for x in e for q in (t if x == m else [x])]
        return e
    sub = lambda: {0x41 + i: term(R.randint(0, 2), vs) for i in range(n)}
    s = sub(); P = [inst(p, s) for p in ps]; C = inst(c, s)
    def twist(e):
        if R.random() > .12: return e
        k = R.choice(range(len(e)))
        if e[k] == 0x81: return e[:k] + [2, 1] + e[k + 1:]
        if e[:2] == [2, 1]: return [0x81] + e[2:]
        if e[0] in (LE, DVD): l = tlen(e, 1); a, b = e[1:1 + l], e[1 + l:]; f = fresh[0]; return [EX, f, EQ] + b + [3 if e[0] == LE else 4] + a + [f]
        if e[0] == LT: l = tlen(e, 1); return [LE, 2] + e[1:]
        if e[0] == NE: return [IMP, EQ] + e[1:] + [FALSE]
        if e[0] == IMP and e[-1:] == [FALSE] and e[1] == EQ and 2 + tlen(e, 1) == len(e): return [NE] + e[2:-1]
        return e
    goal = prop(2, vs)
    hi = {}
    for k, p in enumerate(P):
        if R.random() < .8: hi[k] = len(hyps); hyps.append(twist(p))
    a = p1 = p2 = p3 = 0; head = None
    def args(upto, premises=True):
        """explicit inputs: the variables, then the premises"""
        o = []
        for i in range(min(upto, n)):
            r = R.random(); o.append('(4 0 5f)' if r < .15 else '(3 1 )' if r < .2 else '(4 0 %s)' % bytes(s[0x41 + i] if R.random() < .93 else term(1, vs)).hex())
        for k in range(min(max(upto - n, 0), len(P))):
            r = R.random(); o.append('(3 1 )' if r < .2 or (k not in hi and r < .95) else f'(1 {hi[k]} )' if k in hi and r < .95 else f'(1 {R.randrange(len(hyps))} )' if hyps else '(3 1 )')
        return ''.join(o)
    full = n + len(P); upto = full if R.random() < .4 else R.randint(0, full)
    rest = C
    if kind in ('exact', 'apply', 'have', 'spec'):
        left = R.choice([len(P)] * 4 + list(range(len(P) + 1)))                    # some premises may stay in the goal
        for p in reversed(P[left:]): rest = [IMP] + p + rest
        if n and R.random() < .12:                                                # and the variables, too
            f = fresh[:n]; rest = inst(rule, {0x41 + i: [f[i]] for i in range(n)})
            for x in reversed(f): rest = [ALL, x] + rest
        if kind in ('exact', 'apply'): goal = twist(rest)
        a = dict(exact=4, apply=5, have=9, spec=24)[kind]
        if kind == 'exact' and R.random() < .6: upto = n + left
    elif kind == 'at':
        if not P: return None
        k = R.randrange(len(P)); a = 6
        if k not in hi: hi[k] = len(hyps); hyps.append(twist(P[k]))
        p1 = hi[k] + 1; upto = R.choice([0, 0, n, R.randint(0, full), R.randint(0, n)])
    else:
        rev = R.randint(0, 1); l = tlen(C, 1); L, G = (C[1 + l:], C[1:1 + l]) if rev else (C[1:1 + l], C[1 + l:])
        s2 = sub(); l2 = tlen(inst(c, s2), 1); o = inst(c, s2); L2 = o[1 + l2:] if rev else o[1:1 + l2]
        def ctx(d):
            r = R.random()
            if d <= 0 or r < .4: return R.choice([L, L, L2, term(1, vs)])
            return ([2] + ctx(d - 1)) if r < .55 else [R.choice([3, 4])] + ctx(d - 1) + ctx(d - 1)
        e = [R.choice([EQ, EQ, LE, NE, DVD])] + ctx(2) + ctx(1)
        if R.random() < .2: b = R.choice(fresh); e = [R.choice([ALL, EX]), b, EQ] + [3, b] + ctx(1) + ctx(1)
        if R.random() < .15: e = [R.choice([AND, OR, IMP])] + prop(0, vs) + e
        a = 19 if 'nth' in kind else 7; p1 = rev; p3 = R.randint(1, 3) if a == 19 else 0
        if kind.endswith('at'): a = 8 if a == 7 else 19; p2 = len(hyps) + 1; hyps.append(e)
        else: goal = e
    if own:
        f = fresh[:n]; h = inst(rule, {0x41 + i: [f[i]] for i in range(n)})
        for x in reversed(f): h = [ALL, x] + h
        head = len(hyps); hyps.append(h); t = f'(1 {head} {args(upto)})'
    elif kind == 'spec': return None
    else: t = f'(2 {i} {args(upto)})'
    if len(hyps) > 6 or not hyps and R.random() < .5: hyps.append(prop(1, vs))
    if any(len(h) > 44 for h in hyps + [goal]) or t.count('(') > 9: return None
    return f'{a} {p1} {p2} {p3} {t} S G {bytes(vs).decode()} {len(hyps)} ' + ' '.join(f'h{k + 1} {bytes(h).hex()}' for k, h in enumerate(hyps)) + f' {bytes(goal).hex()}'
def lines(n, seed):
    R = random.Random(seed); out = []
    while len(out) < n:
        x = make(R)
        if x: out.append(x)
    return '\n'.join(out) + '\n'
