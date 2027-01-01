"""Films the scenes of the trailer on the emulator: trailer/clips/*.npz, which make.py puts together. python3 -m trailer.record [NAME ...] (all of them: some minutes)"""
import io, os, re, sys
import numpy as np
from pyboy import PyBoy
from paths import ROOT
from tests.drive2 import GB, GB_TACTICS, Player
from tests.gb_retire import FLT, N, W, upto, win_here
from tests.gb_visit import panel
from tests import gb_folders as F
from src.reference.engine import replay as RP
from src.gb.generate import gen_music
ROM = ROOT + '/src/gb/nng4.gb'; MAP = open(ROOT + '/src/gb/nng4.map').read(); D = ROOT + '/trailer/clips/'
sym = lambda n: int(re.search(rf'([0-9A-F]{{8}})\s+{n}\b', MAP)[1], 16) & 0xFFFF
class Rec(GB):
    """a game of somebody who has done these levels; on: every picture is kept. opts: bit 2 is "no animations" """
    def __init__(s, opts=5, done=(), world=255, level=255, rev=None, met=0x7F, shop=0, save=True):
        s.p = PyBoy(ROM, window='null', sound_emulated=True, sound_volume=100, sound_sample_rate=44100); s.p.set_emulation_speed(0); s.on = False; s.f = []; m = s.p.memory
        if save:
            d = [100 if i in done else 0 for i in range(N)]; r = sum(1 << w for w in range(11) if all(i in done or i == FLT for i in range(N) if W[i] in RP.PREREQ[w])) | 1 if rev is None else rev
            data = [ord(c) for c in 'NGBGJO'] + [0] * 7 + d + [5 if x else 0 for x in d] + [r & 255, r >> 8, world, level, 255, met, 0, 0, shop & 255, shop >> 8] + [0] * 23
            for i, b in enumerate(data): m[0, 0xA010 + i] = b
            for i in range(21 + N): m[0, 0xA480 + i] = 0
        for i, b in enumerate((79, 80, opts, 255 - opts)): m[0, 0xA000 + i] = b
    def tick(s, n=1):
        for _ in range(n):
            s.p.tick(1, True, True)
            if s.on: s.f.append(s.p.screen.ndarray[:, :, 0].copy())
    def enter(s, wait=500):
        s.tick(90)
        for _ in range(12):
            if s.has('PICK A FILE'): break
            s.press('start', 40)
        s.tick(60); s.press('a', 40); s.tick(wait); return s
    def opt(s, o): s.p.memory[sym('_opts')] = o
    def go(s): s.on = True; s.f = []
    def save(s, name): np.savez_compressed(D + name, f=np.array(s.f)); print(name, len(s.f), 'pictures', flush=True); s.on = False
def world(w, lv=0, miss=(), **k):
    """on the circle of level lv + 1 of world w"""
    g = Rec(done=(upto([x for x in range(11) if x != w]) | {i for i in range(N) if W[i] == w and i < W.index(w) + lv and i != FLT}) - set(miss), world=w, level=max(lv - 1, 0), **k).enter(); g.press('a', 500)
    for _ in range(14):
        if g.hud()[0].startswith(f'{lv + 1} '): break
        if g.p.memory[0xFF4A] == 80: g.press('b', 200)
        g.press('right', 160)
    g.opt(1); return g
def title(): g = Rec(opts=0, save=False); g.go(); g.tick(900); g.save('title')
def mul_assoc():
    """the last level of Multiplication World, and its result"""
    g = world(2, 8, shop=1 << 2); g.go(); g.tick(20); g.press('a', 260); P = Player(g); P.level_start(); av = [t for t in GB_TACTICS if t in RP.Replay(21).tacs] + ['repeat']
    for act in RP.run_level(21)[0].actions: P.do(act[:-1], av, act[-1], None); g.tick(6)
    g.tick(700); g.save('mul_assoc')
def count():
    g = Rec(done=upto([x for x in range(11) if x != 4]), world=4).enter(); g.opt(1); g.go(); g.press('a', 420)
    for _ in range(3): g.press('a', 260)
    g.save('count')
