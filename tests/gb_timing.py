"""Player-facing waits, in frames (60 per second). usage: python3 -m tests.gb_timing [rom map]"""
import re, sys; from paths import ROOT
from pyboy import PyBoy
from src.reference.engine import replay as RP; from tests import drive2
from tests.drive2 import GB
ROM, MAP = (sys.argv[1:3] + [ROOT + '/src/gb/nng4.gb', ROOT + '/src/gb/nng4.map'][len(sys.argv[1:3]):])
SPLIT = int(re.search(r'([0-9A-F]{8})\s+_split_on\b', open(MAP).read()).group(1), 16)
N = len(RP.LEVELS)
def boot(done, last_world=255, last_level=0):
    gb = GB.__new__(GB)
    gb.p = PyBoy(ROM, window='null', sound_emulated=False); gb.p.set_emulation_speed(0)
    m = gb.p.memory
    data = [ord(c) for c in 'NGBG'] + [ord(c) for c in 'TIME'] + [0] * 5 + done + [5] * N + [0xFF, 0x0F, last_world, last_level, 0xFF, 0x8F, 0, 0, 0] + [0] * 24
    for i, b in enumerate(data): m[0, 0xA000 + 16 + i] = b
    return gb
def until(gb, cond, lim=2000):
    n = 0
    while not cond() and n < lim: gb.tick(1); n += 1
    return n
def on_map(gb): m = gb.p.memory; return m[SPLIT] == 1 and m[0xFF40] & 0x80 and m[0xFF47] == 0xE4
def off_map(gb): return gb.p.memory[SPLIT] == 0
def go(gb, name, key, cond, pre=None):
    gb.p.button(key, delay=3); gb.tick(1)
    if pre: until(gb, pre)
    print(f'{until(gb, cond):5}  {name}'); gb.tick(60)
def main():
    done = [1] * N; done[62] = 0
    gb = boot(done, 6, 10)
    print(f'{until(gb, lambda: gb.has("PRESS START")):5}  power on -> title'); gb.tick(60)
    go(gb, 'title -> file select', 'start', lambda: gb.has('PICK A FILE'))
    go(gb, 'file -> world map', 'a', lambda: on_map(gb))
    gb.tick(600)
    go(gb, 'world map -> level map', 'a', lambda: on_map(gb), lambda: off_map(gb))
    go(gb, 'level map -> menu', 'start', lambda: gb.p.memory[drive2.sym('map_wx')] == 71)
    go(gb, 'menu -> level map', 'b', lambda: gb.p.memory[drive2.sym('map_wx')] == 7)
    go(gb, 'level map -> world intro', 'select', lambda: gb.has('A:back') or gb.has('B:back'))
    go(gb, 'text page -> next page or map', 'b', lambda: on_map(gb))
    for _ in range(11): gb.press('right', 8); gb.press('right', 70)
    go(gb, 'level map -> level', 'a', lambda: gb.has('A:tactic'))
    go(gb, 'level -> tactic list', 'a', lambda: gb.has('tactic:'))
    go(gb, 'tactic list -> level', 'b', lambda: gb.has('A:tactic'))
    go(gb, 'level -> help text', 'select', lambda: gb.has('B:back') or gb.has('A:more'))
    go(gb, 'help text -> level', 'b', lambda: gb.has('A:tactic'))
    gb.press('start', 40)
    for _ in range(3): gb.press('down', 10)
    go(gb, 'level -> level map (quit)', 'a', lambda: on_map(gb))
    go(gb, 'level map -> world map', 'b', lambda: on_map(gb), lambda: off_map(gb))
if __name__ == '__main__': main()
