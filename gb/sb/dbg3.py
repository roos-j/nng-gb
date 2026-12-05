import re, sys
from pyboy import PyBoy
mp = open(sys.argv[1] if len(sys.argv) > 1 else 'sbtest3.map').read()
syms = sorted((int(a, 16), n) for a, n in re.findall(r'([0-9A-F]{8})  (_\w+)', mp))
def sym(bank, pc):
    best = None
    for a, n in syms:
        b = a >> 16; o = a & 0xFFFF
        if pc < 0x4000: 
            if b == 0 and o <= pc: best = (o, n)
        elif b == bank and o <= pc: best = (o, n)
    return '%s+%x' % (best[1], pc - best[0]) if best else '?'
p = PyBoy(sys.argv[2] if len(sys.argv) > 2 else 'sbtest3.gb', window='null', sound_emulated=False); p.set_emulation_speed(0)
nf = int(sys.argv[3]) if len(sys.argv) > 3 else 5000
for f in range(nf): p.tick()
from collections import Counter
c = Counter()
for i in range(300):
    p.tick()
    r = p.register_file
    bank = p.memory[0x2000] if False else None
    c[(r.PC, r.SP)] += 1
for (pc, sp), n in c.most_common(8):
    print(hex(pc), hex(sp), n)
