"""The library's long files in the sandbox's editor: every one is one file there, and scrolling through it, down and up, shows each line once and without a jump, though only three pieces are loaded at a time."""
import sys; from paths import ROOT
from tests import gb_folders as F
from src.gb.generate import gen_sbfiles as SF
check = F.check; T = []
def body(gb): return gb.text()[1:16]
squeeze = lambda rows: ''.join(''.join(r.split()) for r in rows).replace('_', '')
def frames(gb, b, most=400):
    """press, then wait for the new picture"""
    pic = lambda: bytes(gb.p.memory[0x9800:0x9A40]); a = pic(); n = 0; gb.p.button_press(b)
    while pic() == a and n < most: gb.p.tick(1); n += 1
    gb.p.button_release(b); gb.p.tick(12 if n < 30 else 150); return n
def shift(a, b, down):
    """by how many rows the picture moved; None: it is another one"""
    for most in (0, 1, 2):                # (the cursor at the end of a line is a character of its own)
        for k in range(0, 15 - most):
            x, y = (a[k:], b[:15 - k]) if down else (a[:15 - k], b[k:])
            if sum(p != q for p, q in zip(x, y)) <= most: return k
    return None
def walk(gb, b, stop=1200):
    was = body(gb); rows = list(was); slow = 0; jumps = []; same = 0
    for i in range(stop):
        n = frames(gb, b, 400); now = body(gb)
        if n >= 400:                       # nothing moves any more
            same += 1
            if same == 2: break
            continue
        same = 0; k = shift(was, now, b == 'down'); slow = max(slow, n); T.append(n)
        if k is None: jumps.append((i, was, now)); k = 0
        if k: rows = rows + now[-k:] if b == 'down' else now[:k] + rows
        was = now
    return rows, slow, jumps, i
if __name__ == '__main__':
    gb = F.sandbox(); F.pick(gb, '> Basic/'); check('one entry for each', F.rows(gb) == ['* ' + n for n, _ in SF.BASIC] or len(F.rows(gb)) == len(SF.BASIC), F.rows(gb))
    for name, path in SF.BASIC:
        if len(SF.parts(path)) < 2: continue
        F.pick(gb, '* ' + name); gb.tick(100); check(name + ': its name', gb.text()[0].startswith(' ' + name + ' '), gb)
        down, slow, jumps, n = walk(gb, 'down'); long = len(jumps); check(f'  down to the end: {len(down)} rows, {n} presses, no jump', long <= (name == 'Arith'), jumps[:1])          # (Arith's last theorem but one has a line longer than the screen); print('  slowest step', slow, 'frames; usual', sorted(T)[len(T) // 2]); T.clear()
        up, slow, jumps, n = walk(gb, 'up'); check(f'  up again: {len(up)} rows, {n} presses, no jump', not jumps, jumps[:1]); print('  slowest step', slow, 'frames; usual', sorted(T)[len(T) // 2]); T.clear()
        check('  the same text both ways', long or squeeze(down) == squeeze(up), (len(down), len(up)))
        toks = SF.lex(path); word = [t for t in toks if t.k == 'kw' and t.v in ('theorem', 'def', 'inductive')]
        got = squeeze(up); check('  all of its commands', all(got.count(w) >= sum(t.v == w for t in word) for w in ('theorem', 'def', 'inductive')), '')
        check('  no buttons for editing', gb.text()[17].split() == ['B:back', 'START:menu'], gb)
        gb.press('start', 60); check('  its menu', [r.strip('► ') for r in gb.text()[1:17] if r.strip()] == ['Close'], gb)
        F.pick(gb, 'Close'); gb.tick(60)
    gb.press('b', 100); F.pick(gb, '* Features'); gb.tick(100); gb.press('a', 60); gb.press('start', 60)
    check('a short one to look at: no editing in the menu', [r.strip('► ') for r in gb.text()[1:17] if r.strip()] == ['Check file', 'Check theorem', 'Goals at cursor', 'Messages', 'Save as...', 'Close'], gb)
    gb.press('b', 60); gb.press('b', 100); check('  B leaves it', gb.has('Sandbox: files'), gb)
    print('ALL OK' if F.ok else 'FAILURES')
