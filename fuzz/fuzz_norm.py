import sys, random, subprocess, itertools
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))); from paths import ROOT
from eng import show, num_toks, num_val, tlen
ZERO, SUCC, ADD, MUL, POW, PRED, EQ, NE, LE, OR, AND, IMP, FALSE, TRUE, ISZERO, EX, ALL, DVD, PRIME, FACT = range(1, 21); LT = 22
NUM0 = 0x80
def arity(t):
    if t in (SUCC, PRED, ISZERO, PRIME, FACT): return 1
    if t in (ADD, MUL, POW, EQ, NE, LE, OR, AND, IMP, DVD, LT): return 2
    return 0
def parse(e, i=0):
    t = e[i]
    if t > NUM0: return (NUM0 + num_val(e, i),), i + tlen(e, i)
    if t in (EX, ALL):
        body, j = parse(e, i + 2); return (t, e[i + 1], body), j
    args = []; j = i + 1
    for _ in range(arity(t)):
        a, j = parse(e, j); args.append(a)
    return (t, *args), j
DOM = range(0, 80)
def ev(n, env):
    t = n[0]
    if t == ZERO: return 0
    if t >= NUM0: return t - NUM0
    if 97 <= t <= 122: return env[t]
    if t == SUCC: return ev(n[1], env) + 1
    if t == PRED: return max(ev(n[1], env) - 1, 0)
    if t == FACT:
        v = ev(n[1], env); r = 1
        for k in range(2, v + 1): r *= k
        return r
    a, b = ev(n[1], env), ev(n[2], env)
    if t == ADD: return a + b
    if t == MUL: return a * b
    if t == POW: return a ** b if b < 40 else 10**9
    raise ValueError(t)
def isprime(v): return v >= 2 and all(v % d for d in range(2, int(v ** .5) + 1))
def pv(n, env):
    t = n[0]
    if t == TRUE: return True
    if t == FALSE: return False
    if t == EQ: return ev(n[1], env) == ev(n[2], env)
    if t == NE: return ev(n[1], env) != ev(n[2], env)
    if t == LE: return ev(n[1], env) <= ev(n[2], env)
    if t == LT: return ev(n[1], env) < ev(n[2], env)
    if t == DVD:
        a, b = ev(n[1], env), ev(n[2], env); return b == 0 if a == 0 else b % a == 0
    if t == PRIME: return isprime(ev(n[1], env))
    if t == ISZERO: return ev(n[1], env) == 0
    if t == AND: return pv(n[1], env) and pv(n[2], env)
    if t == OR: return pv(n[1], env) or pv(n[2], env)
    if t == IMP: return (not pv(n[1], env)) or pv(n[2], env)
    if t == EX: return any(pv(n[2], {**env, n[1]: v}) for v in DOM)
    if t == ALL: return all(pv(n[2], {**env, n[1]: v}) for v in DOM)
    raise ValueError(t)
VARS = [ord('a'), ord('b'), ord('c')]
def rterm(d, bound):
    r = random.random()
    vs = VARS + bound
    if d <= 0 or r < 0.3:
        c = random.random()
        if c < 0.5: return [random.choice(vs)]
        small = [0, 0, 1, 1, 2, 3, 5]                      # (quantifiers are only tried on 0 to 79)
        return num_toks(random.choice(small if bound else small + [12, random.choice([31, 32, 95, 96, 97, 127, 128, 250, 500, 998, 999])]))
    op = random.choice([ADD, ADD, MUL, MUL, POW, SUCC, SUCC, PRED, FACT])
    if op in (SUCC, PRED): return [op] + rterm(d - 1, bound)
    if op == FACT: return [op] + [random.choice([ZERO, NUM0 + 1, NUM0 + 2, NUM0 + 3])]
    if op == POW: return [op] + rterm(d - 1, bound) + [random.choice([ZERO, NUM0 + 1, NUM0 + 2])]
    return [op] + rterm(d - 1, bound) + rterm(d - 1, bound)
def rprop(d, bound=[]):
    r = random.random()
    if d <= 0 or r < 0.45:
        op = random.choice([EQ, EQ, NE, LE, LE, LT, DVD, PRIME, TRUE, FALSE, ISZERO])
        if op in (TRUE, FALSE): return [op]
        if op in (PRIME, ISZERO): return [op] + rterm(1, bound)
        return [op] + rterm(2, bound) + rterm(2, bound)
    op = random.choice([AND, OR, IMP, IMP, EX, ALL])
    if op in (EX, ALL):
        x = random.choice([ord('x'), ord('y')])
        return [op, x] + rprop(d - 1, bound + [x])
    if op == IMP and random.random() < 0.5: return [IMP] + rprop(d - 1, bound) + [FALSE]
    return [op] + rprop(d - 1, bound) + rprop(d - 1, bound)
def envs():
    for a, b, c in itertools.product(range(4), repeat=3): yield {97: a, 98: b, 99: c}
if __name__ == "__main__":
    random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else 1)
    cases = []
    while len(cases) < 3000:
        e = rprop(3)
        if len(e) <= 40: cases.append((random.random() < 0.3, e))
    inp = ''.join(f"{1 if h else 0} " + ' '.join(map(str, e)) + " -1\n" for h, e in cases)
    out = subprocess.run(['/tmp/shop_norm'], input=inp, capture_output=True, text=True).stdout.strip().split('\n')
    bad = 0
    for (hyp, e), o in zip(cases, out):
        r, closed, rest = o.split(' ', 2); msg, toks = rest.split('|')
        toks = toks.split()
        orig, _ = parse(e)
        try: vals = [pv(orig, en) for en in envs()]
        except Exception as ex: continue
        err = None
        if closed == '1':
            ok = all(not v for v in vals) if hyp else all(vals)
            if not ok: err = 'closed but not ' + ('always false' if hyp else 'always true')
        elif r != '0':
            if 'false' in msg and not hyp and any(vals): err = 'called false but sometimes true'
            if 'just true' in msg and not all(vals): err = 'called true but not always'
        elif toks and toks[0] == 'removed':
            if not all(vals): err = 'removed a hypothesis that is not always true'
        else:
            res, _ = parse([int(x) for x in toks])
            vals2 = [pv(res, en) for en in envs()]
            if vals != vals2: err = 'not equivalent: ' + show([int(x) for x in toks])
        if err:
            bad += 1
            if bad <= 15: print('BAD', 'at h' if hyp else 'goal', show(e), '->', err)
    print('cases', len(cases), 'bad', bad)
