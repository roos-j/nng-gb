"""Sandbox regression: positive files must have no errors; negative.lean must reject each declaration."""
import sys, os
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__))))); from paths import ROOT; sys.setrecursionlimit(20000)
from sandbox.run import session
here = os.path.dirname(os.path.abspath(__file__))
ok = True
for f in ['basics', 'mynat', 'features', 'recursion', 'tactics']:
    s = session()
    msgs = s.run(open(os.path.join(here, f + '.lean')).read())
    errs = [t for k, t in msgs if k == 'error']
    print('%-10s %s' % (f, 'OK' if not errs else 'ERRORS: ' + errs[0][:200]))
    ok &= not errs
s = session()
msgs = s.run(open(os.path.join(here, 'negative.lean')).read())
rejected = {t.split(':')[0].split()[-1] for k, t in msgs if k == 'error'}
accepted = {t for k, t in msgs if k == 'ok'}
for n in ['bad1', 'bad2', 'bad3', 'bad4', 'Bad5', 'bad6', 'bad7']:
    good = n in rejected and n not in accepted
    print('%-10s %s' % (n, 'rejected' if good else 'WRONGLY ACCEPTED'))
    ok &= good
LV = os.path.join(here, '..', 'levels')
for f in sorted(os.listdir(LV)):
    s = session(); msgs = s.run(open(os.path.join(LV, f)).read()); bad = [t for k, t in msgs if k == 'error' or k == 'warning' and 'power_10' not in t]
    print('%-22s %s' % (f, 'OK' if not bad else bad[0][:200])); ok &= not bad
print('ALL OK' if ok else 'FAILURES')
