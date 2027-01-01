"""PyBoy driver for the full NNG Game Boy ROM."""
import json, sys
from paths import ROOT
from pyboy import PyBoy
GLY = {1: '⊢', 2: '←', 3: '►', 4: '✓', 5: '#', 6: '─', 7: '◄', 8: '↑', 9: '↓', 11: '→', 12: '≠', 13: '≤', 14: '≥',
       15: '∨', 16: '∧', 17: '∃', 18: '∀', 19: 'ℕ', 20: '¬', 21: '↔', 22: '⇒', 23: '×', 24: '∈', 25: '□', 26: '·', 27: '¢', 28: '★', 29: '✔',
       36: 'A:', 38: 'B:', 96: 'S', 92: 'EL:', 126: 'TART:'}        # the button icons
import re as _re, os as _os
def sym(name, mapfile=None):
    m = _re.search(r'([0-9A-F]{8})\s+_' + name[:8] + r'\b', open(mapfile or ROOT + '/src/gb/nng4.map').read())
    return int(m.group(1), 16) & 0xFFFF
try: VW = {k: sym(k) for k in ('vw_on', 'vw_want', 'vw_a', 'vw_n', 'nvl', 'view_scroll', 'MM', 'vw_odd', 'vw_cur', 'split_on')}
except AttributeError: VW = None
RES_ON, SCR = sym('res_on'), sym('scr')
VTEXT = 1280 + (1 + (48 + 1 + 10 + 1 + 10 * 52) + 4 + 1) + 160      # ModeMem: scratch, the proof state, pb, then vlines
def _glyphs():
    src = open(ROOT + '/src/gb/generated/vwf.h').read(); adv = [int(x) for x in _re.search(r'\{(.*)\}', src).group(1).split(',')]
    n = [int(x) for x in _re.findall(r'\d+', open(ROOT + '/src/gb/generated/vwf.c').read().split('{', 1)[1][:200000])]
    out = []
    for c in range(1, 127):
        if not adv[c]: continue
        rows = n[c * 16:c * 16 + 8]
        ink = tuple(sum((rows[y] >> (7 - x) & 1) << y for y in range(8)) if x < 8 else 0 for x in range(adv[c]))
        out.append((adv[c], ink, GLY.get(c, chr(c))))
    return sorted(out, key=lambda g: (-g[0], g[2] in 'IO'))      # widest first; the font draws some letters alike
