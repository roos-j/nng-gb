"""How a level begins: after the sweep the title and the context drop in, and no picture on the way is a stray one (the font on black, when the music began and
the first lines of the picture were missed)."""
import sys; from paths import ROOT
from pyboy import PyBoy
from tests.drive2 import GB, sym
from src.reference.engine import replay as RP
N = len(RP.LEVELS); W = [l['world'] for l in RP.LEVELS]; ok = True
def at_level(w, lv):
    gb = GB.__new__(GB); gb.p = PyBoy(ROOT + '/src/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    done = [100 if W[i] != w or i < W.index(w) + lv else 0 for i in range(N)]
    for i, b in enumerate([ord(c) for c in 'NGBGENTER'] + [0] * 4 + done + [5 if x else 0 for x in done] + [0xFF, 0x0F, w, max(lv - 1, 0), 0xFF, 0xFF, 0, 0, 0, 0] + [0] * 23): m[0, 0xA010 + i] = b
    for i, b in enumerate((79, 80, 4, 251)): m[0, 0xA000 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 540); gb.press('a', 500)
    for _ in range(14):
        if gb.hud()[0].startswith(f'{lv + 1} '): break
        gb.press('right', 160)
    m[sym('opts')] = 0; return gb
for w, lv in ((1, 2), (0, 7), (10, 8), (3, 4), (4, 10), (6, 6), (8, 2), (9, 11), (2, 8)):
    gb = at_level(w, lv); gb.p.button('a', delay=3); F = []
    for _ in range(260): gb.p.tick(1, True); F.append(gb.p.screen.ndarray[:, :, 0].copy())
    stray = [k for k in range(1, len(F) - 1) if (F[k] != F[k - 1]).mean() > .25 and (F[k] != F[k + 1]).mean() > .25 and (F[k - 1] != F[k + 1]).mean() < .12]
    c = gb.has('A:tactic') and not stray; ok &= c; print('PASS' if c else 'FAIL', RP.LEVELS[W.index(w) + lv]['wkey'], lv + 1, stray or '', flush=True); gb.p.stop(save=False)
print('ALL OK' if ok else 'FAILURES')
