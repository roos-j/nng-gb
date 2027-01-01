"""norm_num on injected goals: compare the GB result with the expected expression."""
import os, re, sys; from paths import ROOT
os.environ['SHOP'] = '0x3F'
from tests.debug_at import *
from src.reference.engine.eng import parse_prop, show

MM = int(re.search(r'([0-9A-F]{8})\s+_MM\b', open(ROOT + '/src/gb/nng4.map').read()).group(1), 16)
ML, MAXV, MAXH = 48, 10, 10
GOAL = ML + 1 + MAXV + 1 + MAXH * (4 + ML)
ST = MM + 1280
drive2.CUR_WORLD[0] = 0
gb = gb_with_progress(0); goto_level(gb, 0)
avail = gb_avail(0) + ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?']
P = Player(gb); P.level_start()
m = gb.p.memory

class Waiting:              # the goals behind the first wait in the cartridge RAM (WG in engine.h)
    def __getitem__(s, i): return m[0, i]
    def __setitem__(s, i, v): m[0, i] = v
def where(gi): return (m_, ST + 1) if not gi else (Waiting(), 0xB420 + (gi - 1) * GOAL)
m_ = m
def put_goal(gi, target, hyps=()):
    m, base = where(gi)
    t = target + [0] * (ML - len(target))
    for i, b in enumerate(t): m[base + i] = b
    vs = sorted({c for c in 'abcdxyzpqn'})[:MAXV]
    m[base + ML] = len(vs)
    for i, c in enumerate(vs): m[base + ML + 1 + i] = ord(c)
    hb = base + ML + 1 + MAXV
    m[hb] = len(hyps)
    for k, (nm, e) in enumerate(hyps):
        nb = hb + 1 + k * (4 + ML)
        for i, c in enumerate(nm.ljust(4, '\0')): m[nb + i] = ord(c)
        for i, b in enumerate(e + [0] * (ML - len(e))): m[nb + 4 + i] = b

def target(gi=0):
    m, base = where(gi)
    return [m[base + i] for i in range(ML)]

ok = True
def case(src, expect, hyp=None):
    global ok
    e = parse_prop(src)
    if hyp is None:
        put_goal(0, e); put_goal(1, parse_prop('a = a'))
    else:
        put_goal(0, parse_prop('a = b'), [('h', parse_prop(hyp))]); put_goal(1, parse_prop('a = a'))
    m[ST] = 2
    P.choose_tactic(avail, 'norm_num')
    if hyp is not None: gb.press('down', 8); gb.press('a', 8)
    gb.tick(120)
    ng = m[ST]; msg = (gb.text()[14].strip() + ' ' + gb.text()[15].strip()).strip()
    if expect == 'closed': good = ng == 1; got = 'closed' if ng == 1 else msg
    elif expect.startswith('error'): good = ng == 2 and expect[6:] in msg; got = msg
    else:
        got_e = target() if hyp is None else [m[ST + 1 + ML + 1 + MAXV + 1 + 4 + i] for i in range(ML)]
        exp_e = parse_prop(expect)
        good = got_e[:len(exp_e)] == exp_e and (len(exp_e) == ML or got_e[len(exp_e)] == 0)
        got = show(got_e[:got_e.index(0)] if 0 in got_e else got_e) + ('' if good else ' | msg: ' + msg)
    print(('PASS ' if good else 'FAIL ') + f'{src!r:32} -> {got}')
    if not good: ok = False
    gb.press('b', 30)       # undo
    gb.tick(30)

case('2 + 3 * 4 = 14', 'closed')
case('x + 0 = x', 'closed')
case('0 + x * 1 = x ^ 1', 'closed')
case('a + 3 = b + 5', 'a = b + 2')
case('succ a = succ b', 'a = b')
case('succ a ≤ b', 'a + 1 ≤ b')
case('x + y = y', 'x = 0')
case('a * b = 0', 'a = 0 ∨ b = 0')
case('a + b = 0', 'a = 0 ∧ b = 0')
case('succ a = 0', 'error:false')
case('prime 7', 'closed')
case('prime 9', 'error:false')
case('3 ∣ 12', 'closed')
case('a ∣ 1', 'a = 1')
case('¬ (a ≤ b)', 'b + 1 ≤ a')
case('a ≠ b', '¬ (a = b)')
case('¬ (a = b ∨ c = d)', '¬ (a = b) ∧ ¬ (c = d)')
case('∃ x, x = 3 ∧ x + a = 5', '3 + a = 5')
case('∀ x, x = a + 1 → x ≤ b', 'a + 1 ≤ b')
case('a ≤ a + b', 'closed')
case('x ∣ x * y', 'closed')
case('2 + 2 = 5', 'error:false')
case('a = b', 'error:nothing to compute')
case('a ≤ 0', 'a = 0')
case('a * c = b * c', 'a = b ∨ c = 0')
case('2 ≤ a + 3', 'closed')
case('a + 4 ≤ 3', 'error:false')
case('a = b ∧ True', 'a = b')
case('(a = a → b = c) ∨ False', 'b = c')
case('x = 0', 'closed', hyp='2 ≤ 1')
case('x = 0', 'b + 1 ≤ a', hyp='¬ (a ≤ b)')
case('27 * 37 = 999', 'closed')
case('x = 500 + 499', 'x = 999')
case('x + 96 = 500', 'x = 404')
case('x + 404 = y + 500', 'x = y + 96')
case('500 + 500 = x', 'error:nothing to compute')
case('500 + 500 = 1000', 'closed')
case('prime 997', 'closed')
case('prime 961', 'error:false')
case('x = 0', 'closed', hyp='200 * 200 = 500')
case('200 = 199', 'error:false')
print('ALL OK' if ok else 'SOME FAILED')
