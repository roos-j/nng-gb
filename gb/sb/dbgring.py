import re, sys
from pyboy import PyBoy
from gbdec import Dec
syms = dict((n, int(a, 16)) for n, a in re.findall(r'DEF (_\w+) 0x([0-9A-Fa-f]+)', open('sbtest3.noi').read()))
p = PyBoy('sbtest3.gb', window='null', sound_emulated=False); p.set_emulation_speed(0)
thr = int(sys.argv[1], 16)
done = [False]
def dump():
    d = Dec(p)
    ring, di = syms['_dbg_ring'], syms['_dbg_i']
    i = p.memory[di]
    for k in range(64):
        j = (i + k) & 63
        o = ring + 5 * j
        c = p.memory[o]; a = p.memory[o+1] | p.memory[o+2] << 8; b = p.memory[o+3] | p.memory[o+4] << 8
        if k >= 64 - int(sys.argv[2]): print(c, d.show(a), ' =?= ', d.show(b))
def cb(ctx):
    if not done[0] and p.register_file.SP < thr:
        done[0] = True; dump()
hk = syms['_sb_rd']
p.hook_register(0, hk, cb, None)
for f in range(20000):
    p.tick()
    if done[0]: break
