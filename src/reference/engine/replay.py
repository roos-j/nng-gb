"""Build the game database from NNG4 and replay every official solution through the GB engine.
Produces GB input actions and hint anchor states."""
from paths import NNG4, ROOT
import json, re, sys
from src.reference.engine.eng import *
from src.reference.engine import lean as L, simp as SM

SRC = json.load(open(ROOT + '/src/reference/engine/nng4full.json'))
WORLDS = SRC['worlds']

AXIOMS = {
    'one_eq_succ_zero': ': 1 = succ 0',
    'two_eq_succ_one': ': 2 = succ 1',
    'three_eq_succ_two': ': 3 = succ 2',
    'four_eq_succ_three': ': 4 = succ 3',
    'add_zero': '(a : ℕ) : a + 0 = a',
    'add_succ': '(a d : ℕ) : a + succ d = succ (a + d)',
    'mul_zero': '(a : ℕ) : a * 0 = 0',
    'mul_succ': '(a b : ℕ) : a * succ b = a * b + a',
    'pow_zero': '(m : ℕ) : m ^ 0 = 1',
    'pow_succ': '(m n : ℕ) : m ^ succ n = m ^ n * m',
    'succ_inj': '(a b : ℕ) (h : succ a = succ b) : a = b',
    'zero_ne_succ': '(a : ℕ) : 0 ≠ succ a',
    'pred_succ': '(n : ℕ) : pred (succ n) = n',
    'is_zero_zero': ': is_zero 0 = True',
    'is_zero_succ': '(n : ℕ) : is_zero (succ n) = False',
    'fact_zero': ': 0 ! = 1',
    'fact_succ': '(n : ℕ) : (succ n)! = succ n * n !',
}

# ---------------------------------------------------------------- levels & lemmas in a linear order
LEVELS = []          # dicts
for wi, w in enumerate(WORLDS):
    for l in w['levels']:
        l['statement'] = re.sub(r'(?<!\d)37(?!\d)', '7', l['statement'])   # GB edition: 37 -> 7
        name, vars_, hyps, goal = parse_statement(l['statement'])
        LEVELS.append(dict(world=wi, wkey=w['world'], num=l['level'], title=l['title'], name=name or l['name'],
                           vars=vars_, hyps=hyps, goal=goal, src=l,
                           newtac=l['newtactic'], newthm=l['newtheorem'], disabled=l['disabled']))

def stmt_of_level(l):
    return l['src']['statement']

# items introduced: tactic -> level index, theorem -> level index (available from that level, for NewX)
TAC_INTRO, THM_INTRO, THM_FROM_LEVEL = {}, {}, {}
for i, l in enumerate(LEVELS):
    for t in l['newtac']:
        TAC_INTRO.setdefault(t, i)
    for t in l['newthm']:
        THM_INTRO.setdefault(t, i)
    if l['name']:
        THM_FROM_LEVEL[l['name']] = i     # available after level i is solved

# Hidden tactics in NNG4: «repeat», nth_rewrite (Tutorial 2), xyzzy (Power 10), plus a hidden variant of contrapose.
# They are never listed in NNG's inventory. On the Game Boy, nth_rewrite is listed from Tutorial 8, the level whose
# text teaches it; xyzzy stays secret.
# GB edition: nth_rewrite is removed; rw lets you pick a single occurrence instead.
# Hidden in NNG (never listed in its inventory). On the Game Boy they are listed from the level whose
# text teaches them: repeat after Tutorial 5's conclusion, nth_rewrite in Tutorial 8. xyzzy stays secret.
def _lvl(w, n): return [i for i, l in enumerate(LEVELS) if l['wkey'] == w and l['num'] == n][0]
TAC_INTRO['repeat'] = _lvl('Tutorial', 6)
TAC_INTRO['nth_rewrite'] = _lvl('Tutorial', 8)
HIDDEN_TACTICS = {'xyzzy'}

LEMMAS = {}
for n, s in AXIOMS.items():
    LEMMAS[n] = Lemma(n, s, THM_INTRO[n])
