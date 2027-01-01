"""The music of nng-gb: writes src/gb/generated/music.c (bank 12), which src/gb/player.c plays.

Every place has a famous piece of classical music (all of them long free to use), arranged here for the Game Boy: a melody (square 2), an accompaniment
(square 1) and a bass (wave). Levels have the battle theme, bosses a more dramatic one. The rules: soft tones that are struck and fade like a piano's
strings (the envelopes; player.c lets the bass fade, too), no long notes that just stand there, little above C6, and always something moving gently.

A piece is written as bars of melody, one chord (or several, with commas) per bar for the accompaniment, in a style, or an accompaniment and a bass
note by note. Lengths are in eighths: 'C5' 'C5:2' 'C5:.5' 'r'; '~' lets the note before ring on. A song's unit is the length of a sixteenth in frames.
Identical bars are stored once."""
import re
from src.gb.generate import music_notes

SEMI = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
HOLD = 0x7E


def note(s, low=3):
    """square channels: C3 = 1; the wave channel sounds an octave lower with the same number: C2 = 1 (low = 2)"""
    if s == 'r': return 0
    if s == '~': return HOLD
    m = re.fullmatch(r'([A-G])([#b]?)(\d)', s)
    n = SEMI[m[1]] + {'': 0, '#': 1, 'b': -1}[m[2]] + (int(m[3]) - low) * 12 + 1
    assert 1 <= n <= 48, s
    return n


def bars(text, per, low=3, up=0):
    out = []
    for b in text.replace('\n', ' ').strip().strip('|').split('|'):
        x = []
        for tok in b.split():
            a, _, d = tok.partition(':'); d = float(d or 1) * 2; n = note(a, low)
            assert d == int(d), tok
            if n and n != HOLD: n += up; assert 1 <= n <= 48, tok
            x.append((n, int(d)))
        assert sum(d for _, d in x) == per * 2, (b, sum(d for _, d in x) / 2)
        out.append(x)
    return out


def chord(name):
    """pitch classes: root, third, fifth; 7: the seventh in place of the fifth, o: diminished, 4: a fourth in place of the third"""
    m = re.fullmatch(r'([A-G][#b]?)(m|7|o|4)?', name)
    r = (note(m[1] + '4') - 1) % 12
    return (r, *((r + d) % 12 for d in {'m': (3, 7), '7': (4, 10), 'o': (3, 6), '4': (5, 7)}.get(m[2], (4, 7))))


def near(pc, lo):            # the lowest note of this pitch class from lo on
    n = lo
    while (n - 1) % 12 != pc: n += 1
    return n


# which of the four notes (three of the chord from lo on, and the lowest again an octave higher; None: silence) and for how many sixteenths
STYLES = {
    'roll': [(0, 2), (1, 2), (2, 2), (3, 2), (2, 2), (1, 2), (2, 2), (1, 2)], 'alberti': [(0, 2), (2, 2), (1, 2), (2, 2)],
    'run': [(0, 1), (1, 1), (2, 1), (3, 1), (2, 1), (1, 1), (2, 1), (1, 1)], 'wave': [(0, 1), (1, 1), (2, 1), (3, 1), (2, 1), (1, 1)],
    'six': [(0, 2), (1, 2), (2, 2), (3, 2), (2, 2), (1, 2)], 'waltz': [(None, 4), (1, 2), (2, 2), (1, 2), (2, 2)], 'pah': [(None, 4), (1, 4), (2, 4)],
    'off': [(None, 2), (1, 2), (None, 2), (2, 2)], 'pulse': [(1, 2), (2, 2)], 'chug': [(0, 1), (0, 1), (2, 1), (0, 1)], 'pluck': [(None, 4), (1, 2), (3, 2)],
    'drift': [(0, 4), (1, 4), (2, 4)], 'sway': [(None, 2), (0, 2), (1, 2), (2, 2), (3, 2), (2, 2)]}
BASS = {        # root, fifth, root an octave up
    'one': [(0, 1)], 'two': [(0, 1), (1, 1)], 'walk': [(0, 1), (1, 1), (0, 1), (1, 1)], 'beat': [(0, 1), (None, 1)], 'oom': [(0, 1), (None, 1), (1, 1), (None, 1)],
    'waltz': [(0, 2), (None, 4)], 'drive': [(0, 1), (0, 1), (2, 1), (0, 1)], 'gallop': [(0, 2), (0, 1), (0, 1)] * 2}


def harm(style, names, per, lo):
    out = []
    for c in names.split(','):
        n = per * 2 // len(names.split(',')); v = sorted(near(p, lo) for p in chord(c)); v.append(v[0] + 12); p = STYLES[style]; i = 0
        while n: k, d = p[i % len(p)]; d = min(d, n); out.append((0 if k is None else v[k], d)); n -= d; i += 1
    return out


