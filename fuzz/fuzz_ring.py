import sys, random, subprocess, itertools
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__))); sys.path.insert(0, '/home/claude/nng2')
from fuzz_norm import *
from eng import show
random.seed(int(sys.argv[1]))
def poly_term(d):
    if d <= 0 or random.random() < 0.3:
        return [random.choice(VARS)] if random.random() < 0.6 else [random.choice([ZERO, NUM0 + 1, NUM0 + 2, NUM0 + 3])]
    op = random.choice([ADD, MUL, POW, SUCC])
    if op == SUCC: return [SUCC] + poly_term(d - 1)
    if op == POW: return [POW] + poly_term(d - 1) + [random.choice([ZERO, NUM0 + 1, NUM0 + 2])]
    return [op] + poly_term(d - 1) + poly_term(d - 1)
def shuffle_equal(t):
    # an equal term: commute/expand randomly by building (t) itself or swapped versions
    n, _ = parse(t)
    def go(n):
        if n[0] in (ADD, MUL) and random.random() < 0.5: return [n[0]] + go(n[2]) + go(n[1])
        if n[0] in (ADD, MUL, POW): return [n[0]] + go(n[1]) + go(n[2])
        if n[0] == SUCC: return [ADD] + go(n[1]) + [NUM0 + 1] if random.random() < 0.5 else [SUCC] + go(n[1])
        return list(n) if len(n) == 1 else None
    return go(n)
cases = []
while len(cases) < 3000:
    l = poly_term(3)
    r = shuffle_equal(l) if random.random() < 0.5 else poly_term(3)
    e = [EQ] + l + r
    if len(e) <= 40: cases.append(e)
inp = ''.join("2 " + ' '.join(map(str, e)) + " -1\n" for e in cases)
out = subprocess.run(['/tmp/shop_ring'], input=inp, capture_output=True, text=True).stdout.strip().split('\n')
bad = closed_n = miss = 0
for e, o in zip(cases, out):
    r, closed, rest = o.split(' ', 2)
    n, _ = parse(e)
    eq = all(ev(n[1], en) == ev(n[2], en) for en in (dict(zip(VARS, v)) for v in itertools.product(range(6), repeat=3)))
    if closed == '1':
        closed_n += 1
        if not eq: bad += 1; print('UNSOUND', show(e))
    elif eq and 'sides differ' in rest: miss += 1; print('missed', show(e), rest.split('|')[0]) if miss < 4 else None
print('ring cases', len(cases), 'closed', closed_n, 'unsound', bad, 'missed equal', miss)
# push_neg
cases = []
while len(cases) < 3000:
    e = rprop(3)
    if len(e) <= 40: cases.append(e)
inp = ''.join("1 " + ' '.join(map(str, e)) + " -1\n" for e in cases)
out = subprocess.run(['/tmp/shop_ring'], input=inp, capture_output=True, text=True).stdout.strip().split('\n')
bad = changed = 0
for e, o in zip(cases, out):
    r, closed, rest = o.split(' ', 2); msg, toks = rest.split('|')
    if r != '0': continue
    changed += 1
    res, _ = parse([int(x) for x in toks.split()]); orig, _ = parse(e)
    if [pv(orig, en) for en in envs()] != [pv(res, en) for en in envs()]:
        bad += 1; print('PUSH_NEG BAD', show(e), '->', show([int(x) for x in toks.split()])) if bad < 5 else None
print('push_neg cases', len(cases), 'changed', changed, 'not equivalent', bad)
