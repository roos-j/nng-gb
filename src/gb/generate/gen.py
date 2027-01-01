#!/usr/bin/env python3
"""Generate Game Boy data (levels, lemmas, tactics, texts in ROM banks, font) from NNG4 + replay."""
import json, re, sys, zlib
from paths import ROOT, NNG4
from src.reference.engine.eng import *
from src.reference.engine import replay as RP
from src.gb.generate.convert import convert
from src.gb.generate.overrides import O

OUT = ROOT + '/src/gb/generated/'
SRC = RP.SRC
LEVELS = RP.LEVELS
WORLDS = RP.WORLDS

GLYPH = {'⊢': 1, '←': 2, '→': 11, '≠': 12, '≤': 13, '≥': 14, '∨': 15, '∧': 16, '∃': 17, '∀': 18,
         'ℕ': 19, '¬': 20, '↔': 21, '⇒': 22, '×': 23, '∈': 24, '·': 26, '’': "'", '‘': "'", '“': '"', '”': '"',
         '—': '-', '–': '-', '…': '...', '∣': 124, 'ü': 64, '§': 31, '‵': 29}

def enc(s):
    out = []
    for ch in s:
        if ch == '|': out.append(30)
        elif ch == '¦': out.append(ord('|'))
        elif ch == '\n': out.append(10)
        elif ch in GLYPH:
            g = GLYPH[ch]
            if isinstance(g, str): out += [ord(c) for c in g]
            else: out.append(g)
        elif 32 <= ord(ch) < 127: out.append(ord(ch))
        else: raise ValueError(f'unencodable {ch!r} in {s[:60]!r}')
    return out

def cstr_bytes(b):
    return '{' + ','.join(str(x) for x in b + [0]) + '}'

def inline_str(s):
    """C string literal for short UI strings with glyphs"""
    out = []
    for x in enc(s):
        if x < 32 or x > 126: out.append('\\x%02x""' % x)
        elif chr(x) in '"\\': out.append('\\' + chr(x))
        else: out.append(chr(x))
    return '"' + ''.join(out) + '"'

# ---------------------------------------------------------------- texts
def apply_over(key, txt):
    for old, new in O.get(key, []):
        if old not in txt: raise SystemExit(f'override not found in {key}: {old[:50]!r}')
        txt = txt.replace(old, new)
    return txt

TEXTS = []          # list of byte lists
def add_text(bytes_):
    TEXTS.append(bytes_); return len(TEXTS) - 1

def gbify(s):
    # GB edition readability: succ -> S, 37 -> 7
    s = re.sub(r'(?<![\w])succ(?![\w])', 'S', s)
    s = re.sub(r'(?<!\d)37(?!\d)', '7', s)
    # the game chooses the names itself: cases h with c hc -> cases h
    s = re.sub(r'\b(cases|induction|strong_induction) (\{?\w+\}?) with(?:\.\.\.| (?:\{?(?:h[a-z0-9]?|ih|_|[a-z])\}?)(?: \{?(?:h[a-z0-9]?|ih|_|[b-z])\}?)*(?![\w\'(]))', r'\1 \2', s)
    return s

def split_rw(s):
    """In this game a rw takes one theorem and works in one place: rw [a, b] at h becomes two steps, on lines of their own in a listing."""
    def sub(m):
        rs = [r.strip() for r in m[2].split(',')]
        ats = [''] if not m[3] else ['' if x == '⊢' else ' at ' + x for x in m[3].split()[1:]]
        if len(rs) * len(ats) == 1: return m[0]
        cmd = [f'{m[1]}rw [{r}]{a}' for r in rs for a in ats]
        i, j = m.start(), m.end()
        if (i == 0 or s[i - 1] in '\n|§') and (j == len(s) or s[j] in '\n|§' or s[j:].startswith(' --')): return ('§' if i and s[i - 1] == '§' else '\n').join(cmd)
        return ', '.join(cmd) if s[j:].startswith(' and ') else ', '.join(cmd[:-1]) + ' and ' + cmd[-1]
    return re.sub(r'((?:repeat )?)rw \[([^\]]*)\]( at(?: (?:h\w*(?= ⊢)|h\w*|⊢))+)?', sub, s)

# rewordings of single texts: key -> what it was, what it is now. The last word on every text
EDITS = json.load(open(ROOT + '/src/gb/generate/edits.json'))
TEXT_LOG = {}       # key -> (as made here, as it goes into the game), in the game's order
def final(key, s):
    if key in EDITS and EDITS[key]['old'] != s: raise SystemExit(f'the text under an edit has changed: {key} (src/gb/generate/edits.json)')
    TEXT_LOG[key] = (s, EDITS[key]['new'] if key in EDITS else s)
    return TEXT_LOG[key][1]
from src.gb.generate import shade
SHADES = {}         # key -> the final text, and which letters are grey
def shaded(key, md, text):
    """the text's bytes; bit 7: grey"""
    g = shade.grey(text, shade.flags(md, text)); SHADES[key] = (text, g); out = []
    for c, on in zip(text, g): out += [v | 128 if on and v not in (10, 30, 31, 32) else v for v in enc(c)]
    return out
def T(key, md):
    return add_text(shaded(key, md, final(key, gbify(split_rw(apply_over(key, convert(md))) if key != 'D:TacticDoc:rw' else apply_over(key, convert(md))))))

g = open(NNG4 + '/Game.lean').read()
m = re.search(r'^Introduction\s*\n?\s*"(.*?)"\s*\n\s*Info', g, re.S | re.M)
TEXT_GAME = T('GAME', m.group(1).replace('\\"', '"'))

world_intro = [T(f'W{wi}', w['intro']) for wi, w in enumerate(WORLDS)]

# docs
DOCS = SRC['docs']
from src.reference.engine import simp as _SM
_stmt = lambda n: next((l['src']['statement'] for l in LEVELS if l['name'] == n), RP.AXIOMS.get(n))
def _pack(k):
    out = []
    for n in _SM.PACKS[k]:
        t = re.sub(r'^\s*' + n + r'\b', '', _stmt(n)).strip(); hyp = []
        while t.startswith('('):
            d = 0
            for q, c in enumerate(t):
                d += (c == '(') - (c == ')')
                if not d: break
            b = t[1:q].split(':', 1)[1].strip(); t = t[q + 1:].strip()
            if b != 'ℕ': hyp.append(b)
        assert t[0] == ':', t
        out.append(f"`{n}`: `{' → '.join(hyp + [t[1:].strip()])}`")
    return '## What simp learns\n\nThese theorems, as soon as you have proved them:\n\n' + '\n\n'.join(out) + '\n\nThen `simp` uses them by itself, whatever else you give it.'
