#!/usr/bin/env python3
"""Generate Game Boy data (levels, lemmas, tactics, texts in ROM banks, font) from NNG4 + replay."""
import json, re, sys
sys.path.insert(0, '/home/claude/nng2')
from eng import *
import replay as RP
from convert import convert
from overrides import O, HOWTO

OUT = '/home/claude/nng2/gb/'
SRC = RP.SRC
LEVELS = RP.LEVELS
WORLDS = RP.WORLDS

GLYPH = {'⊢': 1, '←': 2, '→': 11, '≠': 12, '≤': 13, '≥': 14, '∨': 15, '∧': 16, '∃': 17, '∀': 18,
         'ℕ': 19, '¬': 20, '↔': 21, '⇒': 22, '×': 23, '∈': 24, '·': 26, '’': "'", '‘': "'", '“': '"', '”': '"',
         '—': '-', '–': '-', '…': '...', '∣': 124}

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
    return s

def T(key, md):
    return add_text(enc(gbify(apply_over(key, convert(md)))))

g = open('/home/claude/ext/nng4/src/Game.lean').read()
m = re.search(r'^Introduction\s*\n?\s*"(.*?)"\s*\n\s*Info', g, re.S | re.M)
TEXT_GAME = T('GAME', m.group(1).replace('\\"', '"'))
TEXT_HOWTO = add_text(enc(gbify(HOWTO)))

world_intro = [T(f'W{wi}', w['intro']) for wi, w in enumerate(WORLDS)]

# docs
DOCS = SRC['docs']
def doc_id(kind, name):
    k = f'{kind}:{name}'
    if k not in DOCS: return 0xFFFF
    return T('D:' + k, DOCS[k]['text'])

# ---------------------------------------------------------------- lemmas (newest first, same order as replay)
lem_sorted = sorted(RP.LEMMAS.items(), key=lambda kv: (kv[1].intro, kv[0]), reverse=True)
LEM_INDEX = {n: i for i, (n, _) in enumerate(lem_sorted)}

# ---------------------------------------------------------------- tactics
GB_TACTICS = ['rfl', 'rw', 'nth_rewrite', 'induction', 'exact', 'apply', 'intro', 'symm', 'cases', 'use',
              'left', 'right', 'tauto', 'have', 'simp', 'simp_add', 'trivial', 'contrapose', 'decide', 'repeat', 'xyzzy']
TAC_DEFINE = {'rfl': 'RFL', 'rw': 'RW', 'nth_rewrite': 'NTH', 'induction': 'INDUCTION', 'exact': 'EXACT',
              'apply': 'APPLY', 'intro': 'INTRO', 'symm': 'SYMM', 'cases': 'CASES', 'use': 'USE', 'left': 'LEFT',
              'right': 'RIGHT', 'tauto': 'TAUTO', 'have': 'HAVE', 'simp': 'SIMP', 'simp_add': 'SIMP_ADD',
              'trivial': 'TRIVIAL', 'contrapose': 'CONTRAPOSE', 'decide': 'DECIDE', 'repeat': 'REPEAT', 'xyzzy': 'XYZZY'}

# ---------------------------------------------------------------- levels, hints
MENU = ['Tutorial', 'Addition', 'Multiplication', 'Power', 'Implication', 'Adv. Addition', 'Inequality', 'Adv. Mult.', 'Algorithm', 'Divisibility', 'Primes']
SHORT = ['Tut', 'Add', 'Mul', 'Pow', 'Imp', 'AdvAdd', '≤', 'AdvMul', 'Alg', 'Div', 'Prime']
level_rows, hint_rows, anchors = [], [], {}
SOLUTIONS = {}
for i, l in enumerate(LEVELS):
    R, hints = RP.run_level(i)
    SOLUTIONS[i] = R.actions
    intro_t = T(f'L{i}I', l['src']['introduction'])
    concl_t = T(f'L{i}C', l['src']['conclusion'])
    h0 = len(hint_rows)
    k = 0
    for snap, hidden, txt, inbranch, names in hints:
        key = f'L{i}H{k}'; k += 1
        if not snap: continue
        g0 = snap[0]
        blob = list(g0.target) + [len(g0.hyps)]
        for _, p in g0.hyps: blob += p
        bt = tuple(blob)
        if bt not in anchors:
            anchors[bt] = add_text([len(blob) & 255, len(blob) >> 8] + blob)
        t = gbify(apply_over(key, convert(txt)))
        t = re.sub(r'\{(\w+)\}', lambda mm: names.get(mm.group(1), mm.group(1)), t)
        hint_rows.append((anchors[bt], add_text(enc(t)), 1 if hidden else 0))
    level_rows.append(dict(i=i, intro=intro_t, concl=concl_t, hint0=h0, nhint=len(hint_rows) - h0))

