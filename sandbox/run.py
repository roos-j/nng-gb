import sys, os
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))); from paths import ROOT
sys.setrecursionlimit(20000)
from sandbox.elab import Session
LIB = os.path.join(os.path.dirname(__file__), 'lib')
def loader(name):
    p = os.path.join(LIB, name + '.lean')
    if not os.path.exists(p): p = os.path.join(LIB, '..', 'levels', name + '.lean')
    return open(p).read() if os.path.exists(p) else None
def session():
    return Session(loader=loader)
if __name__ == '__main__':
    s = session()
    src = open(sys.argv[1]).read()
    for k, t in s.run(src):
        if k != 'ok' or '-v' in sys.argv: print(k + ':', t)
