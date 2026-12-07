"""Music for nng-gb: one theme per world (its level map), a boss theme, written to gb/music.c (bank 12).
Notes are 'C5', 'F#4', 'Bb5', 'r' (rest), each with a length in frames: 'C5:8'. A bare token takes the
default length of its line. The world map and title songs stay in common.c."""
import re

SEMI = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def note(s):
    if s == 'r':
        return 0
    m = re.fullmatch(r'([A-G])([#b]?)(\d)', s)
    n = SEMI[m.group(1)] + {'': 0, '#': 1, 'b': -1}[m.group(2)] + (int(m.group(3)) - 3) * 12 + 1
    assert 1 <= n <= 48, s
    return n


def seq(text, unit):
    out = []
    for tok in text.replace('|', ' ').split():
        if ':' in tok:
            a, d = tok.split(':')
            d = int(d)
        else:
            a, d = tok, unit
        out.append((note(a), d))
    return out


def octs(pairs, d):
    """bass in octave jumps: 'E3' -> E3 E4 E3 E4 ... filling n beats of d frames"""
    out = []
    for nm, n in pairs:
        lo = note(nm)
        for k in range(n):
            out.append((lo + (12 if k & 1 else 0), d))
    return out


# name, melody, bass, melody envelope, duty (NR21)
SONGS = []


def song(name, mel, bass, env, duty):
    lm, lb = sum(d for _, d in mel), sum(d for _, d in bass)
    assert lm == lb, (name, lm, lb)
    SONGS.append((name, mel, bass, env, duty))


# 0 Tutorial: an exercise book; a gentle music box in C
song('tutorial',
     seq('C5 E5 G5 E5 | F5 A5 G5 r | E5 G5 C6 G5 | A5 G5 E5:16 | D5 F5 A5 F5 | G5 F5 E5 D5 | E5 C5 D5 B4 | C5:24 r:8', 8),
     seq('C3 G3 | F3 C3 | C3 E3 | F3 C3 | D3 F3 | G3 B3 | C3 G3 | C3:24 r:8', 16), 0x52, 0x40)
# 1 Addition: a paved town square; a bouncy march in F
song('addition',
     seq('F5 F5 A5 C6 | A5:12 F5:12 | G5 G5 Bb5 D6 | C6:24 | A5 C6 F6:12 | E6 D6 C6:12 | Bb5 A5 G5 E5 | F5:18 r:6', 6),
     seq('F3 C4 | F3 A3 | G3 D4 | C3 G3 | F3 A3 | C4 C3 | C3 E3 | F3:18 r:6', 12), 0x63, 0x80)
# 2 Multiplication: farm fields; a country shuffle in G
song('multiplication',
     seq('G5:8 B5:4 D6:8 B5:4 | C6:8 A5:4 A5:12 | B5:8 G5:4 A5:8 F#5:4 | G5:24 | D5:8 G5:4 B5:8 G5:4 | C6:8 E6:4 D6:12 | '
         'C6:8 A5:4 F#5:8 A5:4 | G5:18 r:6', 8),
     seq('G3 D3 | C4 G3 | G3 D3 | G3 D4 | G3 B3 | C4 C3 | D3 F#3 | G3:18 r:6', 12), 0x72, 0x40)
# 3 Power: mountain slopes; a heroic climb in D minor, three beats to the bar
song('power',
     seq('D5 A5:20 | G5 F5 E5 | F5 D5:20 | A4:30 | D5 F5 A5 | D6:20 C6 | Bb5 A5 G5 | A5:30 | '
         'Bb5 A5 G5 | F5 E5:20 | G5 F5 E5 | D5:30', 10),
     seq('D3 | C3 | D3 | A3 | D3 | F3 | G3 | A3 | G3 | A3 | E3:15 A3:15 | D3', 30), 0x74, 0x80)
# 4 Implication: river country; a flowing waltz in A minor
song('implication',
     seq('A4 C5 E5 | A5:16 G5 | F5 E5 D5 | E5:24 | C5 E5 A5 | B5:16 A5 | G5 E5 C5 | D5:24 | '
         'A4 C5 E5 | A5:16 C6 | B5 A5 G#5 | A5:24', 8),
     seq('A3 | F3 | D3 | E3 | A3 | G3 | C4 | G3 | A3 | F3 | E3 | A3', 24), 0x62, 0x40)
# 5 Advanced Addition: a brick fortress; a marching tune in E minor
song('advadd',
     seq('E5 E5 r E5 | G5:12 B5:12 | A5 A5 G5 F#5 | E5:24 | B4 E5 G5 B5 | C6:12 B5:12 | A5 F#5 D#5 F#5 | E5:18 r:6', 6),
     seq('E3 B3 E3 B3 | E3 B3 E3 B3 | A3 E3 B3 F#3 | E3 B3 E3 B3 | E3 G3 B3 G3 | C3 G3 C4 G3 | B3 F#3 B3 D#4 | E3:18 r:6', 6),
     0x83, 0x80)
