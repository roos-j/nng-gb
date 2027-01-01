"""Every file has its own settings, and a new game begins with a clean slate: in a file that was erased it is the same, byte for byte, as in a new cartridge; nothing of the old file is left."""
from tests.gb_migrate import *
from tests.saves import Rec, Sv
from tests.drive2 import sym
ok = True
def check(name, c, x=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x, flush=True)
def sel(gb, slot):
    gb = picker(gb); [gb.press('down', 20) for _ in range(slot)]; return gb
opts = lambda gb: gb.p.memory[sym('opts')] & 15
glob = lambda gb: list(gb.p.memory[0, 0xA000:0xA004])
def settings(gb, *which):
    """from the map: the menu, the settings, these lines turned, back"""
    gb.press('start', 60); [gb.press('down', 12) for _ in range(4)]; gb.press('a', 200)
    for k in range(4):
        if k in which: gb.press('right', 60)
        gb.press('down', 20)
    gb.press('b', 300)
def quit_(gb): return machine(ram=ram(gb))
def new(gb, slot, was=True):
    """a new game in this file, with the name that is offered first"""
    gb = sel(gb, slot)
    if was: gb.press('select', 60); gb.press('select', 90)
    gb.press('a', 60); gb.press('a', 30); gb.press('start', 1200); return gb
def everything(gb, slot):
    m = gb.p.memory; r = Rec(gb, slot); return r.all(), bytes(m[sym('sv'):sym('sv') + 9 + 103 + 40])
done = [100] * 40 + [0] * 63
files = [ngbg('ONE', done, [10] * 40 + [0] * 63, 1, 1, 0, 0xFFF), ngbg('TWO', done, [10] * 40 + [0] * 63, 1, 1, 0, 0xFFF)]
gb = sel(machine(files), 0); gb.press('a', 700); check('no setting yet', opts(gb) == 0, opts(gb))
settings(gb, 0, 1, 2, 3); check('all four changed', opts(gb) == 15 and Rec(gb)[20] == 0x80 | 13, (opts(gb), Rec(gb)[20]))
gb = quit_(gb); picker(gb); check('the title and the files: those of the file played last, but for the font', opts(gb) == 13, opts(gb))
gb = sel(gb, 1); gb.press('a', 700); check('the other file has its own', opts(gb) == 0 and Rec(gb, 1)[20] == 0x80 and glob(gb) == [79, 80, 0, 255], (opts(gb), glob(gb)))
settings(gb, 2); check('  and keeps them', opts(gb) == 4)
gb = quit_(gb); gb = sel(gb, 0); gb.press('a', 700); check('the first one still has all four', opts(gb) == 15, opts(gb)); both = gb
# erased
gb = sel(quit_(both), 0); gb.press('select', 60); gb.press('select', 90); m = gb.p.memory
check('erased: nothing is left in the cartridge', not any(m[9, 0xB000:0xB000 + 1360]) and not any(m[0, 0xA010:0xA110]) and not any(m[0, 0xA480:0xA500]))
check('  the other file is as it was', Rec(gb, 1).good() and Rec(gb, 1).name == 'TWO' and Rec(gb, 1)[20] == 0x84, Rec(gb, 1)[20])
check('  its settings are gone, too', opts(gb) == 0 and glob(gb) == [79, 80, 0, 255], (opts(gb), glob(gb)))
fresh = new(machine(), 0, False); want = everything(fresh, 0); check('a new cartridge, a new game', opts(fresh) == 0 and Rec(fresh).good() and want[0][20] == 0x80, fresh.hud())
gb = new(quit_(both), 0); got = everything(gb, 0); check('a new game in the erased file is the same', got == want and opts(gb) == 0 and gb.hud() == fresh.hud(), ([(i, a, b) for i, (a, b) in enumerate(zip(got[0], want[0])) if a != b], opts(gb), gb.hud()))
gb = new(quit_(both), 2, False); check('a new game beside a file with settings', opts(gb) == 0 and everything(gb, 2)[0] == want[0], opts(gb)); gb = sel(quit_(gb), 0); gb.press('a', 700); check('  which keeps them', opts(gb) == 15, opts(gb))
# the file that is erased is not the one played last
gb = sel(quit_(both), 1); gb.press('select', 60); gb.press('select', 90); check('another file erased: the settings stay', opts(gb) == 13 and not any(gb.p.memory[9, 0xB000 + 1360:0xB000 + 2720]), opts(gb))
print('ALL OK' if ok else 'FAILED')
