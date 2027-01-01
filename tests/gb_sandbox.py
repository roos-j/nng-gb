"""Every example of the sandbox is checked on the Game Boy: no error, and the same messages as from the reference in Python (src/reference/sandbox/run.py).
gb_sandbox.py NAME...: only these. The worlds of the folder Levels take some minutes each: gb_sandbox.py Levels, or their names."""
import sys, re; from paths import ROOT
from tests import gb_folders as F
from src.gb.generate import gen_sbfiles as SF; from src.reference.sandbox import run
def messages(gb):
    """the log in cartridge RAM (sb_out.c): kind, text"""
    m = gb.p.memory; a = 0xB714; out = []
    while a < 0xBEF0 and m[15, a] <= 4:                      # (0xFF: nothing has been written there)
        n = m[15, a + 3] | m[15, a + 4] << 8; out.append((['ok', 'info', 'warning', 'error', 'goal'][m[15, a]], bytes(m[15, a + 5:a + 5 + n] if n else []).decode('utf8', 'replace'))); a += 5 + n + 1
    return out
def check_file(gb, name, wait=2000000):
    F.pick(gb, '* ' + name); gb.tick(200)
    for a in range(0xB714, 0xBF00): gb.p.memory[15, a] = 0xFF
    gb.press('start', 60); F.pick(gb, 'Check file'); n = 0
    while not (gb.has('All good') or gb.has('rrors')) and n < wait: gb.tick(60); n += 60
    r = gb.has('All good'), n, messages(gb); gb.press('start', 60); F.pick(gb, 'Close'); gb.tick(60); return r
squeeze = lambda s: re.sub(r'\s+', '', s)
if __name__ == '__main__':
    gb = F.sandbox(); ok = True
    for name, path in SF.EXAMPLES + SF.LEVELS:
        lv = (name, path) in SF.LEVELS
        if (name not in sys.argv[1:] and not (lv and 'Levels' in sys.argv[1:])) if sys.argv[1:] else lv: continue
        if lv: F.pick(gb, '> Levels/')
        good, n, ms = check_file(gb, name); ref = run.session().run(SF.source(path))
        want = [(k, squeeze(t)) for k, t in ref][-len(ms):]; got = [(k, squeeze(t)) for k, t in ms]
        c = [k for k, _ in want] == [k for k, _ in got] and good == all(k != 'error' for k, _ in want); ok = ok and c
        if lv: gb.press('b', 60)
        print('PASS' if c else 'FAIL', name, '%d s' % (n // 60), '' if c else (want, got), flush=True)
    print('ALL OK' if ok else 'FAILURES')