SHOP_DOCS = {
 'exfalso': '''## Summary

`exfalso` changes any goal into `False`.

Use it when your hypotheses contradict each other: then proving `False` is enough.

Bought in the shop. It costs no style marks and no bonus.''',
 'norm_num': '''## Summary

`norm_num` simplifies like Mathlib's `norm_num`: it computes with numerals and rewrites with the
standard `simp` lemmas, then proves the goal if it became `True`.

* Parts without variables are computed: `2 + 3 * 4` becomes `14`, `3 !` becomes `6`.
* `=`, `≠`, `≤`, `∣` and `prime` between numbers are decided.
* `x + 0`, `0 + x`, `x * 1`, `1 * x`, `x * 0`, `x ^ 0`, `x ^ 1`, `1 ^ x` are simplified, and `succ x` becomes `x + 1`.
* Equal summands and numbers cancel: `a + 3 = b + 5` becomes `a = b + 2`, `x + y = y` becomes `x = 0`.
* `a + b = 0` becomes `a = 0 ∧ b = 0`, `a * b = 0` becomes `a = 0 ∨ b = 0`, `a ≤ 0` becomes `a = 0`.
* `x = x`, `x ≤ x`, `0 ≤ x`, `x ≤ x + y`, `x ∣ x`, `1 ∣ x`, `x ∣ 0`, `x ∣ x * y` become `True`.
* Logic is tidied: `P ∧ True` becomes `P`, `False → P` becomes `True`, `¬` is pushed inwards
  (`¬ a ≤ b` becomes `b + 1 ≤ a`), and `∃ x, x = a ∧ P x` becomes `P a`.

It fails if the goal becomes `False`, or if nothing changes.
`norm_num at h` simplifies `h`: if it becomes `False` the goal is proved, if it becomes `True` it is removed.
Like the real one, it does not use your hypotheses.

Bought in the shop. This is automation: in the worlds before Divisibility World, a proof that uses it gets no style marks, no under-par bonus and no PERFECT. From Divisibility World on it costs nothing.''',
 'repeat_rw': '''## Summary

A shortcut: `repeat rw [h]` does `rw [h]` again and again, until it finds nothing more to rewrite.

It is the same as choosing `repeat` and then `rw`, but it is one entry in the list, to the left of `rw`. It is one step, too,
no matter how often it rewrites.

Bought in the shop. It costs no style marks and no bonus.''',
 'ring': '''## Summary

`ring` proves equations that follow from the laws of addition and multiplication:
it multiplies everything out on both sides and compares.

For example it proves `(a + b) ^ 2 = a ^ 2 + 2 * a * b + b ^ 2` in one step.
Powers need a number as exponent; anything else (like `a ^ n`) is treated as a block.
It fails if the two sides are not equal as polynomials.

Bought in the shop. This is automation: in the worlds before Divisibility World, a proof that uses it gets no style marks, no under-par bonus and no PERFECT. From Divisibility World on it costs nothing.''',
 'exact?': '''## Summary

`exact?` searches your hypotheses and the theorems you have for one that closes the goal,
with the extra premises it needs taken from your hypotheses. It lists what it found:
choose one, for example `exact add_zero`, and press A, or press B to leave it.

The search takes a moment.

Bought in the shop. It costs no style marks and no bonus.''',
 'apply?': '''## Summary

`apply?` searches your hypotheses and the theorems you have for one that can be applied
to the goal, and lists them (up to 8). Above the list you see what the goal becomes with the marked one.
Press A to apply it, or B to leave it.

Bought in the shop. It costs no style marks and no bonus.''',
 'claude': '''## Summary

`claude` asks Claude to prove the goal. If the goal can be proved, Claude writes the Lean proof and the level is
done, in one step.

This tactic is made up for this game: there is no `claude` tactic in Lean or Mathlib. But it is the only known way to
prove Fermat's Last Theorem in this game, much like in real life: in September 2026, Fermat's Last Theorem was proved
in Lean by Claude.

It costs 666 coins and goes on sale once the Temple of Primes is complete.''',
 'assumption': '''## Summary

`assumption` closes the goal if one of your hypotheses is exactly what is asked. You need not say which one.

Bought in the shop. It costs no style marks and no bonus.''',
 'contradiction': '''## Summary

`contradiction` proves any goal when your hypotheses contradict each other. It looks for

* a hypothesis `False`,
* a hypothesis `P` together with `P → False`, or `a = b` together with `a ≠ b`,
* `a ≠ a`, or `0 = succ n`, or a false equation of numbers like `2 = 3`.

It does not calculate or rewrite: the contradiction must be there already.

Bought in the shop. It costs no style marks and no bonus.''',
 'obtain': '''## Summary

`obtain` takes a hypothesis apart completely in one step, where `cases` takes one layer at a time.

`∃ c, P c` becomes a number `c` and the hypothesis `P c`; `P ∧ Q` becomes two hypotheses, and so on inside them.
`a ≤ b` and `a ∣ b` are read as `∃ c, b = a + c` and `∃ c, b = a * c`.
It leaves `P ∨ Q` alone: use `cases` for that.

In Lean you write down the new names yourself. Here they are chosen for you.

Bought in the shop. It costs no style marks and no bonus.''',
 'simp_all': '''## Summary

`simp_all` simplifies everything at once: all hypotheses and the goal. It uses the same theorems as `simp`, and every hypothesis to
simplify the others. It goes on until nothing changes any more.

For example, with `hc : b = a * 0` and `h : b ≠ 0` it finds the contradiction and proves the goal (if `simp` knows `mul_zero`: that is in Simp pack 1).

A hypothesis that becomes `True` is removed. It fails if nothing changes.

Bought in the shop. This is automation: in the worlds before Divisibility World, a proof that uses it gets no style marks, no under-par bonus and no PERFECT. From Divisibility World on it costs nothing.''',
 'clear': '''## Summary

`clear h` removes the hypothesis `h`.

Use it when there are things in your way that you do not need any more, or when there are too many hypotheses. It does not count as a step.

Bought in the shop. It costs no style marks and no bonus.''',
 'intros': '''## Summary

`intros` introduces everything in front of the goal at once: every variable after `∀` and every hypothesis before `→`.

If the goal is `∀ x, x = 0 → P x → Q x` then `intros` gives you `x` and two hypotheses, and the goal becomes `Q x`.
It is one step, no matter how much it introduces.

It leaves `a ≠ b` and `¬ P` as they are. Use `intro` to open them.

Bought in the shop. It costs no style marks and no bonus.''',
 'rwa': '''## Summary

`rwa [h]` rewrites like `rw [h]` and then closes the goal with `assumption`: two steps in one.

`rwa [h] at h2` rewrites in the hypothesis `h2` first; then one of your hypotheses must be the goal.
If none is, the whole step fails and nothing changes.

Bought in the shop. It costs no style marks and no bonus.''',
}
for _k, _v in SHOP_DOCS.items(): DOCS['TacticDoc:' + _k] = {'text': _v}
# definitions that the original explains in its levels only: level -> name, text
MORE_DEFS = {'pred_succ': ('pred', '''`pred n` is the number before `n`:

* `pred 0 := 7`
* `pred (succ n) := n`

There is no number before `0`, so `pred 0` could be anything. The theorem `pred_succ n` says that `pred (succ n) = n`.'''),
 'is_zero_succ': ('is_zero', '''`is_zero n` is a statement about `n`:

* `is_zero 0 := True`
* `is_zero (succ n) := False`

The theorems `is_zero_zero` and `is_zero_succ n` say so.''')}
for _k, _v in MORE_DEFS.values(): DOCS['DefinitionDoc:' + _k] = {'text': _v}
def doc_id(kind, name):
    k = f'{kind}:{name}'
    if k not in DOCS: return 0xFFFF
    return T('D:' + k, DOCS[k]['text'])

