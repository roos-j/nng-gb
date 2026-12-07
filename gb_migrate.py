"""NGB3 (98 levels) saves load into the 97-level layout."""
import sys; sys.path.insert(0, '/home/claude/nng2')
from pyboy import PyBoy
from drive2 import GB
gb = GB.__new__(GB)
gb.p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
m = gb.p.memory
N3 = 98
done = [1] * 95 + [1, 1, 0]
coins = [3] * 95 + [10, 20, 30]
data = [ord(c) for c in 'NGB3'] + [ord(c) for c in 'OLD'] + [0] * 6 + done + coins + [0xFF, 0x0F, 255, 0, 0xFF, 0x07, 7, 0]
for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
gb.tick(90)
for _ in range(10):
    if gb.has('Select a file'): break
    gb.press('start', 40)
gb.tick(30)
print('\n'.join(gb.text()[:8]))
gb.press('a', 40); gb.tick(420)
gb.press('start', 40); gb.press('up', 10); gb.press('a', 120)   # Save & quit (last item)
N = 97
r = [m[0, 0xA000 + 16 + i] for i in range(13 + 2 * N + 9)]
print('magic', bytes(r[:4]), 'done 94..96', r[13 + 94:13 + 97], 'coins 94..96', r[13 + N + 94:13 + N + 97],
      'tail', r[13 + 2 * N:])
ok = bytes(r[:4]) == b'NGB5' and r[13 + 2 * N + 6] + 256 * r[13 + 2 * N + 7] == 0 and r[13 + 95:13 + 97] == [1, 0] and r[13 + N + 95:13 + N + 97] == [20, 30] 
print('ALL OK' if ok else 'FAILED')
