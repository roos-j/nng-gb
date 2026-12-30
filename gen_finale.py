"""The credits (gb/finale.c): what they say, in Computer Modern, the title in white on black, the land at the bottom, stars, the moon and sparks. Writes gb/finaledata.c (bank 51),
gb/finalefont.c (bank 48), gb/finaletext.c (bank 38) and gb/finaledata.h."""
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from art.title import bank
from art.px import Cv
# what the background shows is inverted there (BGP 0x1B): white letters on a black sky. s: the shades as one sees them
def enc(t): return [v for r in t for v in (int(''.join(str(int(q) & 1) for q in r), 2), int(''.join(str(int(q) >> 1) for q in r), 2))]
def cut(p):
    p = 3 - np.array(p); tiles, cells = [], []
    for y in range(0, p.shape[0], 8):
        for x in range(0, p.shape[1], 8):
            t = tuple(enc(p[y:y + 8, x:x + 8])); tiles += [] if t in tiles else [t]; cells.append(tiles.index(t))
    return tiles, cells
b = np.array(bank()).astype(int); b[b < 0] = 0
b = 3 - b; r0, r1, c0, c1 = 3, 36, 62, 99                                     # the board as it is, with a white rim; the letters white
b[r0:r1, c0:c1] = 3 - b[r0:r1, c0:c1]; e = b[r0:r1, c0:c1]; e[[0, -1]] = 0; e[:, [0, -1]] = 0
b[0:8, 112:] = 3
logo, logo_c = cut(b)
W = 256; land = Cv(W, 32, 3)                                                   # 0-15: hills far away, 16-31: the way they walk on
def ridge(y, a, k, ph): return [y + a * math.sin(2 * math.pi * k * x / W + ph) + a / 2 * math.sin(2 * math.pi * (2 * k + 2) * x / W + 2 * ph) for x in range(W)]
for x, (u, v) in enumerate(zip(ridge(6, 3, 2, 0), ridge(10, 2, 4, 1))):
    for y in range(16): land.p[y][x] = 2 if y >= min(v, 12) and y > u else 3
    land.p[round(u)][x] = 2; land.p[round(min(v, 15))][x] = 1 if u < v else 2
for y in range(16, 32):                                                       # (repeats after 64 pixels)
    for x in range(W): land.p[y][x] = 2 if y < 22 else 0 if y == 22 else 1 if y < 25 else 1 if (x % 64 * 7 + y * 13) % 29 else 2
for q in range(0, W, 64):
    for x, h in ((5, 3), (7, 5), (9, 3), (38, 2), (40, 4), (42, 2)): land.vl(q + x, 22 - h, 22, 1)
    land.vl(q + 24, 18, 22, 1); land.hl(q + 23, q + 25, 17, 0); land.px(q + 24, 16, 0); land.px(q + 24, 18, 0); land.px(q + 24, 17, 2)
    for x, y in ((14, 27), (33, 29), (51, 26), (58, 30)): land.hl(q + x, q + x + 2, y, 2)
hills, hills_c = cut([r for r in land.p[:16]]); way, way_c = cut([r[:64] for r in land.p[16:]])
# sprites: 0 see-through, 1 white, 2 and 3: dark grey and black behind the text (OBP1 0xE0), light and dark grey at the end (0x90)
def spr(*rows): return [enc([[int(q) if q != '.' else 0 for q in r] for r in rows])]
S = spr('........', '........', '........', '...1....', '........', '........', '........', '........')
S += spr('........', '........', '...2....', '..212...', '...2....', '........', '........', '........')
S += spr('........', '...2....', '...1....', '.21112..', '...1....', '...2....', '........', '........')
moon = [[0] * 16 for _ in range(16)]
for y in range(16):
    for x in range(16):
        if (x - 7.5) ** 2 + (y - 7.5) ** 2 <= 58: moon[y][x] = 3 if (x - 5) ** 2 + (y - 5) ** 2 < 5 or (x - 10) ** 2 + (y - 9) ** 2 < 7 or (x - 6) ** 2 + (y - 12) ** 2 < 3 else 2
