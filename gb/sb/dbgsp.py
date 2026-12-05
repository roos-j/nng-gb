import re, sys
from pyboy import PyBoy
mapf, rom, thr = sys.argv[1], sys.argv[2], int(sys.argv[3], 16)
syms = sorted((int(a, 16), n) for n, a in re.findall(r'DEF (_\w+) 0x([0-9A-Fa-f]+)', open(mapf.replace('.map', '.noi')).read()))
code = [(a, n) for a, n in syms if (a & 0xFFFF) < 0x8000 and not n.startswith('_s__') and not n.startswith('_l__')]
def name(bank, pc):
    best = None
    for a, n in code:
        b = a >> 16; o = a & 0xFFFF
        if (pc < 0x4000 and b == 0 and o <= pc) or (pc >= 0x4000 and b == bank and o <= pc): best = (o, n)
    return '%d:%s+%x' % (bank if pc >= 0x4000 else 0, best[1], pc - best[0]) if best else '?'
tramp = [a for a, n in syms if n == '___sdcc_bcall_ehl'][0]
hookf = sys.argv[5] if len(sys.argv) > 5 else '_sb_rd'
hk = [a for a, n in syms if n == hookf][0]
p = PyBoy(rom, window='null', sound_emulated=False); p.set_emulation_speed(0)
done = [False]
def cb(ctx):
    sp = p.register_file.SP
    if sp < thr and not done[0]:
        done[0] = True
        bank = p.memory[0xFF90]
        print('SP', hex(sp), 'bank', bank)
        words = [p.memory[sp + i] | p.memory[sp + i + 1] << 8 for i in range(0, 3000, 2)]
        i = 0; out = []
        while i < len(words):
            wv = words[i]
            if tramp <= wv < tramp + 0x20 and i + 2 < len(words):
                bank = words[i + 1] >> 8
                out.append(name(bank, words[i + 2])); i += 3; continue
            if 0x4000 <= wv < 0x8000 or 0x150 <= wv < 0x4000:
                out.append('   ~' + name(bank, wv))
            i += 1
        for o in out[:int(sys.argv[6]) if len(sys.argv) > 6 else 80]: print(' ', o)
p.hook_register(hk >> 16, hk & 0xFFFF, cb, None)
for f in range(int(sys.argv[4]) if len(sys.argv) > 4 else 6000):
    p.tick()
    if done[0]: break
