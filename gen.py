#!/usr/bin/env python3
"""Level data, a Python mirror of the Game Boy proof engine, solution checker,
and C data emitter for the Natural Number Game (Game Boy edition)."""
import json, re, sys

END, ZERO, SUCC, ADD, MUL, POW, EQ = 0, 1, 2, 3, 4, 5, 6
ML = 48          # max expression length in bytes (must match C)
MAXG, MAXH = 3, 2

def arity(t):
    if t == SUCC: return 1
    if t in (ADD, MUL, POW, EQ): return 2
    return 0

def isvar(t): return ord('a') <= t <= ord('z')

# ---------------------------------------------------------------- parser
def tokenize(s):
    return re.findall(r"succ|[a-z]|\d+|[+*^=()]", s)

def parse(s):
    toks = tokenize(s); pos = [0]
    def peek(): return toks[pos[0]] if pos[0] < len(toks) else None
    def eat(x=None):
        t = toks[pos[0]]; assert x is None or t == x, (s, t, x); pos[0] += 1; return t
    def atom():
        t = peek()
        if t == '(':
            eat('('); e = add(); eat(')'); return e
        if t == 'succ':
            eat(); return [SUCC] + atom()
        eat()
        if t.isdigit():
            n = int(t); return [ZERO] if n == 0 else [0x80 + n]
        return [ord(t)]
    def pw():
        b = atom()
        if peek() == '^':
            eat(); return [POW] + b + pw()
        return b
    def mul():
        e = pw()
        while peek() == '*':
            eat(); e = [MUL] + e + pw()
        return e
    def add():
        e = mul()
        while peek() == '+':
            eat(); e = [ADD] + e + mul()
        return e
    l = add(); eat('='); r = add(); assert pos[0] == len(toks), s
    return [EQ] + l + r

# ---------------------------------------------------------------- engine
def tlen(b, i=0):
    need, j = 1, i
    while need:
        need += arity(b[j]) - 1; j += 1
    return j - i

def match(p, pi, t, ti, meta, bind):
    tok = p[pi]
    if meta and isvar(tok):
        if tok in bind:
            s = bind[tok]; return s == t[ti:ti + tlen(t, ti)]
        bind[tok] = t[ti:ti + tlen(t, ti)]; return True
    if tok != t[ti]: return False
    a = arity(tok); pi += 1; ti += 1
    if a >= 1:
        if not match(p, pi, t, ti, meta, bind): return False
        if a == 2:
            return match(p, pi + tlen(p, pi), t, ti + tlen(t, ti), meta, bind)
    return True

def sides(stmt):
    l = tlen(stmt, 1); return stmt[1:1 + l], stmt[1 + l:]

def occurrences(goal, lhs, meta):
    out = []
    for i in range(1, len(goal)):
        if match(lhs, 0, goal, i, meta, {}): out.append(i)
    return out

def instantiate(rhs, bind, meta):
    out = []
    for t in rhs:
        if meta and isvar(t):
            if t not in bind: return None
            out += bind[t]
        else: out.append(t)
    return out

def rewrite(goal, lhs, rhs, meta, pos):
    bind = {}
    assert match(lhs, 0, goal, pos, meta, bind)
    ins = instantiate(rhs, bind, meta)
    if ins is None: return None, 'unbound'
    new = goal[:pos] + ins + goal[pos + tlen(goal, pos):]
    if len(new) > ML: return None, 'toolong'
    return new, None

def is_rfl(g):
    l, r = sides(g); return l == r

def subst(e, v, rep):
    out = []
    for t in e: out += rep if t == v else [t]
    return out

# ---------------------------------------------------------------- data
WORLDS = ["Tutorial", "Addition", "Multiplication", "Power"]