S += [enc([r[x:x + 8] for r in moon[y:y + 8]]) for y in (0, 8) for x in (0, 8)]
S += spr('........', '...11...', '..1111..', '..1111..', '...11...', '........', '........', '........')      # sparks: near, further, gone
S += spr('........', '........', '...11...', '...11...', '........', '........', '........', '........')
flat = lambda m: [v for r in m for v in r]
def arr(n, v): return f'const uint8_t {n}[{len(v)}] = {{\n' + '\n'.join(','.join(map(str, v[i:i + 32])) + ',' for i in range(0, len(v), 32)) + '\n};\n'
LAND = 65                                                                      # among the sprites' tiles, behind theirs
assert len(logo) <= 128 and LAND + len(hills) + len(way) <= 128 and 56 + len(S) <= LAND, (len(logo), len(hills), len(way))
# ---- the text: * bold, nothing: an empty line, @ the player's name. The contributors as the original's repository has them (git shortlog, and those who are named as co-authors)
TEXT = """This is a Game Boy
adaptation of the original
Natural Number Game
(NNG4) for Lean.


An introduction to
mathematical proof.


*ORIGINAL GAME


*Creators
Kevin Buzzard
Jon Eugster


*Original Lean 3 version
Kevin Buzzard
Mohammad Pedramfar


*Game engine
Alexander Bentkamp
Jon Eugster
Patrick Massot


*Additional levels
Sian Carey
(Power World)

Ivan Farabella
(Even/Odd World, draft)

Archie Browne
(Divisibility, Prime and
Hard World, drafts)


*Contributors
Kevin Buzzard
Jon Eugster
Alexander Bentkamp
Jiecheng Z
Hang Lu Su
Pietro Monticone
Yannick Seurin
Marcus Zibrowius
Riccardo Brasca
Utensil
Federico Dal Pio Luogo
Andrii Kurdiumov
Arnaud Bodin
Balazs Endresz
Madjosz
Marco Colombo
Steven Clontz
Xyndra
Yu-Ting Hsiung
add-IV
Armen Gabrielyan
Boris Nagaev
Bryan Gin-ge Chen
Bulhwi Cha
Chris Lloyd
dharmatech
Dmitry Savintsev
Emmanuel Osalotioman
Osazuwa
Hans Christian Schmitz
Helder Geovane
Gomes de Lima
James Salvatore
Jan Hrcek
jaredcosulich
Jonas Spinner
Kim Morrison
Konstantin Belyanin
Leonid Ryvkin
Luís Felipe Marques
Marly Gotti
Martin Leduc
Michael Gibson
Naman Chhawchharia
Nicholas Skinsacos
Not-Abram
Peiran Wu
Rida Hamadani
Ruslan Shvedov
seasawher
Thomas Moulin
Ughur Alakbarov
vatrat
Won Seong
Yerkebulan Tulibergenov


*GB EDITION


*Programming
Claude


*Visuals
Claude


*Sound
Claude


*Music
Compositions by

J. S. Bach
L. van Beethoven
E. Grieg
G. F. Handel
W. A. Mozart
J. Pachelbel
C. Petzold
B. Smetana
J. Strauss II
F. Tárrega
and a folk song
from Japan

arranged by Claude


*Directed by
*******


*Made feasible by
Claude Opus 5.5 & 5.6
Codex GPT-6.3 Astra


*License
Licensed under the
Apache License,
Version 2.0 (the
“License”); you may
not use this file
except in compliance
with the License.

You may obtain a
copy of the
License at

www.apache.org/
licenses/LICENSE-2.0

Unless required by
applicable law or
agreed to in
writing, software
distributed under
the License is
distributed on an
“AS IS” BASIS,
WITHOUT
WARRANTIES OR
CONDITIONS OF
ANY KIND,
either express or
implied.

See the License
for the specific
language governing
permissions and
limitations under
the License.


*Proved by
@""".split('\n')
SIZE = 13; BASE = 12                                                           # the height of the letters; the base line in the 16 lines of a row
CM = '/usr/share/texlive/texmf-dist/fonts/type1/public/amsfonts/cm/%s.pfb'
def glyph(font, ch):
    """advance, first column, columns: two words of 16 lines each, the top line in the lowest bit"""
    f = ImageFont.truetype(CM % font, SIZE * 8); im = Image.new('L', (24 * 8, 16 * 8)); d = ImageDraw.Draw(im); acc = {'í': ('\u0131', '\u00b4'), 'á': ('a', '\u00b4'), 'ř': ('r', '\u02c7')}.get(ch)
    if acc:                                                                    # (Computer Modern has the accents by themselves)
        ch = acc[0]; b0, b1 = f.getbbox(ch, anchor='ls'), f.getbbox(acc[1], anchor='ls'); d.text((32 + (b0[0] + b0[2] - b1[0] - b1[2]) // 2, BASE * 8), acc[1], 255, f, anchor='ls')
    d.text((32, BASE * 8), ch, 255, f, anchor='ls')
    a = np.array(im.resize((24, 16), Image.BOX)) / 255.0; q = np.clip(np.round(3 * np.clip(a * 1.35, 0, 1) ** .8), 0, 3).astype(int)
    on = np.nonzero(q.any(0))[0]; adv = round(f.getlength(ch) / 8)
    if not len(on): return adv, 0, []
    return adv, on[0] - 4, [(sum((q[y, x] & 1) << y for y in range(16)), sum((q[y, x] >> 1) << y for y in range(16))) for x in range(on[0], on[-1] + 1)]
CODES = [chr(c) for c in range(32, 127)] + list('íář“”')                          # their numbers in the game: from 32 on
NAMECH = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-. '
fonts = [('cmr10', set(NAMECH).union(*(l for l in TEXT if l[:1] not in '*@'))), ('cmbx10', set().union(*(l[1:] for l in TEXT if l[:1] == '*')))]
G = [{c: glyph(n, c) for c in cs} for n, cs in fonts]; gidx, gdat = [], []
for g in G:
    for c in CODES:
        adv, x0, cols = g.get(c, (0, 0, [])); assert x0 >= -1 and len(cols) <= 16, c
        gidx += [adv, x0 & 255, len(cols), len(gdat) & 255, len(gdat) >> 8]
        for lo, hi in cols: gdat += [lo & 255, lo >> 8, hi & 255, hi >> 8]
assert all(set(l) <= set(CODES) and all(c == ' ' or glyph('cmr10', c)[2] for c in l) for l in TEXT)
def width(l): b = l[:1] == '*'; return sum(G[b][c][0] for c in l[b:])
NT = 255                                                                       # tiles for the letters: all that the sky can have, but for a black one
need = [(lambda w, x: 2 * ((x + w + 8) // 8 - x // 8 + (x % 8 == 0)))(width(l), (160 - width(l)) // 2) if l and l != '@' else 40 if l == '@' else 0 for l in TEXT]
for i in range(len(TEXT)): 
    if sum(need[i:i + 9]) > NT: print("too much in sight:", list(zip(TEXT, need))[i:i + 9])
for l in TEXT:
    if l != '@' and width(l) > 158: print('too wide:', l, width(l))
assert max(map(width, (l for l in TEXT if l != '@'))) <= 158 and max(sum(need[i:i + 9]) for i in range(len(TEXT))) <= NT, (max(map(width, (l for l in TEXT if l != '@'))), max(sum(need[i:i + 9]) for i in range(len(TEXT))))
circle = [(round(16 * math.cos(2 * math.pi * k / 12)), round(16 * math.sin(2 * math.pi * k / 12))) for k in range(12)]
with open('gb/finaledata.c', 'w') as f:
    f.write('#pragma bank 51\n/* generated by gen_finale.py */\n#include <stdint.h>\n' + arr('fin_logo', flat(logo)) + arr('fin_logo_c', logo_c) + arr('fin_land', flat(hills + way))
            + arr('fin_hills', [c + LAND for c in hills_c]) + arr('fin_way', [c + LAND + len(hills) for c in way_c]) + arr('fin_spr', flat(S))
            + f'const int8_t fin_circle[24] = {{{",".join(map(str, flat(circle)))}}};\n')
CYCLES = 3; PIXELS = (len(TEXT) + 12) * 16 * 8 // 3; GAP = PIXELS // (14 * CYCLES)     # the people beside the way: all of them, three times, and the distance between two
assert 112 <= GAP <= 255, GAP
code = lambda l: ''.join(c if c not in '"' and c < '\x7f' else '\\"' if c == '"' else '\\%03o' % (32 + CODES.index(c)) for c in l)
with open('gb/finaletext.c', 'w') as f:
    f.write('#pragma bank 38\n/* generated by gen_finale.py */\nconst char fin_text[] = ' + '\n    '.join('"%s\\n"' % code(l) for l in TEXT) + ';\n')
with open('gb/finalefont.c', 'w') as f:
    f.write('#pragma bank 48\n/* generated by gen_finale.py: Computer Modern, roman and bold: for each letter from the blank on the advance, the first column, how many, where they are */\n#include <stdint.h>\n'
            + arr('fin_gidx', gidx) + arr('fin_gdat', gdat))
with open('gb/finaledata.h', 'w') as f:
    f.write('/* generated by gen_finale.py */\n#include <stdint.h>\nextern const uint8_t fin_logo[], fin_logo_c[], fin_land[], fin_hills[], fin_way[], fin_spr[], fin_gidx[], fin_gdat[];\nextern const char fin_text[];\n#define FIN_FONT_BANK 48\nextern const int8_t fin_circle[24];\n'
            f'#define FIN_LOGO {len(logo)}\n#define FIN_BANK 51\n#define FIN_TEXT_BANK 38\n#define FIN_CODES {len(CODES)}\n#define FIN_NIGHT 255\n#define FIN_NT {NT}\n#define FIN_LAND0 {LAND}\n#define FIN_LAND {len(hills) + len(way)}\n#define FIN_GAP {GAP}\n#define FIN_PEOPLE {14 * CYCLES}\n#define FIN_SPR {len(S)}\n')
if __name__ == '__main__': print(len(TEXT), 'lines', round((len(TEXT) + 12) * 128 / 59.7), 's, tiles', max(sum(need[i:i + 9]) for i in range(len(TEXT))), 'gap', GAP, 'logo', len(logo), 'hills', len(hills), 'way', len(way), 'bytes', 16 * (len(logo) + len(hills) + len(way) + len(S)) + len(logo_c) + len(hills_c) + len(way_c))
