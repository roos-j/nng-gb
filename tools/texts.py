#!/usr/bin/env python3
"""All words of the game as text files that a person can edit, and the way back.

  python3 -m tools.texts export            writes texts/*.txt from the game as it is (the folder is not in git: make it when it is needed)
  python3 -m tools.texts import FILE...    takes edited copies over (any of them; the name does not matter), prints what changed,
                                     what it could not do and the remarks in the files, then exports again
  python3 -m tools.texts check             export and import must agree, and the files must be up to date

What comes from the original Natural Number Game and what was written for this one is told apart by comparing with the untouched
original (the last commit of the source tree). Where a change goes: the texts and documents of the levels to generate/edits.json, which gen.py
applies last; the people's words into npcs.py and gb/npc.c; the screens' into the string literals of the C files."""
from tools.paths import NNG4, ROOT
import sys, os, re, ast, json, glob, subprocess, tempfile, difflib
ROOT = ROOT + '/'; TREE = NNG4
os.chdir(ROOT)
from generate import gen as G

OL, OD, GL, GD, GP, GS, GB = FILES = ['1-original-levels', '2-original-library', '3-generated-levels', '4-generated-library', '5-generated-dialogues', '6-generated-screens', '7-generated-sandbox']
ORIGINAL = 'from the original Natural Number Game (Kevin Buzzard, Jon Eugster and contributors), some of it lightly edited to fit this game'
WRITTEN = 'written by Claude for this game, not part of the original Natural Number Game'
WHAT = {OL: ('The levels of the original game: titles, introductions, hints, conclusions', ORIGINAL),
        OD: ('The library: what the original says about its tactics, theorems and definitions', ORIGINAL),
        GL: ('The levels that are new in this game', WRITTEN),
        GD: ('The library: tactics, theorems and definitions that are new in this game', WRITTEN),
        GP: ('What the people say', WRITTEN),
        GS: ('Screens, menus, messages and the shop', WRITTEN),
        GB: ('The Lean sandbox', WRITTEN + '. The error messages follow the wording of real Lean')}
HOW_TEXT = '''How to edit
- Change the text below a line that begins with "###". Leave the ### lines themselves alone: they say where the text belongs.
- An empty line begins a new paragraph. A single line break is a line break in the game, too. Long lines are fine: the game wraps them.
- Lines that begin with "//" are notes and do not appear in the game. You can add your own: Claude reads them.
- A line that begins with "§" is a line of a listing in small type. Keep the sign.
- S is succ. Besides ordinary letters the game knows: ü ← → ⇒ ↔ ≠ ≤ ≥ ∨ ∧ ¬ ∃ ∀ ∈ ℕ × · ∣'''
HOW_TALK = '''How to edit
- Change the text below a line that begins with "###". Leave the ### lines themselves alone: they say where the text belongs.
- An empty line is a pause: where the text does not fit on one page, the next page begins there. (A page is 5 lines of 15 letters.)
- Lines that begin with "//" are notes and do not appear in the game. You can add your own: Claude reads them.
- {HINT} and {SANDBOX} are prices. The game puts in the number.
- Besides ordinary letters the game knows: ü ← → ⇒ ↔ ≠ ≤ ≥ ∨ ∧ ¬ ∃ ∀ ∈ ℕ × · ∣'''
HOW_LINE = '''How to edit
- Every line is   "as it is now" = "as it shall be".   Change the right side only.
- Lines that begin with "//" are notes. You can add your own: Claude reads them.
- The screen is 20 letters wide and most of these stand on one line, so keep them about as long as they are. Spaces count.
- A text that occurs in several places is listed once, where it occurs first. \\n is a line break, ⇥ puts what follows at the right edge.'''