# axioms: (name, statement, introduced at level key)
AXIOMS = [
    ("one_eq_succ_zero", "1 = succ 0", "T3"),
    ("two_eq_succ_one", "2 = succ 1", "T3"),
    ("add_zero", "a + 0 = a", "T5"),
    ("add_succ", "a + succ b = succ (a + b)", "T6"),
    ("three_eq_succ_two", "3 = succ 2", "T7"),
    ("four_eq_succ_three", "4 = succ 3", "T7"),
    ("mul_zero", "a * 0 = 0", "M1"),
    ("mul_succ", "a * succ b = a * b + a", "M1"),
    ("pow_zero", "a ^ 0 = 1", "P1"),
    ("pow_succ", "a ^ succ b = a ^ b * a", "P1"),
]

# Levels: key, title, theorem name (None = not reusable), goal, hyp, intro, hint, solution
# Solution steps: ('rfl',) | ('rw', name, reverse, occurrence_index) | ('ind', var)
L = []
def lvl(key, title, thm, goal, intro, hint, sol, hyp=None):
    L.append(dict(key=key, title=title, thm=thm, goal=goal, hyp=hyp,
                  intro=intro, hint=hint, sol=sol))

R = lambda n, k=0, rev=False: ('rw', n, rev, k)

# ---- Tutorial
lvl("T1", "The rfl tactic", None, "37 * x + q = 37 * x + q",
    "Welcome to the Natural Number Game!|You prove theorems with tactics. "
    "The goal is shown after the turnstile symbol.|rfl proves any goal of the "
    "form X = X, where both sides are exactly the same.|Press A, pick rfl.",
    "Both sides are identical. Use rfl.",
    [('rfl',)])
lvl("T2", "The rw tactic", None, "2 * y = 2 * (x + 7)",
    "Now you have a hypothesis h: y = x+7.|rw [h] rewrites: it replaces y "
    "with x+7 in the goal. You choose which spot to rewrite.|"
    "rw only rewrites. When both sides match, finish the goal with rfl.",
    "rw with h to replace y, then rfl.",
    [R('h')], hyp="y = x + 7")
lvl("T3", "Numbers", None, "2 = succ (succ 0)",
    "Numbers are built from 0 and succ. S(n) is short for succ n: the "
    "number after n.|So 1 is S(0) and 2 is S(1).|You now have the "
    "lemmas one_eq_succ_zero and two_eq_succ_one.",
    "rw two_eq_succ_one on the 2, then rw one_eq_succ_zero, then rfl.",
    [R('two_eq_succ_one'), R('one_eq_succ_zero')])
lvl("T4", "Backwards rw", None, "succ (succ 0) = 2",
    "rw can also go right to left.|In the lemma list press LEFT or RIGHT "
    "to flip the arrow. rw [<- one_eq_succ_zero] turns S(0) into 1.",
    "Flip the arrow: rw <- one_eq_succ_zero, then rw <- two_eq_succ_one, then rfl.",
    [R('one_eq_succ_zero', 0, True), R('two_eq_succ_one', 0, True)])
lvl("T5", "Adding zero", None, "a + (b + 0) + (c + 0) = a + b + c",
    "Addition is defined by two axioms. The first is add_zero:|a + 0 = a|"
    "Here a can be anything, so it matches any x + 0.",
    "rw add_zero twice, then rfl.",
    [R('add_zero'), R('add_zero')])
lvl("T6", "add_succ", "succ_eq_add_one", "succ n = n + 1",
    "The second axiom is add_succ:|a + S(b) = S(a+b)|Together, add_zero "
    "and add_succ say exactly how + works.",
    "Turn 1 into S(0), then add_succ, then add_zero, then rfl.",
    [R('one_eq_succ_zero'), R('add_succ'), R('add_zero')])
lvl("T7", "2 + 2 = 4", None, "2 + 2 = 4",
    "Time for the famous result.|New lemmas: three_eq_succ_two and "
    "four_eq_succ_three. You choose which 2 to rewrite, so pick carefully.",
    "Unfold 4 to S(S(2)). Unfold the RIGHT 2 on the left side to S(1), "
    "then add_succ, 1 to S(0), add_succ, add_zero, rfl.",
    [R('four_eq_succ_three'), R('three_eq_succ_two', 0), R('two_eq_succ_one', 1),
     R('add_succ'), R('one_eq_succ_zero'), R('add_succ'), R('add_zero')])