# 6 <= : terraced hills; each phrase climbs a step higher, then walks back down
song('le',
     seq('C5 D5 E5 G5 | D5 E5 F5 A5 | E5 F5 G5 B5 | C6:21 r | B5 A5 G5 F5 | A5 G5 F5 E5 | G5 F5 E5 D5 | C5:21 r', 7),
     seq('C3 G3 | D3 A3 | E3 B3 | C3 G3 | G3 D4 | F3 C4 | G3 B3 | C3:21 r:7', 14), 0x63, 0x40)
# 7 Advanced Multiplication: the dark castle realm; slow and heavy in C minor
song('advmul',
     seq('C5:16 Eb5 G5 | Ab5:16 G5:16 | F5 Eb5 D5 Eb5 | C5:32 | G4 C5 Eb5 G5 | Ab5:16 Bb5:16 | G5 F5 Eb5 D5 | C5:24 r', 8),
     seq('C3 C3 G3 C3 | Ab3 Ab3 Eb3 Ab3 | G3 G3 D3 G3 | C3 C3 G3 C3 | C3 G3 C3 G3 | F3 C4 F3 Bb3 | G3 D3 G3 B3 | C3:24 r', 8),
     0x73, 0x80)
# 8 Algorithm: a circuit board; quick sixteenth-note arpeggios in A minor
song('algorithm',
     seq('A4 C5 E5 A5 E5 C5 A4 C5 | F4 A4 C5 F5 C5 A4 F4 A4 | G4 B4 D5 G5 D5 B4 G4 B4 | E4 G#4 B4 E5 G#5 E5 B4 G#4 | '
         'A4 C5 E5 A5 C6 A5 E5 C5 | F4 A4 C5 F5 A5 F5 C5 A4 | E5 G#5 B5 E6 B5 G#5 E5 B4 | A5:16 E5:8 A4:8', 4),
     seq('A3 A3 E3 A3 | F3 F3 C3 F3 | G3 G3 D3 G3 | E3 E3 B3 E3 | A3 A3 E3 A3 | F3 F3 C3 F3 | E3 E3 B3 E3 | A3:16 E3 A3', 8),
     0x51, 0x40)
# 9 Divisibility: the bakery quarter; a cheerful swing in D
song('divisibility',
     seq('D5:8 F#5:4 A5:8 F#5:4 | B5:8 A5:4 F#5:12 | G5:8 B5:4 A5:8 F#5:4 | E5:24 | D5:8 F#5:4 A5:8 D6:4 | '
         'C#6:8 B5:4 A5:12 | G5:8 E5:4 C#5:8 E5:4 | D5:18 r:6', 8),
     seq('D3 A3 | G3 D3 | E3 A3 | A3 E3 | D3 A3 | F#3 B3 | E3 A3 | D3:18 r:6', 12), 0x62, 0x40)
# 10 Prime: marble ruins of an old academy; slow and mysterious, D dorian
song('prime',
     seq('D5 A5:24 | G5 F5 E5 | F5 G5 A5 | B5:36 | C6 B5 A5 | G5:24 E5 | F5 E5 C5 | D5:36', 12),
     seq('D3 | C3 | F3 | G3 | A3 | E3 | F3:18 C3:18 | D3', 36), 0x76, 0x80)
# boss: the castle at the end of each world; fast, tense, E minor with chromatic steps
song('boss',
     seq('E5 G5 F#5 F5 | E5:20 B4:20 | E5 G5 B5 A#5 | B5:20 r B5 | C6 B5 A#5 A5 | G5 F#5 F5 D#5 | E5 B4 E5 G5 | F#5:30 r', 10),
     octs([('E3', 8), ('E3', 8), ('E3', 8), ('E3', 8), ('C3', 8), ('A3', 8), ('E3', 8), ('B3', 8)], 5), 0xA2, 0x80)

with open('gb/music.c', 'w') as f:
    f.write('#pragma bank 12\n/* generated by gen_music.py: one theme per world and the boss theme.\n'
            '   Note/length byte pairs ending in 0xFF; common.c plays them from this bank. */\n'
            '#include <stdint.h>\n#include "common.h"\n')
    for name, mel, bass, env, duty in SONGS:
        for part, data in (('m', mel), ('b', bass)):
            f.write(f'static const uint8_t {name}_{part}[] = {{' + ','.join(f'{n},{d}' for n, d in data) + ',0xFF};\n')
    f.write(f'const Song songs[{len(SONGS)}] = {{\n')
    for name, mel, bass, env, duty in SONGS:
        f.write(f'    {{{name}_m, {name}_b, 0x{env:02X}, 0x{duty:02X}}},\n')
    f.write('};\n')
print(len(SONGS), 'songs')