# ------------------------------------------------------------------------------------------ the original
def original():
    """{'levels': {(world, file): level}, 'worlds': .., 'docs': .., 'game': introduction} of the untouched original"""
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(f'git -C {TREE} archive HEAD Game Game.lean | tar x -C {d}', shell=True, check=True)
        subprocess.run([sys.executable, '-m', 'generate.extract2', d + '/Game', d + '/o.json'], check=True, stdout=subprocess.DEVNULL)
        o = json.load(open(d + '/o.json')); g = open(d + '/Game.lean').read()
    return {'levels': {(w['world'], l['file']): l for w in o['worlds'] for l in w['levels']}, 'worlds': {w['world']: w for w in o['worlds']}, 'docs': o['docs'],
            'game': re.search(r'^Introduction\s*\n?\s*"(.*?)"\s*\n\s*Info', g, re.S | re.M)[1].replace('\\"', '"')}
MOVED = {'add_eq_zero': 'the end of the level before it, in the original', 'lt_or_eq_of_le': 'the end of an earlier level, in the original'}      # conclusions that moved with the end of the world
HAS_NEW = ('GAME', 'D:TacticDoc:rw', 'D:TacticDoc:decide', 'D:DefinitionDoc:Ne')       # original texts with whole sentences of ours in them (and two levels, below)
NEW_IN = ("Fermat's Last Theorem", '≠')
def old_text(U, key):
    """(the original's text for this key or None, did it only move)"""
    conv = lambda s: G.gbify(G.convert(s))
    if key == 'GAME': return conv(U['game'])
    if key[0] == 'W':
        w = U['worlds'].get(G.WORLDS[int(re.match(r'W(\d+)', key)[1])]['world'])
        return w and (conv(w['intro']) if key[-1].isdigit() else w['title'])
    if key[0] == 'L':
        l = G.LEVELS[int(re.match(r'L(\d+)', key)[1])]; u = U['levels'].get((l['wkey'], l['src']['file']))
        if u: return u['title'] if key[-1] == 'T' else conv('\n\n'.join([u['introduction'], u['conclusion']] + [x[2] for x in u['items'] if x[0] == 'hint']))
        return conv(U['levels'][l['wkey'], {'add_eq_zero': 'L06add_left_eq_zero', 'lt_or_eq_of_le': 'L11le_two'}[l['name']]]['conclusion']) if key[-1] == 'C' and l['name'] in MOVED else None
    d = U['docs'].get(key[2:]); return d and conv(d['text'])
def new_sentences(old, now):
    cut = lambda t: [x.strip() for x in re.split(r'(?<=[.!?:])\s+|[|\n§]', t) if x.strip()]
    us = cut(old); return [x for x in cut(now) if len(x) > 12 and x not in old and max((difflib.SequenceMatcher(None, x, y).ratio() for y in us), default=0) < .7]

# ------------------------------------------------------------------------------------------ texts <-> files
def show(s): return s.replace('|', '\n\n').replace('¦', '|').replace('‵', '`')
def unshow(t):
    t = '\n'.join(l.rstrip() for l in t.strip('\n').split('\n')).strip('\n')
    t = re.sub(r'\n{2,}', '\0', t.replace('|', '¦')).replace('\0', '|')
    return '\n'.join(re.sub('`', '‵', l) if '§' in l else l for l in t.split('\n'))
SLUG = ['tutorial', 'addition', 'multiplication', 'power', 'implication', 'advanced-addition', 'inequality', 'advanced-multiplication', 'algorithm', 'divisibility', 'primes']
def name_of(key):
    if key == 'GAME': return 'game.introduction'
    m = re.match(r'W(\d+)([TM]?)$', key)
    if m: return SLUG[int(m[1])] + {'': '.introduction', 'T': '.name', 'M': '.short-name'}[m[2]]
    m = re.match(r'L(\d+)([ITC]|H(\d+))$', key)
    if m:
        l = G.LEVELS[int(m[1])]; return f"{SLUG[l['world']]}-{l['num']}." + ({'I': 'introduction', 'T': 'title', 'C': 'conclusion'}.get(m[2]) or f'hint{int(m[3]) + 1}')
    _, kind, n = key.split(':', 2); return kind[:-3].lower() + '.' + n
