"""Interrupts at the worst moment. PyBoy always has the same timing, a real Game Boy or another emulator has its own: so the interrupt is sent on purpose
1. between the two halves of an address that the interrupts read (title_tab, vw_next), in every place that writes one, and when the kind of raster table changes
2. between reading bar_at and writing bar_end (results.c)
3. at random places while levels are entered and played: seconds as the argument, default 60. NNG_ROM: another ROM (with the same map file)"""
import sys, os, io, random, time; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
ROM = os.environ.get('NNG_ROM', '/home/claude/nng2/gb/nng4.gb'); MAP = '/home/claude/nng2/gb/nng4.map'; d = open(ROM, 'rb').read(); ok = True
S = {n: drive2.sym(n) for n in ('title_ta', 'vw_next', 'split_on', 'bar_at', 'bar_end', 'sys_time', 'snd_lock')}
lohi = lambda a: bytes([a & 255, a >> 8])
def find(p): return [(i >> 14, (0x4000 if i >> 14 else 0) + (i & 0x3FFF)) for i in range(len(d)) if d.startswith(p, i)]
def check(name, good, info=''):
    global ok; ok = ok and good; print('PASS' if good else 'FAIL', name, '' if good else info, flush=True)
# the first half of an address written: ld (nn),a, or ld hl,#nn .. ld (hl+),a
half = []
for n in ('title_ta', 'vw_next'):
    half += [(b, a + 3) for b, a in find(b'\xEA' + lohi(S[n]))]
    for b, a in find(b'\x21' + lohi(S[n])):
        o = (b << 14 | a & 0x3FFF) + 3; k = d.find(b'\x22', o, o + 6)
        if k >= 0: half.append((b, a + 4 + k - o))
lyc = [(b, a + 2) for b, a in find(b'\xE0\x45') if b]
def alive(gb):
    """the pictures go on (while a map is loaded the display is off for a moment)"""
    m = gb.p.memory
    for _ in range(40):
        t = m[S['sys_time']]; gb.p.tick(3, False)
        if m[0xFF40] & 0x80 and m[S['sys_time']] != t: return True
    return False
def door(i):
    gb = gb_with_progress(i)
    for _ in range(8):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 40); gb.tick(420); gb.press('a', 60); gb.tick(300); walk_to(gb, RP.LEVELS[i]['num']); return gb
def strike(gb, places, flag, name, act, most=60):
    """act once for every time one of the places is reached, with the interrupt just there"""
    f = io.BytesIO(); gb.p.save_state(f); m = gb.p.memory; c = [0, 0]; bad = []
    def h(_):
        c[0] += 1
        if c[0] == c[1]: m[0xFF0F] = m[0xFF0F] | flag
    for b, a in places: gb.p.hook_register(b, a, h, None)
    act(gb); n = min(c[0], most)
    for k in range(1, n + 1):
        gb.p.load_state(io.BytesIO(f.getvalue())); c[:] = [0, k]; act(gb)
        if not alive(gb): bad.append(k)
    check(f'{name}: {n} places in time', n > 0 and not bad, f'frozen at {bad[:8]}...')
    for b, a in places: gb.p.hook_deregister(b, a)
    gb.p.load_state(io.BytesIO(f.getvalue()))