def bassline(style, names, per, lo):
    out = []
    for c in names.split(','):
        n = per * 2 // len(names.split(',')); r = near(chord(c)[0], lo); f = near(chord(c.rstrip('7'))[2], lo); p = BASS[style]; t = sum(d for _, d in p)
        if n % t: p = [(0, 1)]; t = 1
        out += [(0 if k is None else (r, f, r + 12)[k], d * n // t) for k, d in p]
    return out


SONGS = []


def song(name, unit, per, mel, chords=None, style='roll', bass='one', env=0x95, henv=0x43, duty=0x80, hduty=0x80, drums=None, lo='G3', blo='F2', h=None, b=None, up=0):
    """h, b: the accompaniment or the bass note by note; up: everything so many semitones higher (chords are given as they sound)"""
    m = bars(mel, per, 3, up); cs = chords.split() if chords else []
    st = style.split() * len(m) if ' ' not in style else style.split()
    s = dict(name=name, unit=unit, per=per, m=m, h=bars(h, per, 3, up) if h else [harm(q, c, per, note(lo)) for q, c in zip(st, cs)],
             b=bars(b, per, 2, up) if b else [bassline(bass, c, per, note(blo, 2)) for c in cs], d=drums, env=env, henv=henv, duty=duty, hduty=hduty)
    assert len(s['m']) == len(s['h']) == len(s['b']), (name, len(s['m']), len(s['h']), len(s['b']))
    SONGS.append(s)


def s16(t): return ' '.join(x + ':.5' if ':' not in x else x for x in t.split())      # sixteenths


# ---- the island: Grieg, Morning Mood, unhurried
song('map', 14, 6, 'C5 A4 G4 F4 G4 A4 | C5 A4 G4 F4 G4:.5 A4:.5 G4:.5 A4:.5 | C5 A4 C5 D5 A4 D5 | C5 A4 G4 F4:2 r |'
     'E5 C#5 B4 A4 B4 C#5 | E5 C#5 B4 A4 B4:.5 C#5:.5 B4:.5 C#5:.5 | E5 C#5 E5 F#5 C#5 F#5 | E5 C#5 B4 A4:2 r |'
     'G5 E5 D5 C5 D5 E5 | G5 E5 D5 C5 D5:.5 E5:.5 D5:.5 E5:.5 | G5 E5 G5 A5 E5 A5 | G5 E5 D5 C5:2 r |'
     'A5 F5 E5 D5 E5 F5 | F5 D5 C5 Bb4 C5 D5 | E5 D5 C5 Bb4 A4 G4 | F4:3 r:3',
     'F F Dm F A A F#m A C C Am C Dm Bb C7 F', 'drift', env=0x75, henv=0x34)
# ---- the title: Pachelbel, Canon in D, brisk
_c = ('D', 'F#5 D5 A4 D5'), ('A', 'E5 C#5 A4 C#5'), ('Bm', 'D5 B4 F#4 B4'), ('F#m', 'C#5 A4 F#4 A4'), ('G', 'B4 G4 D4 G4'), ('D', 'A4 F#4 D4 F#4'), ('G', 'B4 G4 D4 G4'), ('A', 'C#5 A4 E4 A4')
song('title', 7, 8, '|'.join(s16((a + ' ') * 2 + (b + ' ') * 2) for (_, a), (_, b) in zip(_c[::2], _c[1::2])) + '|'
     'F#5:4 E5:4 | D5:4 C#5:4 | B4:4 A4:4 | B4:4 C#5:4 |'
     'D5:2 F#5:2 A5:2 G5:2 | F#5:2 D5:2 F#5:2 E5:2 | D5:2 B4:2 D5:2 A5:2 | G5:2 B5:2 A5:2 G5:2 |' +
     '|'.join(map(s16, ('A5:1 F#5 G5 A5:1 F#5 G5 A5 A4 B4 C#5 D5 E5 F#5 G5', 'F#5:1 D5 E5 F#5:1 F#4 G4 A4 B4 A4 G4 A4 F#4 G4 A4',
                        'G4:1 B4 A4 G4:1 F#4 E4 F#4 E4 D4 E4 F#4 G4 A4 B4', 'G4:1 B4 A4 B4:1 C#5 D5 A4 B4 C#5 D5 E5 F#5 G5 A5'))),
     'D,A Bm,F#m G,D G,A ' * 4, 'alberti ' * 4 + 'run ' * 4 + 'roll ' * 4 + 'alberti ' * 4, 'beat', env=0x95, henv=0x42, lo='F#3')
# ---- the last level of a world: Beethoven, the Fifth
song('boss', 5, 8, 'r G4 G4 G4 Eb4:3 r | r F4 F4 F4 D4:3 r | r G4 G4 G4 Eb4 Ab4 Ab4 Ab4 | G4 Eb5 Eb5 Eb5 C5:3 r | r G4 G4 G4 D4 Ab4 Ab4 Ab4 | G4 F5 F5 F5 D5:3 r |'
     'r G5 G5 F5 Eb5 G5 G5 F5 | Eb5 G5 G5 F5 Eb5:2 C5:2 | r C5 C5 C5 Ab4 C5 C5 C5 | Bb4 D5 D5 D5 G4:3 r | r Eb5 Eb5 Eb5 C5 Eb5 Eb5 Eb5 | D5 F5 F5 F5 B4:3 r |'
     'r Bb4 Bb4 Bb4 Eb4:3 r | F4:3 r Bb4:3 r | Bb4:2 Eb5:2 D5:2 Eb5:2 | F5:2 C5:2 C5:2 Bb4:2 | Bb4:2 Eb5:2 D5:2 Eb5:2 | F5:2 C5:2 C5:2 Bb4:2 |'
     'C5:2 F5:2 E5:2 F5:2 | G5:2 D5:2 D5:2 C5:2 | Eb5:2 Ab5:2 G5:2 Ab5:2 | G5 G5 G5 D5 G5 G5 G5 B4 | r G5 G5 G5 Eb5 G5 G5 G5 | D5 G5 G5 G5 B4:2 r:2',
     'Cm G7 Cm Cm G7 G7 Cm Cm Ab Gm Cm G7 Eb Bb Eb Bb Eb Bb F G Ab G Cm G7', 'pulse ' * 2 + 'chug ' * 12 + 'roll ' * 6 + 'chug ' * 4, 'drive', env=0xA3, henv=0x62, hduty=0x40,
     drums=[[(1, 16)]] * 2 + ([[(1, 8), (2, 8)]] * 3 + [[(1, 8), (2, 4), (3, 2), (3, 2)]]) * 5 + [[(1, 4), (1, 4), (2, 8)], [(1, 4), (3, 4), (3, 2), (3, 2), (2, 4)]])
# ---- the files: Bach, the first prelude. Its broken chords go from voice to voice, so that every note rings on
_b = '''C4 E4 G4 C5 E5|C4 D4 A4 D5 F5|B3 D4 G4 D5 F5|C4 E4 G4 C5 E5|C4 E4 A4 E5 A5|C4 D4 F#4 A4 D5|B3 D4 G4 D5 G5|B3 C4 E4 G4 C5|A3 C4 E4 G4 C5|D3 A3 D4 F#4 C5|
G3 B3 D4 G4 B4|G3 Bb3 E4 G4 C#5|F3 A3 D4 A4 D5|F3 Ab3 D4 F4 B4|E3 G3 C4 G4 C5|E3 F3 A3 C4 F4|D3 F3 A3 C4 F4|G2 D3 G3 B3 F4|C3 E3 G3 C4 E4'''.replace('\n', '').split('|')
_b = [x.split() for x in _b]
song('files', 12, 8, '|'.join(f'~ {c} {e} {d} ' * 2 for _, _, c, d, e in _b), h='|'.join(f'~:.5 {b} {d} {c} {e}:.5 ' * 2 for _, b, c, d, e in _b), b='|'.join(f'{a}:4 {a}:4' for a, *_ in _b),
     env=0x74, henv=0x64)
# ---- the hero's house: Mozart, the sonata for beginners (K. 545)
_h = 'C5:3 r E5:2 G5:2 | B4:3 C5:.5 D5:.5 C5:2 r:2 | A5:3 r G5:2 C6:2 | G5:2 F5:.5 E5:.5 F5 E5:2 r:2 |'
song('house', 8, 8, _h + '|'.join(map(s16, ('A4:1 B4 C5 D5 E5 F5 G5 A5 G5 F5 E5 D5 C5 B4 A4', 'G4:1 A4 B4 C5 D5 E5 F5 G5 F5 E5 D5 C5 B4 A4 G4', 'F4:1 G4 A4 B4 C5 D5 E5 F5 E5 D5 C5 B4 A4 G4 F4',
     'E4:1 F4 G4 A4 B4 C5 D5 E5 D5 C5 B4 A4 G4 F4 E4'))) + '|' + _h + 'A4:2 C5:2 F5:2 A5:2 | G5:2 E5:2 C5:2 E5:2 | D5:2 F5:2 B4:2 D5:2 | C5:3 r:5',
     'C G7,C F,C G,C F C Dm C C G7,C F,C G,C F C G7 C', 'alberti', env=0x84, henv=0x42)
# ---- the shop: Tarrega, Capricho arabe; a bazaar with shady dealings
song('shop', 5, 16, music_notes.CAPRICHO[0], h=music_notes.CAPRICHO[1], b=music_notes.CAPRICHO[2], env=0x96, henv=0x43)
# ---- the sandbox: Bach, the first invention
song('sandbox', 9, 8, '|'.join(map(s16, ('r C4 D4 E4 F4 D4 E4 C4 G4:1 C5:1 B4:1 C5:1', 'r G4 A4 B4 C5 A4 B4 G4 D5:1 G5:1 F5:1 G5:1', 'E5 A5 G5 F5 E5 G5 F5 A5 G5 F5 E5 D5 C5 E5 D5 F5', 'E5 D5 C5 B4 A4 C5 B4 D5 C5 B4 A4 G4 F#4 A4 G4 B4',
     'A4:1 D4:1 C5:1.5 D5 B4 A4 G4 F#4 E4 G4 F#4 A4', 'G4 B4 A4 C5 B4 D5 C5 E5 D5:2 r:2', 'r A4 B4 C5 D5 B4 C5 A4 E5:1 A5:1 G#5:1 A5:1', 'F5 E5 D5 C5 B4 D5 C5 E5 D5 C5 B4 A4 G4 B4 A4 C5',
     'B4 D5 C5 E5 D5 F5 E5 D5 C5 E5 D5 F5 E5 G5 F5 E5', 'D5 F5 E5 D5 C5 D5 B4 D5 C5:2 r:2'))), 'C G C Am,D7 D7,G G Am G C G7,C', 'pluck',
     b='|'.join(map(s16, ('r:4.5 C3 D3 E3 F3 D3 E3 C3', 'G3:1 G2:1 r:2.5 G3 A3 B3 C4 A3 B3 G3', 'C4:1 B3:1 C4:1 D4:1 E4:1 G3:1 A3:1 B3:1', 'C4:1 E3:1 F#3:1 G3:1 A3:1 B3:1 C4:2', 'F#3:1 A3:1 D3:1 F#3:1 G3:1 B3:1 C4:1 D4:1',
     'B3:1 G3:1 D3:1 D4:1 G3:2 r:2', 'A3:2 r:2.5 A3 B3 C4 D4 B3 C4 A3', 'D4:1 C4:1 B3:1 A3:1 G3:1 F3:1 E3:1 D3:1', 'G3:1 A3:1 B3:1 G3:1 C4:1 B3:1 A3:1 G3:1', 'F3:1 D3:1 G3:1 G2:1 C3:2 r:2'))), env=0x83, henv=0x33)

# ---- the worlds
# the school: what every pupil plays, the Minuet in G (Petzold, long taken for Bach's)
_m = 'D5:2 G4 A4 B4 C5 | D5:2 G4:2 G4:2 | E5:2 C5 D5 E5 F#5 | G5:2 G4:2 G4:2 | C5:2 D5 C5 B4 A4 | B4:2 C5 B4 A4 G4 |'
song('tutorial', 9, 6, _m + 'F#4:2 G4 A4 B4 G4 | A4:4 r:2 |' + _m + 'A4:2 B4 A4 G4 F#4 | G4:4 r:2 |'
     'B5:2 G5 A5 B5 G5 | A5:2 D5 E5 F#5 D5 | G5:2 E5 F#5 G5 D5 | C#5:2 B4 C#5 A4:2 | A4 B4 C#5 D5 E5 F#5 | G5:2 F#5:2 E5:2 | F#5:2 A4:2 C#5:2 | D5:4 r:2 |'
     'D5:2 G4 F#4 G4:2 | E5:2 G4 F#4 G4:2 | D5:2 C5:2 B4:2 | A4 G4 F#4 G4 A4:2 | D4 E4 F#4 G4 A4 B4 | C5:2 B4:2 A4:2 | B4 D5 G4:2 F#4:2 | G4:4 r:2',
     'G G C G Am G D D G G C G Am G D G G D Em A7 A A7 D D G C G D D7 D7 G,D G', 'pah', 'waltz', env=0x84, henv=0x43)
# the hospital: Bach, the Air on the G string
song('addition', 7, 16, music_notes.AIR[0], h=music_notes.AIR[1], b=music_notes.AIR[2], env=0xA7, henv=0x65)
# the mill: Smetana, the Moldau; the river that turns the wheel
_v = 'A4:2 B4 C5:2 D5 | E5:3 E5:2 r | F5:3 F5:2 r | E5:4 r E5 | D5:3 D5:2 D5 | C5:3 C5:2 C5 | B4:2 C5 B4:2 G#4 | A4:4 r E4 |'; _w = 'Am Am F Am Dm Am E Am '
song('multiplication', 9, 6, _v + 'G5:3 E5:3 | F5:3 D5:3 | E5:3 C5:3 | B4:4 r E4 |' + _v, _w + 'C G7 Am E ' + _w, 'wave', 'one', env=0x95, henv=0x42, lo='E3')
# the dojo: Sakura, the old song for the koto
song('power', 10, 8, 'A4:2 A4:2 B4:4 | A4:2 A4:2 B4:4 | A4:2 B4:2 C5:2 B4:2 | A4:2 B4 A4 F4:4 | E4:2 C4:2 E4:2 F4:2 | E4:2 E4 C4 B3:4 | A4:2 B4:2 C5:2 B4:2 | A4:2 B4 A4 F4:4 |'
     'E4:2 C4:2 E4:2 F4:2 | E4:2 E4 C4 B3:4 | A4:2 A4:2 B4:4 | A4:2 A4:2 B4:4 | E4:2 F4:2 B4 A4 F4:2 | E4:4 r:4', 'Dm Dm Dm Dm,Bb Dm Dm,A4 Dm Dm,Bb Dm Dm,A4 Dm Dm Dm,Bb A4', 'pluck', 'two', env=0x93, henv=0x53, duty=0x40, hduty=0x40, up=5)
# the palace: Mozart, A Little Night Music: a call and its answer
_n = 'D5 D5:3 F#5 E5 D5 r | D5 C#5:3 E5 G5 C#5 r | E5 D5:3 F#5 E5 D5 r |'
song('implication', 8, 8, 'D5:2 r A4 D5:2 r A4 | D5 A4 D5 F#5 A5:2 r:2 | G5:2 r E5 G5:2 r E5 | G5 E5 C#5 E5 A4:2 r:2 |' + _n + 'D5 C#5 C#5 C#5 C#5 E5 G5 E5 |'
     'F#5:3 G5 A5:2 F#5:2 | E5:3 F#5 G5:2 E5:2 | D5:2 F#5:2 B5:2 A5:2 | G5:2 E5:2 C#5:2 A4:2 |' + _n + 'E5 G5 E5 C#5 D5:2 r:2', 'D D A7 A7 D A7 D A7 D A7 Bm,D Em,A7 D A7 D A7,D', 'pulse ' * 8 + 'roll ' * 4 + 'pulse ' * 4,
     'oom', env=0x94, henv=0x42)
# the castle: Bach, the famous toccata, but steady
song('advadd', 2, 48, music_notes.TOCCATA[0], h=music_notes.TOCCATA[1], b=music_notes.TOCCATA[2], env=0xA5, henv=0x54, hduty=0x40)
# the observatory: Beethoven, the Moonlight Sonata, first movement, the first 28 bars. A quarter is three 'eighths' here: the triplets
_t=lambda *g:' '.join(' '.join([x]*n) for x,n in g); _q='G#4:2.5 G#4:.5'
_m=['r:12']*4+['r:9 '+_q,'G#4:9 '+_q,'G#4:6 A4:6','G#4:6 F#4:3 B4:3','E4:3 r:9','r:9 G4:2.5 G4:.5','G4:9 G4:2.5 G4:.5','G4:9 F#4:3','F#4:6 G4:3 E4:3','F#4:6 F#4:6',
     'B3:3 r:6 B4:3','C5:9 A#4:3','B4:9 B4:3','C5:9 A#4:3','B4:6 B4:6','B4:6 A4:6','G4:6 F#4:6','C#4:6 C#4:3 C#4:3','r:9 C#5:2.5 C#5:.5','C#5:9 C#5:2.5 C#5:.5',
     'C#5:6 B#4:3 C#5:3','D#5:9 D#5:3','E5:6 D#5:3 C#5:3','r:3 G#4:3 A4:3 F#4:3']
_a='G#3 C#4 E4'
_h=[_t((_a,4)),_t((_a,4)),_t(('A3 C#4 E4',2),('A3 D4 F#4',2)),'G#3 B#3 F#4 G#3 C#4 E4 G#3 C#4 D#4 F#3 B#3 D#4','E3 G#3 C#4 '+_t((_a,3)),_t(('G#3 D#4 F#4',4)),_t((_a,
     2),('A3 C#4 F#4',2)),_t(('G#3 B3 E4',2),('A3 B3 D#4',2)),_t(('G#3 B3 E4',4)),_t(('G3 B3 E4',4)),_t(('G3 B3 F4',4)),
 'G3 C4 E4 G3 B3 E4 G3 C#4 E4 F#3 C#4 E4',_t(('F#3 B3 D4',2))+' G3 B3 C#4 E3 B3 C#4',_t(('F#3 B3 D4',2),('F#3 A#3 C#4',2)),_t(('B3 D4 F#4',2),('B3 D#4 F#4',2)),
     _t(('B3 E4 G4',4)),_t(('B3 D#4 F#4',4)),_t(('B3 E4 G4',4)),_t(('B3 D#4 F#4',2),('B3 D4 E#4',2)),_t(('B3 C#4 G#4',2),('A3 C#4 F#4',2)),_t(('G3 B3 D4',2),
     ('F#3 A3 D#4',2)),_t(('C#3 F#3 A3',2))+' C#3 F#3 G#3 C#3 E#3 G#3',
 'F#3 A3 C#4 A3 C#4 F#4 '+_t(('C#4 F#4 A4',2)),_t(('C#4 G#4 B4',4)),_t(('C#4 F#4 A4',2))+' B#3 F#4 A4 C#4 F#4 A4',_t(('D#4 F#4 G#4',4)),_t(('E4 G#4 C#5',
     2))+' D#4 F#4 A4 C#4 E4 A#4','B#4 B#3 D#4 G#4 B#3 D#4 A4 B#3 D#4 F#4 B#3 D#4']
_b=['C#3:12','B2:12','A2:6 F#2:6','G#2:6 G#2:6','C#3:12','B#2:12','C#3:6 F#2:6','B2:6 B2:6','E2:12','E2:12','D2:12','C2:3 B2:3 A#2:6','B2:6 E2:3 G2:3','F#2:6 F#2:6',
     'B2:12','B2:3 E2:3 G2:3 E2:3','B2:12','B2:3 E2:3 G2:3 E2:3','B2:6 G#2:6','E#2:6 F#2:6','B2:6 B#2:6','C#2:6 C#3:6','F#2:12','E#3:12','F#3:6 D#3:3 C#3:3',
     'B#2:9 B#2:3','C#3:6 F#2:3 G2:3','G#2:12']
song('le',9,12,'|'.join(_m),h='|'.join(_h),b='|'.join(_b),env=0xA6,henv=0x53)
# the laboratory: Grieg, In the Hall of the Mountain King, on tiptoe between the flasks
def _g(o):
    return '|'.join(' '.join(re.sub(r'^([A-G][#b]?)(\d)', lambda m: m[1] + str(int(m[2]) + o), x) for x in b.split()) for b in (
        'A3 B3 C4 D4 E4 C4 E4:2 | D#4 B3 D#4:2 D4 Bb3 D4:2 | A3 B3 C4 D4 E4 C4 E4 A4 | G4 E4 C4 E4 G4:2 r:2 | E4 F#4 G#4 A4 B4 G#4 B4:2 | C5 G#4 C5:2 B4 G#4 B4:2 | E4 F#4 G#4 A4 B4 G#4 B4:2 | C5 G#4 C5:2 B4:2 r:2').split('|'))
song('advmul', 7, 8, _g(0) + '|' + _g(1), 'Am B,Bb Am C E Am,E E Am,E ' * 2, 'off ' * 8 + 'pulse ' * 8, 'oom', env=0x92, henv=0x41, lo='A3')
# the computer hall: Bach, the prelude in C minor
_r = 'C5 Eb4 D4 Eb4 C4', 'C5 F4 E4 F4 C4', 'B4 F4 Eb4 F4 D4', 'C5 G4 F4 G4 Eb4', 'Eb5 Ab4 G4 Ab4 Eb4', 'D5 F#4 E4 F#4 D4', 'D5 G4 F#4 G4 D4', 'C5 E4 D4 E4 C4', 'C5 F4 E4 F4 C4', 'Bb4 F4 Eb4 F4 D4', 'Bb4 G4 F4 G4 Eb4', 'Ab4 G4 F4 G4 Eb4', 'Ab4 D4 C4 D4 Bb3', \
     'G4 Eb4 D4 Eb4 Bb3', 'Ab4 F4 E4 F4 C4', 'B4 F4 Eb4 F4 D4'
_a = 'C3 G3 F3 G3 Eb3', 'C3 Ab3 G3 Ab3 F3', 'C3 Ab3 G3 Ab3 F3', 'C3 G3 F3 G3 Eb3', 'C3 Ab3 G3 Ab3 Eb3', 'C3 A3 G3 A3 F#3', 'Bb2 Bb3 A3 Bb3 G3', 'Bb2 C4 Bb3 C4 G3', 'Ab2 Ab3 G3 Ab3 F3', 'Ab2 Bb3 Ab3 Bb3 F3', 'G2 Bb3 Ab3 Bb3 Eb3', 'C3 Ab3 G3 Ab3 Eb3', 'Bb2 F3 Eb3 F3 D3', \
     'Eb3 Bb3 Ab3 Bb3 G3', 'F3 C4 Bb3 C4 Ab3', 'G2 G3 F3 G3 D3'
def _x(q): q = q.split(); return s16(' '.join((q + q[1:4]) * 2))
song('algorithm', 7, 8, '|'.join(map(_x, _r)), 'Cm Fm G7 Cm Ab D Gm C7 Fm Bb Eb Ab Bb7 Eb Fm G7', 'pah', b='|'.join(map(_x, _a)), env=0x82, henv=0x43)
# the bakery: Strauss, The Blue Danube, from around the corner
song('divisibility', 8, 6, 'C4:2 E4:2 G4:2 | G4:2 G5:2 G5:2 | r:2 E5:2 E5:2 | r:4 C4:2 | C4:2 E4:2 G4:2 | G4:2 G5:2 G5:2 | r:2 F5:2 F5:2 | r:4 B3:2 | B3:2 D4:2 A4:2 | A4:2 A5:2 A5:2 | r:2 F5:2 F5:2 | r:4 B3:2 |'
     'B3:2 D4:2 A4:2 | A4:2 A5:2 A5:2 | r:2 E5:2 E5:2 | r:4 C4:2 | C4:2 E4:2 G4:2 | C5:2 C6:2 C6:2 | r:2 G5:2 G5:2 | r:4 C4:2 | C4:2 E4:2 G4:2 | C5:2 C6:2 C6:2 | r:2 A5:2 A5:2 | r:4 D4:2 |'
     'D4:2 F4:2 A4:2 | A4:2 F#4:2 G4:2 | E5:4 r:2 | C5:4 r:2 | E4:4 D4:2 | A4:4 G4:2 | C4:4 r:2 | r:6', 'C C C C C C G7 G7 G7 G7 G7 G7 G7 G7 C C C C C C C C F F Dm Dm C C C G7 C C', 'pah', 'waltz', env=0x94, henv=0x43)
# the temple: the title's Canon comes back at the end of the way (the same bars, so it takes no room)
SONGS.append({**next(s for s in SONGS if s['name'] == 'title'), 'name': 'prime'})
# ---- a level: Mozart, the great G minor symphony; between its phrases there is room to think
_f = 'D5:2 Eb5 D5 D5:2 Eb5 D5 | D5:2 Bb5:2 r:2 Bb5 A5 | G5:2 G5 F5 Eb5:2 Eb5 D5 | C5:2 C5:2 r:2 D5 C5 | C5:2 D5 C5 C5:2 D5 C5 | C5:2 A5:2 r:2 A5 G5 | F#5:2 F#5 Eb5 D5:2 D5 C5 | Bb4:2 Bb4:2 r:4 |'
_k = 'Gm Gm Eb Cm D7 D7 D7 Gm '
song('battle', 7, 8, _f + 'G4:2 r:6 | r:8 | r:4 G4 A4 Bb4:2 | C5:3 r:5 | r:4 A4 Bb4 C5:2 | D5:3 r:5 | r:4 C5:2 Bb4:2 | A4:3 r:3 Eb5 D5 |' + _f + 'r:8 |' * 7 + 'r:6 Eb5 D5',
     _k + 'Gm Eb Cm F F7 Bb Cm D ' + _k + 'Gm Eb Bb F Gm Cm D D7', ('pulse ' * 8 + 'roll ' * 8) * 2, 'beat', env=0x84, henv=0x42)
# ---- the results: Beethoven, Ode to Joy
_o = 'F#5:2 F#5:2 G5:2 A5:2 | A5:2 G5:2 F#5:2 E5:2 | D5:2 D5:2 E5:2 F#5:2 |'
song('victory', 5, 8, _o + 'F#5:3 E5 E5:2 r:2 |' + _o + 'E5:3 D5 D5:2 r:2 | E5:2 E5:2 F#5:2 D5:2 | E5:2 F#5 G5 F#5:2 D5:2 | E5:2 F#5 G5 F#5:2 E5:2 | D5:2 E5:2 A4:2 r:2 |' + _o + 'E5:3 D5 D5:2 r:2',
     'D G,A Bm,D A7 D G,A Bm,D A7,D A7,D A7,D A7,D Bm,A D G,A Bm,D A7,D', 'run', 'walk', env=0xA4, henv=0x52, drums=[[(3, 4), (2, 4), (3, 4), (2, 4)]] * 3 + [[(3, 4), (2, 4), (3, 4), (2, 2), (2, 2)]])
SONGS[-1]['d'] *= 4
# ---- Claude: Bach, the Badinerie from the second orchestral suite; the end of the second part is arranged. x. is a sixteenth. The upbeat is the last bar: JG_ENTER_CLAUDE plays it, too
def h16(t): return ' '.join(x[:-1] + ':.5' if x[-1] == '.' else x for x in t.replace('|', ' | ').split())
_o = 'F#5 B5. F#5. D5 F#5. D5. |'
song('claude', 7, 4, h16(_o + 'B4 r F#4. B4. D5. B4. | C#5. B4. C#5. B4. A#4. C#5. E5. C#5. | D5 B4 B5 D6. B5. |' + _o + 'B4 D5 D5 D5 | B5 D5 D5 C#5 | C#5 F#5 F#5 F#5 | A5 F#5 F#5 F5 |'
     'F#5. C#5. F#5. A5. G#5. C#5. G#5. B5. | A5. G#5. A5. F#5. F5. F#5. G#5. F5. | F#5 r F#5 A5. F#5. | C#5 F#5. C#5. A4 C#5. A4. | F#4 r E5. G5. F#5. E5. | D5 F#5. E5. D5 B4 |'
     'E5. D5. C#5. B4. A#4. C#5. E5. C#5. | D5. B4. F#5. D5. C#5. E5. A#4. C#5. | B4 F#4 B4 r | r:2 B5 D6. B5.'),
     'Bm Bm F# Bm Bm Bm G,A D,F#m D,C# F#m,C# F#m,C# F#m F#m Em Bm F# Bm,F# Bm Bm', 'off', 'beat', env=0x83, henv=0x31, duty=0x40, lo='A3')
# ---- the credits: Handel, See, the conquering hero comes (Judas Maccabaeus), with drums; the passage between is arranged freely
_a = 'A5:3.5 r:.5 F#5:3 G5 | A5:3.5 r:.5 D5:3.5 r:.5 | E5 F#5 G5 A5 G5:2 F#5:2 | E5:6 r:2 | A5:3.5 r:.5 F#5:3 G5 | A5:3.5 r:.5 D5:3.5 r:.5 | G5 F#5 E5 D5 E5:3 D5 | D5:6 r:2 |'
_b = 'F#5 E5 F#5 G5 F#5:2 F#5:2 | E5 D5 E5 F#5 E5:2 E5:2 | D5 C#5 D5 E5 D5:2 B4:2 | C#5:6 r:2 | F#5 E5 F#5 G5 F#5:2 B5:2 | A5 G5 F#5 E5 D5:2 G5:2 | F#5:2 E5:2 D5:2 B4:2 | E5:4 A5:4 |'
_hi = 'A5:3.5 r:.5 F#5:3 G5 | A5:3.5 r:.5 D6:3.5 r:.5 | E5 F#5 G5 A5 G5:2 F#5:2 | E5:6 r:2 | D6:3.5 r:.5 A5:3 B5 | A5:3.5 r:.5 D5:3.5 r:.5 | G5 F#5 E5 D5 E5:3 D5 | D5:6 r:2'
_c = 'D D A7,D A D D,Bm G,A D '
song('credits', 9, 8, _a + _b + _hi, _c + 'Bm A G A D,G D,G D,Em A7 ' + _c, 'chug ' * 8 + 'roll ' * 8 + 'chug ' * 8, 'walk', env=0xB6, henv=0x52, lo='A3',
     drums=([[(1, 4), (2, 4), (1, 4), (2, 2), (2, 2)]] * 3 + [[(1, 4), (2, 2), (2, 2), (1, 2), (2, 1), (2, 1), (2, 2), (2, 2)]]) * 6)

# ---- jingles: (note, frames) for melody, harmony and bass; most from the motif of counting, four steps up the scale (1 2 3 5). JG_* in common.h
def j(text, low=3): return [(note(t.split(':')[0], low), int(t.split(':')[1])) for t in text.split()]
# into a level: the motif of its music climbs, faster and faster; the last two notes (one, for a boss) are its upbeat
def enter():
    m = 'G4:7 A4:7 Bb4:7 A4:6 Bb4:6 C5:6 Bb4:5 C5:5 D5:5 C5:4 D5:4 Eb5:4 D5:3 Eb5:3 F#5:3 G5:3 A5:3 Bb5:3 C6:3 D6:12 Eb5:14 D5:14'
    h = 'D4:21 Eb4:18 F#4:15 A4:12 C5:9 Eb5:12 F#5:12 r:28'; b = ' '.join(['D3:7'] * 3 + ['D3:6'] * 3 + ['D3:5'] * 3 + ['D3:4'] * 3 + ['D3:3'] * 7 + ['D3:12', 'r:28'])
    return m, h, b, [(3, 21), (3, 18), (3, 15), (3, 12)] + [(2, 3)] * 7 + [(1, 40)]
def enter_claude():
    m = 'B3:7 D4:7 F#4:7 D4:6 F#4:6 B4:6 F#4:5 B4:5 D5:5 B4:4 D5:4 F#5:4 D5:3 E5:3 F#5:3 G5:3 A#5:3 B5:3 C#6:3 A#5:12 B5:14 D6:7 B5:7'
    h = 'F#3:21 B3:18 D4:15 F#4:12 A#4:9 C#5:12 E5:12 r:28'; b = ' '.join(['B2:7'] * 3 + ['B2:6'] * 3 + ['B2:5'] * 3 + ['B2:4'] * 3 + ['F#2:3'] * 7 + ['F#2:12', 'r:28'])
    return m, h, b
def enter_boss():
    g = [('G4', 'C5', 6, 14), ('Ab4', 'D5', 5, 12), ('B4', 'F5', 5, 10), ('D5', 'Ab5', 4, 8), ('F5', 'B5', 3, 6), ('G5', 'C6', 3, 18)]
    m = ' '.join(f'{a}:{n} {a}:{n} {a}:{n} {z}:{l}' for a, z, n, l in g); h = ' '.join(f'{x}:{3 * n} {y}:{l}' for (x, y), (_, _, n, l) in zip((('Eb4', 'Eb4'), ('F4', 'F4'), ('F4', 'Ab4'), ('Ab4', 'B4'), ('B4', 'D5'), ('Eb5', 'Eb5')), g))
    b = ' '.join(f'{x}:{3 * n} {x}:{l}' for x, (_, _, n, l) in zip(('C3', 'B2', 'G2', 'B2', 'G2', 'C3'), g))
    return m, h, b, [x for _, _, n, l in g for x in ((2, n), (2, n), (2, n), (1, l))]
JINGLES = [
 ('enter', *enter()),
 ('world', 'C5:7 D5:7 E5:7 G5:14 A5:7 B5:7 C6:14 B5:7 C6:7 D6:14 C6:54', 'E4:21 E4:14 F4:14 E4:14 G4:14 F4:14 E4:54', 'C3:21 C3:14 F3:14 A3:14 G3:14 G3:14 C3:54'),
 ('start', 'C5:6 D5:6 E5:6 G5:28', 'r:18 E5:28', 'C3:18 C3:28'),
 ('perfect', 'G5:5 A5:5 B5:5 D6:26', 'r:15 B5:26', 'G3:15 G3:26'),
 ('unlock', 'r:6 G4:5 A4:5 B4:5 D5:5 G5:28', 'r:26 B4:28', 'r:6 G3:20 G3:28'),
 ('enter_boss', *enter_boss()),
 ('medal', 'C5:8 C5:4 D5:4 E5:12 G5:12 F5:8 E5:8 F5:8 A5:12 G5:8 C6:50', 'E4:16 C4:12 E4:12 A4:24 C5:12 B4:8 E5:50', 'C3:16 C3:12 C3:12 F3:24 F3:12 G3:8 C3:50'),
 ('enter_claude', *enter_claude())]
SFX = {'coin': 'B5:4 E6:12', 'bling': 'E6:2 B6:4', 'reveal': 'C6:3 E6:3 G6:3', 'magic': 'C6:3 G5:3 E6:3 C6:3 G6:3 E6:3 G6:12', 'goal': 'G5:4 C6:8',
       'fair': 'G5:12', 'good': 'G5:5 C6:14', 'great': 'G5:4 C6:4 E6:16', 'new': 'F5:5 A5:5 C6:5 A5:5 F6:22'}
# noises: envelope, polynomial counter, and what a sequence of them (noise, frames) sounds like
NOISES = [(0x91, 0x55), (0x51, 0x32), (0x71, 0x46),     # drums: 1 kick, 2 snare, 3 tom
          (0x81, 0x20), (0x1A, 0x44), (0x32, 0x43), (0xD2, 0x65), (0x61, 0x22)]   # a door: 4 latch, 5 swings (swells), 6 swings on, 7 falls shut, 8 lock
NSEQ = {'open': '4:5 5:9 6:12', 'close': '6:5 7:7 8:6'}


def check():
    """harsh clashes of the melody with the harmony or the bass on a beat"""
    for s in SONGS:
        line = lambda v: [n for bar in s[v] for n, d in bar for _ in range(d)]
        m, h, b = line('m'), line('h'), line('b')
        assert len(m) == len(h) == len(b), s['name']
        bad = sum(1 for i in range(0, len(m), 4) if 0 < m[i] < HOLD and (0 < h[i] < HOLD and (m[i] - h[i]) % 12 in (1, 6) or b[i] and (m[i] - b[i]) % 12 in (1, 6)))
        notes = sum(1 for bar in s['m'] for n, _ in bar if 0 < n < HOLD)
        sec = len(m) * s['unit'] / 59.7
        print(f"{s['name']:18} {sec:5.1f} s  {900 * 4 / s['unit'] / 4 * 59.7 / 60:4.0f} bpm  {notes / sec:4.1f} notes/s  clashes {bad}")


if __name__ == '__main__':
    pats, out = {}, []
    assert all(d * s['unit'] < 256 for s in SONGS for v in 'mhb' for bar in s[v] for _, d in bar)
    def pat(data, name=None):
        k = b''; l = 0                                               # a length only where it changes; every bar begins with one
        for n, d in data:
            while d:
                e = min(d, 126); d -= e
                if e != l: k += bytes([0x80 | e]); l = e
                k += bytes([n]); n = HOLD
        k += b'\xff'
        if k not in pats:
            pats[k] = name or f'p{len(pats)}'
            out.append(f'static const uint8_t {pats[k]}[] = {{' + ','.join(map(str, k)) + '};')
        return pats[k]
    def order(name, bs):
        out.append(f'static const uint8_t *const {name}[] = {{' + ','.join(pat(b) for b in bs) + ',0};')
        return name
    orders = {}
    def o(bs):
        k = repr(bs)
        if k not in orders: orders[k] = None; pp = [pat(b) for b in bs]; orders[k] = f'o{len(orders)}'; out.append(f'static const uint8_t *const {orders[k]}[] = {{' + ','.join(pp) + ',0};')
        return orders[k]
    songs = [f"    {{{{{o(s['m'])}, {o(s['h'])}, {o(s['b'])}, {o(s['d']) if s['d'] else 0}}}, {s['unit']}, 0x{s['env']:02X}, 0x{s['henv']:02X}, 0x{s['duty']:02X}, 0x{s['hduty']:02X}}},    /* {s['name']} */" for s in SONGS]
    jing = []
    for n, m, h, b, *d in JINGLES:
        m, h, b = j(m), j(h), j(b, 2); assert len({sum(d for _, d in x) for x in (m, h, b)}) == 1, (n, [sum(d for _, d in x) for x in (m, h, b)])
        assert not d or sum(q for _, q in d[0]) == sum(q for _, q in m), n
        jing.append(f"    {{{{{o([m])}, {o([h])}, {o([b])}, {o(d) if d else 0}}}, 1, 0xB4, 0x63, 0x80, 0x40}},    /* {n} */")
    with open('src/gb/generated/music.c', 'w') as f:
        f.write('#pragma bank 12\n/* generated by gen_music.py. A bar is notes up to 0xFF, a length (0x80 + n) before the first and wherever it changes; a voice is a list of bars. player.c plays them. */\n'
                '#include <stdint.h>\n#include "common.h"\n' + '\n'.join(out) + '\n')
        for n, t in SFX.items(): f.write(f'const uint8_t s_{n}[] = {{' + ','.join(f'{a},{d}' for a, d in j(t)) + ',0xFF};\n')
        for n, t in NSEQ.items(): f.write(f'const uint8_t n_{n}[] = {{' + ','.join(x.replace(':', ',') for x in t.split()) + ',0xFF};\n')
        f.write('const uint8_t noises[][2] = {' + ','.join(f'{{0x{a:02X},0x{b:02X}}}' for a, b in NOISES) + '};\n')
        f.write('const Song songs[] = {      /* by M_* */\n' + '\n'.join(songs) + '\n};\nconst Song jingles[] = {    /* by JG_* */\n' + '\n'.join(jing) + '\n};\n')
    check()
    size = sum(map(len, pats)) + sum(2 * (len(eval(k)) + 1) for k in orders) + 13 * len(songs)
    print(len(SONGS), 'songs,', len(pats), 'bars,', size, 'bytes')
