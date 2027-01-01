"""Timeline of a wait: the frame (and cycle) at which chosen functions are entered. gb_prof.py boot|world|level|play"""
import sys, re; from tools.paths import ROOT
what = sys.argv[1]; sys.argv = sys.argv[:1]
from tests import gb_timing as G
syms = {}
for a, n in re.findall(r'([0-9A-F]{8})  _(\w+)', open(G.MAP).read()): syms.setdefault(n, int(a, 16))
done = [1] * G.N; done[62] = 0
gb = G.boot(done, 6, 10); log = []; fr = [0]
def add(n):
    k = n[:8]
    if k in syms: a = syms[k]; gb.p.hook_register(a >> 16, a & 0xFFFF, lambda c: log.append((fr[0], gb.p.memory[0xFF44], c)), n)
    else: print('no', n)
def run(cond, lim=600):
    fr[0] = 0; log.clear()
    while not cond() and fr[0] < lim: gb.tick(1); fr[0] += 1
    out = []; 
    for f, ly, n in log:
        if out and out[-1][2] == n: out[-1][3] += 1
        else: out.append([f, ly, n, 1])
    for f, ly, n, c in out[:80]: print(f'{f:4}.{ly:<4}{n} x{c}')
    print(fr[0], 'frames')
for n in ['ui_main','gfx_font','gfx_hero','split_init','slot_read','slot_write_to','title_screen_b','file_select_b','gfx_base','far_copy','lm_place','lm_load_at','music','jingle','hud','split_set','vw_forget','text_mode_b','flush','play_level','build_state_view','draw_state_area','render_to','fit_title','start_level_state','warn_missing_b','goal_sorted_vars','vw_row','level_style','coin_screen_b']: add(n)
if what == 'boot': run(lambda: gb.has('PRESS START'))
else:
    gb.tick(200); gb.press('start', 60); gb.p.button('a', 3)
    if what == 'world': run(lambda: G.on_map(gb))
    else:
        gb.tick(700); gb.p.button('a', 3)
        if what == 'level': G.until(gb, lambda: G.off_map(gb)); run(lambda: G.on_map(gb))
        else:
            gb.tick(400); gb.p.button('a', 3)
            run(lambda: gb.has('A:tactic'))