# ---- Addition
lvl("A1", "zero_add", "zero_add", "0 + n = n",
    "0 + n = n is not an axiom! You need induction.|induction n splits "
    "the goal in two: the base case n = 0, and a step case where you get "
    "ih for n and must prove it for S(n).|Close each case with rfl.",
    "induction n. Base: add_zero. Step: add_succ, then rw ih.",
    [('ind', 'n'), R('add_zero'), R('add_succ'), R('ih')])
lvl("A2", "succ_add", "succ_add", "succ a + b = succ (a + b)",
    "Every theorem you prove becomes a lemma you can use later.|"
    "zero_add is now in your lemma list.",
    "induction b. Step: add_succ, rw ih, add_succ.",
    [('ind', 'b'), R('add_zero'), R('add_zero'),
     R('add_succ'), R('ih'), R('add_succ')])
lvl("A3", "add_comm", "add_comm", "a + b = b + a",
    "Addition is commutative. A classic.",
    "induction b. Base: add_zero, zero_add. Step: add_succ, succ_add, ih.",
    [('ind', 'b'), R('add_zero'), R('zero_add'),
     R('add_succ'), R('succ_add'), R('ih')])
lvl("A4", "add_assoc", "add_assoc", "a + b + c = a + (b + c)",
    "a+b+c means (a+b)+c. Prove you can move the brackets.",
    "induction c, then add_succ wherever you can, then ih.",
    [('ind', 'c'), R('add_zero'), R('add_zero'),
     R('add_succ'), R('add_succ'), R('add_succ'), R('ih')])
lvl("A5", "add_right_comm", "add_right_comm", "a + b + c = a + c + b",
    "No induction needed here: combine add_assoc and add_comm.|Remember "
    "you pick exactly where each rewrite happens.",
    "add_assoc on the left, add_comm on b+c, then <- add_assoc.",
    [R('add_assoc'), R('add_comm', 1), R('add_assoc', 0, True)])

# ---- Multiplication
lvl("M1", "mul_one", "mul_one", "m * 1 = m",
    "Welcome to Multiplication World.|Two new axioms:|mul_zero: a*0 = 0|"
    "mul_succ: a*S(b) = a*b+a",
    "1 to S(0), mul_succ, mul_zero, zero_add.",
    [R('one_eq_succ_zero'), R('mul_succ'), R('mul_zero'), R('zero_add')])
lvl("M2", "zero_mul", "zero_mul", "0 * m = 0",
    "Zero times anything is zero. Needs induction.",
    "induction m. Step: mul_succ, add_zero, ih.",
    [('ind', 'm'), R('mul_zero'), R('mul_succ'), R('add_zero'), R('ih')])
lvl("M3", "succ_mul", "succ_mul", "succ a * b = a * b + b",
    "A trickier one. add_right_comm will come in handy.",
    "induction b. Step: mul_succ twice, ih, add_succ twice, add_right_comm.",
    [('ind', 'b'), R('mul_zero'), R('mul_zero'), R('add_zero'),
     R('mul_succ'), R('ih'), R('mul_succ'), R('add_succ'), R('add_succ'),
     R('add_right_comm')])
lvl("M4", "mul_comm", "mul_comm", "a * b = b * a",
    "Multiplication is commutative too.",
    "induction b. Base: mul_zero, zero_mul. Step: mul_succ, succ_mul, ih.",
    [('ind', 'b'), R('mul_zero'), R('zero_mul'),
     R('mul_succ'), R('succ_mul'), R('ih')])
lvl("M5", "one_mul", "one_mul", "1 * m = m",
    "With mul_comm this is quick.",
    "mul_comm, then mul_one.",
    [R('mul_comm'), R('mul_one')])
lvl("M6", "two_mul", "two_mul", "2 * m = m + m",
    "Doubling.",
    "2 to S(1), succ_mul, one_mul.",
    [R('two_eq_succ_one'), R('succ_mul'), R('one_mul')])