DOCS['ShopDoc:sandbox'] = {'text': '''Here you write your own Lean, a subset of Lean 4:

* definitions, inductive types, structures, `match`, recursion, universes, namespaces, notation
* theorems, with about 40 tactics
* `#check`, `#reduce`, `#eval`, `#print axioms`

Missing: type classes, macros, Mathlib, mutual and nested inductive types.

A Lean 4 kernel on this Game Boy checks everything. That can take minutes.

The levels have a Lean of their own, made for menus and for speed: only natural numbers and logic, and each tactic checks its own step, without a kernel.'''}
TEXT_SANDBOX = T('D:ShopDoc:sandbox', DOCS['ShopDoc:sandbox']['text'])
TEXT_PACK1, TEXT_PACK2 = T('D:ShopDoc:simp-pack-1', _pack(0)), T('D:ShopDoc:simp-pack-2', _pack(1))

# ---------------------------------------------------------------- lemmas (newest first, same order as replay)
lem_sorted = sorted(RP.LEMMAS.items(), key=lambda kv: (kv[1].intro, kv[0]), reverse=True)
LEM_INDEX = {n: i for i, (n, _) in enumerate(lem_sorted)}

# ---------------------------------------------------------------- tactics
GB_TACTICS = ['rfl', 'rw', 'nth_rewrite', 'induction', 'exact', 'apply', 'intro', 'symm', 'cases', 'use',
              'left', 'right', 'tauto', 'have', 'simp', 'simp_add', 'trivial', 'contrapose', 'decide', 'repeat', 'constructor', 'by_cases', 'strong_induction', 'xyzzy', 'specialize']
# tactics bought in the shop: no level introduces them. What of them is automation and costs style marks and bonus: style_features in house.c
SHOP_TACTICS = ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?', 'claude', 'assumption', 'contradiction', 'obtain', 'rwa', 'simp_all', 'clear', 'intros']
TAC_LABEL = lambda t: 'repeat rw' if t == 'repeat_rw' else t          # as the game shows it
NCORE_TAC = len(GB_TACTICS)
GB_TACTICS = GB_TACTICS + SHOP_TACTICS
TAC_DEFINE = {'rfl': 'RFL', 'rw': 'RW', 'nth_rewrite': 'NTH', 'induction': 'INDUCTION', 'exact': 'EXACT',
              'apply': 'APPLY', 'intro': 'INTRO', 'symm': 'SYMM', 'cases': 'CASES', 'use': 'USE', 'left': 'LEFT',
              'right': 'RIGHT', 'tauto': 'TAUTO', 'have': 'HAVE', 'simp': 'SIMP', 'simp_add': 'SIMP_ADD',
              'trivial': 'TRIVIAL', 'contrapose': 'CONTRAPOSE', 'decide': 'DECIDE', 'repeat': 'REPEAT', 'xyzzy': 'XYZZY', 'by_cases': 'BY_CASES',
              'strong_induction': 'STRONG', 'constructor': 'CONSTRUCTOR', 'exfalso': 'EXFALSO', 'norm_num': 'NORM_NUM',
              'repeat_rw': 'RRW', 'simp_all': 'SIMP_ALL', 'clear': 'CLEAR', 'intros': 'INTROS', 'specialize': 'SPECIALIZE', 'ring': 'RING', 'exact?': 'EXACTQ', 'apply?': 'APPLYQ', 'claude': 'CLAUDE',
              'assumption': 'ASSUMPTION', 'contradiction': 'CONTRADICTION', 'obtain': 'OBTAIN', 'rwa': 'RWA'}

# ---------------------------------------------------------------- levels, hints
MENU = ['Tutorial', 'Addition', 'Multiplication', 'Power', 'Implication', 'Adv. Addition', 'Inequality', 'Adv. Mult.', 'Algorithm', 'Divisibility', 'Primes']
level_rows, hint_rows, anchors = [], [], {}
HIDDEN = {}
SOLUTIONS, GIVEN = {}, {}          # the reference proofs; the official ones, without `repeat` for what is there several times: what a level needs and its style go by these
for i, l in enumerate(LEVELS):
    R, hints = RP.run_level(i)
    SOLUTIONS[i] = R.actions; GIVEN[i] = RP.run_given(i)[0].actions
    intro_t = T(f'L{i}I', l['src']['introduction'])
    concl_t = T(f'L{i}C', l['src']['conclusion'])
    h0 = len(hint_rows)
    k = 0
    for snap, hidden, txt, inbranch, names in hints:
        key = f'L{i}H{k}'; k += 1
        if not snap or O.get(key, 1) is None: continue
        g0 = snap[0]
        blob = list(g0.target) + [len(g0.hyps)]
        for _, p in g0.hyps: blob += p
        bt = tuple(blob)
        if bt not in anchors:
            anchors[bt] = add_text([len(blob) & 255, len(blob) >> 8] + blob)
        t = gbify(split_rw(apply_over(key, convert(txt))))
        t = re.sub(r'\{(\w+)\}', lambda mm: names.get(mm.group(1), mm.group(1)), t)
        hint_rows.append((anchors[bt], add_text(shaded(key, re.sub(r'\{(\w+)\}', lambda mm: names.get(mm.group(1), mm.group(1)), txt), final(key, t))), 1 if hidden else 0)); HIDDEN[key] = hidden
    level_rows.append(dict(i=i, intro=intro_t, concl=concl_t, hint0=h0, nhint=len(hint_rows) - h0))

