import os
import sys; from paths import ROOT
from pyboy import PyBoy
from tests import drive2; from src.reference.engine import replay as RP
from tests.drive2 import GB, Player, GB_TACTICS, cursor_row, nav_to_world

AWAY_SMALL = sum(int(__import__('re').search(rf'#define {n} (\d+)', open(ROOT + '/src/gb/generated/data.h').read())[1]) for n in ('NLEMMAS', 'NTACTICS', 'NWORLDS'))      # as in src/gb/save.h
def gb_with_progress(upto):
    gb = GB.__new__(GB)
    gb.p = PyBoy(__import__('os').environ.get('NNG_ROM',ROOT + '/src/gb/nng4.gb'), window='null', sound_emulated=False)
    gb.p.set_emulation_speed(0)
    m = gb.p.memory
    w = RP.LEVELS[upto]['world']; k = RP.LEVELS[upto]['wkey'], RP.LEVELS[upto]['num']
    drive2.CUR_WORLD[0] = w; drive2.LT_THERE[0] = k[0] == 'LessOrEqual' and k[1] >= 12; drive2.FACT_THERE[0] = k[0] == 'Divisibility' and k[1] >= 11
    first = [i for i, l in enumerate(RP.LEVELS) if l['world'] == w][0]
    name = [ord(c) for c in 'TEST'] + [0] * 5
    N = len(RP.LEVELS)
    done = [0 if i == upto else 1 for i in range(N)]
    data = [ord(c) for c in 'NGBG'] + name + done + [5] * N + [0xFF, 0x0F] + [w, upto - first] + [0xFF, 0x8F, 0, 0] + [int(os.environ.get('SHOP', '0'), 0) & 255, int(os.environ.get('SHOP', '0'), 0) >> 8] + [0] * 23
    for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
    o = int(os.environ.get('OPTS', '0'))           # the settings: 1 no music, 2 small font (the driver cannot read it), 4 no animations
    for i, b in enumerate((79, 80, o, 255 - o)): m[0, 0xA000 + i] = b
    if o & 2: k = AWAY_SMALL - 32; m[0, 0xA480 + 6 + N + k // 8] = 1 << (k % 8)        # the small font belongs to the file
    gb.tick(90)
    return gb

def walk_to(gb, n):
    """inside a world: from the door to level n, running (the direction twice)"""
    for _ in range(3 * n + 3):
        if gb.hud()[0].startswith(f'{n} '): return
        gb.press('right', 8); gb.press('right', 70)
def goto_level(gb, idx):
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60)
    gb.press('a', 40)          # file 1 -> world map
    gb.tick(420)
    gb.press('a', 60)          # enter world -> level map, by the door
    gb.tick(300)
    walk_to(gb, idx - [i for i, l in enumerate(RP.LEVELS) if l['world'] == RP.LEVELS[idx]['world']][0] + 1)
    gb.press('a', 40)          # play ("let's go!" pose, then the level)
    gb.tick(120)

def play_partial(gb, idx, nact):
    R = RP.Replay(idx); avail = [t for t in GB_TACTICS if t in R.tacs]
    gb.press('a', 12)
    P = Player(gb); P.level_start()
    Rf, _ = RP.run_level(idx)
    for act0 in Rf.actions[:nact]:
        P.do(act0[:-1], avail, act0[-1], None)
    return Rf

NCMP = 0
def gb_avail(idx):
    # the test save has every level but idx done, so every tactic is unlocked (and usable everywhere)
    return [t for t in GB_TACTICS if (t == 'rfl' or t in RP.TAC_INTRO) and t not in RP.HIDDEN_TACTICS]
def screen_items(gb):
    for _ in range(12): gb.press('up', 8)     # scroll to the top of the proof state
    gb.tick(30)
    rows = gb.text()[1:13]
    items = []
    for r in rows:
        if r.startswith('──'): break          # the step list starts below the context
        r2 = r[:19] if r.endswith(('↑', '↓')) else r
        if r2.startswith('  ') and items: items[-1] += r2[2:].rstrip()
        elif r2.strip(): items.append(r2.rstrip())
    return items

def truncated(got, exp):
    # state view taller than the screen: compare the visible prefix only
    return len(got) >= 1 and all(g == e or e.startswith(g) for g, e in zip(got, exp))

def test_level(idx, shot=None):
    flt = RP.LEVELS[idx]['title'] == "Fermat's Last Theorem"
    if flt: os.environ['SHOP'] = '0x40'       # FLT: only the claude tactic proves it
    gb = gb_with_progress(idx)
    if flt: os.environ['SHOP'] = '0'
    drive2.CUR_WORLD[0] = RP.LEVELS[idx]['world']
    goto_level(gb, idx)
    avail = gb_avail(idx)
    assert gb.has('A:tactic'), gb.text()
    P = Player(gb); P.level_start()
    Rf, _ = RP.run_level(idx)
    for n, act0 in enumerate(Rf.actions):
        if flt and act0[0] == 'xyzzy':
            P.do(act0[:-1], avail, act0[-1], None); gb.tick(60)          # the secret spell no longer works here
            if gb.has('LEVEL CLEAR'): return False, 'xyzzy proved FLT'
            gb.press('b', 30); P.tac_cur = 0            # the final A of the spell opened the tactic menu
            P.choose_tactic(avail + ['claude'], 'claude'); gb.tick(60)
            continue
        P.do(act0[:-1], avail, act0[-1], None)
        for _ in range(80):
            if gb.has('LEVEL CLEAR') or gb.has('A:tactic'): break
            gb.tick(5)
        if gb.has('LEVEL CLEAR'): break
        msg = gb.text()[14].strip()
        if not gb.has('A:tactic') or (msg and msg != 'Undone.'):
            return False, f'action {n} {act0[:-1]}: ' + '\n'.join(gb.text())
        if Rf.post.get(n) is not None:
            global NCMP; NCMP += 1
            got = [x.replace(' ', '') for x in screen_items(gb)]; exp = [x.replace(' ', '').replace('∣', '|') for x in Rf.post[n]]
            if got != exp and not truncated(got, exp):
                return False, f'state mismatch after action {n} {act0[:-1]}:\n GB: {got}\n PY: {exp}'
    gb.tick(30)
    if os.environ.get('SHOWCLEAR'): gb.tick(400); gb.show()
    if shot: gb.shot(shot)
    ok = gb.has('LEVEL CLEAR')
    return ok, '' if ok else '\n'.join(gb.text())

if __name__ == '__main__':
    lv = [int(x) for x in sys.argv[1:]] or range(len(RP.LEVELS))
    bad = []
    for i in lv:
        ok, info = test_level(i)
        print(i, RP.LEVELS[i]['wkey'], RP.LEVELS[i]['num'], 'OK' if ok else 'FAIL', flush=True)
        if not ok: print(info); bad.append(i)
    print('failures:', bad, 'state comparisons:', NCMP)