def order():
    """the keys of gen.py as one reads them"""
    log = G.TEXT_LOG; out = ['GAME']
    for w in range(len(G.WORLDS)):
        out += [f'W{w}T', f'W{w}M', f'W{w}']
        for i, l in enumerate(G.LEVELS):
            if l['world'] == w: out += [f'L{i}T', f'L{i}I'] + sorted((k for k in log if re.match(rf'L{i}H\d', k)), key=lambda k: int(k.split('H')[1])) + [f'L{i}C']
    for kind, names in (('TacticDoc', G.GB_TACTICS), ('ShopDoc', ('simp-pack-1', 'simp-pack-2', 'sandbox')), ('DefinitionDoc', [d[0] for d in G.DEFS]), ('TheoremDoc', sorted(G.RP.LEMMAS, key=lambda n: G.RP.LEMMAS[n].intro))):
        out += [k for k in (f'D:{kind}:{n}' for n in names) if k in log]
    assert set(out) == set(log), set(out) ^ set(log)
    return out

# the people: where their words stand in npcs.py
WHO = ['zorn', 'rieux', 'mueller', 'sensei', 'count', 'lionheart', 'epsilon', 'merlin', 'thane', 'max-pain', 'octavia', 'bors', 'herr-k', 'gregor', 'claude', 'dog', 'alfons']
PLACE = ['Tutorial World', 'Addition World', 'Multiplication World', 'Power World', 'Implication World', 'Advanced Addition World', 'Inequality World', 'Advanced Multiplication World', 'Algorithm World', 'Divisibility World',
         'Temple of Primes', 'the road block at the beginning', 'before the sandbox', 'on the road to Advanced Multiplication World', 'comes once the Temple is complete', 'after Addition World', 'the shop']
SPECIAL = {'herr-k': {'sayings': ('sayings', 'one by chance, every second time; an empty line separates them. Adapted from literature'), 'talk2': ('offer', 'after one of the sayings; adapted from literature'), 'greeting': ('paid', 'adapted from literature')},
           'gregor': {'sayings': ('sayings', 'one by chance, every second time; an empty line separates them. Adapted from literature'), 'greeting': ('blocked-by-inequality', 'he blocks the road: Inequality World is not complete'),
                      'complete': ('blocked-by-multiplication', 'he blocks the road: Multiplication World is not complete'), 'on-the-way-up': ('on-the-way-up', 'once: he runs after the hero on the first way up to Divisibility World')},
           'claude': {'talk1': ('visit', '')}, 'dog': {'talk1': ('visit', 'an empty line separates the pages')}, 'bors': {'talk1': ('halt', '')}}
SHOP = (['first-visit', 'later-visit', 'everything-sold', 'already-yours'] + ['sold.' + x for x in G.SHOP_TACTICS + ['simp-pack-1', 'simp-pack-2']]
        + ['not-yet.' + x for x in G.SHOP_TACTICS + ['simp-pack-1', 'simp-pack-2']] + ['asked-about-?????', 'claude.discount', 'claude.for-nothing'])
def node_text(n):
    if isinstance(n, ast.List): return '\n\n'.join(node_text(x) for x in n.elts)
    if isinstance(n, ast.JoinedStr): return ''.join(v.value if isinstance(v, ast.Constant) else '{' + v.value.id + '}' for v in n.values)
    return n.value
def node_code(t):
    one = lambda s: ('f' if re.search(r'\{(HINT|SANDBOX)\}', s) else '') + json.dumps(s, ensure_ascii=False)
    ps = [' '.join(p.split()) for p in re.split(r'\n\s*\n', t.strip())]
    return one(ps[0]) if len(ps) == 1 else '[' + ', '.join(map(one, ps)) + ']'