lemma_docs = [doc_id('TheoremDoc', n) for n, _ in lem_sorted]
tactic_docs = [doc_id('TacticDoc', t) for t in GB_TACTICS]
DEFS = []
for i, l in enumerate(LEVELS):
    for dn in l['src'].get('newdef', []) + [d for t, (d, _) in MORE_DEFS.items() if t in l['newthm']]:
        if dn not in [x[0] for x in DEFS]: DEFS.append((dn, i, doc_id('DefinitionDoc', dn)))
DEF_LABEL = {'MyNat': 'ℕ', 'Add': 'a+b', 'Mul': 'a*b', 'Pow': 'a^b',
             'Ne': 'a≠b', 'LE': 'a≤b', 'LT': 'a<b',
             'Dvd': 'a∣b', 'factorial': 'n!', 'prime': 'prime p', 'pred': 'pred n', 'is_zero': 'is_zero n'}

# ---------------------------------------------------------------- par & difficulty (stars)
from src.reference.engine.bosses import BOSS, SUBBOSS
from src.reference.engine.stars import STARS
PAR, DIFF = {}, {}
for i, l in enumerate(LEVELS):
    PAR[i] = len(SOLUTIONS[i]); DIFF[i] = int(STARS[l['wkey']][l['num'] - 1])

# ---------------------------------------------------------------- style: did the player use what the level teaches?
# A level asks for a feature when its official solution uses it AND the level's introduction (not a hint) talks about it: the tactic, rewriting backwards (←), working at a hypothesis, generalizing, or a
# named theorem. Order never matters; only whether the feature was used somewhere in the proof.
F_REV, F_AT, F_GEN, F_SHOP, F_RULE, F_KEY0 = 1 << 23, 1 << 24, 1 << 25, 1 << 26, 1 << 27, 1 << 28
# Read by hand: instructions of a level that the features do not show. A rule is kept or broken as a whole (style_features in house.c)
R_NOIND, R_ALLREV, R_GOAL, R_BYHAND, R_FIRST = 1, 2, 3, 4, 5
NO_NORM = [i for i, l in enumerate(LEVELS) if l['title'] in ('dvd_refl', 'dvd_zero', 'dvd_mul_right', 'One is not prime', 'Not prime', 'Two is prime')]; assert len(NO_NORM) == 6
RULES = {'rewriting backwards': R_ALLREV,         # "this time by changing succ (succ 0) into 2"
         'Precision rewriting': R_FIRST,          # "tell Lean to change c + 0 first by giving add_zero an explicit input"
         'add_mul': R_NOIND,                      # "there's a trick which avoids" induction
         'Arguing backwards': R_GOAL,             # "manipulate the goal until it becomes our hypothesis"
         'add_left_comm': R_BYHAND}               # "we need to prove it manually"
MUST = {'succ_add': 'induction', 'add_assoc (associativity of addition)': 'induction', 'decide again': 'decide', 'dvd_fact': 'induction'}
FREE = ('add_left_cancel', 'mul_left_ne_zero', 'mul_ne_zero')    # the text leaves the choice of the way: nothing is asked for
assert NCORE_TAC == 25 and GB_TACTICS.index('xyzzy') == 23 and GB_TACTICS[24] == 'specialize'     # xyzzy's bit is F_REV, and specialize has that of rfl: no level asks for these two
TBIT = lambda t: 0 if t == 'specialize' else GB_TACTICS.index(t)
STYLE, KEYLEM = {}, {}
flat_acts = lambda acts: [x for a in acts for x in ([('repeat',), a[1] + (a[2],)] if a[0] == 'repeat' else [a])]       # repeat, and what it repeats
def _lemmas_in(enc, names, out):
    idx, args = enc
    if names[idx] is not None: out.add(names[idx])
    for a in args:
        if a[0] == 'p': _lemmas_in(a[1], names, out)
for i, l in enumerate(LEVELS):
    txt = l['src']['introduction']
    code = ' '.join(re.findall(r'`([^`]*)`', txt))          # only what the text shows as Lean
    words = set(re.findall(r'[A-Za-z_][A-Za-z_0-9]*', code))
    feat, used_lem = 0, set()
    for a in flat_acts(GIVEN[i]):
        k = a[0]
        t = {'have_prop': 'have', 'have_lemma': 'have'}.get(k, k)
        if t in GB_TACTICS and t != 'rfl': feat |= 1 << TBIT(t)
        if k == 'rw' and a[2]: feat |= F_REV
        if k == 'nth_rewrite' and a[3]: feat |= F_REV
        if (k == 'rw' and a[3]) or (k == 'nth_rewrite' and a[4]) or (k == 'apply' and a[2]) or (k == 'symm' and a[1]): feat |= F_AT
        if k == 'induction' and a[2]: feat |= F_GEN
        if k in ('rw', 'nth_rewrite', 'exact', 'apply', 'have_lemma', 'specialize'):
            enc_ = a[2] if k == 'nth_rewrite' else a[1]
            cx = a[-2]
            _lemmas_in(enc_, cx['names'], used_lem)
    req = 0
    for t, name in enumerate(GB_TACTICS):
        if name in ('rfl', 'repeat', 'xyzzy') or name in SHOP_TACTICS or not (feat >> TBIT(name)) & 1: continue
        if name in words: req |= 1 << TBIT(name)           # only what the introduction tells you to use
    if feat & F_REV and '←' in code: req |= F_REV
    if feat & F_AT and re.search(r'\bat\b', code): req |= F_AT
    if feat & F_GEN and 'generalizing' in words: req |= F_GEN
    keys = [n for n in sorted(used_lem, key=lambda n: code.find(n)) if n in words and n in LEM_INDEX][:4]
    for k_, n in enumerate(keys): req |= F_KEY0 << k_
    if l['title'] in MUST:
        t_ = GB_TACTICS.index(MUST[l['title']]); assert feat >> t_ & 1; req |= 1 << t_
    if l['title'] in RULES:
        rw_ = [a for a in flat_acts(GIVEN[i]) if a[0] == 'rw']; tacs_ = [a[0] for a in flat_acts(GIVEN[i])]
        assert {R_NOIND: 'induction' not in tacs_, R_ALLREV: all(a[2] for a in rw_), R_GOAL: not feat & F_AT, R_BYHAND: 'simp' not in tacs_, R_FIRST: True}[RULES[l['title']]]
        req |= F_RULE
    if l['title'] in FREE: req = 0; keys = []
    STYLE[i] = req; KEYLEM[i] = [LEM_INDEX[n] for n in keys] + [255] * (4 - len(keys))