for i, l in enumerate(LEVELS):
    if l['name']:
        LEMMAS[l['name']] = Lemma(l['name'], stmt_of_level(l), i + 0.5)

# world dependency graph: world W depends on V if W's official solutions use an item introduced in V
def tactic_words(line):
    return re.findall(r'[A-Za-z_]+', line)

def world_of_item(kind, name):
    if kind == 'tac': i = TAC_INTRO.get(name)
    else:
        i = THM_INTRO.get(name, THM_FROM_LEVEL.get(name))
    return None if i is None else LEVELS[i]['world']

DEPS = {wi: set() for wi in range(len(WORLDS))}
for i, l in enumerate(LEVELS):
    for it in l['src']['items']:
        if it[0] != 'tac': continue
        for wd in tactic_words(it[1]):
            for kind in ('tac', 'thm'):
                w2 = world_of_item(kind, wd)
                if w2 is not None and w2 != l['world'] and w2 < 99:
                    # ignore items introduced in a *later* position of the same world
                    DEPS[l['world']].add(w2)
# explicit dependency from Game.lean
# GB edition: Power does not depend on Implication (only its joke last level shows ≠)
W_ALGO, W_IMP = 8, 4
# Algorithm World is optional. The reference proofs may use it all the same (Advanced Addition 5: succ_ne_zero, Temple 1: decide)
assert [w for w in DEPS if W_ALGO in DEPS[w]] == [5, 10]
DEPS[5].discard(W_ALGO); DEPS[10].discard(W_ALGO)
def closure(w, seen=None):
    seen = seen if seen is not None else set()
    for v in DEPS[w]:
        if v not in seen:
            seen.add(v); closure(v, seen)
    return seen
PREREQ = {w: closure(w) for w in DEPS}

def avail_item(i, strictly_after, level_idx):
    if i is None: return False
    if LEVELS[i]['world'] == LEVELS[level_idx]['world']:
        return i < level_idx or (i == level_idx and not strictly_after)
    w = PREREQ[LEVELS[level_idx]['world']]
    return LEVELS[i]['world'] in w or LEVELS[i]['world'] == W_ALGO and W_IMP in w       # (on the Game Boy only what is done of Algorithm World)

def available(level_idx):
    """(set of tactics, list of lemma names newest first) available in level"""
    l = LEVELS[level_idx]
    tacs = {t for t, i in TAC_INTRO.items() if avail_item(i, False, level_idx)}
    lem = []
    for n, L in LEMMAS.items():
        strict = L.intro != int(L.intro)
        if avail_item(int(L.intro), strict, level_idx): lem.append((L.intro, n))
    lem = [n for _, n in sorted(lem, reverse=True) if n not in l['disabled']]
    return tacs, lem

GB_TACTICS = ['rfl', 'rw', 'nth_rewrite', 'induction', 'exact', 'apply', 'intro', 'symm', 'cases',
              'use', 'left', 'right', 'tauto', 'have', 'simp', 'simp_add', 'trivial', 'contrapose',
              'decide', 'xyzzy', 'by_cases', 'strong_induction', 'constructor', 'specialize']
TAC_UNLOCK_NAME = {'left': 'left', 'right': 'right', 'have': 'have', 'nth_rewrite': 'nth_rewrite'}

