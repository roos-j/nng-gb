"""The save files for the tests. Rec: a file in the cartridge RAM (format NGBH, src/gb/saves.c); Sv: what the game holds in the work RAM (Save in src/gb/save.h). By index as the game has it now; the numbers in the files come from save_ids.json.
Most tests begin with a file of build 109 (NGBG, in bank 0), which the game converts when the file picker comes: from then on only bank 9 counts."""
import re; from paths import ROOT
H = open(ROOT + '/src/gb/generated/saveids.h').read(); ids = lambda n: [int(x) for x in re.search(n + r'\[\w+\] = \{([\d,]*)\}', H)[1].split(',')]
LEVEL, WORLD, LEMMA, TACTIC, ITEM = (ids(n + '_id') for n in ('level', 'world', 'lemma', 'tactic', 'item')); N, NW, NL, NT = len(LEVEL), len(WORLD), len(LEMMA), len(TACTIC)
BANK, BASE, SIZE, END = 9, 0xB000, 1360, 1118
SPENT, LAST, FLAGS, SHOP, WORLDS, LEMMAS, TACTICS, DONE, COINS, BEST, HINTS = 14, 16, 18, 22, 26, 58, 90, 98, 353, 608, 863
OPEN, MET, TOLD, LEFT, AWAY = 1, 2, 4, 8, 16
DOG, SB, ALFONS, FINALE, CHEAT, GREGOR = 1, 2, 4, 8, 16, 32
class Rec:
    def __init__(self, gb, slot=0): self.m, self.a = gb.p.memory, BASE + SIZE * slot
    def __getitem__(self, k): return self.m[BANK, self.a + k]
    def __setitem__(self, k, v):
        """a byte, and the sum with it"""
        s = self.word(4) + v - self[k]; self.m[BANK, self.a + k] = v; self.m[BANK, self.a + 4] = s & 255; self.m[BANK, self.a + 5] = s >> 8 & 255
    def word(self, k): return self[k] | self[k + 1] << 8
    def all(self): return [self[k] for k in range(END)]
    def good(self): return bytes(self[k] for k in range(4)) == b'NGBH' and sum(self[k] for k in range(6, END)) & 0xFFFF == self.word(4)
    name = property(lambda s: bytes(s[6 + k] for k in range(8)).split(b'\0')[0].decode())
    done = lambda s, i: s[DONE + LEVEL[i]]
    coins = lambda s, i: s[COINS + LEVEL[i]]
    best = lambda s, i: s[BEST + LEVEL[i]]
    hints = lambda s: sum(bin(s[HINTS + k]).count('1') for k in range(255))
    world = lambda s, w: s[WORLDS + WORLD[w]]
    spent = property(lambda s: s.word(SPENT)); flags = property(lambda s: s[FLAGS]); sandbox = property(lambda s: s[FLAGS + 1] >> 7)
    items = property(lambda s: {k for k, i in enumerate(ITEM) if s[SHOP + (i >> 3)] >> (i & 7) & 1})
class Sv:
    """name 9, done N, then words: revealed met told fresh, two bytes: last world and level, words: flags spent earned shop, away"""
    def __init__(self, gb):
        self.m = gb.p.memory; self.a = int(re.search(r'([0-9A-F]{8})\s+_sv\b', open(ROOT + '/src/gb/nng4.map').read())[1], 16) & 0xFFFF; self.done = self.a + 9; self.w = self.done + N
    def word(self, k): return self.m[self.w + k] | self.m[self.w + k + 1] << 8
    def put(self, k, v): self.m[self.w + k] = v & 255; self.m[self.w + k + 1] = v >> 8 & 255
    revealed, met, told, fresh, flags, spent, earned, shop = (property(lambda s, k=k: s.word(k), lambda s, v, k=k: s.put(k, v)) for k in (0, 2, 4, 6, 10, 12, 14, 16))
    def away(self): return {k for k in range(NL + NT + NW) if self.m[self.w + 18 + (k >> 3)] >> (k & 7) & 1}
    def flip(self, k): self.m[self.w + 18 + (k >> 3)] ^= 1 << (k & 7)