# ---------------------------------------------------------------- emit text banks
BANK_SIZE = 16384 - 64
TEXT_BANKS = [4, 5, 6, 7, 11, 19, 1]
ROOM = {19: 7600, 1: 2900}          # other things are there, too
banks = [[]]; used = [0]
text_loc = []
for tid, b in enumerate(TEXTS):
    sz = len(b) + 1
    if used[-1] + sz > ROOM.get(TEXT_BANKS[len(banks) - 1], BANK_SIZE):
        banks.append([]); used.append(0)
    banks[-1].append(tid); used[-1] += sz
    text_loc.append(len(banks) - 1)
TEXT_IDX_BANK = 15     # ROM banks 8-10 hold code/fonts, 16+ the sandbox
assert len(banks) <= len(TEXT_BANKS)
import glob, os
for f_ in glob.glob(OUT + 'text[0-9]*.c'): os.remove(f_)
for bi, tids in enumerate(banks):
    with open(OUT + f'text{bi}.c', 'w') as f:
        f.write(f'#pragma bank {TEXT_BANKS[bi]}\n#include <stdint.h>\n')
        for tid in tids:
            f.write(f'const uint8_t TX{tid}[] = {cstr_bytes(TEXTS[tid])};\n')
NBANKS_USED = max(TEXT_BANKS[:len(banks)]) + 1

# ---------------------------------------------------------------- data.h / data.c
def carr(b): return '{' + ','.join(str(x) for x in b + [0]) + '}'
H = f'''// generated by gen.py
#ifndef DATA_H
#define DATA_H
#include <stdint.h>
#include <gb/gb.h>
#define NLEMMAS {len(lem_sorted)}
#define NLEVELS {len(LEVELS)}
#define NLEVELS_STR "{len(LEVELS)}"
#define LT_LEVEL {[i for i, l in enumerate(LEVELS) if l['name'] == 'lt_succ_self'][0]}      /* < is there from here on */
#define FACT_LEVEL {[i for i, l in enumerate(LEVELS) if l['title'] == 'Factorials'][0]}
'''+''.join(f'#define LEM_{n.upper()} {LEM_INDEX[n]}\n' for n in ('add_zero', 'zero_add', 'add_assoc', 'add_left_comm', 'add_comm'))+f'''#define FLT_LEVEL {[i for i, l in enumerate(LEVELS) if l['title'] == "Fermat's Last Theorem"][0]}
/* the levels that explain what rw can do besides rewriting with a theorem as it is: backwards, with inputs, and (after the Tutorial) at a
   hypothesis; and the first one that needs induction ... generalizing */
#define RW_REV_LEVEL {[l['title'] for l in LEVELS].index('rewriting backwards')}
#define RW_ARG_LEVEL {[l['title'] for l in LEVELS].index('Precision rewriting')}
#define RW_AT_LEVEL {[l['world'] for l in LEVELS].index(1)}
#define GEN_LEVEL {next(i for i in range(len(LEVELS)) if any(a[0] == 'induction' and a[2] for a in SOLUTIONS[i]))}
#define NWORLDS {len(WORLDS)}
#define NTACTICS {len(GB_TACTICS)}
#define NHINTS {len(hint_rows)}
#define TEXT_GAME {TEXT_GAME}\n#define TEXT_PACK1 {TEXT_PACK1}\n#define TEXT_PACK2 {TEXT_PACK2}\n#define TEXT_SANDBOX {TEXT_SANDBOX}
#define TEXT_IDX_BANK {TEXT_IDX_BANK}
#define F_REV (1UL << 23)
#define F_AT (1UL << 24)
#define F_GEN (1UL << 25)
#define F_SHOP (1UL << 26)
#define F_RULE (1UL << 27)      /* the level's rule: broken so far, for R_FIRST kept */
#define R_NOIND 1               /* no induction */
#define R_ALLREV 2              /* rw only backwards */
#define R_GOAL 3                /* nothing at a hypothesis */
#define R_BYHAND 4              /* no simp */
#define R_FIRST 5               /* the first rewrite with the key theorem names the variable c */
#define F_KEY0 (1UL << 28)
#define NCORE_TAC {NCORE_TAC}
#define DRAFT_SIG {hex(zlib.crc32(repr((GB_TACTICS, [(n, vars(L)) for n, L in lem_sorted], [(l['title'], l['goal'], l['world']) for l in LEVELS])).encode()) & 0xFFFF)}u          /* other tactics, theorems or levels: older drafts are gone */
#define TACTIC_DOC(t) (uint16_t)({tactic_docs[0]} + (t))          /* (bank 0 is full: no tables) */
#define TACTIC_HIDDEN(t) ((t) == TAC_XYZZY)
#define NSHOP {len(SHOP_TACTICS)}
#define OWN_PACK1 {len(SHOP_TACTICS)}          /* bits of shop_owned behind the tactics: the simp packs */
#define NO_NORM(l) ({' || '.join('(l) == %d' % i for i in NO_NORM)})      /* norm_num does all that these levels are about: automation there */
#define PRE_ALGO(w) ((w) < 5)      /* the worlds before Algorithm World: simp, simp_add, decide, tauto and trivial are automation there: no style marks, no bonus */
#define PRE_DIV(w) ((w) < 9)       /* the worlds before Divisibility World: ring, simp_all and norm_num as well */
''' + ''.join(f'#define TAC_{TAC_DEFINE[t]} {k}\n' for k, t in enumerate(GB_TACTICS)) + '''
typedef struct { uint8_t bank; const char *p; } TextRef;
typedef struct { const char *name; const uint8_t *stmt; uint8_t nvars; uint8_t intro; uint8_t strict; uint16_t doc; } Lemma;
typedef struct { uint8_t world, num; const char *title; const char *thm; uint8_t nvars; const char *vars;
  uint8_t nh; const char *hnames; const uint8_t *hyps; const uint8_t *goal; uint16_t intro, concl; uint8_t nhint; uint8_t par, diff; } Level;      /* its hints: hint_first */
typedef struct { uint16_t anchor; uint16_t text; uint8_t hidden; } Hint;
typedef struct { const char *name; const char *mname; uint8_t first, count; uint16_t prereq; uint16_t intro; } World;
extern const TextRef text_table[];
extern const Lemma lemmas[NLEMMAS];
extern const Level levels[NLEVELS];
extern const Hint hints[];
extern const World worlds[NWORLDS];
extern const char * const tactic_names[NTACTICS];
#define NDEFS ''' + str(len(DEFS)) + '''
typedef struct { const char *name; uint8_t intro; uint16_t doc; } Def;
extern const uint8_t font1bpp[1024];
uint8_t lemma_available(uint8_t i, uint8_t lvl);
extern const uint8_t *done_flags;
extern uint16_t shop_owned;     /* bit k: shop tactic NCORE_TAC + k was bought */
uint8_t missing_needed(uint8_t lvl, uint8_t *out) BANKED;
typedef struct { uint32_t style; uint8_t keylem[4], rule; } LevelStyle;      /* rule: R_*, with F_RULE in style */
void level_style(uint8_t lvl, LevelStyle *out) BANKED;
uint8_t boss_level(uint8_t lvl) BANKED;      /* bosses and sub-bosses: they have their own music (bosses.py) */
uint8_t tactic_available(uint8_t t, uint8_t lvl);
uint8_t tactic_unlocked(uint8_t t);
uint8_t tactic_intro_level(uint8_t t);
extern const uint32_t world_req_tacs[];
#endif
'''
open(OUT + 'data.h', 'w').write(H)
from src.reference.engine import simp as SM
with open(OUT + 'simpacks.h', 'w') as f:      # the theorems of the shop's simp packs; + 0x80: P -> Q used as P <-> Q
    f.write(f'/* generated by gen.py from simp.py (PACKS) */\n#define PACK1 {len(SM.PACKS[0])}\n#define PACK2 {len(SM.PACKS[1])}\n')
    f.write('static const uint8_t pack_lemma[PACK1 + PACK2] = {' + ', '.join(str(LEM_INDEX[n] | (128 if n in SM.IFF else 0)) for p in SM.PACKS for n in p) + '};\n')

