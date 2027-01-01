"""simp on the Game Boy: typical uses and the longest one (Algorithm World 3) give what simp.py says, and quickly; the list where the theorems are
chosen; hypotheses, backwards, at a hypothesis. (simp.py against simp.c and against real Lean: tests/fuzz/fuzz_simp.py.)"""
import sys; from paths import ROOT
import re
from tests.debug_at import *
from src.reference.engine import simp as SM, eng
from src.reference.engine.eng import *
from tests.drive2 import goal_state
MAPT = open(ROOT + '/src/gb/nng4.map').read(); E = lambda k, *a: [k] + sum(a, [])
v = lambda c: [ord(c)]; n = lambda k: num_toks(k)
A, B, C = v('a'), v('b'), v('c'); add = lambda *x: x[0] if len(x) == 1 else E(ADD, add(*x[:-1]), x[-1]); mul = lambda *x: x[0] if len(x) == 1 else E(MUL, mul(*x[:-1]), x[-1])
AC, MC = ['add_assoc', 'add_left_comm', 'add_comm'], ['mul_comm']
CASES = [(E(EQ, mul(A, n(1)), A), ['mul_one']), (E(EQ, add(A, n(0), B), add(n(0), B, A)), ['add_comm']), (E(EQ, mul(n(0), A), n(0)), ['zero_mul']),
         (E(EQ, add(mul(A, n(1)), mul(n(1), B)), add(B, A)), ['mul_one', 'one_mul', 'add_comm']), (E(EQ, add(A, B, C), add(C, A, B)), AC),
         (E(EQ, mul(add(A, B), C), add(mul(B, C), mul(A, C))), ['add_mul'] + AC[2:]), (E(EQ, mul(E(ADD, A, B), n(2)), add(A, B, A, B)), ['mul_comm', 'two_mul'] + AC),
         (E(NE, E(SUCC, A), n(0)), ['succ_ne_zero']), (E(EQ, E(SUCC, add(A, B)), E(SUCC, add(B, A))), ['add_comm']), (E(AND, E(LE, n(0), A), E(EQ, add(A, n(0)), A)), ['zero_le']),
         (E(EX, v('x'), E(EQ, add(A, n(0)), v('x'))), []), (E(EQ, add(A, B, C, A, B), add(B, A, B, C, A)), AC), (E(EQ, add(A, B), C), ['mul_one'])]
