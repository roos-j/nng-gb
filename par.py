"""Par: the steps of the reference proof (replay.py), after what is easy to save. The same step several times in one branch becomes `repeat` once, if the proof still works,
and a step that is not needed is left out. gen.py uses par()."""
import re, replay as RP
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
            tries = [seq[:i] + seq[i + 1:]]
            one = seq[i].removeprefix('repeat '); again = 'repeat ' + one
            for j in range(i + 1, len(seq)):                  # in the place of the first or of the last one
                if seq[j].removeprefix('repeat ') == one: tries += [seq[:i] + [again] + seq[i + 1:j] + seq[j + 1:], seq[:i] + seq[i + 1:j] + [again] + seq[j + 1:]]
            for t in tries:
                k = steps(idx, t)
                if k is not None and k < n and (best is None or k < best[0]): best = (k, t)
        if not best: return n, seq
        n, seq = best
def par(idx, R):
    n = len(R.actions); seq = atoms(R.log); k = steps(idx, seq)
    if k is None: return n, None
    return min((n, None), shorter(idx, seq, k), key=lambda x: x[0])