C = ['// generated by gen.py', '#include "data.h"', '']
# the text index lives in its own bank (TEXT_IDX_BANK); text.c reads it with a bank switch
with open(OUT + 'textidx.c', 'w') as f_:
    f_.write(f'#pragma bank {TEXT_IDX_BANK}\n#include "data.h"\n')
    f_.write(''.join(f'extern const uint8_t TX{tid}[];\n' for tid in range(len(TEXTS))))
    f_.write('const TextRef text_table[] = {' + ','.join(f'{{{TEXT_BANKS[text_loc[tid]]},(const char*)TX{tid}}}' for tid in range(len(TEXTS))) + '};\n')
for k, (n, L) in enumerate(lem_sorted):
    C.append(f'static const uint8_t LS{k}[] = {carr(L.prop)};')
C.append('const Lemma lemmas[NLEMMAS] = {')
for k, (n, L) in enumerate(lem_sorted):
    C.append(f'  {{{inline_str(n)}, LS{k}, {len(L.vars)}, {int(L.intro)}, {1 if L.intro != int(L.intro) else 0}, {lemma_docs[k]}}},')
C.append('};')
for i, l in enumerate(LEVELS):
    C.append(f'static const uint8_t LG{i}[] = {carr(l["goal"])};')
    hb = []
    for _, p in l['hyps']: hb += p
    C.append(f'static const uint8_t LH{i}[] = {carr(hb)};')
C.append('const Level levels[NLEVELS] = {')
for i, l in enumerate(LEVELS):
    r = level_rows[i]
    title = gbify(l['title'].replace('`', ''))
    if title == '≠': title = 'not equal'
    title = final(f'L{i}T', title.rstrip('.'))
    C.append(f'  {{{l["world"]}, {l["num"]}, {inline_str(title)}, {inline_str(l["name"] or "")}, {len(l["vars"])}, '
             f'"{"".join(l["vars"])}", {len(l["hyps"])}, "{" ".join(n for n, _ in l["hyps"])}", LH{i}, LG{i}, '
             f'{r["intro"]}, {r["concl"]}, {r["nhint"]}, {PAR[i]}, {DIFF[i]}}},')
C.append('};')
with open(OUT + 'hintdata.c', 'w') as f_:      # read through hint_get (house.c, same bank)
    f_.write(f'#pragma bank {TEXT_IDX_BANK}\n#include "data.h"\n')
    f_.write('const Hint hints[] = {' + ','.join(f'{{{a},{t},{h}}}' for a, t, h in hint_rows) + ('{0,0,0}' if not hint_rows else '') + '};\n')
    f_.write('void hint_get(uint16_t i, Hint *out) BANKED { *out = hints[i]; }\n')
C.append('const World worlds[NWORLDS] = {')
first = 0
for wi, w in enumerate(WORLDS):
    cnt = len(w['levels'])
    mask = sum(1 << v for v in RP.PREREQ[wi])
    wt = {'≤ World': 'Inequality World'}.get(w['title'], w['title'])
    C.append(f'  {{{inline_str(final(f"W{wi}T", wt))}, {inline_str(final(f"W{wi}M", MENU[wi]))}, {first}, {cnt}, {mask}, {world_intro[wi]}}},')
    first += cnt
C.append('};')
C.append('const char * const tactic_names[NTACTICS] = {' + ','.join(inline_str(TAC_LABEL(t)) for t in GB_TACTICS) + '};')
assert tactic_docs == list(range(tactic_docs[0], tactic_docs[0] + len(tactic_docs))) and set(RP.HIDDEN_TACTICS) == {'xyzzy'}, 'TACTIC_DOC, TACTIC_HIDDEN'
open(OUT + 'defs.h', 'w').write('/* generated by gen.py: the definitions (for house.c, in its bank) */\nstatic ' + 'const Def defs[NDEFS] = {' + ','.join(f'{{{inline_str(DEF_LABEL.get(n, n))},{i},{d}}}' for n, i, d in DEFS) + '};' + '\n')
tac_intro = [RP.TAC_INTRO.get(t, 255) for t in GB_TACTICS]
C.append('static const uint8_t tac_intro[NCORE_TAC] = {' + ','.join(map(str, tac_intro[:NCORE_TAC])) + '};')
dis = []
for i, l in enumerate(LEVELS):
    for n in l['disabled']:
        if n in LEM_INDEX: dis.append((i, LEM_INDEX[n]))
C.append(f'static const uint8_t disabled[][2] = {{' + ','.join(f'{{{a},{b}}}' for a, b in dis) + '};')
def _used_in(i):
    out = set()
    for a in flat_acts(GIVEN[i]):
        if a[0] in ('rw', 'nth_rewrite', 'exact', 'apply', 'have_lemma'): _lemmas_in(a[2] if a[0] == 'nth_rewrite' else a[1], a[-2]['names'], out)
    return sorted(n for n in out if n in RP.LEMMAS)