def people():
    """[(name, text, note, node)] from npcs.py"""
    tree = {t.targets[0].id: t.value for t in ast.parse(open('generate/npcs.py').read()).body if isinstance(t, ast.Assign) and isinstance(t.targets[0], ast.Name)}; out = []
    for i, p in enumerate(tree['NPC'].elts):
        nm, _, chat, greet, done = p.elts; w = WHO[i]; rows = [('name', nm)] + [(f'talk{k + 1}', c) for k, c in enumerate(chat.elts)] + [('greeting', greet), ('complete', done)]
        if i < 11: rows.append(('offers-a-hint', tree['OFFER'].elts[i]))
        if w in ('herr-k', 'gregor'): rows += [('sayings', tree['SAYINGS_K' if w == 'herr-k' else 'SAYINGS_G']), ('useful', tree['HELP_K' if w == 'herr-k' else 'HELP_G'])]
        if w == 'gregor': rows.append(('on-the-way-up', tree['GREGOR_ROAD']))
        for k, n in rows:
            if isinstance(n, ast.Constant) and n.value is None: continue
            a, note = SPECIAL.get(w, {}).get(k, (k, {'greeting': 'the first time one meets this person' if w != 'sensei' else "about Fermat's Last Theorem", 'complete': 'once the world is complete'}.get(k, '')))
            out.append((f'{w}.{a}', node_text(n), note, n))
    return out

# the screens: string literals in the C files
STR = r'"(?:[^"\\\n]|\\.)*"'
C_TOKEN = re.compile(rf"/\*.*?\*/|//[^\n]*|#include[^\n]*|'(?:[^'\\]|\\.)*'|({STR}(?:\s*{STR})*)", re.S)
GLYPHS = {**{v: k for k, v in G.GLYPH.items() if isinstance(v, int) and v < 32}, 7: '◄', 3: '►', 8: '▲', 9: '▼'}; BACK = {v: k for k, v in GLYPHS.items()}
def c_decode(lit, utf8):
    b = bytearray()
    for part in re.findall(STR, lit):
        for m in re.finditer(r'\\x([0-9a-fA-F]+)|\\(.)|([^\\])', part[1:-1]):
            if m[1]: b.append(int(m[1], 16))
            elif m[2]: b += {'n': b'\n', 't': b'\t'}.get(m[2], m[2].encode())
            else: b += m[3].encode()
    if utf8: return b.decode('utf8', 'replace').replace('\x08\t', '▲▼').replace('\t', '⇥')
    return ''.join('⇥' if c == 9 and i == next((j for j, d in enumerate(b) if d == 9), -1) and not b[i + 1:i + 2] == b':' and b[i - 1:i] != b'\x08' else '\n' if c == 10 else chr(c) if c >= 32 else GLYPHS.get(c, f'<{c}>') for i, c in enumerate(b))
def c_encode(s, utf8):
    out = ''; s = s.replace('▲▼', '\x08\t').replace('⇥', '\t') if utf8 else ''.join(v if isinstance(v := G.GLYPH.get(c), str) else c for c in s)       # (typographic quotes and dashes)
    for ch in s:
        if ch == '\n': out += '\\n'
        elif ch in '\t⇥': out += '\\t'
        elif ch in '"\\': out += '\\' + ch
        elif 32 <= ord(ch) < 127: out += ch
        elif ch == '\x08': out += '\\x08""'
        elif utf8: out += ''.join('\\x%02x""' % c for c in ch.encode())
        elif ch == 'ü': out += '@'
        elif ch in BACK: out += '\\x%02x""' % BACK[ch]
        else: raise ValueError(f'the game has no letter {ch!r}')
    out = '"' + out + '"'
    return re.sub(r'""(?=")', '', re.sub(r'(\\x[0-9a-f]{2})""(?=[^0-9a-fA-F"])', r'\1', out))
SCREENS = [('The warning before a level that needs theorems not proved yet', ['screens.c']), ('Choosing a file', ['files.c']), ('START menu, settings, statistics', ['menu.c']),
           ('The island', ['world.c']), ('New places and tactics', ['reveal.c']), ('Inside a level', ['main.c']), ('Building a statement, number or proof', ['builder.c']), ('Why a step fails', ['msgs.c']),
           ('Hints and talks', ['hints.c', 'npc.c']), ('Results', ['results.c']), ('The library, and entering a name', ['house.c']), ("The hero's house, trophies and the dog", ['rooms.c']), ('The shop, and what its tactics report', ['shop.c'])]