GLYPHS = _glyphs()
MMADDR = 0
class GB:
    def __init__(self, rom=ROOT + '/src/gb/nng4.gb'):
        self.p = PyBoy(rom, window='null', sound_emulated=False)
        self.p.set_emulation_speed(0)
        self.tick(90)
    def tick(self, n=1):
        for _ in range(n): self.p.tick()
    def press(self, b, wait=10):
        self.p.button(b, delay=3); self.tick(wait)
    def settle(self, most=900):
        """until nothing changes any more: texts appear letter by letter"""
        old = None
        for _ in range(most // 5):
            t = self.text()
            if t == old: return
            old = t; self.tick(5)
    def text(self):
        rows = []
        if not getattr(self, 'sandbox', 0) and self.p.memory[RES_ON] == 1 or self.p.memory[VW['split_on']] == 2:            # (in the sandbox its stack lies there) the results are drawn pixel by pixel: their text is in the screen buffer
            return [''.join(GLY.get(c & 127, chr(c & 127) if 32 <= c & 127 < 127 else '?') for c in self.p.memory[SCR + y * 20:SCR + y * 20 + 20]) for y in range(18)]
        for y in range(18):
            r = ''
            for x in range(20):
                c = self.p.memory[0x9800 + y * 32 + x] & 0x7F
                r += GLY.get(c, chr(c) if 32 <= c < 127 else '?')
            rows.append(r)
        m = self.p.memory
        if VW and m[VW['vw_on']] == 1 and m[VW['vw_want']] == 2:       # odd letters are in tiles of their own
            for y in range(18): rows[y] = ''.join(GLY.get(c, chr(c) if 32 <= c < 127 else '?') for c in [c & 0x7F if c < 0xF0 else m[VW['vw_odd'] + c - 0xF0] for c in m[0x9800 + y * 32:0x9814 + y * 32]])
        if VW and m[VW['vw_on']] == 1:            # proportional text: read it back from the bitmap
            a, n = m[VW['vw_a']], m[VW['vw_n']]
            rows[a:a + n] = [r.ljust(20) for r in self.ocr(n)]
        return rows
    def inverse(self, y):
        """is this row light on dark from end to end (but for an arrow at its edge)?"""
        m = self.p.memory
        if VW and m[VW['vw_on']] and m[VW['vw_want']] == 2:            # its palette is
            p = m[VW['vw_cur']] + 256 * m[VW['vw_cur'] + 1]; c = m[p + 1]
            while m[p + 2] < y * 8: p += 2; c = m[p + 1]
            return c == 1
        return sum(c >= 0x80 for c in m[0x9800 + y * 32:0x9814 + y * 32]) >= 18
    def ocr(self, n=12):
        """the proportional rows as text, matched against the glyphs of gen_vwf.py"""
        two = self.p.memory[VW['vw_want']] >= 2                  # two shades: every row has its own tiles
        raw = bytes(self.p.memory[0x8000:0x8000 + (3840 if two else 1920)])
        if (raw, n) == getattr(self, '_key', None): return self._rows
        out = []
        for r in range(n):
            pl = r >= 6; base = r * 320 if two else (r % 6) * 320 + pl
            cols = [0] * 168                                        # one byte per pixel column, top row = bit 0
            for c in range(20):
                for y in range(8):
                    v = raw[base + c * 16 + 2 * y] | (raw[base + c * 16 + 2 * y + 1] if two else 0)
                    for b in range(8):
                        if v >> (7 - b) & 1: cols[c * 8 + b] |= 1 << y
            if not any(cols): out.append(''); continue
            best = ''
            for x0 in (1, 11, 0, 14, 7):
                x, t = x0, ''
                while x < 160:
                    if not any(cols[x:160]): break
                    for w, ink, ch in GLYPHS:
                        seg = tuple(cols[x:x + w])
                        if seg == ink or tuple(255 - v for v in seg) == ink or (ch == ' ' and seg == (0, 0, 0, 255)):       # (a highlight starts a pixel early)
                            t += ch; x += w; break
                    else: break
                if not any(cols[x:160]): best = t; break
                if len(t) > len(best): best = t + '?'
            out.append(('  ' if x0 == 11 else '') + best.rstrip())
        self._key, self._rows = (raw, n), out
        return out
    def view(self):
        m = self.p.memory; base = sym('MM') + VTEXT
        n, top = m[VW['nvl']], m[VW['view_scroll']]
        off = [m[base + 2 * k] + 256 * m[base + 2 * k + 1] for k in range(n + 1)]
        ln = [''.join(GLY.get(c & 0x7F, chr(c & 0x7F)) for c in m[base + 98 + off[k]:base + 98 + off[k + 1]]) for k in range(n)]
        return [(ln[top + r] if top + r < n else '').ljust(20) for r in range(12)]
    def show(self):
        print('+' + '-' * 20 + '+')
        for r in self.text(): print('|' + r + '|')
        print('+' + '-' * 20 + '+')
    def hud(self):
        """the two lines at the bottom of the maps, as the game was given them ('\\t': the rest is flush right)"""
        import re
        global MMADDR
        if not MMADDR: MMADDR = int(re.search(r'(\w{8})\s+_MM\s', open(ROOT + '/src/gb/nng4.map').read())[1], 16) + 3560
        m = self.p.memory; out = []
        for k in (0, 48):
            r = [m[MMADDR + k + i] for i in range(48)]; r = r[:r.index(0)] if 0 in r else r
            out.append(''.join(chr(c) for c in r))
        return out
    def has(self, s):
        t = self.text()                           # (a boss level says WORLD; a perfect proof is one, too)
        return any(s in r.replace('WORLD CLEAR', 'LEVEL CLEAR') for r in t) or s == 'LEVEL CLEAR' and 'PERFECT' in t[0]
    def shot(self, path): self.p.screen.image.convert('RGB').resize((320, 288), 0).save(path)

# ---------------------------------------------------------------- automated play
from src.reference.engine import replay as RP
from src.reference.engine.eng import *
GB_TACTICS = ['rfl', 'rw', 'nth_rewrite', 'induction', 'exact', 'apply', 'intro', 'symm', 'cases', 'use',
              'left', 'right', 'tauto', 'have', 'simp', 'simp_add', 'trivial', 'contrapose', 'decide', 'repeat', 'constructor', 'by_cases', 'strong_induction', 'xyzzy', 'specialize']
HOLE = 95
NOT = 21

def nbind(t):
    n = 0
    while True:
        if t[0] == ALL: t = t[2:]; n += 1
        elif t[0] == IMP: t = t[1 + tlen(t, 1):]; n += 1
        elif t[0] == NE: return n + 1
        else: return n

def move(gb, cur, target, up='up', down='down'):
    while cur < target: gb.press(down); cur += 1
    while cur > target: gb.press(up); cur -= 1
    return target

def tac_row(gb):
    """the row of the tactic list that the cursor is on, and whether it has variants"""
    m = gb.p.memory
    for i in range(14, 18):
        if gb.inverse(i):
            r = gb.text()[i]; return r.strip('◄►↑↓ ?'[:-1]), '◄' in r
    return '', False

CUR_WORLD = [0]
FACT_THERE = [False]       # the last two levels of Divisibility World have !
LT_THERE = [False]         # the last two levels of Inequality World have <, too
GAPS = {EQ: 'nn', NE: 'nn', LE: 'nn', LT: 'nn', DVD: 'nn', PRIME: 'n', FALSE: '', IMP: 'ss', AND: 'ss', OR: 'ss', NOT: 's', ALL: 's', EX: 's'}
DIAL = 'dial'
def palette(kind, nvars_sorted, bound, hole):
    """what the builder offers for a gap: 's' a statement, 'n' a number"""
    w = CUR_WORLD[0]
    if kind == 's': return [EQ, NE, LE] + ([LT] if w >= 7 or LT_THERE[0] else []) + [IMP, AND, OR, NOT, ALL, EX, FALSE] + ([DVD, PRIME] if w >= 9 else [])
    return bound[::-1] + [ord(v) for v in nvars_sorted] + [ZERO] + [NUM0 + i for i in range(1, 10)] + [DIAL] + [ADD, MUL, POW, SUCC] + ([FACT] if w > 9 or FACT_THERE[0] else []) + ([HOLE] if hole else [])
def goal_state(gb):
    """the statements the copying helper offers: the goal, then the hypotheses, as token lists (read from the game's memory)"""
    import re
    a = int(re.search(r'(\w{8})\s+_MM\s', open(ROOT + '/src/gb/nng4.map').read())[1], 16) + 1280 + 1; m = gb.p.memory
    ex = lambda p: (lambda b: b[:tlen(b)])([m[p + i] for i in range(48)] + [0] * 48)
    return [ex(a)] + [ex(a + 60 + 52 * i + 4) for i in range(m[a + 59])]
def pieces(e, i=0, keys=()):
    """every part of e: (its place, the buttons that lead there from the whole)"""
    yield i, keys
    t = e[i]
    if t in (ALL, EX): yield from pieces(e, i + 2, keys + ('down',)); return
    if arity(t) == 0: return
    if arity(t) == 1: yield from pieces(e, i + 1, keys + ('down',)); return
    j = i + 1; j2 = j + tlen(e, j)
    if t in (ADD, MUL) and e[j] == t:                # down leads to the first piece of a chain, up to the brackets
        n = 1; k = j
        while e[k] == t: k += 1; n += 1
        yield from pieces(e, j, keys + ('down',) + ('up',) * (n - 1))
    else: yield from pieces(e, j, keys + ('down',))
    if t == IMP and e[j2] == FALSE: return                       # not P
    if t in (OR, AND, IMP) and e[j2] == t and not (t == IMP and e[j2 + 1 + tlen(e, j2 + 1)] == FALSE): yield from pieces(e, j2, keys + ('down', 'right', 'up'))
    elif t in (ADD, MUL) and e[j] == t: yield from pieces(e, j2, keys + ('down',) + ('up',) * (n - 1) + ('right',))
    else: yield from pieces(e, j2, keys + ('down', 'right'))
def copy_piece(gb, want):
    """in the builder: SELECT, the statement that holds it, the part, A"""
    for si, e in enumerate(goal_state(gb)):
        for i, ks in pieces(e):
            if e[i:i + len(want)] == list(want):
                gb.press('select', 20); move(gb, 0, si); gb.press('a', 20)
                for k in ks: gb.press(k, 12)
                gb.press('a', 30); return
    raise SystemExit(f'nothing to copy: {want}')
def enter_term(gb, term, mode, vars_sorted):
    """term: a token list; NOT p may be used for p -> False. The builder picks the letters of quantifiers itself."""
    for _ in range(12):
        if gb.has('Next: a'): break
        gb.tick(4)
    gaps = [('s' if mode == 1 else 'n', [])]; cur = {'s': 0, 'n': 0}; used = []; i = 0
    while gaps:
        kind, bound = gaps.pop(); pal = palette(kind, vars_sorted, [b for _, b in bound], mode == 2)
        if cur[kind] >= len(pal): cur[kind] = 0
        l = tlen(term, i)
        if term[i] in (ALL, EX) and not bound and any(e[j:j + l] == list(term[i:i + l]) for e in goal_state(gb) for j, _ in pieces(e)):
            copy_piece(gb, term[i:i + l]); used += term[i:i + l]; i += l; continue
        t = term[i]; i += 1
        t = next((b for a, b in reversed(bound) if a == t), t)
        if isnum(t) and t > NUM0 + 9:                           # digit by digit
            d = f'{num_val(term, i - 1):03}'; i += tlen(term, i - 1) - 1
            cur[kind] = move(gb, cur[kind], pal.index(DIAL), 'left', 'right'); gb.press('a', 24)      # 010, on the middle one
            def digit(have, want):
                k = (want - have) % 10
                for _ in range(min(k, 10 - k)): gb.press('up' if k <= 5 else 'down', 12)
            digit(1, int(d[1]))
            if d[0] != '0': gb.press('left', 12); digit(0, int(d[0])); gb.press('right', 12)
            if d[2] != '0': gb.press('right', 12); digit(0, int(d[2]))
            gb.press('a', 24); used += num_toks(int(d)); continue
        if t not in pal: copy_piece(gb, [t]); used.append(t); continue
        cur[kind] = move(gb, cur[kind], pal.index(t), 'left', 'right'); gb.press('a', 10 if len(used) < 12 else 24)
        used.append(t)
        if t in (ALL, EX):
            v = next(ord(c) for c in 'xyzwnmkabcdpqrst' if c not in vars_sorted and ord(c) not in used)
            used.append(v); gaps.append(('s', bound + [(term[i], v)])); i += 1
        else: gaps += [(k, bound) for k in (GAPS[t] if kind == 's' else 'n' * arity(t))]
    gb.tick(30)                                 # the last gap filled: done

class Player:
    def __init__(self, gb):
        self.gb = gb; self.rw_rev = False

    def level_start(self):
        self.tac_cur = 0; self.rw_cur = 0

    def choose_tactic(self, avail, name, again=False):
        """by what is on the screen: down to the row, then right to the variant"""
        gb = self.gb; from src.gb.generate import gen
        group = [gen.TAC_LABEL(t) for t in next(g for g in gen.TAC_GROUPS if name in g)]; name = gen.TAC_LABEL(name)
        if not again:
            for _ in range(80):                       # repeat may take a while
                if gb.text()[16].startswith(' A:tactic') and gb.p.memory[sym('split_on')] != 3 or gb.has('CLEAR') or gb.has('PERFECT'): break
                gb.tick(5)
            gb.press('a', 24)
        for _ in range(60):
            row, side = tac_row(gb)
            if row in group: break
            if row == 'More...': gb.press('a', 24); continue
            gb.press('down', 6)
        else: raise Exception(f'no {name}: ' + '\n'.join(gb.text()))
        for _ in range(8):
            row, side = tac_row(gb)
            if row == name: break
            if not side: gb.press('down', 6)          # (what is put away is not in the rows)
            else: gb.press('right', 6)
        assert row == name, (name, gb.text())
        gb.press('a', 8)
        for _ in range(60):                       # until what comes next is there: buttons pressed before are lost
            if not gb.text()[13].startswith(('tactic:', 'repeat')): break
            gb.tick()

    def choose_rule(self, ri, nrules, rev=None):
        gb = self.gb
        if self.rw_cur >= nrules: self.rw_cur = 0
        self.rw_cur = move(gb, self.rw_cur, ri)
        if rev is not None and rev != self.rw_rev:
            gb.press('select'); self.rw_rev = rev
        gb.press('a', 8)

    def cursor_to(self, target, n):
        if self.rw_cur >= n: self.rw_cur = 0
        self.gb.tick(8)                                            # (a long list takes a moment to come up)
        self.rw_cur = move(self.gb, self.rw_cur, target)

    def term(self, enc, cx, vars_sorted, rev=None, head=True):
        """enter a term with the head chooser + editor"""
        gb = self.gb; nr = cx['nrules']; rules = cx['rules']
        idx, args = enc
        if head: self.cursor_to(idx, nr)
        if rev is not None and rev != self.rw_rev:
            gb.press('select'); self.rw_rev = rev
        if not args:
            gb.press('a', 10); return
        gb.press('start', 40) if head else gb.tick(40)             # the first input is asked for at once
        def fill(args, first=False):
            for a in args:
                if not first:
                    for _ in range(40):                            # back in the editor (it checks the term first)
                        if gb.has('START:input') or gb.has(':input'): break
                        gb.tick(5)
                    gb.press('start', 10)
                first = False
                for _ in range(10):                                # the chooser draws the proof first
                    if gb.has('a number...') or gb.has('a theorem...') or gb.has('number input') or gb.has('choose'): break
                    gb.tick(5)
                proof = gb.has('a theorem...')                     # the list: a number or a theorem to be chosen next, the hypotheses, _
                if proof or gb.has('a number...'):
                    nh = cx['nh']; hyp = a[0] not in '_n' and a[1][0] < nh
                    move(gb, 1 if proof and nh else 0, nh + 1 if a[0] == '_' else a[1][0] + 1 if hyp else 0); gb.press('a', 40)
                    if a[0] == '_': continue
                    if hyp:
                        fill(a[1][1])
                        if nbind(rules[a[1][0]]) > len(a[1][1]): gb.press('right', 40)
                        continue
                if a[0] == 'n': enter_term(gb, a[1], 2, vars_sorted)
                elif a[0] == '_':
                    for _ in range(10):
                        if gb.has('number input') or gb.has('(placeholder)'): break
                        gb.tick(5)
                    if gb.has('number input'): enter_term(gb, [HOLE], 2, vars_sorted)
                    else: self.cursor_to(0, nr + 1); gb.press('a', 40)
                else:
                    sidx, sargs = a[1]
                    self.cursor_to(sidx + 1, nr + 1); gb.press('a', 40)
                    fill(sargs)
                    if nbind(rules[sidx]) > len(sargs): gb.press('right', 40)
        fill(args, True)
        for _ in range(40):
            if gb.has(':input') and not gb.has('A:ok'): break
            gb.tick(5)
        gb.press('a', 20)

    def choose_index(self, i):
        gb = self.gb
        for _ in range(30):                       # wait for the bottom chooser (it draws the proof first)
            t = gb.text()
            if t[14].startswith('►') and not t[13].startswith(('tactic:', 'repeat')): break
            gb.tick(4)
        move(gb, 0, i); gb.press('a', 8)

    def do(self, act, avail, vars_sorted, goal):
        gb = self.gb; k = act[0]; again = False
        if k == 'repeat':                             # the same list once more
            self.choose_tactic(avail, 'repeat'); again = True
            for _ in range(60):
                if gb.text()[13].startswith('repeat'): break
                gb.tick()
            gb.tick(10); act = act[1]; k = act[0]
        if k == 'xyzzy':
            for b in ['up', 'up', 'down', 'down', 'left', 'right', 'left', 'right', 'b', 'a']: gb.press(b, 6)
            gb.tick(10); return
        self.choose_tactic(avail, 'have' if k.startswith('have') else k, again)
        if k in ('rfl', 'intro', 'left', 'right', 'tauto', 'trivial', 'decide', 'simp_add', 'xyzzy', 'constructor'):
            return
        if k in ('rw', 'nth_rewrite'):
            if k == 'rw': _, enc, rev, li, cx = act
            else:
                _, n, enc, rev, li, cx = act
                self.choose_index(n - 1)
            self.term(enc, cx, vars_sorted, rev)
            if cx['nh']: self.choose_index(li)
        elif k == 'simp':                             # START marks a theorem, left and right turn it, A runs
            _, given, li, cx = act; cur = 1
            for idx, rev in given: self.cursor_to(idx, len(cx['rules'])); gb.press('select' if rev else 'start', 10)
            gb.press('a', 20)
            if cx['nh']: self.choose_index(li)
        elif k == 'exact':
            _, enc, cx = act
            self.term(enc, cx, vars_sorted)
        elif k == 'specialize':
            _, enc, cx = act
            self.choose_index(enc[0]); gb.tick(20); self.term(enc, cx, vars_sorted, head=False)
        elif k == 'apply':
            _, enc, li, cx = act
            self.term(enc, cx, vars_sorted)
            if cx['nh']: self.choose_index(li)
        elif k == 'symm':
            _, li, cx = act
            if cx['nh']: self.choose_index(li)
        elif k == 'induction':
            _, vi, gi = act
            self.choose_index(vi); self.choose_index(gi)
        elif k == 'cases':
            self.choose_index(act[1])
        elif k == 'contrapose':
            self.choose_index(act[1])
        elif k == 'strong_induction':
            self.choose_index(act[1])
        elif k == 'use':
            enter_term(gb, act[1], 0, vars_sorted)
        elif k == 'by_cases':
            enter_term(gb, act[1], 1, vars_sorted)
        elif k == 'have_prop':
            self.choose_index(0); enter_term(gb, act[1], 1, vars_sorted)
        elif k == 'have_lemma':
            _, enc, cx = act
            self.choose_index(1); self.term(enc, cx, vars_sorted)
        gb.tick(4)

def replay_actions_with_states(idx):
    """re-run the Python replay, yielding (action, state-before)"""
    R, hints = RP.run_level(idx)
    return R

def play_all(shots=None, upto=None):
    gb = GB(); P = Player(gb)
    for _ in range(5):
        if gb.has('Natural Number Game'): break
        gb.press('start', 30)
    order = list(range(len(RP.LEVELS))) if upto is None else list(range(upto))
    # play world by world in a valid unlock order
    world_order = [0, 1, 2, 4, 3, 8, 5, 6, 7]
    results = {}
    for w in world_order:
        levels = [i for i, l in enumerate(RP.LEVELS) if l['world'] == w]
        if upto is not None and levels[0] >= upto: continue
        # navigate to world w in world menu (cursor index = w); go top first
        assert gb.has('Natural Number Game'), gb.text()
        nav_to_world(gb, w)
        gb.press('a', 15)
        # world intro (first time) then level list
        for _ in range(15):
            if gb.has('A:play'): break
            gb.press('a', 12)
        else:
            raise SystemExit(f'world {w}: level list not found\n' + '\n'.join(gb.text()))
        gb.press('a', 12)
        for i in levels:
            if upto is not None and i >= upto: break
            l = RP.LEVELS[i]
            R = RP.Replay(i)
            avail = [t for t in GB_TACTICS if t in R.tacs]
            for _ in range(15):
                if gb.has('A: start'): break
                gb.press('a', 10)
            else:
                raise SystemExit(f'level {i}: intro not found\n' + '\n'.join(gb.text()))
            gb.press('a', 12)
            assert gb.has('A:tactic'), ('level not started', i, gb.text())
            P.level_start()
            Rfull, _ = RP.run_level(i)
            for n, act0 in enumerate(Rfull.actions):
                vs = act0[-1]; act = act0[:-1]
                P.do(act, avail, vs, None)
                if gb.has('Level complete'): break
                if not gb.has('A:tactic'):
                    raise SystemExit(f'level {i} stuck after action {n} {act}: ' + '\n'.join(gb.text()))
                msg = gb.text()[14].strip()
                if msg and msg not in ('Undone.',):
                    raise SystemExit(f'level {i} action {n} {act} error: {msg}\n' + '\n'.join(gb.text()))
            gb.tick(240)
            assert gb.has('Level complete'), (i, gb.text())
            results[i] = True
            print('solved', i, l['wkey'], l['num'], flush=True)
            if shots and i in shots: gb.shot(f'{ROOT}/shots/win{i}.png')
            gb.press('a', 15)
            # conclusion pages
            for _ in range(10):
                if gb.has('A: start') or gb.has('Natural Number Game') or gb.has('A:play'): break
                gb.press('a', 12)
        # back at world menu (last level of world returns there)
        for _ in range(10):
            if gb.has('Natural Number Game'): break
            gb.press('b', 10)
    return gb, results

def nav_to_world(gb, w):
    # world menu cursor: we track absolute position by pressing 'down' from the top.
    # Find which row is inverted by reading tile high bit
    for _ in range(30):
        row = cursor_row(gb)
        if row == w: return
        gb.press('down' if row < w else 'up', 4)
    raise SystemExit('cannot navigate to world')

def cursor_row(gb):
    for y in range(1, 16):
        if gb.inverse(y):
            return y - 1
    return -1