_lv_need, _lv_ix, _tacs = [], [], []
_kind2tac = {'have_lemma': 'have', 'have_prop': 'have'}
for i in range(len(LEVELS)):
    _lv_ix.append(len(_lv_need))
    for n in _used_in(i):
        L_ = RP.LEMMAS.get(n)
        if L_ is not None and L_.intro != int(L_.intro) and n in LEM_INDEX: _lv_need.append(LEM_INDEX[n])
    m = 0
    for a in flat_acts(GIVEN[i]):
        t = _kind2tac.get(a[0], a[0])
        if t in GB_TACTICS: m |= 1 << GB_TACTICS.index(t)
    _tacs.append(m)
_lv_ix.append(len(_lv_need))
def _world_req(wi):
    # tactics the world's levels need that are introduced in other worlds: these must be
    # unlocked before the world can be unlocked
    m = 0
    for i, l in enumerate(LEVELS):
        if l['world'] != wi: continue
        for t, name in enumerate(GB_TACTICS):
            if not (_tacs[i] >> t) & 1 or name == 'rfl' or name in RP.HIDDEN_TACTICS: continue
            ti = RP.TAC_INTRO.get(name, 255)
            if ti != 255 and LEVELS[ti]['world'] not in RP.PREREQ[wi] | {wi}: continue      # (of an optional world)
            if ti == 255 or LEVELS[ti]['world'] != wi: m |= 1 << t
    return m
need_tables = ('static const uint8_t lvl_need[] = {' + ','.join(map(str, _lv_need or [0])) + '};\n'
    + 'static const uint8_t lvl_need_ix[] = {' + ','.join(map(str, _lv_ix)) + '};\n'
    + 'static const uint32_t lvl_tacs[] = {' + ','.join('%dUL' % m for m in _tacs) + '};\n'
    + 'static uint32_t lvl_avail_tacs(uint8_t lvl) { uint32_t m = 0; for (uint8_t t = 0; t < NTACTICS; t++) if (tactic_available(t, lvl)) m |= 1UL << t; return m; }')
C.append(f'''
#define W_ALGO 8
#define W_IMP 4
const uint8_t *done_flags;   /* points at the current save's per-level completion flags */
static uint8_t avail_item(uint8_t intro, uint8_t strict, uint8_t lvl) {{
    uint8_t wi, wl;
    if (intro == 255) return 0;
    wi = levels[intro].world; wl = levels[lvl].world;
    if (wi == wl) return intro < lvl || (intro == lvl && !strict);
    if ((worlds[wl].prereq >> wi) & 1) return 1;
    return wi == W_ALGO && ((worlds[wl].prereq >> W_IMP) & 1) && done_flags && done_flags[intro];     /* optional: whatever is done of it, in all worlds after Implication */
}}
/* a tactic is usable once the level introducing it is completed (rfl from the start);
   in its own introducing level it may of course be used */
uint16_t shop_owned;
uint8_t tactic_unlocked(uint8_t t) {{
    uint8_t i;
    if (t == TAC_RFL) return 1;
    if (t >= NCORE_TAC) return (shop_owned >> (t - NCORE_TAC)) & 1;
    i = tac_intro[t];
    if (i == 255) return 0;
    return done_flags && done_flags[i];
}}
/* once unlocked, a tactic can be used in every level (also in earlier worlds) */
uint8_t tactic_available(uint8_t t, uint8_t lvl) {{
    if (t == TAC_RFL) return 1;
    if (t >= NCORE_TAC) return tactic_unlocked(t);
    if (tac_intro[t] == 255) return 0;
    return tac_intro[t] == lvl || tactic_unlocked(t);
}}
uint8_t tactic_intro_level(uint8_t t) {{ return t < NCORE_TAC ? tac_intro[t] : 255; }}
uint8_t lemma_available(uint8_t i, uint8_t lvl) {{
    for (uint8_t k = 0; k < {len(dis)}; k++) if (disabled[k][0] == lvl && disabled[k][1] == i) return 0;
    if (!avail_item(lemmas[i].intro, lemmas[i].strict, lvl)) return 0;
    /* a theorem proved in a level is only usable once the player has proved it */
    if (lemmas[i].strict && !(done_flags && done_flags[lemmas[i].intro])) return 0;
    return 1;
}}
const uint32_t world_req_tacs[] = {{{','.join('%dUL' % _world_req(wi) for wi in range(len(WORLDS)))}}};
''')
open(OUT + 'data.c', 'w').write('\n'.join(C) + '\n')
DATA9_CODE = r'''static uint8_t can_rebuild(uint8_t li, uint8_t lvl, uint8_t depth) {
    /* a missing theorem can be re-proved inside the level (with have) if its usual proof only
       needs tactics available here and theorems that are available or can be rebuilt too */
    uint8_t pl = lemmas[li].intro, k;
    if (depth > 6) return 0;
    if ((lvl_tacs[pl] & ~lvl_avail_tacs(lvl)) != 0) return 0;
    /* proofs by induction need a general (∀) statement, which have : cannot state here */
    if (lvl_tacs[pl] & (1UL << TAC_INDUCTION)) return 0;
    for (k = lvl_need_ix[pl]; k < lvl_need_ix[pl + 1]; k++) {
        uint8_t d = lvl_need[k];
        if (!lemma_available(d, lvl) && !can_rebuild(d, lvl, depth + 1)) return 0;
    }
    return 1;
}
/* fills out[] with the theorems the level's usual proof needs that the player lacks and cannot
   re-prove there; returns how many */
uint8_t missing_needed(uint8_t lvl, uint8_t *out) BANKED {
    uint8_t n = 0, k;
    for (k = lvl_need_ix[lvl]; k < lvl_need_ix[lvl + 1]; k++) {
        uint8_t d = lvl_need[k];
        if (!lemma_available(d, lvl) && !can_rebuild(d, lvl, 0)) out[n++] = d;
    }
    return n;
}
'''
# bank-9 data and code (bank 0 is full): style tables, rebuild analysis
with open(OUT + 'data9.c', 'w') as f_:
    f_.write('#pragma bank 12\n#include "data.h"\n' + need_tables + '\n')
    f_.write('static const LevelStyle lstyle[NLEVELS] = {' + ','.join('{%dUL,{%s},%d}' % (STYLE[i], ','.join(map(str, KEYLEM[i])), RULES.get(LEVELS[i]['title'], 0)) for i in range(len(LEVELS))) + '};\n')
    f_.write('void level_style(uint8_t lvl, LevelStyle *out) BANKED { *out = lstyle[lvl]; }\n')
    f_.write('static const uint8_t bosses[] = {' + ','.join(str(i) for i, l in enumerate(LEVELS) if (l['world'], l['num']) in BOSS | SUBBOSS) + '};\n')
    f_.write('uint8_t boss_level(uint8_t lvl) BANKED { for (uint8_t i = 0; i < sizeof(bosses); i++) if (bosses[i] == lvl) return 1; return 0; }\n')
    f_.write(DATA9_CODE)