lvl("M7", "mul_add", "mul_add", "a * (b + c) = a * b + a * c",
    "Multiplication distributes over addition.",
    "induction c. Step: add_succ, mul_succ, ih, mul_succ, <- add_assoc.",
    [('ind', 'c'), R('add_zero'), R('mul_zero'), R('add_zero'),
     R('add_succ'), R('mul_succ'), R('ih'), R('mul_succ'),
     R('add_assoc', 0, True)])
lvl("M8", "add_mul", "add_mul", "(a + b) * c = a * c + b * c",
    "Distributivity on the other side. No induction needed.",
    "mul_comm on the left side, mul_add, then mul_comm twice.",
    [R('mul_comm'), R('mul_add'), R('mul_comm', 1), R('mul_comm', 2)])
lvl("M9", "mul_assoc", "mul_assoc", "a * b * c = a * (b * c)",
    "The last level of Multiplication World.",
    "induction c. Step: mul_succ twice, mul_add, ih.",
    [('ind', 'c'), R('mul_zero'), R('mul_zero'), R('mul_zero'),
     R('mul_succ'), R('mul_succ'), R('mul_add'), R('ih')])

# ---- Power
lvl("P1", "zero_pow_zero", "zero_pow_zero", "0 ^ 0 = 1",
    "Welcome to Power World. New axioms:|pow_zero: a^0 = 1|"
    "pow_succ: a^S(b) = a^b*a",
    "rw pow_zero.",
    [R('pow_zero')])
lvl("P2", "zero_pow_succ", "zero_pow_succ", "0 ^ succ m = 0",
    "Zero to a positive power.",
    "pow_succ, then mul_zero.",
    [R('pow_succ'), R('mul_zero')])
lvl("P3", "pow_one", "pow_one", "a ^ 1 = a",
    "Anything to the first power.",
    "1 to S(0), pow_succ, pow_zero, one_mul.",
    [R('one_eq_succ_zero'), R('pow_succ'), R('pow_zero'), R('one_mul')])
lvl("P4", "one_pow", "one_pow", "1 ^ m = 1",
    "One to any power.",
    "induction m. Step: pow_succ, ih, mul_one.",
    [('ind', 'm'), R('pow_zero'), R('pow_succ'), R('ih'), R('mul_one')])
lvl("P5", "pow_two", "pow_two", "a ^ 2 = a * a",
    "Squares.",
    "2 to S(1), pow_succ, pow_one.",
    [R('two_eq_succ_one'), R('pow_succ'), R('pow_one')])
lvl("P6", "pow_add", "pow_add", "a ^ (m + n) = a ^ m * a ^ n",
    "Adding exponents.",
    "induction n. Step: add_succ, pow_succ twice, ih, <- mul_assoc.",
    [('ind', 'n'), R('add_zero'), R('pow_zero'), R('mul_one'),
     R('add_succ'), R('pow_succ'), R('ih'), R('pow_succ'),
     R('mul_assoc', 0, True)])
lvl("P7", "mul_pow", "mul_pow", "(a * b) ^ n = a ^ n * b ^ n",
    "Powers of products. Lots of shuffling with mul_assoc and mul_comm.",
    "induction n. In the step, unfold with pow_succ and ih, flatten with "
    "<- mul_assoc, then swap the middle with mul_assoc and mul_comm.",
    [('ind', 'n'), R('pow_zero'), R('pow_zero'), R('pow_zero'), R('mul_one'),
     R('pow_succ'), R('ih'), R('pow_succ'), R('pow_succ'),
     R('mul_assoc', 0, True), R('mul_assoc', 0, True),
     R('mul_assoc', 'a^n*b^n*a'), R('mul_comm', 'b^n*a'), R('mul_assoc', 'a^n*(a*b^n)', True)])
lvl("P8", "pow_pow", "pow_pow", "(a ^ m) ^ n = a ^ (m * n)",
    "Powers of powers.",
    "induction n. Step: pow_succ, ih, mul_succ, pow_add.",
    [('ind', 'n'), R('pow_zero'), R('mul_zero'), R('pow_zero'),
     R('pow_succ'), R('ih'), R('mul_succ'), R('pow_add')])
