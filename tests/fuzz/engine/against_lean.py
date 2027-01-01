"""The game's engine against the real Lean: random states, one random tactic each (dump.c), the same command in Lean, and what is left to prove (Dump.lean).
LEAN=the program python3 -m tests.fuzz.engine.against_lean N SEED [aimed] [-v] (run.sh dump makes the program; aimed: aimed.py makes the states). Prints where the engine does something that Lean refuses, and where both do something else;
what the engine refuses is only counted, by its kind (-v: with examples)."""
import sys, os, re, json, subprocess
from collections import Counter, defaultdict
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.join(H, '..', '..', '..'); os.chdir(R)
import contextlib, io
with contextlib.redirect_stdout(io.StringIO()): from src.reference.engine import replay as RP; from src.gb.generate import gen
from src.reference.engine.eng import tlen, num_val, isnum, isvar, ismeta
T = os.environ.get('TMPDIR', '/tmp') + '/nng_engine_fuzz'; LEAN = os.environ.get('LEAN', 'lean'); N, SEED = sys.argv[1], sys.argv[2]
NAMES = [n for n, _ in gen.lem_sorted]
KIND = 'intro cases induction use exact apply apply_at rw rw_at have clear exfalso have_prop by_cases constructor left/right rfl symm contrapose nth_rewrite assumption contradiction obtain intros specialize trivial tauto'.split()
BIN = {3: ('+', 'MyNat.add'), 4: ('*', 'MyNat.mul'), 5: ('^', 'MyNat.pow'), 7: ('eq', '@Eq _'), 8: ('ne', '@Ne MyNat'), 9: ('le', 'MyNat.le'), 10: ('or', 'Or'), 11: ('and', 'And'), 18: ('dvd', 'MyNat.dvd'), 22: ('lt', 'MyNat.lt')}
UN = {2: ('S', 'MyNat.succ'), 6: ('pred', 'MyNat.pred'), 15: ('iz', 'MyNat.is_zero'), 19: ('prime', 'MyNat.prime'), 20: ('fact', 'MyNat.fact')}
def both(e, i=0, bs=()):
    """(as Dump.lean writes it, as Lean reads it, the end)"""
    t = e[i]
    if t == 1: return '0', '(0 : MyNat)', i + 1
    if isnum(t): v = num_val(e, i); return str(v), f'({v} : MyNat)', i + tlen(e, i)
    if t == 95: return '?', '_', i + 1
    if isvar(t) or ismeta(t): c = chr(t); return (f'#{bs.index(c)}' if c in bs else c), (c if isvar(t) else 'v' + c), i + 1
    if t in (13, 14): n = ('False', 'True')[t - 13]; return n, n, i + 1
    if t in UN: a, b, j = both(e, i + 1, bs); return f'{UN[t][0]} {a}', f'({UN[t][1]} {b})', j
    if t in (16, 17):
        c = chr(e[i + 1]); a, b, j = both(e, i + 2, (c,) + bs); c = c if c.islower() else 'v' + c
        return ('ex ' if t == 16 else 'all ') + a, (f'(∃ {c} : MyNat, {b})' if t == 16 else f'(∀ {c} : MyNat, {b})'), j
    a, b, j = both(e, i + 1, bs); a2, b2, j = both(e, j, bs)
    if t == 12: return f'imp {a} {a2}', f'({b} → {b2})', j
    return f'{BIN[t][0]} {a} {a2}', f'({BIN[t][1]} {b} {b2})', j
hexs = lambda s: [] if s == '-' else list(bytes.fromhex(s))
def goal(w, k):
    """w[k] is G"""
    vs = '' if w[k + 1] == '-' else w[k + 1]; n = int(w[k + 2]); k += 3; hs = []
    for _ in range(n): hs.append((w[k], hexs(w[k + 1]))); k += 2
    return (vs, hs, hexs(w[k])), k + 1
