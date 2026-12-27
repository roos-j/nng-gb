"""The pictures of the title screen (gen_title.py): the lettering, the board with the N, the edge of the clouds."""
import math, sys, warnings; warnings.filterwarnings('ignore')
import numpy as np
from PIL import Image
sys.path.insert(0, 'tools')
from bbn import render               # the glyph from TeX Live's msbm10.pfb, box-filtered from 16x
import art.island as I
T = -1                               # see-through
def blank(w, h): return np.full((h, w), T, np.int8)
def blit(dst, s, x, y):
    h, w = s.shape; d = dst[y:y + h, x:x + w]; d[s >= 0] = s[s >= 0]
# small capitals like Computer Modern's, drawn by hand for this size: capitals 15 high, small ones 11
CAPS = {
'N':"""#####......#####
..###........#..
..####.......#..
..#.###......#..
..#..###.....#..
..#..###.....#..
..#...###....#..
..#....###...#..
..#....###...#..
..#.....###..#..
..#......###.#..
..#......###.#..
..#.......####..
..#........###..
#####.......##..""",
'G':""".....#####...#.
...###...##.##.
..##.......###.
.##.........##.
.##..........#.
##...........#.
##.............
##.............
##.......######
##.........##..
.##........##..
.##........##..
..##.......##..
...###...####..
.....#####..#..""",
'a':"""......#.....
.....###....
.....###....
....#.##....
....#..##...
...#...##...
...#...##...
..########..
..#.....##..
..#.....##..
####...#####""",
't':"""############
##...##...##
#....##....#
#....##....#
.....##.....
.....##.....
.....##.....
.....##.....
.....##.....
.....##.....
...######...""",
'u':"""#####...####
.##......#..
.##......#..
.##......#..
.##......#..
.##......#..
.##......#..
.##......#..
.##......#..
..##....#...
...#####....""",
'r':"""########....
.##....##...
.##.....##..
.##.....##..
.##....##...
.######.....
.##...##....
.##....##...
.##....##...
.##....##.#.
#####...##..""",
'l':"""######....
.##.......
.##.......
.##.......
.##.......
.##.......
.##.......
.##......#
.##......#
.##.....##
##########""",
'm':"""####.......####
.###.......###.
.#.##.....#.##.
.#.##.....#.##.
.#..##...#..##.
.#..##...#..##.
.#...##.#...##.
.#...##.#...##.
.#....##....##.
.#....##....##.
###....#...####""",
'b':"""########...
.##....##..
.##.....##.
.##.....##.
.##....##..
.#######...
.##....##..
.##.....##.
.##.....##.
.##....##..
########...""",
'e':"""##########
.##.....##
.##......#
.##...#..#
.##...#...
.######...
.##...#...
.##...#..#
.##......#
.##.....##
##########"""}
KERN = {'at': -2, 'ta': -2, 'ra': -1}
def caps(s, gap=6):
    x = 0; pos = []
    for i, c in enumerate(s):
        if c == ' ': x += gap; continue
        g = np.array([[3 if q == '#' else T for q in r] for r in CAPS[c].split('\n')], np.int8)
        pos.append((x, g)); x += g.shape[1] + 1 + KERN.get(s[i:i + 2], 0)
    out = blank(x - 1, 15)
    for x, g in pos: blit(out, g, x, 15 - g.shape[0])
    return out
def board(scale):
    """a chalk N on a blackboard, 60 x 54, scaled"""
    w, h = int(round(60 * scale)), int(round(54 * scale)); _, big = render(40, 0, 0)
    v = np.array(big.crop((6 * 16, 16, 66 * 16, 55 * 16)).resize((w, h), Image.BOX))
    a = np.where(v < 90, 0, np.where(v < 190, 1, 2)).astype(np.int8); a[0] = a[-1] = 3; a[:, 0] = a[:, -1] = 3; return a
def rim():
    """the lower edge of the clouds, 128 x 16, 11 rows of it seen; the last row is black: the top of the bar at the bottom of the screen"""
    p = np.full((48, 224), 1, np.int8); p[:16, :192] = 2
    ps = {(i, j): I.R for j in range(-2, 5) for i in range(-1, 14) if I.PUFF(i, j)[1] < 0}
    a = np.clip(I.clouds(p, ps), 0, 3)[:16, 32:160].astype(np.int8); a[a == 2] = 0; a[15] = 3; return a
def ball(r):
    yy, xx = np.indices((16, 16)); d = np.hypot(xx - 7.5, yy - 7.5); g = blank(16, 16)
    g[d <= r] = 3; g[d <= r - 1.1] = 0; g[(d <= r - 1.1) & (np.hypot(xx - 6.7, yy - 6.7) > r - 1.9)] = 0; return g
BALL = [ball(r) for r in (2.6, 4.6, 6.4, 7.9)]
def bank():
    """what comes down: the board and the two lines, 160 x 72"""
    p = np.zeros((72, 160), np.int8); a, b, c = board(.62), caps('Natural'), caps('Number Game')
    blit(p, a, 80 - a.shape[1] // 2, 3); blit(p, b, 80 - b.shape[1] // 2, 39); blit(p, c, 80 - c.shape[1] // 2, 56); return p