def by_chance(g, line, name):
    """he says one of many lines: wait until it is this one"""
    st = io.BytesIO(); g.p.save_state(st)
    for k in range(200):
        for film in (0, 1):
            st.seek(0); g.p.load_state(st); g.tick(k + 1)
            if film: g.go()
            g.press('a', 330)
            if line not in ' '.join(' '.join(panel(g)).split()): break
            if film: g.save(name); return
    raise SystemExit(f'{name}: he does not say it')
def herr_k():
    g = Rec(done=upto(range(11)), rev=0x7FF, met=0x5F).enter()
    for b in ('right', 'up'): g.press(b, 200)
    g.opt(1); g.press('right', 150)
    for _ in range(2): g.press('a', 330); g.press('a', 330); g.press('b', 250)       # the first line of the list never comes at once
    by_chance(g, 'It is possible. But not now.', 'herr_k')
def gregor():
    g = Rec(done=upto([0, 1, 2, 4, 5, 6]), world=6, rev=0x1FF).enter(); g.opt(1); g.press('right', 300)
    for _ in range(2):
        g.press('a', 330)
        for _ in range(4):
            if g.p.memory[0xFF4A] < 120: g.press('a', 250)
    by_chance(g, 'my model had changed', 'gregor')
def shop():
    g = Rec(done=upto(range(7)), rev=0x2FF).enter()
    for b in ('right', 'up', 'left'): g.press(b, 200)
    g.opt(1); g.go(); g.press('a', 500)
    for _ in range(3): g.press('a', 200)
    for _ in range(3): g.press('down', 25)
    g.press('a', 400); g.press('a', 300); g.save('shop')
def sandbox():
    g = Rec(done=upto(range(11)), rev=0xFFF, met=0xFF).enter(300 - 40)
    for b in ('right', 'up', 'right', 'a'): g.press(b, 200)
    g.sandbox = 1; F.pick(g, '* Features'); g.tick(100); g.go()
    for _ in range(40): g.press('down', 6)
    g.press('start', 60); F.pick(g, 'Check file'); g.on = False
    for _ in range(700):
        if g.has('All good'): break
        g.tick(60)
    g.on = True; g.tick(200); g.save('sandbox')
def temple():
    """the last level before it is won, and the clouds draw back from the Temple"""
    g = world(9, 11, miss={i for i in range(N) if W[i] == 10} | {93}, rev=0x3FF); g.go(); win_here(g)
    for _ in range(12): g.tick(120); g.p.button('a', delay=3)
    g.tick(600); g.save('temple')
def music():
    """the title's song by itself, and where in it each picture begins"""
    rom = open(ROM, 'rb').read(); B = 12 * 16384; word = lambda a: rom[B + a - 0x4000] | rom[B + a - 0x3FFF] << 8
    p = PyBoy(ROM, window='null', sound_emulated=True, sound_volume=100, sound_sample_rate=44100); p.set_emulation_speed(0); p.tick(200, False, True); m = p.memory
    def poke(a, v): m[a] = v & 255; m[a + 1] = v >> 8
    k = [s['name'] for s in gen_music.SONGS].index('title'); a = sym('_songs') + 13 * k; poke(sym('_sg'), a); m[sym('_song_now')] = k
    for v in range(4):
        o = word(a + 2 * v); poke(sym('_ord') + 2 * v, o); m[sym('_cnt') + v] = 1
        if o: poke(sym('_vp') + 2 * v, word(o))
    s = []
    for _ in range(56 * 34): p.tick(1, False, True); s.append(p.sound.ndarray.astype(float).mean(1))
    np.savez_compressed(D + 'music', s=np.concatenate(s).astype(np.float32), tl=np.cumsum([0] + [len(x) for x in s])); print('music')
SCENES = (title, mul_assoc, count, herr_k, gregor, shop, sandbox, temple, music)
if __name__ == '__main__':
    os.makedirs(D, exist_ok=True)
    for f in SCENES:
        if len(sys.argv) < 2 or f.__name__ in sys.argv: f()
