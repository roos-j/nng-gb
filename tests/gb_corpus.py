"""Unusual commands in the sandbox (tests/fuzz/lean/cases.txt): the Game Boy against the reference in Python. python3 -m tests.gb_corpus [FROM TO] [-v]
The reference against the real Lean: tests/fuzz/lean/compare.py."""
import sys, os, re; from paths import ROOT; sys.setrecursionlimit(20000)
import signal
from tests import gb_folders as F, gb_sandbox as SB, gb_sbtac as T
from src.reference.sandbox import run
CASES = open(os.environ.get('CASES', ROOT + '/tests/fuzz/lean/cases.txt')).read().strip('\n').split('\n%%\n')
HEAD = 'import Nat\n'
def ref(src):
    signal.signal(signal.SIGALRM, lambda *a: 1 / 0); signal.alarm(60)
    try: return run.session().run(HEAD + src)[len(run.session().run(HEAD)):]
    except Exception as e: return [('error', 'CRASH ' + str(e))]
    finally: signal.alarm(0)
def plain(t):
    """without what is only written differently: {p q : A} and {p : A} {q : A}, the numbers of universes"""
    t = re.sub(r'([({])(\w+(?: \w+)+) : ([^(){}]*)([)}])', lambda m: ' '.join('%s%s : %s%s' % (m[1], v, m[3], m[4]) for v in m[2].split()), t)
    return SB.squeeze(re.sub(r'\?u\d+', '?u', t))
def main(lo, hi):
    todo = []
    for i in range(lo, min(hi, len(CASES))):
        try: todo.append((i, T.tok(HEAD + CASES[i])))
        except Exception: continue                       # (a character that the Game Boy's keyboard hasn't)
    bad = n = 0
    for b in range(0, len(todo), 12):
        part = todo[b:b + 12]; gb = F.sandbox([('t%d' % i, t) for i, t in part], 'H')
        for i, _ in part:
            F.pick(gb, 't%d' % i); gb.tick(100)
            for a in range(0xB714, 0xBF00): gb.p.memory[15, a] = 0xFF
            gb.press('start', 60); F.pick(gb, 'Check file'); w = 0
            while not (gb.has('All good') or gb.has('rrors')) and w < 40000: gb.tick(30); w += 30
            n += 1; ms, r = SB.messages(gb), ref(CASES[i])
            same = [k for k, _ in ms] == [k for k, _ in r] and all(plain(x) == plain(y) for (k, x), (_, y) in zip(ms, r) if k == 'info')
            if not same: bad += 1
            text = [(x, y) for (k, x), (_, y) in zip(ms, r) if k == 'error' and SB.squeeze(x) != SB.squeeze(y)]
            if not same or ('-v' in sys.argv and text): print('=====', i, '' if same else 'DIFFERENT', w // 60, 's'); print(CASES[i]); print('  GB', ms); print('  PY', r); sys.stdout.flush()
            if w >= 40000: gb.p.stop(save=False); gb = F.sandbox([('t%d' % j, t) for j, t in part], 'H'); continue
            gb.press('start', 60); F.pick(gb, 'Close'); gb.tick(60)
        gb.p.stop(save=False)
    print(n, 'cases', bad, 'different'); return bad
if __name__ == '__main__':
    a = [int(x) for x in sys.argv[1:] if x.isdigit()] or [0, 9999]
    print('ALL OK' if not main(*a) else 'FAILURES')