lemma_docs = [doc_id('TheoremDoc', n) for n, _ in lem_sorted]
tactic_docs = [doc_id('TacticDoc', t) for t in GB_TACTICS]
DEFS = []
for i, l in enumerate(LEVELS):
    for dn in l['src'].get('newdef', []):
        if dn not in [x[0] for x in DEFS]: DEFS.append((dn, i, doc_id('DefinitionDoc', dn)))
DEF_LABEL = {'MyNat': 'ℕ (definition)', 'Add': '+ (definition)', 'Mul': '* (definition)', 'Pow': '^ (definition)',
             'Ne': '≠ (definition)', 'LE': '≤ (definition)',
             'Dvd': '∣ (definition)', 'factorial': '! (definition)', 'prime': 'prime (def.)'}

# ---------------------------------------------------------------- par & difficulty for coins
PAR, DIFF = {}, {}
for i, l in enumerate(LEVELS):
    PAR[i] = len(SOLUTIONS[i])
    last = (i + 1 == len(LEVELS)) or LEVELS[i + 1]['world'] != l['world']
    d = 1 + PAR[i] // 4 + (1 if last or 'boss' in l['title'].lower() else 0)
    DIFF[i] = max(1, min(5, d))

# ---------------------------------------------------------------- emit text banks
BANK_SIZE = 16384 - 64
banks = [[]]; used = [0]
text_loc = []
for tid, b in enumerate(TEXTS):
    sz = len(b) + 1
    if used[-1] + sz > BANK_SIZE:
        banks.append([]); used.append(0)
    banks[-1].append(tid); used[-1] += sz
    text_loc.append(len(banks) - 1)
TEXT_BANKS = [4, 5, 6, 7, 11, 19, 20, 21]
TEXT_IDX_BANK = 15     # ROM banks 8-10 hold code/fonts, 16+ the sandbox
assert len(banks) <= len(TEXT_BANKS)
import glob, os
for f_ in glob.glob(OUT + 'text[0-9]*.c'): os.remove(f_)
for bi, tids in enumerate(banks):
    with open(OUT + f'text{bi}.c', 'w') as f:
        f.write(f'#pragma bank {TEXT_BANKS[bi]}\n#include <stdint.h>\n')
        for tid in tids:
            f.write(f'const uint8_t TX{tid}[] = {cstr_bytes(TEXTS[tid])};\n')
NBANKS_USED = TEXT_BANKS[len(banks) - 1] + 1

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
#define NWORLDS {len(WORLDS)}
#define NTACTICS {len(GB_TACTICS)}
#define NHINTS {len(hint_rows)}
#define TEXT_GAME {TEXT_GAME}
#define TEXT_HOWTO {TEXT_HOWTO}
''' + ''.join(f'#define TAC_{TAC_DEFINE[t]} {k}\n' for k, t in enumerate(GB_TACTICS)) + '''
typedef struct { uint8_t bank; const char *p; } TextRef;
typedef struct { const char *name; const uint8_t *stmt; uint8_t nvars; uint8_t intro; uint8_t strict; uint16_t doc; } Lemma;
typedef struct { uint8_t world, num; const char *title; const char *thm; uint8_t nvars; const char *vars;
  uint8_t nh; const char *hnames; const uint8_t *hyps; const uint8_t *goal; uint16_t intro, concl; uint8_t hint0, nhint; uint8_t par, diff; } Level;