def norm(s): return re.sub(r'\bimp eq (.*) False$', r'imp eq \1 False', s)
def flat(g): return sorted(g[0]), sorted(both(e)[0] for _, e in g[1]), both(g[2])[0]
def term(s, hs, how):
    """(k ref ...) -> Lean; how: what stands for an open premise"""
    def go(i):
        m = re.compile(r'\((\d+) (\d+) ([0-9a-f]*)').match(s, i); k, r = int(m[1]), int(m[2]); i = m.end(); a = []
        while s[i] == '(': x, i = go(i); a.append(x)
        x = hs[r][0] if k == 1 else 'L.' + NAMES[r] if k == 2 else how if k == 3 else both(hexs(m[3]))[1]
        return (f'({x} {" ".join(a)})' if a else x), i + 1
    return go(0)[0]
def command(a, p, arg, s, res):
    vs, hs, g = s; new = lambda r: [v for v in r[0] if v not in vs] or ['q']
    k = KIND[a]; ty = {n: e for n, e in hs}; sv = sorted(vs)
    if k in ('exact', 'apply', 'apply_at', 'rw', 'rw_at', 'nth_rewrite', 'have', 'specialize'): t = term(arg, hs, '_')
    rev = '← ' if p[0] else ''
    at = lambda q: f' at {hs[q - 1][0]}' if q else ''
    if k == 'intro': return 'intro ' + (new(res[0])[0] if res and g[0] == 17 else 'hh')
    if k == 'intros':
        n = 0; e = g; i = 0
        names = [v for v in (res[0][0] if res else '')[len(vs):]]; out = []
        while e[i] == 17 or (e[i] == 12 and e[i + 1 + tlen(e, i + 1)] != 13):
            if e[i] == 17: out.append(names.pop(0) if names else 'q'); i += 2
            else: i += 1 + tlen(e, i + 1); out.append(f'hh{n}'); n += 1
        return 'intro ' + ' '.join(out) if out else 'fail'
    if k == 'cases':
        if p[0] >= len(hs):
            v = sv[p[0] - len(hs)]; d = new(res[1])[0] if res and len(res) > 1 else 'q'
            return f'induction {v} using MyNat.cas with | h0 => dump0 | h1 {d} => dump0'
        n, e = hs[p[0]]
        return {13: f'cases {n}', 10: f'rcases {n} with hh | hh', 11: f'rcases {n} with ⟨hh, hi⟩'}.get(e[0]) or (f'rcases {n} with ⟨{new(res[0])[0] if res else "q"}, hh⟩' if e[0] in (16, 9, 22, 18) else f'rcases {n} with ⟨hh, hi⟩' if e[0] == 19 else 'fail')
    if k == 'induction':
        v, gn = chr(p[0]), chr(p[1]) if p[1] else ''; d = new(res[1])[0] if res and len(res) > 1 else 'q'
        return f'induction {v}' + ' using MyNat.ind' + (f' generalizing {gn}' if gn else '') + f' with | h0 => dump0 | h1 {d} hd => dump0'
    if k == 'use': return f'refine ⟨{both(hexs(arg))[1]}, ?_⟩'
    if k == 'exact': return 'exact ' + t
    if k == 'apply': return 'apply ' + t
    if k == 'apply_at': return f'apply {t} att {hs[p[0] - 1][0]}' if t[0] == '(' or t.startswith('L.') or 1 else ''
    if k in ('rw', 'rw_at'): return f'rewrite [{rev}{t}]' + at(p[1])
    if k == 'nth_rewrite': return f'rewrite (occs := .pos [{p[2]}]) [{rev}{t}]' + at(p[1])
    if k == 'specialize': return f'specialize {t}' if '(' in t else 'fail'
    if k == 'trivial': return 'first | trivial | grind'
    if k == 'tauto': return 'first | grind | (classical simp_all)'
    if k == 'have': return 'have hh := ' + t
    if k == 'clear': return 'clear ' + hs[p[0]][0]
    if k == 'have_prop': return 'have hh : ' + both(hexs(arg))[1] + ' := ?_; rotate_left'
    if k == 'by_cases': return 'by_cases hh : ' + both(hexs(arg))[1]
    if k == 'left/right': return ('left', 'right')[p[0]]
    if k == 'symm': return 'symm' + at(p[0])
    if k == 'contrapose': n = hs[p[0]][0]; return f'revert {n}; refine fun {n} => Classical.byContradiction fun hc => ?_'      # (only whether it is sound)
    if k == 'obtain':
        return ''
    return k
def lemma_lean(n):
    L = RP.LEMMAS[n]; e = list(L.prop); return ''.join(f'∀ v{chr(65 + i)} : MyNat, ' for i in range(len(L.vars))) + both(e)[1]
