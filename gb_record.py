"""Records the songs and effects from the emulator, for listening: gb_record.py OUT_DIR [seconds]. Prints loudness and peaks."""
import sys, re, wave, numpy as np
sys.path.insert(0, '/home/claude/nng2')
from pyboy import PyBoy
import gen_music as G
out, sec = sys.argv[1], float(sys.argv[2]) if len(sys.argv) > 2 else 20
MAP = open('/home/claude/nng2/gb/nng4.map').read(); LST = {}
def sym(n): return int(re.search(rf'([0-9A-F]{{8}})\s+{n}\b', MAP)[1], 16) & 0xFFFF
rom = open('/home/claude/nng2/gb/nng4.gb', 'rb').read(); B = 12 * 16384
word = lambda a: rom[B + a - 0x4000] | rom[B + a - 0x3FFF] << 8
now, CNT, VP, ORD, SG = (sym(n) for n in ('_song_now', '_cnt', '_vp', '_ord', '_sg'))
def poke(m, a, v): m[a] = v & 255; m[a + 1] = v >> 8
def run(p, frames):
    pcm = []
    for _ in range(frames): p.tick(1, False, True); pcm.append(p.sound.ndarray.copy())
    return np.concatenate(pcm)
p = PyBoy('/home/claude/nng2/gb/nng4.gb', window='null', sound_emulated=True, sound_volume=100, sound_sample_rate=44100); p.set_emulation_speed(0)
p.tick(200, False, True)
for k, s in enumerate(G.SONGS):
    m = p.memory; a = sym('_songs') + 13 * k
    poke(m, SG, a); m[now] = k
    for v in range(4):
        o = word(a + 2 * v); poke(m, ORD + 2 * v, o)
        if o: poke(m, VP + 2 * v, word(o))
        m[CNT + v] = 1
    x = run(p, int(sec * 59.7)).astype(np.float32)
    x = x.reshape(-1, 2); mono = x.mean(1); mono -= mono.mean()
    print(f"{s['name']:18} rms {np.sqrt((mono ** 2).mean()):6.1f} peak {np.abs(mono).max():6.1f}")
    y = np.clip(mono * 220, -32000, 32000); n = 44100 // 2; y[-n:] *= np.linspace(1, 0, n)
    with wave.open(f"{out}/{k:02d}_{s['name']}.wav", 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(44100); w.writeframes(y.astype('<i2').tobytes())