SANDBOX_C = [('Menus and the editor', ['sb/sb_ui.c', 'sb/sb_ui2.c']), ("What the checker reports. Messages are often put together from pieces: a piece may end with a space or a line break",
             [f'sb/sb_{x}.c' for x in 'parse elab tac tac2 auto auto2 simp cases rw match cmd ind decl tc meta core big aux'.split()])]
NOT_TEXT = set('''True False pred prime is_zero ih all rec casesOn below brecOn noConfusion noConfusionType _ih _below motive self mk this Prod ofNat LEVCAR!PFTmapskiredu simplest use xyzzy
 Nat zero succ trivial id foo hx h1 h2 Prelude Logic MyNat Arith'''.split())
def is_text(s, f):
    t = s.strip()
    if not re.search(r'[A-Za-z]{2}', t) or t in NOT_TEXT or re.search(r'abcde|ABCDE|klmno|KLMNO|uvwxyz|UVWXYZ|xyzwnm|%', t): return False
    if re.match(r'(Nat|_root_)?\.\w+$|Nat\.\w+$|\w+✝$', t): return False
    if f == 'house.c' and t in HOUSE_ABBR: return False
    if f == 'shop.c' and t in ('repeat', 'generalizing', 'at'): return False
    if f in ('main.c',) and t in ('at', 'goal') : return t == 'goal'
    if f.startswith('sb/') and t in ('fun', 'let', 'case', 'max', 'imax', 'Prop', 'Type', 'Sort', 'axiom', 'def', 'theorem', 'opaque', 'inductive', 'constructor', 'recursor', 'rfl', 'a_eq✝', 'is_zero'): return False
    return True
HOUSE_ABBR = {c_decode(x, False).strip() for x in re.findall(STR, re.search(r'\{" World", ""\}.*?\};', open('gb/house.c').read(), re.S)[0])}
def shop_span():
    s = open('gb/npc.c').read(); a = s.index('"', s.index('*const kline[] = {')); return a, s.rindex('\n    "', a, s.index('\n};', a)) + 5          # (the first text and the last, whatever they say)
def literals(f):
    """[(start, end, text)] of the literals in gb/f that are words for the player"""
    s = open('gb/' + f).read(); u = f.startswith('sb/'); skip = shop_span() if f == 'npc.c' else (0, 0); out = []
    for m in C_TOKEN.finditer(s):
        if m[1] and not (skip[0] <= m.start() <= skip[1]):
            t = c_decode(m[1], u)
            if is_text(t, f): out.append((m.start(), m.end(), t))
    return out
def shop_lines():
    s = open('gb/npc.c').read(); a, b = shop_span()
    return [(m.start() + a, m.end() + a, c_decode(m[1], False)) for m in C_TOKEN.finditer(s[a:s.index('\n', b)]) if m[1]]