def main(limit=1.4, packs=0):
    os.environ['SHOP'] = hex(packs << 14)
    LV = 100; gb = gb_with_progress(LV); goto_level(gb, LV); P = Player(gb); P.level_start(); bad = 0
    P.level_start(); a = int(re.search(r'(\w{8})\s+_MM\s', MAPT)[1], 16) + 1280; m = gb.p.memory
    av = gb_avail(LV)
    L76 = RP.LEVELS[76]['goal']
    for goal, given in CASES + [(L76, AC[1:]), (L76, AC)]:
        goal = list(goal); vs = sorted({chr(c) for c in goal if isvar(c)} | set('abc') - {'x'})
        # the state is written into memory; a call of the tactic from its menu
        for i in range(48): m[a + 1 + i] = goal[i] if i < len(goal) else 0
        m[a] = 1; m[a + 49] = len(vs)
        for i, c in enumerate(vs): m[a + 50 + i] = ord(c)
        m[a + 60] = 0
        P.choose_tactic(av, 'simp'); gb.tick(20); rules = RP.available(LV)[1]
        for g in given: P.cursor_to(rules.index(g), len(rules)); gb.press('start', 8)
        gb.p.button_press('a'); gb.tick(4); gb.p.button_release('a'); f = 4
        while not (gb.has('B:undo') or gb.has('CLEAR')) and f < 1500: gb.tick(1); f += 1
        g = Goal(vs, [], goal)
        try: r = SM.tac_simp(g, [(RP.LEMMAS[x].prop, False) for x in given], None, [RP.LEMMAS[x].prop for x in SM.MARKED] + SM.pack([n for k in (0, 1) if packs >> k & 1 for n in SM.PACKS[k]], RP.LEMMAS)); want = 'solved' if not r else r[0].target
        except TacticError as e: want = 'fails'
        got = 'solved' if gb.has('CLEAR') else [m[a + 1 + i] for i in range(48)]; got = got if got == 'solved' else got[:tlen(got + [0] * 48)]
        ok = got == want or (want == 'fails' and got == goal)
        s = f / 59.7; bad += not ok or s > limit
        print('OK  ' if ok else 'BAD ', f'{s:5.2f} s', show(goal), given, '->', got if isinstance(got, str) else show(got))
        if not ok: print('\n'.join(gb.text()))
        if got == 'solved':
            gb = gb_with_progress(LV); goto_level(gb, LV); P = Player(gb); P.level_start(); m = gb.p.memory
        else: gb.press('b', 40)
    if packs: return bad
    # ---- choosing
    LV = 100; gb = gb_with_progress(LV); goto_level(gb, LV); P = Player(gb); P.level_start(); m = gb.p.memory; rules = ['h', 'k'] + RP.available(LV)[1]
    def put(goal, hyps):
        for i in range(48): m[a + 1 + i] = goal[i] if i < len(goal) else 0
        m[a] = 1; m[a + 49] = 3; m[a + 60] = len(hyps)
        for i in range(3): m[a + 50 + i] = 97 + i
        for j, (nm, h) in enumerate(hyps):
            for i, c in enumerate(nm + '\0'): m[a + 61 + 52 * j + i] = ord(c)
            for i in range(48): m[a + 65 + 52 * j + i] = h[i] if i < len(h) else 0
    def check(name, c):
        nonlocal bad
        bad += not c; print(('PASS ' if c else 'FAIL ') + name)
        if not c: print('\n'.join(gb.text()))
    def goal(): return show([m[a + 1 + i] for i in range(48)] + [0] * 48)
    def hyp(j): return show([m[a + 65 + 52 * j + i] for i in range(48)] + [0] * 48)
    def count(): return int(gb.text()[0][19]) if gb.text()[0].startswith(' simp') else None       # how many are chosen: at the right edge
    H = [('h', E(EQ, A, B)), ('k', E(EQ, mul(A, n(1)), C))]; G = E(EQ, add(A, C), add(C, B)); put(G, H)
    P.choose_tactic(av, 'simp'); gb.tick(20); check('the list, nothing chosen', count() == 0 and gb.has('A:run') and gb.has('START:add'))
    P.cursor_to(0, len(rules)); gb.press('start', 10); check('START adds a hypothesis', count() == 1 and gb.has('START:remove'))
    P.cursor_to(rules.index('add_comm'), len(rules)); gb.press('select', 10); check('SELECT adds it backwards', count() == 2); gb.press('select', 10); gb.press('start', 10); check('START takes it out', count() == 1); gb.press('start', 10)
    gb.press('a', 30); check('where?', gb.has('where?')); gb.press('a', 60)
    check('simp [h, add_comm] at the goal', m[a] == 0 or gb.has('CLEAR')); gb.tick(400)
    gb = gb_with_progress(LV); goto_level(gb, LV); P = Player(gb); P.level_start(); m = gb.p.memory; put(G, H)
    P.choose_tactic(av, 'simp'); gb.tick(20)
    P.cursor_to(rules.index('mul_one'), len(rules)); gb.press('start', 10); P.cursor_to(0, len(rules)); gb.press('select', 10); gb.press('a', 30); gb.press('down', 10); gb.press('down', 10); gb.press('a', 60)
    check('simp [mul_one, <- h] at k', hyp(1) == 'a = c' and any('simp [mul_one, ← h] at k' in r.replace('  ', ' ') for r in [' '.join(gb.text()[1:14])])); print(hyp(1), '|', ' '.join(gb.text()[1:14]))
    P.choose_tactic(av, 'simp'); gb.tick(20); gb.press('a', 30); gb.press('a', 60); check('plain simp finds nothing', gb.has('no progress') and goal() == show(G))
    P.choose_tactic(av, 'simp'); gb.tick(20); P.cursor_to(rules.index('mul_one'), len(rules)); gb.press('select', 10); gb.press('a', 30); gb.press('a', 200); check('backwards without end: an error, nothing changed', gb.has('end') or gb.has('long')); print(gb.text()[14:16]); check('  the goal is untouched', goal() == show(G))
    P.choose_tactic(av, 'simp'); gb.tick(20)
    for i in range(7): P.cursor_to(i, len(rules)); gb.press('start', 8)
    check('six at most', count() == 6); gb.press('b', 40); check('B leaves', gb.has('A:tactic') and goal() == show(G))
    print('ALL OK' if not bad else f'{bad} BAD')
PACKED = [(E(LE, mul(A, n(1)), E(SUCC, A)), []), (E(EQ, mul(A, B), n(0)), []), (E(DVD, A, mul(A, B)), []), (E(AND, E(LE, A, n(0)), E(DVD, A, n(1))), []), (E(EQ, E(FACT, n(0)), n(1)), []),
          (E(EQ, add(mul(n(0), A), B), n(0)), ['add_comm'])]
if __name__ == '__main__':
    if len(sys.argv) > 1: CASES[:0] = PACKED; bad = main(1.6, packs=3); print('ALL OK' if not bad else f'{bad} BAD')           # gb_simp.py packs: with the shop's simp packs
    else: main()
