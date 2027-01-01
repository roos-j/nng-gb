"""The limits: ten hypotheses, five goals, 64 steps of undo, a log longer than that, more than 255 steps; "have ... := by" and its indented steps;
the first screen of a level comes in without a wrong picture."""
import os, sys; from paths import ROOT
from tests.debug_at import *
from tests import drive2; import numpy as np
ok = True
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x, flush=True)
def start(i, k=0):
    global gb, P
    drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start()
    while not gb.has('A:tactic'): gb.press('b', 40)
    for a in RP.run_level(i)[0].actions[:k]: P.do(a[:-1], None, a[-1], None); gb.tick(40)
steps = lambda: int(gb.text()[17].split()[-1])
idx = lambda s: next(i for i, l in enumerate(RP.LEVELS) if s in l['src']['statement'])
import re
src = open('src/gb/engine.h').read(); C = lambda n: int(re.search(r'#define ' + n + r' (\w+)', src)[1], 0)
ML, MAXH, MAXG, MAXV, WG = map(C, ('ML', 'MAXH', 'MAXG', 'MAXV', 'WG_ADDR')); SIZE = ML + 1 + MAXV + 1 + MAXH * (4 + ML)
def state():
    """every goal: target, variables, hypotheses with their names"""
    m = gb.p.memory; a = drive2.VW['MM'] + 1280; out = []
    for g in range(m[a]):
        q = list(m[a + 1:a + 1 + SIZE]) if not g else list(m[0, WG + (g - 1) * SIZE:WG + g * SIZE]); nh = q[ML + 1 + MAXV]; b = ML + 2 + MAXV
        E = lambda e: tuple(e[:tlen(e, 0)])
        out.append((E(q[:ML]), tuple(q[ML + 1:ML + 1 + q[ML]]), tuple((bytes(q[b + (4 + ML) * h:b + (4 + ML) * h + 4]).split(b'\0')[0].decode(), E(q[b + (4 + ML) * h + 4:b + (4 + ML) * (h + 1)])) for h in range(nh))))
    return out
from src.reference.engine.eng import tlen
def tac(t): gb.tick(20); P.choose_tactic(None, t)
# ---- ten hypotheses, named up to h10
start(33); S = [state()]; n0 = len(S[0][0][2])
for k in range(10 - n0): tac('have'); P.choose_index(1); gb.tick(40); gb.press('a', 60); S.append(state())
names = [h[0] for h in S[-1][0][2]]; check('ten hypotheses, h2 to h10', len(names) == 10 and len(set(names)) == 10 and 'h10' in names, (names, gb.text()))
gb.press('down', 30); gb.press('down', 30); gb.press('up', 30); gb.press('up', 30); gb.shot('/tmp/li1.png')
tac('have'); P.choose_index(1); gb.tick(40); gb.press('a', 60); check('one more: max. 10 hypotheses', gb.has('max. 10 hypotheses') and state() == S[-1] and steps() == 10 - n0, gb.text())
for k in range(10 - n0): gb.press('b', 30); check('undo %d' % (k + 1), state() == S[-2 - k]) if state() != S[-2 - k] or k == 9 - n0 else None
gb.press('b', 40); check('nothing left to undo', gb.has('Nothing to undo'), gb.text())
# ---- goals
j = 75; start(j); S = [state()]
for k in range(12):
    t = 'induction' if S[-1][0][1] else 'simp_add'
    tac(t)
    if t == 'induction': P.choose_index(0); gb.tick(60); gb.has('generalizing') and gb.press('a', 60)
    gb.tick(60)
    if gb.has('too many goals'): break
    S.append(state()); assert S[-1] != S[-2], gb.text()
r = len(S) - 1
check('five goals, and no more', len(S[-1]) == 5 and gb.has('too many goals'), (len(S[-1]), gb.text())); print([len(s) for s in S], gb.text()[0], gb.text()[13:16]); gb.shot('/tmp/li2.png')
for k in range(r): gb.press('b', 40); check('undo with goals %d' % (k + 1), state() == S[-2 - k], (state(), S[-2 - k]))
# ---- many steps
def many(n):
    for _ in range(n): tac('symm')
    gb.tick(90)
