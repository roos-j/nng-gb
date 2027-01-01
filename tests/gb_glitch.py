"""No flashes when the screen changes. Maps and text read the same cells through different halves of the tile memory (LCDC bit 4),
so a map that is still visible when the mode changes shows as letters, and the other way round. Checked in every frame of
every change of screen. usage: python3 -m tests.gb_glitch"""
import sys; from paths import ROOT
from tests import gb_maps as G; from src.reference.engine import replay as RP
from tests.debug_at import *
N = len(RP.LEVELS); ok = True
def go(gb, name, key, frames=260, hold=6):
    global ok; bad = []; m = gb.p.memory; gb.p.button_press(key); state = lambda: (m[0xFF40] & 0x10, bytes(m[0x9800:0x9C00]))
    seen = state()                                                 # as last properly visible
    for f in range(frames):
        if f == hold: gb.p.button_release(key)
        gb.p.tick(1, True); now = state()
        if not (m[0xFF47] and m[0xFF40] & 0x80) or m[drive2.VW['split_on']] == 3: continue      # (3: a level's first screen comes in, in the text's half all along)
        if now[1] == seen[1] and now[0] != seen[0]: bad.append(f)
        else: seen = now
    ok = ok and not bad; print(('FAIL ' if bad else 'PASS ') + name + (f': {len(bad)} frames, from {bad[0]}' if bad else ''), flush=True)
def map_boot(done=None, last=255): 
    gb = G.boot(done or [1] * N, last_world=last); gb.tick(60); return gb
if __name__ == '__main__':
    gb = map_boot(); go(gb, 'into the house', 'a'); go(gb, 'out of the house', 'b')
    gb.press('a', 260)
    go(gb, 'out by the door', 'down')
    gb = map_boot(); gb.press('a', 260)
    # the library
    for k, n in (('left', 40), ('up', 70)):
        gb.p.button_press(k); gb.tick(n); gb.p.button_release(k); gb.tick(5)
    for _ in range(30):
        if 'library' in gb.hud()[0]: break
        gb.p.button_press('left'); gb.tick(2); gb.p.button_release('left'); gb.p.button_press('up'); gb.tick(12); gb.p.button_release('up'); gb.tick(20)
    go(gb, 'library to hall', 'b')
    gb = map_boot(); gb.press('right', 200); gb.press('up', 200); gb.press('left', 200)
    go(gb, 'into the shop', 'a'); go(gb, 'Alfons ends', 'b'); go(gb, 'tactic doc', 'select'); go(gb, 'back from the doc', 'b'); go(gb, 'out of the shop', 'b')
    go(gb, 'map menu', 'start'); go(gb, 'menu back', 'b')
    gb = map_boot(last=0); go(gb, 'into a world', 'a', 420); go(gb, 'world intro', 'select'); go(gb, 'intro back', 'b'); go(gb, 'world menu', 'start'); go(gb, 'menu back', 'b')
    gb.press('right', 160); go(gb, 'into a level', 'a', 400); go(gb, 'level text', 'a'); gb.press('b', 60); go(gb, 'level menu', 'start'); go(gb, 'level menu, back', 'b')
    gb = map_boot(last=0); gb.press('a', 400); go(gb, 'talk', 'a'); gb.press('b', 100); go(gb, 'out of a world', 'b', 400)
    os.environ['SHOP'] = '0x7F'
    i = 12; drive2.CUR_WORLD[0] = 1; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); P.choose_tactic(gb_avail(i) + ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?', 'claude'], 'claude')
    gb.tick(500); go(gb, 'end screen to the medal', 'a'); go(gb, 'medal to the island', 'a', 400)
    i = 9; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); P.choose_tactic(gb_avail(i) + ['exfalso', 'norm_num', 'repeat_rw', 'ring', 'exact?', 'apply?', 'claude'], 'claude')
    gb.tick(500); go(gb, 'end screen to the world', 'a', 400)
    # the results are drawn into the font's tiles: back in the world the letters must be whole again
    gb = map_boot(last=1); gb.press('a', 400); gb.press('right', 160); m = gb.p.memory
    letters = lambda: [bytes(m[0x9000 + 16 * c:0x9010 + 16 * c]) for c in map(ord, 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_/:-')]
    before = letters(); gb.press('a', 400); P = Player(gb); P.level_start()
    for x in RP.run_level(8)[0].actions: P.do(x[:-1], gb_avail(8), x[-1], None)
    gb.tick(600); check = gb.has('PERFECT!'); gb.press('a', 400); good = check and letters() == before; ok = ok and good
    print(('PASS ' if good else 'FAIL ') + 'the letters after the end screen', flush=True)
    print('ALL OK' if ok else 'SOME FAILED')
