"""The worlds of the game as files of the sandbox: every level a theorem with its reference proof (replay.py). Writes src/reference/sandbox/levels/WORLD.lean; each is
also a module that the later worlds import (gen_sbenv.py). Fermat's Last Theorem is sorry."""
import sys, os, re
from paths import ROOT
OUT = os.path.join(ROOT, 'src', 'reference', 'sandbox', 'levels')
WORLDS = ['Tutorial', 'Addition', 'Multiplication', 'Power', 'Implication', 'AdvAddition', 'LessOrEqual', 'AdvMultiplication', 'Algorithm', 'Divisibility', 'Prime']

# what a world needs (the worlds before those are known, too)
DEPS = {'Tutorial': [], 'Addition': ['Tutorial'], 'Multiplication': ['Addition'], 'Power': ['Multiplication'], 'Implication': ['Addition'], 'AdvAddition': ['Algorithm'],
        'LessOrEqual': ['AdvAddition'], 'AdvMultiplication': ['Multiplication', 'LessOrEqual'], 'Algorithm': ['Implication'], 'Divisibility': ['AdvMultiplication'], 'Prime': ['Divisibility']}


def lean(s):
    """the game's Lean -> the sandbox's: ℕ is MyNat, n ! is fact n"""
    s = re.sub(r'\(([^()]*)\) ?!(?!=)', r'fact (\1)', s); s = re.sub(r'(\w+) ?!(?!=)', r'fact \1', s)
    return s.replace('ℕ', 'MyNat').replace('←', '← ').replace('←  ', '← ')


def traced():
    """per level: (line, goals before, goals after) of its reference proof"""
    from src.reference.engine import replay as RP
    old = RP.Replay.step
    def step(self, line):
        n, k = len(self.goals), len(self.actions)
        tr = self.__dict__.setdefault('trace', []); outer = not self.__dict__.get('inside'); self.inside = True
        try: r = old(self, line)
        finally:
            if outer: self.inside = False
        if outer: tr[:] = [t for t in tr if t[3] < k] + [(re.sub(r'\s*--.*$', '', line).lstrip('· ').strip(), n, len(self.goals), k)] * (len(self.actions) > k)
        return r
    RP.Replay.step = step
    try: return [(l, RP.run_level(i)[0].trace) for i, l in enumerate(RP.LEVELS)]
    finally: RP.Replay.step = old


def layout(steps):
    """a tactic that leaves several goals: all but the last one in a block of their own; what follows "have h : P" proves P"""
    out = []; steps = list(steps)
    def goal(ind, first=''):
        """proves one goal; first: what stands before its first line"""
        while True:
            line, n, m = steps.pop(0); new = m - n + 1; pad = ' ' * ind
            have = re.match(r'have \w+ : ', line) and new == 2
            out.append((first or pad) + line + (' := by' if have else '')); first = ''
            for j in range(new - 1):
                if have: goal(ind + 2)
                else: goal(ind + 2, pad + '· ')
            if not new: return
    goal(2); assert not steps
    return out


def world(wkey, levels):
    out = ['import ' + d for d in DEPS[wkey] or ['Game']] + ['namespace MyNat']
    for l, tr in levels:
        s = l['src']['statement']; name = l['name'] or '%s_%d' % (wkey[0].lower() + wkey[1:], l['num'])
        s = re.sub(r'^\s*' + re.escape(l['name'] or '\0') + r'\b', '', s).strip()
        if s.startswith('n :'): s = '(n : ℕ) :' + s[3:]
        out.append('theorem ' + name + ' ' + lean(s) + ' := by')
        tr = [(re.sub(r'^(have \w+ : )(\d+)(?= )', r'\1(\2 : ℕ)', t[0]),) + t[1:] for t in tr]
        out += ['  sorry'] if 'Fermat' in l['title'] else [lean(x) for x in layout([t[:3] for t in tr])]
    return '\n'.join(out + ['end MyNat']) + '\n'


if __name__ == '__main__':
    L = traced(); os.makedirs(OUT, exist_ok=True)
    from src.reference.sandbox import tokens as TK
    for w in WORLDS: open(os.path.join(OUT, w + '.lean'), 'w').write(world(w, [x for x in L if x[0]['wkey'] == w]))