j = idx('add_comm (a b'); start(j); g0 = state(); tac('symm'); g1 = state(); has = g1 != g0; print('symm', has, gb.text()[1:5])
many(69); check('70 steps', steps() == 70 and state() == g0, (steps(), gb.text()))
for k in range(63): gb.press('b', 40)
check('63 undone', steps() == 7 and state() == g1, (steps(), gb.text())); gb.press('b', 40); check('the 64th', steps() == 6 and state() == g0, steps()); gb.press('b', 40); check('and no more', steps() == 6 and gb.has('Nothing to undo'), gb.text())
check('the log is right', [r.strip() for r in gb.text()[1:14]].count('symm') >= 4, gb.text())
many(260); check('266 steps: the counter stops at 255', steps() == 255 and state() == g0, (steps(), gb.text())); gb.shot('/tmp/li3.png')
for k in range(64): gb.press('b', 40)
check('undo still works', state() == g0 and steps() == 191, (steps(), gb.text())); gb.press('b', 40); check('  64 times', gb.has('Nothing to undo'), gb.text())
for a in RP.run_level(j)[0].actions: P.do(a[:-1], None, a[-1], None); gb.tick(40)
gb.tick(900); check('and the level can be won', any(x in ' '.join(gb.text()) for x in ('Score', 'SCORE', 'CLEAR', 'Solved', 'steps', 'Try ', 'coins', 'New:')), gb.text()); gb.shot('/tmp/li4.png')
# ---- the log: what "have h : P := by" opens is indented until it is proved
j = next(i for i, l in enumerate(RP.LEVELS) if l['title'] == 'Two is prime'); start(j, 7); gb.tick(60); m = gb.p.memory; n = int(re.search(r'([0-9A-F]{8})\s+_proof_st', open('src/gb/nng4.map').read())[1], 16)
log = [(bin(m[14, 0xA031 + 50 * k]).count('1'), bytes(m[14, 0xA000 + 50 * k:0xA030 + 50 * k]).split(b'\0')[0].decode('latin1')) for k in range(m[n])]
k = next(k for k, (_, t) in enumerate(log) if t.endswith(':= by')); d = log[k][0]
check('have ... := by, and its proof indented', log[k][1].startswith('have h2 : ') and [x for x, _ in log[k:]] == [d, d + 1, d], log)
check('  on the screen', any(r.startswith('  tauto') for r in gb.text()) and any('have h2 : ' in r for r in gb.text()), gb.text())
# ---- the first screen: the title and the context from above, the bar from below, more and more of it in every picture
for op in ('0', '2', '4'):
    os.environ['OPTS'] = op; i = 96; drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']; gb = gb_with_progress(i)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 40); gb.tick(420); gb.press('a', 60); gb.tick(300); walk_to(gb, i - next(k for k, l in enumerate(RP.LEVELS) if l['world'] == RP.LEVELS[i]['world']) + 1)
    gb.p.button_press('a'); F = []
    for k in range(200):
        gb.p.tick(1, True); F.append(gb.p.screen.ndarray[:, :, 0].copy())
        if k == 3: gb.p.button_release('a')
    last = max(k for k in range(1, 200) if (F[k] != F[k - 1]).any()); first = max(k for k in range(last) if (F[k] > 200).all())
    ink = [int((f[:96] < 200).sum()) for f in F[first:last + 1]]; bar = [int((f[104:] < 200).sum()) for f in F[first:last + 1]]
    up = lambda v: all(b >= 0.95 * a for a, b in zip(v, v[1:]))
    check('first screen, settings ' + op, (up(ink) and up(bar) and 14 <= last - first <= 26) if op != '4' else last - first <= 3, (last - first, ink, bar))
print('ALL OK' if ok else 'FAILURES')
