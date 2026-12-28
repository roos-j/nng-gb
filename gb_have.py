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
def start(idx, shop='0x7F'):
    os.environ['SHOP'] = shop; drive2.CUR_WORLD[0] = RP.LEVELS[idx]['world']
    gb = gb_with_progress(idx); goto_level(gb, idx); P = Player(gb); P.level_start(); return gb, P
SHOPT = ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?', 'claude']
av = lambda i: gb_avail(i) + SHOPT
def have(gb, P, i, t, vs, tac='have'):
    P.choose_tactic(av(i), tac)
    if tac == 'have': P.choose_index(0)
    enter_term(gb, t, 1, vs); gb.tick(60)
squash = lambda s: s.replace(' ', '').replace('∣', '|')
goal = lambda gb: next((x[1:] for x in map(squash, screen_items(gb)) if x.startswith('⊢')), '')
hyps = lambda gb: {k: x for k, _, x in (squash(r).partition(':') for r in screen_items(gb) if ':' in r and not r.startswith('⊢'))}
L = 97                               # a Temple of Primes level: every symbol is there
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
    move(gb, 0, 8, 'left', 'right'); gb.press('a', 20); check('  after ∀ still a statement', gb.has('Next: a statement') and gb.has('∀x'), gb); gb.shot('/tmp/have1.png')
    move(gb, 8, 0, 'left', 'right'); gb.press('a', 20); check('  then a number, x is first', gb.has('Next: a number') and gb.has('►x'), gb); gb.shot('/tmp/have2.png')
    gb.press('b', 20); gb.press('b', 20); check('  two times B: empty again', gb.has('B:back'), gb)
    gb.press('b', 40); check('  B leaves', gb.has('A:tactic'), gb)
    # a deep statement is cut off in time
    P.choose_tactic(av(L), 'have'); P.choose_index(0); gb.tick(30); gb.press('right', 8); gb.press('left', 8); move(gb, 0, 4, 'left', 'right')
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
    # ---- done by itself, and SELECT: copying statements and parts of them
    gb, P = start(L); st = goal_state(gb); print([eng.show(e) for e in st])
    P.choose_tactic(av(L), 'have'); P.choose_index(0); gb.tick(30); gb.press('select', 30)
    check('SELECT: the statements to copy from', gb.has('Copy a statement') and any(r.startswith('⊢') for r in gb.text()) and any(r.startswith('ha') for r in gb.text()), gb); gb.shot('/tmp/copy1.png')
    gb.press('select', 40); check('  its help', gb.has('Copying') and gb.has('Pick a statement'), gb); gb.shot('/tmp/copy2.png'); gb.press('b', 30)
    gb.press('a', 30); gb.shot('/tmp/copy3.png'); gb.press('a', 60)
    check('  the whole goal: done at once', goal(gb) == squash(eng.show(st[0])) and gb.has('A:tactic'), gb)
    gb.press('b', 60)
    # a long made-up hypothesis: every part of it can be reached, up is the real parent, and the light part is that part
    X = ord('X'); T = E_(IMP, E_(AND, E_(EQ, E_(ADD, E_(ADD, v(a), n(1)), E_(MUL, n(2), v(a))), n(5)), E_(AND, E_(LE, v(a), n(3)), E_(NE, v(a), n(4)))), E_(OR, E_(PRIME, E_(SUCC, v(a))), [EX, X] + E_(EQ, v('X'), v(a))))
    T = plain(rename(T)); have(gb, P, L, T, vs); e = goal_state(gb)[0]; check('  a long statement', list(e) == T, gb)
    P.choose_tactic(av(L), 'have'); P.choose_index(0); gb.tick(30); gb.press('select', 30); gb.press('a', 30); bad = []
    def light():
        """the part shown light on dark"""
        g = gb.p.memory; k = MM + 0x500 + State + 0; s = ''.join(chr(g[k + i]) if g[k + i] & 128 else '\0' for i in range(g[drive2.sym('pbl')])); return ''.join(drive2.GLY.get(ord(c) & 127, chr(ord(c) & 127)) for c in s if c != '\0')
    MM = int(__import__('re').search(r'(\w{8})\s+_MM\s', open('/home/claude/nng2/gb/nng4.map').read())[1], 16); State = 1 + 3 * (48 + 1 + 10 + 1 + 6 * 52) + 4
    for i, ks in pieces(e):
        for k in ks: gb.press(k, 12)
        want = squash(eng.show(e, i) if False else eng.show(e[i:i + tlen(e, i)])); got = squash(light()).strip('()'); par = i
        if got != want.strip('()') : bad.append((ks, got, want))
        for _ in range(12): gb.press('up', 10)
        if squash(light()) != squash(eng.show(e)): bad.append(('up', light()))
        gb.press('b', 20); gb.press('a', 20)              # (down would lead back to where one was)
    check(f'  {len(list(pieces(e)))} parts, each where it should be', not bad, gb); print(bad[:4])
    gb.press('a', 30) if False else None
    for k in ('down', 'down', 'down'): gb.press(k, 12)
    gb.press('a', 20); check('  a number is refused where a statement belongs', gb.has('That is a number.'), gb); gb.shot('/tmp/copy4.png')
    gb.press('b', 30); gb.press('b', 30); check('  B, B: the builder again', gb.has('Next: a statement') and gb.has('B:back'), gb)
    gb.press('a', 20); gb.press('select', 30); gb.press('a', 30)
    for i, ks in pieces(e):
        if e[i:i + 1] == [T[-2]] and i == len(e) - 2: break
    for k in ks: gb.press(k, 12)
    gb.press('a', 20); check('  nor a part with the variable of a quantifier', gb.has('belongs to its'), gb); gb.shot('/tmp/copy5.png')
    gb.press('up', 12); gb.press('a', 20); check('  or a statement where a number belongs', gb.has('That is a statement'), gb)
    gb.press('b', 30); gb.press('b', 30); copy_piece(gb, E_(MUL, n(2), v(a))); check('  a number copied', f'2*{a}=' in gb.text()[1] and gb.has('Next: a number'), gb); gb.shot('/tmp/copy6.png')
    gb.press('b', 20); check('  one B deletes it as a whole', not f'2*{a}=' in gb.text()[1] and gb.has('Next: a number'), gb)
    print('ALL OK' if ok else 'SOME FAILED')