# ------------------------------------------------------------------------------------------ export
def entries():
    """for every file: lines of the file, and {name: text} of what can be edited"""
    U = original(); body = {f: [] for f in FILES}; val = {f: {} for f in FILES}; head = {}
    def put(f, name, text, notes=()):
        assert name not in val[f], name; val[f][name] = text
        assert not re.search(r'^(###|//)', text, re.M)
        body[f] += [f'### {name}', *[f'// {n}' for n in notes], text, '']
    def section(f, title):
        if head.get(f) != title: head[f] = title; body[f] += ['', f'//////// {title} ////////', '']
    for key in order():
        auto, now = G.TEXT_LOG[key]; old = old_text(U, key); notes = []; w = None
        if key[0] in 'WL' and key != 'GAME':
            n = int(re.match(r'[WL](\d+)', key)[1]); w = n if key[0] == 'W' else G.LEVELS[n]['world']
        if key[:2] == 'D:': f = GD if old is None else OD; sec = {'T': 'Theorems', 'D': 'Definitions', 'S': 'Shop'}[key[2]] if 'TacticDoc' not in key else 'Tactics'
        else: f = GL if old is None else OL; sec = 'The game' if w is None else (G.WORLDS[w]['title'] if w != 6 else 'Inequality World')
        section(f, sec)
        if re.match(r'L\d+T', key): notes.append('proves  ' + re.sub(r'\s+', ' ', G.LEVELS[n]['src']['statement']).replace('succ', 'S'))
        if G.HIDDEN.get(key): notes.append('comes only when one asks for more help')
        if old is not None and key[0] == 'L' and G.LEVELS[n]['name'] in MOVED: notes.append('was ' + MOVED[G.LEVELS[n]['name']])
        if key == 'GAME': notes.append('written by Claude in this text: the first sentence. The credits at the end were added, too')
        elif old is not None and (key in HAS_NEW or key[0] == 'L' and key[-1] in 'IC' and G.LEVELS[n]['title'] in NEW_IN):
            notes += [f'written by Claude in this text: {x}' for x in new_sentences(old, now)]
        if key in G.EDITS: notes.append('edited by you')
        put(f, name_of(key), show(now), notes)
        assert unshow(show(now)) == now, (key, now)
    for name, text, note, _ in people():
        section(GP, f"{G_NAME[name.split('.')[0]]} ({PLACE[WHO.index(name.split('.')[0])]})"); put(GP, name, text, [note] if note else [])
    lines = shop_lines(); assert len(lines) == len(SHOP), (len(lines), len(SHOP))
    for k, (_, _, t) in zip(SHOP, lines): put(GP, 'alfons.' + k, t.replace('|', '\n\n'), ['a tactic that cannot be bought yet'] if k.startswith('not-yet') else [])
    for f, groups in ((GS, SCREENS), (GB, SANDBOX_C)):
        for title, fs in groups:
            section(f, title)
            for c in fs:
                for _, _, t in literals(c):
                    if t not in val[f]: val[f][t] = t; q = t.replace('\n', '\\n'); body[f].append(f'"{q}" = "{q}"')
    return body, val
G_NAME = {}
def build(): return 'build ' + open('gb/BUILD').read().strip()
def write():
    global G_NAME
    G_NAME = {n.split('.')[0]: t for n, t, _, _ in people() if n.endswith('.name')}
    body, val = entries(); os.makedirs('texts', exist_ok=True)
    for f in FILES:
        what, by = WHAT[f]; how = HOW_LINE if f in (GS, GB) else HOW_TALK if f == GP else HOW_TEXT
        h = [f'// {what}', f'// {by[0].upper() + by[1:]}.', f'// {open_build()}, {len(val[f])} texts', '//'] + ['// ' + l for l in how.split('\n')]
        open(f'texts/{f}.txt', 'w').write(re.sub(r'\n{3,}', '\n\n', '\n'.join(h + [''] + body[f])).rstrip() + '\n')
        print(f'{f}.txt', len(val[f]), 'texts')
    return val
def open_build(): return 'Natural Number Game Boy, ' + build()

# ------------------------------------------------------------------------------------------ import
def parse(path):
    """({name: text}, [notes]) of an edited file"""
    s = open(path, encoding='utf-8-sig').read().replace('\r\n', '\n').replace('\r', '\n').replace('\u00a0', ' '); out, notes, cur = {}, [], None
    for l in s.split('\n'):
        if l.startswith('//'): notes.append((cur, l)); continue
        m = re.match(r'###\s*(\S+)\s*$', l)
        if m: cur = m[1]; assert cur not in out, cur; out[cur] = []; continue
        m = re.match(r'\s*["“”](.*)["“”] = ["“”](.*)["“”]\s*$', l) if cur is None or cur.startswith('"') else None
        if m: cur = '"' + m[1]; out[m[1].replace('\\n', '\n')] = m[2].replace('\\n', '\n'); continue
        if cur and not cur.startswith('"'): out[cur].append(l)
        elif l.strip(): print('  ? not understood:', l)
    return {k: v if isinstance(v, str) else '\n'.join(v).strip('\n') for k, v in out.items()}, notes
def replace_in(path, spans):
    s = open(path).read()
    for a, b, new in sorted(spans, reverse=True): s = s[:a] + new + s[b:]
    open(path, 'w').write(s)
