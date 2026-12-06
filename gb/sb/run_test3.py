import re, sys, time
from pyboy import PyBoy
mp = open('sbtest3.map').read()
addr = int(re.search(r'([0-9A-F]{8})  _res[ |]', mp).group(1), 16)
dbg = int(re.search(r'([0-9A-F]{8})  _sb_dbg_p', mp).group(1), 16)
mm = int(re.search(r'([0-9A-F]{8})  _MM[ |]', mp).group(1), 16)
p = PyBoy('sbtest3.gb', window='null', sound_emulated=False); p.set_emulation_speed(0)
w = lambda o: p.memory[addr+o] | p.memory[addr+o+1] << 8
t0 = time.time(); last = -1
maxf = int(sys.argv[1]) if len(sys.argv) > 1 else 60*60*30
for f in range(maxf):
    p.tick()
    if f % 3600 == 0:
        cur = p.memory[addr+2]
        print('  file', cur, 'frame', f, 'cmdpos', p.memory[dbg] | p.memory[dbg+1] << 8, 'cnt', p.memory[dbg+2], flush=True)
    if w(0) == 0xBEEF: break
N = 9
print('frames', f, 'secs', round(time.time()-t0), 'nerr', [p.memory[addr+3+i] for i in range(N)], 'minsp %04x MM %04x' % (w(5+N), mm))
ft = [w(7+3*N+1500+2*i) for i in range(N)]
print('file end times', ft, 'deltas', [ft[i]-ft[i-1] if i else ft[0] for i in range(N)])
out = bytes(p.memory[addr+7+3*N+i] for i in range(1500)).split(b'\0')[0].decode('utf-8', 'replace')
print(out)