lvl("P9", "BOSS: add_sq", "add_sq", "(a + b) ^ 2 = a ^ 2 + b ^ 2 + 2 * a * b",
    "The final boss!|Expand everything, then rearrange the sum. You have "
    "every lemma you have proved. Good luck!",
    "pow_two x3, mul_add, add_mul x2, two_mul, add_mul, mul_comm on b*a, "
    "<- add_assoc on both sides, add_right_comm twice on the right.",
    [R('pow_two'), R('pow_two'), R('pow_two'),
     R('mul_add'), R('add_mul'), R('add_mul'),
     R('two_mul'), R('add_mul'), R('mul_comm', 1),
     R('add_assoc', 0, True), R('add_assoc', 0, True),
     R('add_right_comm', 'a*a+b*b+a*b'), R('add_right_comm', 'a*a+a*b+b*b+a*b')])

KEY2IDX = {l['key']: i for i, l in enumerate(L)}
WORLD_START = [0, 7, 12, 21]

# ---- lemma table: (name, stmt bytes, avail_from level index)
LEMMAS = []
for n, s, k in AXIOMS:
    LEMMAS.append((n, parse(s), KEY2IDX[k]))
for i, l in enumerate(L):
    if l['thm']:
        LEMMAS.append((l['thm'], parse(l['goal']), i + 1))
# newest first (stable: later-defined first on ties)
LEMMAS = sorted(enumerate(LEMMAS), key=lambda x: (-x[1][2], -x[0]))
LEMMAS = [x[1] for x in LEMMAS]

def rules_for(level_idx, goal):
    rules = []
    for name, h in goal['hyps']:
        rules.append((name, h, False))
    for n, s, a in LEMMAS:
        if a <= level_idx: rules.append((n, s, True))
    return rules

def vars_in(e):
    return [chr(c) for c in range(ord('a'), ord('z') + 1) if c in e]

def play(idx, verbose=False):
    lv = L[idx]
    goals = [dict(g=parse(lv['goal']),
                  hyps=[('h', parse(lv['hyp']))] if lv['hyp'] else [])]
    inputs = []   # abstract actions for ROM driver
    for step in lv['sol']:
        assert goals, (lv['key'], 'no goals left', step)
        g = goals[0]
        if step[0] == 'rfl':
            assert is_rfl(g['g']), (lv['key'], 'rfl')
            goals.pop(0); inputs.append(('rfl',)); continue
        if step[0] == 'ind':
            v = ord(step[1]); vs = vars_in(g['g'])
            assert step[1] in vs
            assert len(goals) < MAXG and len(g['hyps']) < MAXH
            base = dict(g=subst(g['g'], v, [ZERO]),
                        hyps=[(n, subst(h, v, [ZERO])) for n, h in g['hyps']])
            stp = dict(g=subst(g['g'], v, [SUCC, v]),
                       hyps=[(n, subst(h, v, [SUCC, v])) for n, h in g['hyps']]
                       + [('ih', g['g'])])
            goals[0:1] = [base, stp]
            inputs.append(('ind', vs.index(step[1])))
            if is_rfl(base['g']):
                goals.pop(0); inputs.append(('rfl',))
            continue
        _, name, rev, k = step
        rules = rules_for(idx, g)
        ri = [r[0] for r in rules].index(name)
        _, stmt, meta = rules[ri]
        l, r = sides(stmt)
        if rev: l, r = r, l
        occ = occurrences(g['g'], l, meta)
        if isinstance(k, str):
            subs = [show([EQ] + g['g'][o:o + tlen(g['g'], o)] + [ZERO]).split(' = ')[0] for o in occ]
            assert k in subs, (lv['key'], step, show(g['g']), subs)
            k = subs.index(k)
        assert k < len(occ), (lv['key'], step, 'occ', occ, show(g['g']))
        new, err = rewrite(g['g'], l, r, meta, occ[k])
        assert not err, (lv['key'], step, err)
        g['g'] = new
        inputs.append(('rw', ri, rev, k, len(occ)))
        if verbose: print('   ', show(new))
        if is_rfl(new):   # NNG's rw does not try rfl: close it explicitly
            goals.pop(0); inputs.append(('rfl',))
    assert not goals, (lv['key'], 'unsolved', [show(x['g']) for x in goals])
    return inputs

