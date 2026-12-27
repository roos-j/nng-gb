"""The title screen, frame by frame against the picture that gen_title.py's data describe: every strip in its place, no frame dropped, whatever the music does."""
import sys; sys.path.insert(0, '/home/claude/nng2')
import numpy as np
from debug_at import *
import gen_title as G
ok = True
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x, flush=True)
px = {v: np.frombuffer(k, np.int8).reshape(8, 8) for k, v in G.tiles.items()}
pic = lambda m: np.vstack([np.hstack([px[c] for c in r]) for r in m])
BANK, EDGE, BAR, CODE = pic(G.bk), pic(G.edge), pic([G.bar]), pic(G.code); CODE = np.vstack([CODE, CODE, CODE]); EDGE = np.hstack([EDGE] * 3)
spr = {v: np.frombuffer(k, np.int8).reshape(16, 8) for k, v in G.spr.items()}
def want(t):
    f = G.frames[min(t, G.FIRST - 1)]; h = f[0]; y = np.arange(144); p = np.empty((144, 160), np.int8); s = t % (G.LINES * 8)
    p[:] = CODE[s:s + 144]
    a = max(h - G.EDGE, 0); p[:a] = BANK[72 - a:72]; n = h - a; p[a:h] = EDGE[G.EDGE - n:G.EDGE, t // 2 % 128:][:, :160]
    p[135] = 3; k = t - G.FIRST; p[136:] = BAR if k >= 0 and not k // 32 & 1 else 3
    o = [f[2 + 3 * i:5 + 3 * i] for i in range(f[1])]
    for i, (Y, X, c) in sorted(enumerate(o), key=lambda q: (q[1][1], q[0]), reverse=True):             # the leftmost in front
        for r in range(16):
            for q in range(8):
                v = spr[c // 2][r, q]
                if v and 0 <= Y - 16 + r < 144 and 0 <= X - 8 + q < 160: p[Y - 16 + r, X - 8 + q] = (0, 0, 2, 3)[v]
    return p
gb = GB.__new__(GB); gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
def frame(): gb.p.tick(1, True); return 3 - np.digitize(gb.p.screen.ndarray[:, :, 0], [42, 127, 212])
for _ in range(400):
    a = frame()
    if (a != want(0)).mean() < .01: break
bad = []; t = 0; N = int(sys.argv[1]) if len(sys.argv) > 1 else 2000
for t in range(1, N):
    a = frame(); w = want(t); d = a != w; a = max(G.frames[min(t, G.FIRST - 1)][0] - G.DEEP, -99); d[:max(a + 8, 0), 120:] = False      # (the build number)
    if d.any(): bad.append((t, int(d.sum()), int(np.where(d.any(1))[0][0]), int(np.where(d.any(1))[0][-1])))
check(f'{N} frames as they should be', not bad, (len(bad), bad[:8]))
# START during the film: on to the finished title; the next one goes on
g2 = GB.__new__(GB); g2.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); g2.p.set_emulation_speed(0); g0, gb = gb, g2
for _ in range(400):
    a = frame()
    if (a != want(0)).mean() < .01: break
for _ in range(60): a = frame()
gb.p.button('start', 3); [frame() for _ in range(6)]; a = frame(); w = want(G.FIRST)
check('START during the film: the finished title and PRESS START', (a[:72, :120] == w[:72, :120]).all() and (a[136:] == w[136:]).all(), (a[:72, :120] != w[:72, :120]).sum()); gb.tick(60); check('  and it waits there', not gb.has('PICK A FILE'))
gb.press('a', 60); check('  the next press leads to the files', gb.has('PICK A FILE')); gb = g0
from PIL import Image
gb.shot('/tmp/title1.png')
gb.press('start', 60); check('START leads to the files', gb.has('PICK A FILE'), gb.text()); gb.shot('/tmp/title2.png')
print('ALL OK' if ok else 'SOME FAILED')
