"""Stack depth: the free memory below the stack is painted, then demanding levels, tactics and screens are run."""
import os, re, sys; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
HEAP = int(re.search(r'([0-9A-F]{8})\s+s__HEAP\b', open('/home/claude/nng2/gb/nng4.map').read()).group(1), 16)
worst = 0xE000
def paint(gb):
    sp = gb.p.register_file.SP
    for a in range(HEAP, sp - 40): gb.p.memory[a] = 0xA5
def low(gb):
    for a in range(HEAP, 0xE000):
        if gb.p.memory[a] != 0xA5: return a
def note(gb, what):
    global worst
    a = low(gb); worst = min(worst, a)
    print(f'{what:32} deepest {0xE000 - a:4} bytes, {a - HEAP} free', flush=True)
for i in ([int(x) for x in sys.argv[1:]] or [16, 30, 47, 58, 69, 78, 88, 94, 95, 96]):
    drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']
    gb = gb_with_progress(i); paint(gb); goto_level(gb, i)
    P = Player(gb); P.level_start(); av = gb_avail(i)
    Rf, _ = RP.run_level(i)
    gb.press('select', 60); gb.press('select', 60); gb.press('a', 60)
    while not gb.has('A:tactic'): gb.press('b', 30)
    for a in Rf.actions: P.do(a[:-1], av, a[-1], None); gb.tick(20)
    note(gb, RP.LEVELS[i]['title'][:30])
os.environ['SHOP'] = '0xFF'
for i, tac in ((30, 'ring'), (95, 'exact?'), (69, 'apply?'), (16, 'norm_num'), (95, 'claude')):
    drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']
    gb = gb_with_progress(i); paint(gb); goto_level(gb, i)
    P = Player(gb); P.level_start()
    P.choose_tactic(gb_avail(i) + ['constructor', 'exfalso', 'norm_num', 'push_neg', 'ring', 'exact?', 'apply?', 'claude'], tac); gb.tick(400)
    for _ in range(5): gb.press('a', 60)
    note(gb, tac)
# the deepest statements that fit, for the tactics that go through them part by part
import gb_have as H
from drive2 import *
L = H.L
chain = lambda op, k, last: [op] * k + last
for nm, t in (('17 times not', chain(NOT, 17, [EQ, ord('a'), ZERO])), ('and/or nested', [AND, OR] * 5 + [EQ, ord('a'), ZERO] + [FALSE] * 10),
              ('implications', [IMP, FALSE] * 11 + [EQ, ord('a'), ZERO]), ('quantifiers', [x for k in range(8) for x in ((ALL, EX)[k & 1], 65 + k)] + [EQ, 65, 72])):
    for tac in ('tauto', 'norm_num', 'push_neg', 'trivial', 'intro'):
        os.environ['SHOP'] = '0xFF'; drive2.CUR_WORLD[0] = RP.LEVELS[L]['world']
        gb = gb_with_progress(L); paint(gb); goto_level(gb, L); P = Player(gb); P.level_start()
        H.have(gb, P, L, t, ['a', 'n'])
        P.choose_tactic(H.av(L), tac); gb.tick(400)
        if tac in ('norm_num', 'push_neg'): gb.press('a', 200)
        assert gb.has('A:tactic') or gb.has('LEVEL CLEAR'), gb.text()
        note(gb, f'{nm}: {tac}')
print('ALL OK' if worst - HEAP > 60 else 'SOME FAILED: less than 60 bytes left')