# ---------------------------------------------------------------- replay
class Replay:
    def __init__(self, idx):
        self.idx = idx
        l = LEVELS[idx]
        self.level = l
        self.tacs, self.lemma_names = available(idx)
        self.goals = [Goal(l['vars'], [[n, p] for n, p in l['hyps']], l['goal'])]
        self.names = {}       # lean name -> gb name
        self.post = {}        # action index -> expected GB view after it
        self.log = []; self.actions = []
        self.anchors = []     # (goal snapshot)
        self.log = []
        self.whole = False    # is repeat one step, or as many as it takes?

    # rule list as the GB shows it: hyps of current goal then lemmas
    def rules(self, g):
        out = [(h[0], 'hyp', h[1]) for h in g.hyps]
        for n in self.lemma_names: out.append((n, 'lem', LEMMAS[n]))
        return out

    def rule_index(self, g, name):
        name = self.names.get(name, name)
        for i, r in enumerate(self.rules(g)):
            if r[0] == name: return i, r
        raise TacticError(f'rule {name} not available in level {self.idx}')

    def mk_rule(self, r):
        if r[1] == 'hyp': p, metas, order = rule_of(hyp=r[2])
        else: p, metas, order = rule_of(lemma=r[2])
        return p, metas, order

    def term(self, s):
        s = s.strip()
        e = parse_term(s)
        out = []
        for t in e:
            if isvar(t) and chr(t) in self.names: out.append(ord(self.names[chr(t)]))
            else: out.append(t)
        return out

    def prop(self, s):
        e = parse_prop(s)
        return [ord(self.names[chr(t)]) if isvar(t) and chr(t) in self.names else t for t in e]

    def loc_index(self, g, loc):
        if loc is None: return 0
        return 1 + [h[0] for h in g.hyps].index(self.names.get(loc, loc))

    def split_args(self, s):
        """split 'add_comm a (_ * b)' into ['add_comm', 'a', '(_ * b)']"""
        out = []; i = 0; s = s.strip()
        while i < len(s):
            if s[i].isspace(): i += 1; continue
            if s[i] == '(':
                d = 0
                for j in range(i, len(s)):
                    d += s[j] == '('; d -= s[j] == ')'
                    if d == 0: break
                out.append(s[i:j + 1]); i = j + 1
            else:
                m = re.match(r'[^\s()]+', s[i:]); out.append(m.group(0)); i += m.end()
        return out

    def bind_args(self, rule, args, g):
        """Lean explicit args -> partial binding of metas (vars in order), proof args skipped"""
        p, metas, order = rule
        b = {}
        k = 0
        for a in args:
            if k < len(order):
                t = self.term(a)
                if any(0x41 <= x <= 0x5A for x in t):
                    b[order[k]] = t       # contains placeholders; handled by pattern instantiation
                else:
                    b[order[k]] = t
                k += 1
        return b

    def view_lines(self):
        if not self.goals: return None
        g = self.goals[0]; out = []
        if g.vars: out.append(' '.join(sorted(g.vars)) + ' : ℕ')
        for n, p in g.hyps: out.append(f'{n} : {show(p)}')
        out.append('⊢ ' + show(g.target))
        return out

    def snapshot(self):
        return [g.copy() for g in self.goals]

    def step(self, line):
        line = re.sub(r'--.*$', '', line).strip()
        if line.startswith('·'): line = line[1:].strip()
        if not line or line in ('Branch',): return
        m = re.match(r'repeat\s+(.*)', line)
        if m and self.whole:                    # one step
            if 'repeat' not in self.tacs: raise TacticError(f'repeat not available in level {self.idx}')
            before = len(self.actions); self.whole = False
            try: self.step(line)
            finally: self.whole = True
            new = self.actions[before:]; assert new, line
            for k in range(before, len(self.actions)): last = self.post.pop(k, None)
            self.actions[before:] = [('repeat', new[0][:-1], new[0][-1])]; self.post[before] = last
            return
        if m:
            n = 0; others = len(self.goals) - 1                    # (not on with the next goal: as the game does it, again() in main.c)
            while n < 30 and len(self.goals) > others:
                saved = (self.snapshot(), list(self.actions), dict(self.names))
                try:
                    self.step(m.group(1)); n += 1
                except TacticError:
                    self.goals, self.actions, self.names = saved
                    break
            return
        if not self.goals: raise TacticError('no goals')
        g = self.goals[0]
        tac = line.split()[0].rstrip('!')
        need = tac
        if need not in self.tacs: raise TacticError(f'tactic {tac} not available in level {self.idx}')
        handler = getattr(self, 't_' + tac, None)
        if handler is None: raise TacticError('unknown tactic ' + line)
        before = len(self.actions)
        snap = sorted(g.vars)
        handler(g, line)
        self.actions[before:] = [a + (snap,) for a in self.actions[before:]]
        if len(self.actions) > before:
            self.post[len(self.actions) - 1] = self.view_lines()

    def replace_goal(self, new):
        self.goals[0:1] = new

    def ctx(self, g):
        return {'nrules': len(self.rules(g)), 'nh': len(g.hyps),
                'rules': [L.lemma_type(r[2]) if r[1] == 'lem' else r[2] for r in self.rules(g)],
                'names': [r[2].name if r[1] == 'lem' else None for r in self.rules(g)]}

    # ---- tactic handlers
    def simple(self, name, fn):
        def h(g, line):
            new = fn(g); self.replace_goal(new); self.actions.append((name,))
        return h

    def t_rfl(self, g, line): self.replace_goal(tac_rfl(g)); self.actions.append(('rfl',))
    def t_tauto(self, g, line): self.replace_goal(tac_tauto(g)); self.actions.append(('tauto',))
    def t_trivial(self, g, line): self.replace_goal(L.t_trivial(self.ctxo(g))); self.actions.append(('trivial',))
    def t_decide(self, g, line): self.replace_goal(L.t_decide(self.ctxo(g))); self.actions.append(('decide',))
    def simp_with(self, g, given, loc):
        ty = lambda n: LEMMAS[n].prop if n in LEMMAS else g.hyp(n)[1]
        self.replace_goal(SM.tac_simp(g, [(ty(n), r) for n, r in given], loc, [LEMMAS[n].prop for n in SM.MARKED if n in self.lemma_names]))
    def t_simp(self, g, line):
        m = re.match(r'simp(?:\s*\[(.*?)\])?(?:\s+at\s+(\w+))?$', line); given = []
        for x in (m[1] or '').split(','):
            if x.strip(): n = x.replace('←', '').strip(); given.append((self.names.get(n, n), '←' in x))
        cx = self.ctx(g); li = self.loc_index(g, m[2]); enc = [(self.rule_index(g, n)[0], r) for n, r in given]
        self.simp_with(g, given, self.names.get(m[2], m[2])); self.actions.append(('simp', enc, li, cx))
    def t_simp_add(self, g, line):
        self.simp_with(g, [(n, False) for n in ('add_assoc', 'add_left_comm', 'add_comm')], None); self.actions.append(('simp_add',))
    def t_xyzzy(self, g, line): self.replace_goal(tac_xyzzy(g)); self.actions.append(('xyzzy',))
    def t_left(self, g, line): self.replace_goal(tac_left(g)); self.actions.append(('left',))
    def t_constructor(self, g, line): self.replace_goal(tac_constructor(g)); self.actions.append(('constructor',))
    def t_right(self, g, line): self.replace_goal(tac_left(g, True)); self.actions.append(('right',))

    def t_intro(self, g, line):
        if g.target[0] == ALL:
            new, _ = tac_intro(g); self.names[line.split()[1]] = new[0].vars[-1]
            self.replace_goal(new); self.actions.append(('intro',)); return
        new, name = tac_intro(g)
        parts = line.split()
        if len(parts) > 1: self.names[parts[1]] = name
        self.replace_goal(new); self.actions.append(('intro',))

    def t_symm(self, g, line):
        m = re.match(r'symm(\s+at\s+(\w+))?$', line)
        loc = m.group(2)
        li = self.loc_index(g, loc)
        cx = self.ctx(g)
        self.replace_goal(tac_symm(g, self.names.get(loc, loc) if loc else None)); self.actions.append(('symm', li, cx))

    def t_contrapose(self, g, line):
        m = re.match(r'contrapose!?\s+(\w+)$', line)
        hn = self.names.get(m.group(1), m.group(1))
        hi = [h[0] for h in g.hyps].index(hn)
        self.replace_goal(tac_contrapose(g, hn)); self.actions.append(('contrapose', hi))

    def t_induction(self, g, line):
        m = re.match(r'induction\s+(\w+)(\s+with\s+(\S+)\s+(\S+))?(\s+generalizing\s+(\w+))?$', line)
        v = self.names.get(m.group(1), m.group(1)); gen = m.group(6)
        gen = self.names.get(gen, gen) if gen else None
        vlist = sorted(g.vars)
        vi = vlist.index(v)
        gi = 0 if gen is None else 1 + [x for x in vlist if x != v].index(gen)
        new, (d, hd) = tac_induction(g, v, gen)
        if m.group(3):
            self.names[m.group(3)] = d; self.names[m.group(4)] = hd
        self.replace_goal(new); self.actions.append(('induction', vi, gi))

    def t_strong_induction(self, g, line):
        m = re.match(r'strong_induction\s+(\w+)\s+with\s+(\w+)\s+(\w+)$', line)
        v = self.names.get(m.group(1), m.group(1))
        vi = sorted(g.vars).index(v)
        new, name = tac_strong_induction(g, v)
        self.names[m.group(2)] = v; self.names[m.group(3)] = name
        self.replace_goal(new); self.actions.append(('strong_induction', vi))

    def t_cases(self, g, line):
        m = re.match(r'cases\s+(\w+)(\s+with\s+(.*))?$', line)
        x = self.names.get(m.group(1), m.group(1))
        withn = m.group(3).split() if m.group(3) else []
        targets = [h[0] for h in g.hyps] + sorted(g.vars)
        ti = targets.index(x)
        if x in [h[0] for h in g.hyps]:
            new, names = tac_cases_hyp(g, x)
            p = g.hyp(x)[1]
            if p[0] in (EX, LE, LT, DVD, AND, PRIME) and withn:
                self.names[withn[0]] = names[0]
                if len(withn) > 1: self.names[withn[1]] = names[1]
            if p[0] == OR and withn:
                for wn in withn: self.names[wn] = x
        else:
            new, names = tac_cases_var(g, x)
            if withn: self.names[withn[0]] = names[0]
        self.replace_goal(new); self.actions.append(('cases', ti))

    def t_by_cases(self, g, line):
        m = re.match(r'by_cases\s+(\w+)\s*:\s*(.*)$', line)
        p = self.prop(m.group(2))
        new, name = tac_by_cases(g, p)
        self.names[m.group(1)] = name
        self.replace_goal(new); self.actions.append(('by_cases', p))

    def t_use(self, g, line):
        t = self.term(line[4:])
        self.replace_goal(tac_use(g, t)); self.actions.append(('use', t))

    def t_have(self, g, line):
        m = re.match(r'have\s+(\w+)\s*:(?!=)\s*(.*)$', line)
        if m:
            p = self.prop(m.group(2))
            new, name = tac_have_prop(g, p)
            self.names[m.group(1)] = name
            self.replace_goal(new); self.actions.append(('have_prop', p)); return
        m = re.match(r'have\s+(\w+)\s*:=\s*(.*)$', line)
        cx = self.ctx(g)
        term = self.build(m.group(2), g)
        enc = self.enc(term, g)
        new, name = L.t_have_term(self.ctxo(g), term)
        self.names[m.group(1)] = name
        self.replace_goal(new); self.actions.append(('have_lemma', enc, cx))

    def t_specialize(self, g, line):
        cx = self.ctx(g); term = self.build(line[11:], g); enc = self.enc(term, g)
        assert term[0] == 'hyp' and term[2]
        self.replace_goal(L.t_specialize(self.ctxo(g), term)); self.actions.append(('specialize', enc, cx))

    # ---- Lean terms
    class _Ctx:
        pass
    def ctxo(self, g):
        c = Replay._Ctx(); c.goal = g; c.lemmas = LEMMAS; return c

    def strip(self, a):
        a = a.strip()
        while a.startswith('(') and a.endswith(')'):
            d = 0; ok = True
            for k, ch in enumerate(a):
                d += ch == '('; d -= ch == ')'
                if d == 0 and k < len(a) - 1: ok = False; break
            if not ok: break
            a = a[1:-1].strip()
        return a

    def build(self, s, g):
        parts = self.split_args(self.strip(s))
        head = parts[0]
        hn = self.names.get(head, head)
        if hn in [h[0] for h in g.hyps]:
            kind, name, ty = 'hyp', hn, list(g.hyp(hn)[1])
        else:
            if head not in self.lemma_names: raise TacticError(f'unknown identifier {head}')
            kind, name, ty = 'lem', head, L.lemma_type(LEMMAS[head])
        E = L.Elab(); args = []
        for a in parts[1:]:
            b = E.peel(ty)
            if b is None: raise TacticError('function expected: ' + s)
            a2 = self.strip(a)
            if b[0] == 'nat':
                if a2 == '_': args.append(('hole',))
                else: args.append(('nat', self.term(a2)))
                ty = subst(b[2], b[1], [E.fresh()])
            else:
                args.append(('hole',) if a2 == '_' else self.build(a2, g))
                ty = b[2]
        return (kind, name, args)

    def enc(self, term, g):
        """encode a term as the GB editor sees it: head index in the rule list, then the inputs"""
        rl = [r[0] for r in self.rules(g)]
        def e(t):
            idx = rl.index(t[1])
            out = []
            for a in t[2]:
                if a[0] == 'hole': out.append(('_',))
                elif a[0] == 'nat': out.append(('n', a[1]))
                else: out.append(('p', e(a)))
            return (idx, out)
        return e(term)

    def t_exact(self, g, line):
        term = self.build(line[6:], g)
        cx = self.ctx(g); enc = self.enc(term, g)
        self.replace_goal(L.t_exact(self.ctxo(g), term)); self.actions.append(('exact', enc, cx))

    def t_apply(self, g, line):
        m = re.match(r'apply\s+(.*?)(\s+at\s+(\w+))?$', line)
        cx = self.ctx(g)
        term = self.build(m.group(1), g); enc = self.enc(term, g)
        loc = m.group(3)
        if loc:
            hn = self.names.get(loc, loc); li = self.loc_index(g, loc)
            new = L.t_apply_at(self.ctxo(g), term, hn)
        else:
            li = 0; new = L.t_apply(self.ctxo(g), term)
        self.replace_goal(new); self.actions.append(('apply', enc, li, cx))

    def t_rw(self, g, line):
        m = re.match(r'(rw|nth_rewrite\s+(\d+))\s*\[(.*)\](\s+at\s+(.*))?$', line)
        n_occ = int(m.group(2)) if m.group(2) else None
        rules = [x.strip() for x in m.group(3).split(',')]
        locs = m.group(5).split() if m.group(5) else ['⊢']
        for rs in rules:
            for loc in locs:
                g = self.goals[0]
                rev = rs.startswith('←')
                rs2 = rs[1:].strip() if rev else rs
                cx = self.ctx(g)
                term = self.build(rs2, g); enc = self.enc(term, g)
                hn = None if loc == '⊢' else self.names.get(loc, loc)
                li = self.loc_index(g, None if loc == '⊢' else loc)          # (the source's name; hn is the game's already)
                if n_occ is None:
                    new = L.t_rw(self.ctxo(g), term, rev, hn)
                    self.replace_goal(new); self.actions.append(('rw', enc, rev, li, cx))
                else:
                    new = L.t_nth(self.ctxo(g), n_occ, term, rev, hn)
                    self.replace_goal(new); self.actions.append(('nth_rewrite', n_occ, enc, rev, li, cx))

    def t_nth_rewrite(self, g, line): self.t_rw(g, line)