def take(paths):
    val = write_quiet(); names = {name_of(k): k for k in G.TEXT_LOG}; own = {l for f in FILES if os.path.exists(f'texts/{f}.txt') for l in open(f'texts/{f}.txt').read().split('\n') if l.startswith('//')}; n = 0
    edits = json.load(open('generate/edits.json')); py, npc, lit = [], [], {GS: {}, GB: {}}
    src = open('generate/npcs.py').read(); starts = [0]
    for l in src.split('\n'): starts.append(starts[-1] + len(l.encode()) + 1)
    talk = {a: d for a, _, _, d in people()}; shop = dict(zip(['alfons.' + k for k in SHOP], shop_lines()))
    for p in paths:
        new, notes = parse(p); f = max(FILES, key=lambda f: len(val[f].keys() & new.keys())); print(f'{os.path.basename(p)}: {f}, {len(new)} texts')
        for k in val[f].keys() - new.keys(): print('  missing in the file, left as it is:', k)
        for k, l in notes:
            if l not in own: print(f'  remark at {k}: {l}')
        for k, t in new.items():
            if k not in val[f]: print('  ? there is no', k); continue
            same = (lambda x: unshow(x)) if f in (OL, OD, GL, GD) else (lambda x: [' '.join(q.split()) for q in re.split(r'\n\s*\n', x.strip())]) if f == GP else (lambda x: x)
            if same(t) == same(val[f][k]): continue
            try: c_encode(t.replace('\n', ' '), True) if f == GB else c_encode(t.replace('\n', ' '), False) if f == GS else G.enc(unshow(t))
            except ValueError as e: print(f'  ? {k}: {e}'); continue
            if not t.strip(): print('  ? empty, left as it is:', k); continue
            n += 1; print(f'  changed: {k}')
            if f in (OL, OD, GL, GD):
                key = names[k]; auto = G.TEXT_LOG[key][0]; edits.pop(key, None)
                if unshow(t) != auto: edits[key] = {'old': auto, 'new': unshow(t)}
            elif f in lit: lit[f][k] = t
            elif k in shop: a, b, _ = shop[k]; npc.append((a, b, c_encode('|'.join(same(t)), False)))
            else:
                d = talk[k]; at = lambda l, c: len(src.encode()[:starts[l - 1] + c].decode()); py.append((at(d.lineno, d.col_offset), at(d.end_lineno, d.end_col_offset), node_code(t)))
    replace_in('generate/npcs.py', py)
    for f, groups in ((GS, SCREENS), (GB, SANDBOX_C)):
        for c in [c for _, fs in groups for c in fs]:
            s = open('gb/' + c).read(); sp = [(a, b, c_encode(lit[f][t], f == GB)) for a, b, t in literals(c) if t in lit[f]]
            for a, b, _ in sp:
                line = s[s.rfind('\n', 0, a) + 1:s.find('\n', b)]
                if re.search(r'memcpy|PRESS START|LEVEL CLEAR', line): print(f'  ! look at gb/{c}, its length or place is fixed: {line.strip()[:120]}')
            replace_in('gb/' + c, sp + (npc if c == 'npc.c' else []))
    json.dump(edits, open('generate/edits.json', 'w'), ensure_ascii=False, indent=1); open('generate/edits.json', 'a').write('\n')
    print(n, 'texts changed. Now: python3 -m generate.gen, python3 -m generate.gen_npcs, sh gb/build.sh, python3 -m tools.texts export')
def write_quiet():
    global G_NAME
    G_NAME = {n.split('.')[0]: t for n, t, _, _ in people() if n.endswith('.name')}
    return entries()[1]
if __name__ == '__main__':
    c = sys.argv[1] if len(sys.argv) > 1 else ''
    if c == 'export': write()
    elif c == 'import': take(sys.argv[2:])
    elif c == 'check':
        val = write_quiet(); bad = 0
        for f in FILES:
            new, _ = parse(f'texts/{f}.txt')
            d = [k for k in val[f].keys() | new.keys() if val[f].get(k) != new.get(k)]; bad += len(d); print(f, len(new), 'texts', d[:5] or 'ALL OK')
        sys.exit(bool(bad))
    else: print(__doc__)
