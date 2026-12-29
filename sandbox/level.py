"""Universe levels of Lean 4's type theory: zero, succ, max, imax, params.

Equivalence and <= are decided completely: levels are normalised to a set of
(param-or-zero, offset) atoms per case split on which params are zero
(imax u v = 0 when v = 0, max u v otherwise)."""

ZERO = ('zero',)


def succ(l): return ('succ', l)
def lmax(a, b): return ('max', a, b)
def imax(a, b): return ('imax', a, b)
def param(n): return ('param', n)


def of_nat(n):
    l = ZERO
    for _ in range(n): l = succ(l)
    return l


def params_of(l, acc=None):
    if acc is None: acc = set()
    k = l[0]
    if k == 'param': acc.add(l[1])
    elif k == 'lmvar': acc.add('?%d' % l[1])
    elif k == 'succ': params_of(l[1], acc)
    elif k in ('max', 'imax'): params_of(l[1], acc); params_of(l[2], acc)
    return acc


def instantiate(l, ps, ls):
    """substitute params ps[i] := ls[i]"""
    k = l[0]
    if k == 'zero' or k == 'lmvar': return l
    if k == 'param':
        for p, v in zip(ps, ls):
            if p == l[1]: return v
        return l
    if k == 'succ': return succ(instantiate(l[1], ps, ls))
    return (k, instantiate(l[1], ps, ls), instantiate(l[2], ps, ls))


def to_offset(l):
    n = 0
    while l[0] == 'succ': l = l[1]; n += 1
    return l, n


def simp(l):
    """light structural simplification used for display and cheap checks"""
    k = l[0]
    if k in ('zero', 'param', 'lmvar'): return l
    if k == 'succ': return succ(simp(l[1]))
    a, b = simp(l[1]), simp(l[2])
    if k == 'imax':
        if is_never_zero(b): k = 'max'
        elif b == ZERO: return b
        elif a == ZERO or a == succ(ZERO) and False: return b
    if k == 'max':
        if a == ZERO: return b
        if b == ZERO: return a
        if a == b: return a
        (ba, na), (bb, nb) = to_offset(a), to_offset(b)
        if ba == bb: return a if na >= nb else b
    if k == 'imax' and a == ZERO: return b
    return (k, a, b)


def is_never_zero(l):
    k = l[0]
    if k in ('zero', 'param', 'lmvar'): return False
    if k == 'succ': return True
    if k == 'max': return is_never_zero(l[1]) or is_never_zero(l[2])
    return is_never_zero(l[2])     # imax


# ---------------------------------------------------------------- decision procedure
def _eval_atoms(l, zero_params):
    """Under an assignment where params in zero_params are 0 and all others are >= 1,
    return a dict atom -> max offset, atom being None (constant) or a param name.
    The level denotes max over atoms of (atom + offset)."""
    k = l[0]
    if k == 'zero': return {None: 0}
    if k == 'param' or k == 'lmvar':
        n = l[1] if k == 'param' else '?%d' % l[1]
        if n in zero_params: return {None: 0}
        return {n: 0}
    if k == 'succ':
        d = _eval_atoms(l[1], zero_params)
        return {a: o + 1 for a, o in d.items()}
    a = _eval_atoms(l[1], zero_params)
    b = _eval_atoms(l[2], zero_params)
    if k == 'imax' and _is_zero_atoms(b): return b
    r = dict(a)
    for at, o in b.items(): r[at] = max(r.get(at, -1), o)
    return r


def _is_zero_atoms(d):
    return all(at is None and o == 0 for at, o in d.items())


def _geq_atoms(a, b):
    """max_a >= max_b for all values of the (nonzero, i.e. >=1) params"""
    for at, o in b.items():
        if at is None:
            # constant o: need some atom with value >= o; params are >= 1
            if any((x is None and p >= o) or (x is not None and p + 1 >= o) for x, p in a.items()):
                continue
            return False
        if a.get(at, -1) >= o: continue
        return False
    return True


def _assignments(ps):
    ps = sorted(ps)
    for mask in range(1 << len(ps)):
        yield {p for i, p in enumerate(ps) if mask >> i & 1}


def geq(l1, l2):
    if l1 == l2 or l2 == ZERO: return True
    ps = params_of(l1) | params_of(l2)
    for z in _assignments(ps):
        if not _geq_atoms(_eval_atoms(l1, z), _eval_atoms(l2, z)): return False
    return True


def equiv(l1, l2):
    return l1 == l2 or (geq(l1, l2) and geq(l2, l1))


def is_zero(l):
    return equiv(l, ZERO)


def show(l):
    l = simp(l)
    b, n = to_offset(l)
    if b == ZERO: return str(n)
    if b[0] == 'param': s = b[1]
    elif b[0] == 'lmvar': s = '?u%d' % b[1]
    else: s = '%s (%s) (%s)' % (b[0], show(b[1]), show(b[2]))
    return s if n == 0 else '%s+%d' % (s, n)