if __name__ == '__main__':
    gb = GB.__new__(GB); gb.p = PyBoy(ROM, window='null', sound_emulated=False); gb.p.set_emulation_speed(0); gb.tick(20)
    strike(gb, half, 1, 'the title', lambda g: g.tick(90)); gb.tick(300)
    def files(g): g.press('start', 60); g.press('start', 160)
    strike(gb, half, 1, 'to the files', files, 120)
    for i in (8, 9, 40):
        gb = door(i)
        def enter(g): g.p.button('a', 5); g.tick(330)
        strike(gb, half, 1, f'into level {i}', enter); strike(gb, lyc, 2, f'into level {i}, the raster', enter)
    # the results: the bar is stopped while it grows
    os.environ['SHOP'] = '0x7F'; i = 9; drive2.CUR_WORLD[0] = 1; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); m = gb.p.memory
    P.choose_tactic(gb_avail(i) + ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?', 'claude'], 'claude')
    t = 0
    while m[S['bar_at']] == m[S['bar_end']] and t < 900: gb.p.tick(1, False); t += 1
    gb.tick(20); grown = m[S['bar_at']] < m[S['bar_end']]
    once = []; stop = [(b, a + 3) for b, a in find(b'\xFA' + lohi(S['bar_at']) + b'\xEA' + lohi(S['bar_end']))]
    for b, a in stop: gb.p.hook_register(b, a, lambda _: (m.__setitem__(0xFF0F, m[0xFF0F] | 1) if not once else 0, once.append((m[S['bar_at']], m[S['bar_end']]))), None)
    gb.p.button('a', 4); gb.tick(60); x = m[S['bar_at']], m[S['bar_end']]; gb.tick(20); check('the results are stopped while the bar grows', grown and len(stop) == 1 and once and once[0][0] < once[0][1] and m[S['bar_at']] == x[0] and x[0] in (x[1], x[1] + 1), (grown, stop, once[:3], x, m[S['bar_at']]))
    # anywhere
    R = random.Random(int(os.environ.get('SEED', '1'))); hits = [0]; where = []; end = time.time() + float(sys.argv[1] if len(sys.argv) > 1 else 60); n = bad = 0
    import re; syms = [(int(a[:4], 16), int(a[4:], 16)) for a in re.findall(r'\s([0-9A-F]{8})\s+_[a-z]\w+', open(MAP).read())]
    syms = sorted({(b, a) for b, a in syms if 0x150 < a < 0x8000 and (b == 0) == (a < 0x4000) and b < 45 and d[(b << 14 | a & 0x3FFF) if b else a] in (0xE8, 0xC5, 0xD5, 0x3B, 0xF8, 0x21, 0xFA, 0xF5, 0x4F, 0x5F, 0x57, 0x47)})
    while time.time() < end:
        i = R.choice([k for k in range(len(RP.LEVELS)) if k < 40]); os.environ['OPTS'] = str(R.choice([0, 0, 2])); gb = door(i); m = gb.p.memory; f = io.BytesIO(); gb.p.save_state(f); crash = []; p = [0]
        gb.p.hook_register(0, 0x38, lambda _: crash.append(1), None)
        def h(_):                                                  # once in every try, and only what could happen: the screen refresh, with the display on
            p[0] -= 1
            if p[0] <= 0 and m[0xFF40] & 0x80 and not m[S['snd_lock']]: p[0] = 1 << 30; m[0xFF0F] = m[0xFF0F] | 1; hits[0] += 1; where[:] = [hex(gb.p.register_file.PC), m[0xFF90], m[0xFF44], hex(m[0xFFFF])]
        for b, a in R.sample(syms, 40): gb.p.hook_register(b, a, h, None)
        for _ in range(12):
            gb.p.load_state(io.BytesIO(f.getvalue())); p[0] = R.randrange(1, 400); log = []; gb.p.button('a', 5); gb.p.tick(R.randrange(20, 300), False)
            for _ in range(R.randrange(0, 25)): k = R.choice(('a', 'a', 'b', 'select', 'start', 'up', 'down', 'left', 'right')); gb.p.button(k, 4); w = R.randrange(5, 50); gb.p.tick(w, False); log.append((k, w))
            p[0] = 1 << 30; gb.p.tick(30, False); n += 1
            if crash or not alive(gb): bad += 1; print('  level', i, 'crash' if crash else 'frozen', 'interrupt at', where, 'LCDC', hex(m[0xFF40]), 'IE', hex(m[0xFFFF]), 'split_on', m[S['split_on']], 'then', log); break
        gb.p.stop(save=False)
    check(f'interrupts at random places, {n} times, {hits[0]} hit', not bad and n > 0, bad)
    print('ALL OK' if ok else 'SOME FAILED')