typedef struct { uint16_t anchor; uint16_t text; uint8_t hidden; } Hint;
typedef struct { const char *name; const char *shortname; const char *mname; uint8_t first, count; uint16_t prereq; uint16_t intro; } World;
extern const TextRef text_table[];
extern const Lemma lemmas[NLEMMAS];
extern const Level levels[NLEVELS];
extern const Hint hints[];
extern const World worlds[NWORLDS];
extern const char * const tactic_names[NTACTICS];
extern const uint16_t tactic_docs[NTACTICS];
extern const uint8_t tactic_hidden[NTACTICS];
#define NDEFS ''' + str(len(DEFS)) + '''
typedef struct { const char *name; uint8_t intro; uint16_t doc; } Def;
extern const Def defs[NDEFS];
uint8_t def_available(uint8_t d, uint8_t lvl);
extern const uint8_t font1bpp[1024];
uint8_t lemma_available(uint8_t i, uint8_t lvl);
uint8_t tactic_available(uint8_t t, uint8_t lvl);
uint8_t tactic_unlocked(uint8_t t);
uint8_t tactic_intro_level(uint8_t t);
extern const uint32_t world_req_tacs[];
#endif
'''
open(OUT + 'data.h', 'w').write(H)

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
    title = title.rstrip('.')
    C.append(f'  {{{l["world"]}, {l["num"]}, {inline_str(title)}, {inline_str(l["name"] or "")}, {len(l["vars"])}, '
             f'"{"".join(l["vars"])}", {len(l["hyps"])}, "{" ".join(n for n, _ in l["hyps"])}", LH{i}, LG{i}, '
             f'{r["intro"]}, {r["concl"]}, {r["hint0"]}, {r["nhint"]}, {PAR[i]}, {DIFF[i]}}},')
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
    C.append(f'  {{{inline_str(wt)}, {inline_str(SHORT[wi])}, {inline_str(MENU[wi])}, {first}, {cnt}, {mask}, {world_intro[wi]}}},')
    first += cnt
C.append('};')
C.append('const char * const tactic_names[NTACTICS] = {' + ','.join(inline_str(t) for t in GB_TACTICS) + '};')
C.append('const uint16_t tactic_docs[NTACTICS] = {' + ','.join(str(x) for x in tactic_docs) + '};')
C.append('const uint8_t tactic_hidden[NTACTICS] = {' + ','.join('1' if t in RP.HIDDEN_TACTICS else '0' for t in GB_TACTICS) + '};')
C.append('const Def defs[NDEFS] = {' + ','.join(f'{{{inline_str(DEF_LABEL.get(n, n))},{i},{d}}}' for n, i, d in DEFS) + '};')
tac_intro = [RP.TAC_INTRO.get(t, 255) for t in GB_TACTICS]
C.append('static const uint8_t tac_intro[NTACTICS] = {' + ','.join(map(str, tac_intro)) + '};')
dis = []
for i, l in enumerate(LEVELS):
    for n in l['disabled']:
        if n in LEM_INDEX: dis.append((i, LEM_INDEX[n]))
C.append(f'static const uint8_t disabled[][2] = {{' + ','.join(f'{{{a},{b}}}' for a, b in dis) + '};')
_used = json.load(open('used_lemmas.json'))
_lv_need, _lv_ix, _tacs = [], [], []
_kind2tac = {'have_lemma': 'have', 'have_prop': 'have'}
for i in range(len(LEVELS)):
    _lv_ix.append(len(_lv_need))
    for n in _used[str(i)]:
        L_ = RP.LEMMAS.get(n)
        if L_ is not None and L_.intro != int(L_.intro) and n in LEM_INDEX: _lv_need.append(LEM_INDEX[n])
    R_, _ = RP.run_level(i)
    m = 0
    for a in R_.actions:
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
            if ti == 255 or LEVELS[ti]['world'] != wi: m |= 1 << t
    return m
need_tables = ('static const uint8_t lvl_need[] = {' + ','.join(map(str, _lv_need or [0])) + '};\n'
    + 'static const uint8_t lvl_need_ix[] = {' + ','.join(map(str, _lv_ix)) + '};\n'
    + 'static const uint32_t lvl_tacs[] = {' + ','.join('%dUL' % m for m in _tacs) + '};\n'
    + 'static uint32_t lvl_avail_tacs(uint8_t lvl) { uint32_t m = 0; for (uint8_t t = 0; t < NTACTICS; t++) if (tactic_available(t, lvl)) m |= 1UL << t; return m; }')
C.append(f'''
static uint8_t avail_item(uint8_t intro, uint8_t strict, uint8_t lvl) {{
    uint8_t wi, wl;
    if (intro == 255) return 0;
    wi = levels[intro].world; wl = levels[lvl].world;
    if (wi == wl) return intro < lvl || (intro == lvl && !strict);
    return (worlds[wl].prereq >> wi) & 1;
}}
uint8_t lemma_available(uint8_t i, uint8_t lvl) {{
    for (uint8_t k = 0; k < {len(dis)}; k++) if (disabled[k][0] == lvl && disabled[k][1] == i) return 0;
    if (!avail_item(lemmas[i].intro, lemmas[i].strict, lvl)) return 0;
    /* a theorem proved in a level is only usable once the player has proved it */
    if (lemmas[i].strict && !(done_flags && done_flags[lemmas[i].intro])) return 0;
    return 1;
}}
const uint32_t world_req_tacs[] = {{{','.join('%dUL' % _world_req(wi) for wi in range(len(WORLDS)))}}};
uint8_t def_available(uint8_t d, uint8_t lvl) {{ return avail_item(defs[d].intro, 0, lvl); }}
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
    f_.write('static const LevelStyle lstyle[NLEVELS] = {' + ','.join('{%dUL,{%s}}' % (STYLE[i], ','.join(map(str, KEYLEM[i]))) for i in range(len(LEVELS))) + '};\n')
    f_.write('void level_style(uint8_t lvl, LevelStyle *out) BANKED { *out = lstyle[lvl]; }\n')
    f_.write(DATA9_CODE)