def parse_items(items):
    """items -> list of ('hint', hidden, text) / ('tac', line, indent) ; Branch blocks as ('branch', [items])"""
    return items

def run_level(idx, verbose=False):
    """the reference proof and the hints: what the original (or proofs.py) gives, without what is easy to save (par.py)"""
    R, hints = run_given(idx, verbose)
    from src.reference.engine import par
    return par.best(idx, R), hints

def run_given(idx, verbose=False):
    """the official proof. If the texts give another one away, that is it (proofs.py); the hints still follow the one in the source"""
    from src.reference.engine.proofs import PROOFS, SHOWN_LOOSELY
    R, hints = run_source(idx, verbose); l = LEVELS[idx]; p = PROOFS.get((l['wkey'], l['num']))
    if p is None: return R, hints
    flat = lambda t: re.sub(r'[\s{}]+', '', re.sub(r'--.*', '', t)); s = l['src']
    texts = flat(s['introduction'] + s['conclusion'] + ''.join(q[2] for q in s['items'] if q[0] == 'hint'))
    N = Replay(idx); N.whole = True
    for line in p.split('|'):
        if line not in SHOWN_LOOSELY and not all(flat(w) in texts for w in re.split(r' at ', line)[:1]): raise TacticError(f'level {idx}: no text shows {line}')
        N.step(line); N.log.append(line)
    if N.goals: raise TacticError(f'level {idx}: the proof in proofs.py leaves goals')
    return N, hints

