"""The reference proofs with what `repeat` saves: the same step several times in one branch becomes `repeat` once, if the proof still works. Nothing is left out that is not needed: hints may ask for it.
How long that proof is is par (replay.run_level, gen.py)."""
import re; from src.reference.engine import replay as RP
def atoms(lines):
    """one rewriting rule each"""
    out = []
    for l in lines:
        l = re.sub(r'\s*--.*', '', l.lstrip('· ')).strip(); m = re.match(r'(repeat\s+)?rw\s*\[(.*)\](\s+at\s+.*)?$', l)
        if m and ',' in m[2] and '(' not in m[2] and not m[1]: out += [f'rw [{r.strip()}]{(m[3] or "").rstrip()}' for r in m[2].split(',')]
        elif l: out.append(l)
    return out
def steps(idx, seq):
    """how many steps, or None if it is no proof. `repeat` as the game does it (again() in main.c): until it fails or the goal is gone; it does not go on with the next goal"""
    R = RP.Replay(idx); n = 0
    try:
        for l in seq:
            if not R.goals: return None
            m = re.match(r'repeat\s+(.*)', l); a = len(R.actions)
            if not m: R.step(l); n += len(R.actions) - a; continue
            if 'repeat' not in R.tacs: return None
            others = len(R.goals) - 1; k = 0
            while k < 30 and len(R.goals) > others:
                saved = (R.snapshot(), list(R.actions), dict(R.names))
                try: R.step(m[1]); k += 1
                except RP.TacticError: R.goals, R.actions, R.names = saved; break
            if not k: return None
            n += 1
    except (RP.TacticError, IndexError, AssertionError, KeyError, ValueError): return None
    return None if R.goals else n
def shorter(idx, seq, n):
    """(steps, proof): the best that is reached by one change at a time"""
    while True:
        best = None
        for i in range(len(seq)):
            tries = []
            one = seq[i].removeprefix('repeat '); again = 'repeat ' + one
            for j in range(i + 1, len(seq)):                  # in the place of the first or of the last one
                if seq[j].removeprefix('repeat ') == one: tries += [seq[:i] + [again] + seq[i + 1:j] + seq[j + 1:], seq[:i] + seq[i + 1:j] + [again] + seq[j + 1:]]
            for t in tries:
                k = steps(idx, t)
                if k is not None and k < n and (best is None or k < best[0]): best = (k, t)
        if not best: return n, seq
        n, seq = best
def together(seq):
    """rewriting steps in a row on one line again"""
    out = []; one = re.compile(r'rw \[(.*)\]( at .*)?$')
    for l in seq:
        m = one.match(l); p = one.match(out[-1]) if out else None
        if m and p and m[2] == p[2]: out[-1] = f'rw [{p[1]}, {m[1]}]{m[2] or ""}'
        else: out.append(l)
    return out
PLAYED = {}
def best(idx, R):
    """the proof that par counts, played (a Replay): the official one if there is nothing to save"""
    if idx not in PLAYED:
        n = len(R.actions); seq = atoms(R.log); k = steps(idx, seq); PLAYED[idx] = None
        if k is not None:
            m, seq = shorter(idx, seq, k)
            if m < n: PLAYED[idx] = (m, seq)
    if not PLAYED[idx]: return R
    m, seq = PLAYED[idx]; N = RP.Replay(idx); N.whole = True
    for l in together(seq): N.step(l); N.log.append(l)
    assert not N.goals and len(N.actions) == m, (idx, seq, len(N.actions))
    return N