# ---------------------------------------------------------------- font
fnt = json.load(open('/home/claude/nng/fontdump/font.json'))
font = [[0] * 8 for _ in range(128)]
for c in range(32, 128): font[c] = fnt[str(c)]
def pic(rows): return [int(r.replace('.', '0').replace('#', '1'), 2) for r in rows]
custom = {
 1: ["........", ".##.....", ".##.....", ".######.", ".######.", ".##.....", ".##.....", "........"],
 2: ["........", "..#.....", ".##.....", "#######.", ".##.....", "..#.....", "........", "........"],
 3: [".#......", ".##.....", ".###....", ".####...", ".###....", ".##.....", ".#......", "........"],
 4: ["........", ".......#", "......##", "#....##.", "##..##..", ".####...", "..##....", "........"],
 5: ["..###...", ".#...#..", ".#...#..", "#######.", "###.###.", "###.###.", "#######.", "........"],
 6: ["........", "........", "........", "########", "........", "........", "........", "........"],
 7: ["......#.", ".....##.", "....###.", "...####.", "....###.", ".....##.", "......#.", "........"],
 8: ["...#....", "..###...", ".#####..", "...#....", "...#....", "...#....", "........", "........"],
 9: ["........", "...#....", "...#....", "...#....", ".#####..", "..###...", "...#....", "........"],
 11: ["........", ".....#..", ".....##.", "#######.", ".....##.", ".....#..", "........", "........"],
 12: ["........", "....#...", "..####..", "...#....", "..####..", "..#.....", "........", "........"],
 13: [".....#..", "...##...", "..#.....", "...##...", ".....#..", "........", "..####..", "........"],
 43: ["........", "........", "...#....", "..###...", "...#....", "........", "........", "........"],
 14: ["##......", "..##....", "....##..", "..##....", "##......", "........", "######..", "........"],
 15: ["........", "##...##.", "##...##.", ".##.##..", ".##.##..", "..###...", "...#....", "........"],
 16: ["........", "...#....", "..###...", ".##.##..", ".##.##..", "##...##.", "##...##.", "........"],
 17: ["######..", "....##..", "....##..", ".#####..", "....##..", "....##..", "######..", "........"],
 18: ["##...##.", "##...##.", ".#####..", ".##.##..", "..###...", "..###...", "...#....", "........"],
 19: ["##...##.", "###..##.", "#.##.##.", "#.#####.", "#.#.###.", "#.#..##.", "##...##.", "........"],
 20: ["........", "........", "######..", "....##..", "....##..", "........", "........", "........"],
 21: ["........", "..#..#..", ".##..##.", "########", ".##..##.", "..#..#..", "........", "........"],
 22: ["........", "....#...", "######..", "......#.", "######..", "....#...", "........", "........"],
 23: ["........", "##...##.", ".##.##..", "..###...", ".##.##..", "##...##.", "........", "........"],
 24: ["........", "..####..", ".##.....", ".#####..", ".##.....", "..####..", "........", "........"],
 25: ["#######.", "#.....#.", "#.....#.", "#.....#.", "#.....#.", "#.....#.", "#######.", "........"],
 26: ["........", "........", "........", "...##...", "...##...", "........", "........", "........"],
 27: ["..####..", ".##..##.", "##.##.##", "##.##.##", "##.##.##", "##.##.##", ".##..##.", "..####.."],
 28: ["...#....", "...#....", "..###...", "#######.", ".#####..", "..###...", ".##.##..", ".#...#.."],
}
for k, v in custom.items(): font[k] = pic(v)
with open(OUT + 'font.c', 'w') as f:
    f.write('#pragma bank 8\n#include <stdint.h>\nconst uint8_t font1bpp[1024] = {\n')
    for r in font: f.write(','.join(str(x) for x in r) + ',\n')
    f.write('};\n')

json.dump({str(i): [STYLE[i], KEYLEM[i]] for i in STYLE}, open('/home/claude/nng2/style.json', 'w'))
json.dump({str(k): v for k, v in SOLUTIONS.items()}, open('/home/claude/nng2/solutions.json', 'w'))
print('texts', len(TEXTS), 'bytes', sum(len(t) for t in TEXTS), 'banks', len(banks), 'hints', len(hint_rows),
      'anchors', len(anchors), 'lemmas', len(lem_sorted), 'rombanks needed', NBANKS_USED)
open(OUT + 'nbanks.txt', 'w').write(str(NBANKS_USED))