def run_source(idx, verbose=False):
    l = LEVELS[idx]
    R = Replay(idx)
    raw = l['src']['items']
    # recover indentation from source file to find Branch blocks
    src = open(f"{NNG4}/Game/Levels/{l['wkey']}/{l['src']['file']}.lean").read()
    hints = []   # (state snapshot, hidden, text)
    i = 0
    seq = raw
    branch_mode = False; branch_state = None; branch_names = None; branch_actions = None
    pending = []
    lines_iter = []
    # build tactic lines with indentation from source order
    body = src[re.search(r'^Statement(.*?):= by', src, re.S | re.M).end():]
    tac_lines = []
    for ln in body.split('\n'):
        st = ln.strip()
        if not st: continue
        if not ln.startswith(' '): break
        tac_lines.append((len(ln) - len(ln.lstrip()), st))
    # walk raw items, matching tac items with indentation info sequentially
    ti = 0
    indent_of = {}
    tl_idx = 0
    def find_indent(text):
        nonlocal tl_idx
        while tl_idx < len(tac_lines):
            ind, st = tac_lines[tl_idx]; tl_idx += 1
            if st.startswith(text[:20]) or text.startswith(st[:20]): return ind
        return 2
    stack = []    # branch stack: (indent, saved state)
    log = []      # (how many steps before, line)
    for it in raw:
        if it[0] == 'hint':
            hints.append((R.snapshot(), it[1], it[2], bool(stack), dict(R.names)))
            continue
        line = it[1]
        if line.startswith('Hint') or line.startswith('· Hint'):
            continue
        ind = find_indent(line)
        while stack and ind <= stack[-1][0]:
            ind0, saved = stack.pop()
            R.goals, R.actions, R.names, R.dead = saved; log[:] = [x for x in log if x[0] < len(R.actions)]
            R.post = dict(getattr(R, 'post_saved', R.post))
        if getattr(R, 'dead', False):
            continue
        st = line.lstrip('· ').strip()
        if st == 'Branch':
            stack.append((ind, (R.snapshot(), list(R.actions), dict(R.names), getattr(R, 'dead', False))))
            R.post_saved = dict(R.post)
            continue
        if st == 'sorry':
            R.dead = True; continue
        try:
            n = len(R.actions); R.step(line); log.append((n, line))
            if verbose: print('   ', line, '=>', R.goals[:1])
        except TacticError as e:
            if stack:
                R.dead = True
                if verbose: print('    (branch dead)', line, e)
            else:
                raise
    while stack:
        ind0, saved = stack.pop()
        R.goals, R.actions, R.names, R.dead = saved; log[:] = [x for x in log if x[0] < len(R.actions)]
    R.log = [x for _, x in log]                 # the lines of the proof (par.py)
    if R.goals:
        raise TacticError(f'level {idx} unsolved: {R.goals}')
    return R, hints

if __name__ == '__main__':
    bad = 0
    for i, l in enumerate(LEVELS):
        try:
            R, hints = run_level(i, verbose='-v' in sys.argv and str(i) in sys.argv)
            print(f"{i:2} {l['wkey'][:6]:6} {l['num']:2} ok  {len(R.actions):2} actions {len(hints)} hints")
        except Exception as e:
            bad += 1
            print(f"{i:2} {l['wkey'][:6]:6} {l['num']:2} FAIL {type(e).__name__}: {e}")
    print('deps', {WORLDS[w]['world']: sorted(WORLDS[v]['world'] for v in d) for w, d in DEPS.items()})
    print(bad, 'failures')
