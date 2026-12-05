import sys, re
from pyboy import PyBoy
mp = open('sbtest.map').read()
addr = int(re.search(r'([0-9A-F]{8})  _res ', mp).group(1), 16)
p = PyBoy('sbtest.gb', window='null', sound_emulated=False)
p.set_emulation_speed(0)
def w0(o): return p.memory[addr + o] | p.memory[addr + o + 1] << 8
print_user = True
def w(o): return w0(o + 6)
for f in range(60 * 60 * int(sys.argv[1] if len(sys.argv) > 1 else 5)):
    p.tick()
    if w(0) == 0xBEEF: break
print('user ok', w0(0), 'user wrongly accepted', w0(2), 'top', w0(4))
names = ['magic', 'ndecls', 'nok', 'nfail', 'nerr', 'first_bad', 'time', 'top']
print({n: w(2 * i) for i, n in enumerate(names)}, 'frames', f)
res = [p.memory[addr + 16 + i] for i in range(w(2))]
msg = bytes(p.memory[addr + 16 + 256 + i] for i in range(32)).split(b'\0')[0]
print('bad:', [i for i, r in enumerate(res) if r != 1][:20], msg)
for k in range(min(8, w(8))):
    print(' ', bytes(p.memory[addr + 16 + 256 + 32 + 32 * k + i] for i in range(32)).split(b'\0')[0])
