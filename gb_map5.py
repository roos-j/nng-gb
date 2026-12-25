"""World map: shop building, automatic unlocking, perfect marks; claude in the shop."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from pyboy import PyBoy
import replay as RP
from drive2 import GB

def boot(done, shop=0, last_world=255, spent=0):
    gb = GB.__new__(GB)
    gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    m = gb.p.memory
    N = len(RP.LEVELS)
    data = [ord(c) for c in 'NGB8'] + [ord(c) for c in 'MAP'] + [0] * 6 + done + [5] * N + [0xFF, 0x0F, last_world, 0, 0, 0, spent & 255, spent >> 8, shop] + [0] * 24
    for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 40); gb.tick(700)
    return gb

ok = True
def check(name, c, gb):
    global ok
    print(('PASS ' if c else 'FAIL ') + name)
    if not c: ok = False; print('\n'.join(gb.text())); print(gb.hud())

N = len(RP.LEVELS)
FLT = [i for i, l in enumerate(RP.LEVELS) if l['title'] == "Fermat's Last Theorem"][0]
# Tutorial perfect, Addition done (not perfect)
done = [2 if l['world'] == 0 else 1 if l['world'] == 1 else 0 for l in RP.LEVELS]
gb = boot(done)
gb.shot('/home/claude/nng2/shots/map_home.png')
check('HUD at home', 'Home of MAP' in gb.hud()[0], gb)
gb.press('right', 200); gb.press('up', 200); gb.press('left', 200)
check('the shop, up the avenue', 'Tactic shop' in gb.hud()[0], gb)
gb.shot('/home/claude/nng2/shots/map_shop.png')
gb.press('a', 120)
check('shop opens from the map', gb.has('Tactic shop') and gb.has('Alfons'), gb)
gb.settle(); gb.press('b', 60)                    # (Alfons)
gb.press('up', 20)
check('only the next tactics are listed, claude is not', any('►contradiction' in r for r in gb.text()) and gb.has('A:ask') and not gb.has('claude'), gb)
gb.shot('/home/claude/nng2/shots/shop_claude.png')
gb.press('b', 400)
check('back on the map', 'Tactic shop' in gb.hud()[0], gb)
# back down the avenue, to the Tutorial
gb.press('right', 200); gb.press('down', 200); gb.press('right', 200)
gb.shot('/home/claude/nng2/shots/map_tut_perfect.png')
gb.press('a', 400)
gb.shot('/home/claude/nng2/shots/lm_tut_perfect.png')
while gb.p.memory[0xFF4A] != 120: gb.press('b', 60)      # the greeting
gb.press('right', 300)
check('level HUD shows the badge of a perfect level', gb.hud()[1][0] == chr(29), gb)
# all levels but FLT done -> claude for sale
done2 = [1] * N; done2[FLT] = 0
gb = boot(done2, last_world=255)
gb.press('right', 200); gb.press('up', 200); gb.press('left', 200); gb.press('a', 120); gb.settle(); gb.press('b', 60)
gb.press('up', 20)
check('claude for sale (999)', gb.has('999') and gb.has('A:buy'), gb)
print('ALL OK' if ok else 'SOME FAILED')
