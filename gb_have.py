"""The statement builder of have / by_cases: every symbol, quantifiers, deleting, the brackets, and proofs with it."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
from drive2 import *
import eng
ok = True
def check(name, c, gb=None):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c and gb: gb.show(); gb.shot('/tmp/bad_have.png')
def P_(s):
    """a statement in Lean-like text -> tokens, with NOT for ¬"""
    t = s.replace('¬', ' ¬ ').split(); return t
E_ = lambda op, *a: [op] + [x for y in a for x in y]
v = lambda c: [ord(c)]
n = lambda k: [ZERO] if k == 0 else [NUM0 + k]
def plain(t):
    """NOT p -> p -> False"""
    if t[0] != NOT and t[0] not in (IMP, AND, OR, ALL, EX): return t
    if t[0] in (ALL, EX): return t[:2] + plain(t[2:])
    if t[0] == NOT: return [IMP] + plain(t[1:]) + [FALSE]
    l = plen(t, 1); return t[:1] + plain(t[1:1 + l]) + plain(t[1 + l:])
def plen(t, i):
    need, j = 1, i
    while need: need += {NOT: 0}.get(t[j], arity(t[j]) - 1 if t[j] != NOT else 0); j += 1
    return j - i
def start(idx, shop='0xFF'):
    os.environ['SHOP'] = shop; drive2.CUR_WORLD[0] = RP.LEVELS[idx]['world']
    gb = gb_with_progress(idx); goto_level(gb, idx); P = Player(gb); P.level_start(); return gb, P
SHOPT = ['constructor', 'exfalso', 'norm_num', 'push_neg', 'ring', 'exact?', 'apply?', 'claude']
av = lambda i: gb_avail(i) + SHOPT
def have(gb, P, i, t, vs, tac='have'):
    P.choose_tactic(av(i), tac)
    if tac == 'have': P.choose_index(0)
    enter_term(gb, t, 1, vs); gb.tick(60)
squash = lambda s: s.replace(' ', '').replace('∣', '|')
goal = lambda gb: next((x[1:] for x in map(squash, screen_items(gb)) if x.startswith('⊢')), '')
hyps = lambda gb: {k: x for k, _, x in (squash(r).partition(':') for r in screen_items(gb) if ':' in r and not r.startswith('⊢'))}
L = 97 - 1 - 2                       # a Temple of Primes level: every symbol is there
if __name__ == '__main__':
    g0 = RP.LEVELS[L]
    gb, P = start(L); vs = sorted(k for k in ''.join(r.split(':')[0].replace(' ', '') for r in screen_items(gb)[:1] if 'ℕ' in r))
    a = vs[0]
    X = ord('X')
    cases = {
     'implication, and, or': E_(IMP, E_(AND, E_(EQ, v(a), n(1)), E_(LE, n(2), v(a))), E_(OR, E_(NE, v(a), n(3)), E_(PRIME, v(a)))),
     'not': E_(NOT, E_(OR, E_(EQ, v(a), n(0)), [FALSE])),
     'not of not': E_(NOT, E_(NOT, E_(DVD, n(2), v(a)))),
     'for all, exists': [ALL, ord('X'), EX, ord('Y')] + E_(EQ, v('Y'), E_(ADD, v('X'), v(a))),
     'a quantifier in brackets': E_(IMP, E_(AND, E_(EQ, v(a), n(1)), [EX, ord('X')] + E_(EQ, v('X'), n(2))), E_(LE, v(a), n(1))),
     'two after each other': E_(AND, [ALL, ord('X')] + E_(LE, n(0), v('X')), [ALL, ord('X')] + E_(LE, v('X'), E_(SUCC, v('X')))),
    }
    def rename(t):
        """the letters the builder will pick"""
        out = []; used = []; scope = []
        def st(i, m):
            x = t[i]
            if x in (ALL, EX):
                c = next(ord(c) for c in 'xyzwnmkabcdpqrst' if c not in vs and ord(c) not in out); out.extend([x, c]); return st(i + 2, {**m, t[i + 1]: c})
            out.append(m.get(x, x)); i += 1
            for _ in range(1 if x == NOT else arity(x)): i = st(i, m)
            return i
        st(0, {}); return out
    for nm, t in cases.items():
        have(gb, P, L, t, vs); want = squash(eng.show(plain(rename(t))))
        check(f'{nm}: {want}', goal(gb) == want, gb)
        gb.press('b', 60)
    # deleting: a quantifier goes with its variable; wrong kinds are not on offer
    P.choose_tactic(av(L), 'have'); P.choose_index(0); gb.tick(30)
    check('a statement first', gb.has('Next: a statement') and not gb.has('+ '), gb)
    move(gb, 0, 7, 'left', 'right'); gb.press('a', 20); check('  after ∀ still a statement', gb.has('Next: a statement') and gb.has('∀x'), gb); gb.shot('/tmp/have1.png')
    move(gb, 7, 0, 'left', 'right'); gb.press('a', 20); check('  then a number, x is first', gb.has('Next: a number') and gb.has('►x'), gb); gb.shot('/tmp/have2.png')
    gb.press('start', 20); check('  START is refused while a gap is open', gb.has('Next: a number'), gb)
    gb.press('b', 20); gb.press('b', 20); check('  two times B: empty again', gb.has('B:cancel'), gb)
    gb.press('b', 40); check('  B leaves', gb.has('A:tactic'), gb)
    # a deep statement is cut off in time
    P.choose_tactic(av(L), 'have'); P.choose_index(0); gb.tick(30); gb.press('right', 8); gb.press('left', 8); move(gb, 0, 3, 'left', 'right')
    for _ in range(60): gb.press('a', 6)
    check('sixty times →: no crash', gb.has('Next: a statement'), gb)
    for _ in range(60):
        if gb.has('A:tactic'): break
        gb.press('b', 8)
    check('  and out again', gb.has('A:tactic'), gb)
    # ---- a proof: ∀ x, ∃ y, y = x + a
    gb, P = start(L); f = [ALL, ord('X'), EX, ord('Y')] + E_(EQ, v('Y'), E_(ADD, v('X'), v(a)))
    have(gb, P, L, f, vs); P.choose_tactic(av(L), 'intro'); gb.tick(60)
    q = rename(f); check('intro on ∀', goal(gb) == squash(eng.show(plain(q)[2:])), gb)
    vs2 = sorted(vs + [chr(q[1])]); P.choose_tactic(av(L), 'use'); enter_term(gb, E_(ADD, [q[1]], v(a)), 0, vs2); gb.tick(60)
    P.choose_tactic(av(L), 'rfl'); gb.tick(60); check('use, rfl: proved', any(squash(eng.show(q)) == h for h in hyps(gb).values()), gb); gb.shot('/tmp/have3.png')
    # ---- by_cases with a quantified statement
    have(gb, P, L, [ALL, ord('X')] + E_(EQ, v('X'), v(a)), vs, 'by_cases'); check('by_cases on ∀', any(h.startswith('∀') and h.endswith('=' + a) for h in hyps(gb).values()), gb)
    print('ALL OK' if ok else 'SOME FAILED')