# ---------------------------------------------------------------- font
from src.gb.generate import fontart
font = fontart.font()
with open(OUT + 'font.c', 'w') as f:
    f.write('#pragma bank 8\n#include <stdint.h>\nconst uint8_t font1bpp[1024] = {\n')
    for r in font: f.write(','.join(str(x) for x in r) + ',\n')
    f.write('};\nconst uint8_t font1bpp_small[1024] = {\n')
    from src.gb.generate.font6 import tile_font
    for r in tile_font(font): f.write(','.join(str(x) for x in r) + ',\n')
    f.write('};\n')
    # the window border: a fine double rule, dark grey outside, light grey inside, 1 px apart (2 bits per pixel:
    # '.' white, '1' light grey, '2' dark grey). Order: TL T TR L | R BL B BR (common.c gfx_font puts the first
    # four in unused normal-font slots, the rest in unused inverse slots; common.h B_*)
    TL = ["........", "........", "..222222", "..2.....", "..2.1111", "..2.1...", "..2.1...", "..2.1..."]
    T = ["........", "........", "22222222", "........", "11111111", "........", "........", "........"]
    L = ["..2.1..."] * 8
    hf = lambda g: [r[::-1] for r in g]
    vf = lambda g: g[::-1]
    border = [TL, T, hf(TL), L, hf(L), vf(TL), vf(T), vf(hf(TL))]
    def enc2(rows):
        out = []
        for r in rows:
            lo = hi = 0
            for ch in r:
                v = {'.': 0, '1': 1, '2': 2, '#': 3}[ch]
                lo = lo << 1 | (v & 1); hi = hi << 1 | (v >> 1)
            out += [lo, hi]
        return out
    f.write('const uint8_t border_tiles[128] = {\n' + ''.join(','.join(map(str, enc2(g))) + ',\n' for g in border) + '};\n')

print('texts', len(TEXTS), 'bytes', sum(len(t) for t in TEXTS), 'banks', len(banks), 'hints', len(hint_rows),
      'anchors', len(anchors), 'lemmas', len(lem_sorted), 'rombanks needed', NBANKS_USED)
open(OUT + 'nbanks.txt', 'w').write(str(NBANKS_USED))
# ---------------------------------------------------------------- what retires (src/gb/generated/retire.h): a theorem is put away in the library, silently, when one
# leaves the first world after whose completion no world is left that needs it
BASICS = set('''add_zero add_succ zero_add succ_add add_comm add_assoc mul_zero mul_succ mul_comm mul_one one_mul mul_assoc mul_add succ_inj zero_ne_succ
zero_le mul_eq_zero dvd_add mul_left_cancel'''.split())        # never
OTHER_WAYS = {'le_antisymm': [9], 'add_right_cancel': [9]}         # not in our proofs, but in other sensible ones
LAST_WORLD = 10
_names = [n for n, _ in lem_sorted]; NEED = {n: 0 for n in _names}
for i, l in enumerate(LEVELS):
    used = set(); src = l['src']
    if src.get('name') in NEED: used.add(src['name'])
    used |= {n for n, L in RP.LEMMAS.items() if int(L.intro) == i}
    txt = src['introduction'] + ' ' + src['conclusion'] + ' ' + ' '.join(it[2] for it in src['items'] if it[0] == 'hint')
    used |= set(re.findall(r'[A-Za-z_][A-Za-z_0-9]*', ' '.join(re.findall(r'`([^`]*)`', txt)))) & set(NEED)
    for a in GIVEN[i]:
        for nm in [d['names'] for d in a if isinstance(d, dict) and 'names' in d]:
            for x in a:
                if isinstance(x, (list, tuple)) and len(x) == 2 and isinstance(x[0], int) and isinstance(x[1], (list, tuple)): _lemmas_in(x, nm, used)
    for n in used & set(NEED): NEED[n] |= 1 << l['world']
for n, ws in OTHER_WAYS.items():
    for w in ws: NEED[n] |= 1 << w
RETIRE = {n: 0 if n in BASICS or m >> LAST_WORLD & 1 else m for n, m in NEED.items()}
with open('src/gb/generated/retire.h', 'w') as f:
    f.write('/* generated by gen.py: the worlds that need a theorem (0: it never retires) */\n')
    f.write('static const uint16_t lem_need[NLEMMAS] = {' + ','.join(hex(RETIRE[n]) for n in _names) + '};\n')
# the permanent numbers of the save files
from src.gb.generate import gen_ids
gen_ids.write([f'{l["wkey"]}: {l["title"]}' for l in LEVELS], [w['world'] for w in WORLDS], _names, GB_TACTICS, SHOP_TACTICS + ['simp pack 1', 'simp pack 2'], [r['nhint'] for r in level_rows])
# the rows of the tactic list: left and right go through the variants, those that one has
TAC_GROUPS = [g.split() for g in ('''rfl|rw rwa nth_rewrite repeat_rw|induction strong_induction|exact exact? assumption|apply apply?|intro intros|symm|cases obtain by_cases|use|left right
|tauto decide contradiction exfalso trivial|have specialize|clear|simp simp_all simp_add norm_num ring|contrapose|repeat|constructor|claude|xyzzy''').split('|')]
_all = GB_TACTICS; assert sorted(sum(TAC_GROUPS, [])) == sorted(_all), set(sum(TAC_GROUPS, [])) ^ set(_all)
with open('src/gb/generated/tacrows.h', 'w') as f:
    f.write('/* generated by gen.py: the tactics as they are listed, and the row of each */\n')
    f.write('static const uint8_t tac_order[NTACTICS] = {' + ','.join(str(_all.index(t)) for g in TAC_GROUPS for t in g) + '};\n')
    f.write('static const uint8_t tac_row[NTACTICS] = {' + ','.join(str(next(k for k, g in enumerate(TAC_GROUPS) if t in g)) for t in _all) + '};\n')