def main():
    if 'aimed' in sys.argv: from tests.fuzz.engine import aimed; out = subprocess.run([T + '/dump'], input=aimed.lines(int(N), int(SEED)), capture_output=True, text=True)
    else: out = subprocess.run([T + '/dump', N, SEED], capture_output=True, text=True); assert not out.returncode, out.stderr[-900:]
    cases = []; src = open(H + '/Dump.lean').read().replace('elab "dump" :', 'elab "dump" :') + 'macro "dump0" : tactic => `(tactic| (dump; sorry))\nset_option linter.all false\nset_option linter.unusedVariables false\n' + ''.join(f'axiom L.{n} : {lemma_lean(n)}\n' for n in NAMES)
    why = out.stderr.splitlines()
    for q0, l in enumerate(out.stdout.splitlines()):
        w = l.split(); i = w.index('S'); a = int(w[0]); p = list(map(int, w[1:4])); arg = ' '.join(w[4:i]); s, k = goal(w, i + 1); r = int(w[k + 1]); k += 2; res = []
        while k < len(w): g, k = goal(w, k); res.append(g)
        c = command(a, p, arg, s, res if r == 0 else None)
        if not c: continue
        n0 = src.count('\n'); q = f'example ({" ".join(s[0])} : MyNat) ' + ' '.join(f'({n} : {both(e)[1]})' for n, e in s[1]) + f' : {both(s[2])[1]} := by attempt '
        src += q + (c if 'dump0' in c else f'(({c}); dump; all_goals sorry)') + '\n'; cases.append((n0 + 1, KIND[a], q + c, r, res, why[q0] if why else ''))
    open(T + '/x.lean', 'w').write(src)
    o = subprocess.run([LEAN, '-DmaxErrors=9999999', '--json', T + '/x.lean'], capture_output=True, text=True); msg = defaultdict(list)
    for l in o.stdout.splitlines():
        try: d = json.loads(l)
        except ValueError: continue
        msg[d['pos']['line']].append((d['severity'], d['data']))
    head = min(c[0] for c in cases); bad = [m for k in msg if k < head for m in msg[k] if m[0] == 'error']; assert not bad, bad[:3]
    n = Counter(); shown = Counter()
    for line, k, q, r, res, ms in cases:
        m = msg[line]; err = [t for s, t in m if s == 'error' or t.startswith('X')]; ds = [t for s, t in m if t.startswith('D')]
        if r not in (0, 1, 3): n[k, 'too long or full'] += 1; continue
        op = any(re.search(r' \?|<MyNat>', d) for d in ds)                     # Lean leaves a number open: the game wants to have it (deliberate)
        if r: q_ = 'both refuse' if err else 'only Lean, a number is open' if op else 'only Lean does it'; n[k, q_] += 1; kind = q_ if q_ == 'only Lean does it' else ''; lg = ds
        elif err: n[k, 'ONLY THE ENGINE'] += 1; kind = 'ONLY THE ENGINE'; lg = err[0]
        else:
            lg = []
            for d in ds:
                for g in d.split(' | ')[1:]:
                    hs, t = g.split('T ', 1) if not g.startswith('T ') else ('', g[2:]); it = [x.strip() for x in hs.split(' ; ') if x.strip()]
                    lg.append((sorted(x[2:] for x in it if x[0] == 'V'), sorted(x[2:] for x in it if x[0] == 'H'), t.strip()))
            me = [flat(g) for g in res]; lg = [g for g in lg if g[2] != '<MyNat>']       # (a number that nothing has fixed: the game leaves it, too)
            kind = '' if me == lg else 'other order' if sorted(me) == sorted(lg) else 'DIFFERENT'; n[k, kind or 'same'] += 1
        if kind and (kind.isupper() or '-v' in sys.argv) and shown[k, kind] < (6 if '-v' in sys.argv else 4):
            shown[k, kind] += 1; print('=====', k, kind); print('  ', q); print('   engine:', [flat(g) for g in res] if not r else 'refuses: ' + ms); print('   Lean:  ', str(lg)[:500])
    for k in KIND:
        x = {b: c for (a, b), c in n.items() if a == k}
        if x: print(f'{k:14}', x)
main()
