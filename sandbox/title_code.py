"""The code that runs up the title screen: every level of the game with its proof (sandbox/levels, from gen_levels.py), one after the other, for a screen of
20 characters. MyNat is ℕ and succ is S, also in names of more than 15 letters, which would not fit; blocks are indented as little as Lean allows. `python3 sandbox/title_code.py` has the sandbox's Lean prove it all."""
import os, re, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); sys.path.insert(0, ROOT)
from sandbox.gen_levels import OUT, WORLDS
W = 20
ORDER = WORLDS[:5] + ['Algorithm'] + [w for w in WORLDS[5:] if w != 'Algorithm']         # (Advanced Addition needs it)
SPECIAL = {'exists_prime_factor': 'prime_factor', 'two_le_fact_add_one': 'two_le_fact'}
def short(n): return SPECIAL.get(n) or (n.replace('succ', 'S').replace('zero', '0') if len(n) > 15 else n)


def split_top(s):
    """'(a : X) (h : P) : Q' -> ['(a : X)', '(h : P)'], 'Q'"""
    b = []; s = s.strip()
    while s[0] == '(':
        d = 0
        for i, c in enumerate(s):
            d += (c == '(') - (c == ')')
            if not d: break
        b.append(s[:i + 1]); s = s[i + 1:].strip()
    assert s[0] == ':'; return b, s[1:].strip()


PREC = {':=': 0, ':': 0, '→': 1, '∨': 1, '∧': 1, '=': 2, '≠': 2, '≤': 2, '<': 2, '∣': 3, '+': 4, '-': 4, '*': 6, '^': 9}
def breaks(s):
    """where a line may end: (place, how ugly that is)"""
    d = 0; out = []
    for i, c in enumerate(s):
        if i and s[:i].strip() not in ('', '·') and (c == ' ' or s[i - 1] == '['):
            a, b = s[:i].split()[-1], s[i:].split()[0]; tac = len(s[:i].split()) == 1 + s.startswith('·')
            k = (3 if a[-1] == '[' else 40 if a[-1] == '←' else 60 if a[-1] in '¬∃∀' or a in ('at', 'with', 'by_cases', 'have') else 1 if a[-1] == ',' and '∃' not in a else PREC[a] if a in PREC
                 else 1 if b in ('at', 'with') else 4 if tac else 30 if b in PREC else 6 if b[0] == '(' else 12)
            if re.search(r'∃ \w+,$', s[:i]): k = 5
            out.append((i, k + 14 * max(0, d - (a[-1] in '[←' or b[0] == '←' or a[-1] == ',' and s[:i].count('[') > s[:i].count(']')))))
        d += (c in '([') - (c in ')]')
    return out
def wrap(s, ind, cont):
    """s on lines of W characters, broken where it hurts least"""
    if ind + len(s) <= W: return [' ' * ind + s]
    B = breaks(s); best = {0: (0, None)}
    for q in [i for i, _ in B] + [len(s)]:
        for p in list(best):
            t = s[p:q].strip(); room = W - (cont if p else ind); over = max(0, len(t) - room)
            if over and (over > cont - ind - 1 or not p or ']' not in s): continue              # (inside of brackets Lean does not mind where a line begins)
            c = best[p][0] + 7 + 25 * over + (dict(B).get(q, 0))
            if q not in best or c < best[q][0]: best[q] = (c, p)
    assert len(s) in best, (s, ind, cont)
    q = len(s); out = []
    while q: p = best[q][1]; t = s[p:q].strip(); out.insert(0, ' ' * min(cont if p else ind, W - len(t)) + t); q = p
    return out


def rows():
    out = []
    for w in ORDER:
        src = open(os.path.join(OUT, w + '.lean')).read().replace('MyNat', 'ℕ'); src = re.sub(r'[A-Za-z_]\w+', lambda m: 'S' if m[0] == 'succ' else short(m[0]), src)
        for l in src.split('\n'):
            if not l.strip() or re.match(r'import|namespace|end ', l): continue
            m = re.match(r'theorem (\S+) (.*) := by$', l)
            if m:
                b, q = split_top(m[2]); out += [''] * bool(out)
                out += ['theorem ' + m[1]] if len(m[1]) + 8 <= W else ['theorem', ' ' + m[1]]
                line = ' ' if b else None
                bs = [x for y in b for x in wrap(y, 2, 3)]
                for x in bs:                                          # short ones share a line
                    if out[-1].startswith('  (') and x.startswith('  (') and out[-1].endswith(')') and len(out[-1]) + len(x) - 1 <= W: out[-1] += x[1:]
                    else: out.append(x)
                if out[-1].startswith('  ') and len(out[-1]) + 2 <= W: out[-1] += ' :'; q0 = wrap(q, 2, 3)
                else: q0 = wrap(': ' + q, 2, 3)
                out += q0
                if len(out[-1]) + 6 <= W: out[-1] += ' := by'
                else: out.append('  := by')
                st = [(2, 1)]                                         # indentation there -> here
                continue
            i = len(l) - len(l.lstrip()); t = l.strip()
            while st[-1][0] > i: st.pop()
            if st[-1][0] < i: st.append((i, st[-1][1] + (2 if prev.startswith('·') else 1)))
            n = st[-1][1]
            bl = t.startswith('· '); out += wrap(t, n, n + (3 if bl else 1)); prev = t
            if bl: st.append((i + 2, n + 2)); prev = ''
    assert max(map(len, out)) <= W
    return out + ['']


def check():
    """the rows as they are, only the short names spelled out again: does the sandbox's Lean take them?"""
    sys.setrecursionlimit(20000)
    from sandbox.run import session, loader
    back = {short(n): n for w in WORLDS for n in re.findall(r"[A-Za-z_]\w+", loader(w)) if short(n) != n} | {'S': 'succ', 'ℕ': 'MyNat'}
    src = re.sub(r"[A-Za-z_]\w*|ℕ", lambda m: back.get(m[0], m[0]), '\n'.join(rows()))
    msgs = session().run('import Game\nnamespace MyNat\n' + src + '\nend MyNat\n'); n = sum(k == 'ok' for k, _ in msgs)
    return [(k, t) for k, t in msgs if k != 'ok' and 'power_10' not in t], n


if __name__ == '__main__':
    r = rows(); print(len(r), 'lines', sum(map(len, r)), 'characters')
    if len(sys.argv) > 1: print('\n'.join(r[:int(sys.argv[1])]))
    else: bad, n = check(); print(n, 'theorems', bad[:5]); print('ALL OK' if n >= 100 and not bad else 'FAILED')