# ---------------------------------------------------------------- printer (mirror of C)
def show(e):
    out = []
    def pr(i, ctx, right):
        t = e[i]
        if t == ZERO: out.append('0'); return i + 1
        if t > 0x80: out.append(str(t - 0x80)); return i + 1
        if isvar(t): out.append(chr(t)); return i + 1
        if t == SUCC:
            out.append('S('); j = pr(i + 1, 0, 0); out.append(')'); return j
        if t == EQ:
            j = pr(i + 1, 0, 0); out.append(' = '); return pr(j, 0, 0)
        prec = {ADD: 1, MUL: 2, POW: 3}[t]; sym = {ADD: '+', MUL: '*', POW: '^'}[t]
        if t == POW: par = ctx > 3 or (ctx == 3 and not right)
        else: par = ctx > prec or (ctx == prec and right)
        if par: out.append('(')
        j = pr(i + 1, prec, 0); out.append(sym); j = pr(j, prec, 1)
        if par: out.append(')')
        return j
    pr(0, 0, 0)
    return ''.join(out)

# ---------------------------------------------------------------- C emitter
def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

def carr(b): return '{' + ','.join(str(x) for x in b + [0]) + '}'

def emit(path):
    o = ['// generated by gen.py', '#include "data.h"', '']
    for i, (n, s, a) in enumerate(LEMMAS):
        o.append(f'static const uint8_t LS{i}[] = {carr(s)};')
    o.append(f'const Lemma lemmas[NLEMMAS] = {{')
    for i, (n, s, a) in enumerate(LEMMAS):
        o.append(f'  {{{cstr(n)}, LS{i}, {a}}},')
    o.append('};')
    for i, l in enumerate(L):
        o.append(f'static const uint8_t LG{i}[] = {carr(parse(l["goal"]))};')
        if l['hyp']:
            o.append(f'static const uint8_t LH{i}[] = {carr(parse(l["hyp"]))};')
    o.append('const Level levels[NLEVELS] = {')
    for i, l in enumerate(L):
        h = f'LH{i}' if l['hyp'] else '0'
        o.append(f'  {{{cstr(l["key"])}, {cstr(l["title"])}, {cstr(l["thm"] or "")}, '
                 f'LG{i}, {h}, {cstr(l["intro"])}, {cstr(l["hint"])}}},')
    o.append('};')
    o.append('const char * const world_names[NWORLDS] = {' + ','.join(cstr(w) for w in WORLDS) + '};')
    o.append('const uint8_t world_start[NWORLDS+1] = {' + ','.join(map(str, WORLD_START + [len(L)])) + '};')
    open(path, 'w').write('\n'.join(o) + '\n')
    h = f'''// generated by gen.py
#ifndef DATA_H
#define DATA_H
#include <stdint.h>
#define NLEMMAS {len(LEMMAS)}
#define NLEVELS {len(L)}
#define NWORLDS {len(WORLDS)}
typedef struct {{ const char *name; const uint8_t *stmt; uint8_t avail; }} Lemma;
typedef struct {{ const char *key; const char *title; const char *thm;
  const uint8_t *goal; const uint8_t *hyp; const char *intro; const char *hint; }} Level;
extern const Lemma lemmas[NLEMMAS];
extern const Level levels[NLEVELS];
extern const char * const world_names[NWORLDS];
extern const uint8_t world_start[NWORLDS+1];
#endif
'''
    open(path.replace('.c', '.h'), 'w').write(h)

if __name__ == '__main__':
    allin = {}
    maxlen = 0
    for i, l in enumerate(L):
        assert len(l['title']) <= 16, l['title']
        ins = play(i, verbose='-v' in sys.argv)
        allin[i] = ins
        print(f"{l['key']:3} ok  {len(ins):2} steps  {show(parse(l['goal']))}")
    json.dump(allin, open('solutions.json', 'w'))
    emit('data.c')
    print(len(LEMMAS), 'lemmas')
