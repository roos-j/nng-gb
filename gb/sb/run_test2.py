import re
from pyboy import PyBoy
mp = open('sbtest2.map').read()
addr = int(re.search(r'([0-9A-F]{8})  _res ', mp).group(1), 16)
p = PyBoy('sbtest2.gb', window='null', sound_emulated=False); p.set_emulation_speed(0)
w = lambda o: p.memory[addr+o] | p.memory[addr+o+1] << 8
for f in range(60*600):
    p.tick()
    if w(0) == 0xBEEF: break
for i in range(5):
    msg = bytes(p.memory[addr+42+24*i+k] for k in range(24)).split(b'\0')[0]
    print('file', i, 'cmds', w(2+2*i), 'toks', w(12+2*i), 'errpos', w(22+2*i), 'maxsyn', w(32+2*i), msg)
print('frames', f)
