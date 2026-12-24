"""The music of nng-gb: writes gb/music.c (bank 12), which gb/player.c plays.

Every place has a tune of its own, 16 bars in the form A A' B B', slow enough to stay in the background for a long time. The game's
motif is counting, four steps up the scale (1 2 3 5): it opens the title, the world map, the house and the jingles. In
a level one hears its world's tune again, slower and thinner (think()), so that there is room to think; only the last level of
a world has the dramatic boss theme.

A tune is written as a melody and one chord (or two) per bar; the harmony (square 1) and the bass (wave) follow from the chords in
a style. Lengths are in eighths: 'C5' 'C5:2' 'r'. A song's unit is the length of a sixteenth in frames. Identical bars are
stored once."""
import re

SEMI = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def note(s, low=3):
    """square channels: C3 = 1; the wave channel sounds an octave lower with the same number: C2 = 1 (low = 2)"""
    if s == 'r': return 0
    m = re.fullmatch(r'([A-G])([#b]?)(\d)', s)
    n = SEMI[m[1]] + {'': 0, '#': 1, 'b': -1}[m[2]] + (int(m[3]) - low) * 12 + 1
    assert 1 <= n <= 48, s
    return n


def bars(text, per):
    out = []
    for b in text.replace('\n', ' ').split('|'):
        x = []
        for tok in b.split():
            a, _, d = tok.partition(':')
            x.append((note(a), int(d or 1) * 2))
        assert sum(d for _, d in x) == per * 2, (b, sum(d for _, d in x) / 2)
        out.append(x)
    assert len(out) == 16, len(out)
    return out


def chord(name):
    """pitch classes: root, third (or the fourth of a chord without one: 'E5'), fifth"""
    m = re.fullmatch(r'([A-G][#b]?)(m|5)?', name)
    r = (note(m[1] + '4') - 1) % 12
    return (r, (r + {'m': 3, '5': 7}.get(m[2], 4)) % 12, (r + 7) % 12)


def near(pc, lo):            # the lowest note of this pitch class from lo on
    n = lo
    while (n - 1) % 12 != pc: n += 1
    return n


def harm(style, ch, half, bar):
    """one bar (or half of one) of harmony over a chord; half: its length in eighths"""
    lo = note('A3')
    t = sorted(near(p, lo) for p in set(chord(ch)))
    if len(t) == 2: t.append(t[0] + 12)
    a, b, c = t; up = a + 12
    e = lambda *ns: [(n, 2) for n in ns]
    if style == 'arp': p = e(a, b, c, b, up, c, b, c) if half == 8 else e(a, b, c, up, c, b) if half == 6 else e(a, b, c, b)
    elif style == 'slow': p = [(a, 4), (b, 4), (c, 4), (b, 4)] if half == 8 else [(a, 4), (b, 4), (c, 4)] if half == 6 else [(a, 4), (c, 4)]
    elif style == 'sus': p = [(b, 8), (c, 8)] if half == 8 else [(b, 12)] if half == 6 else [(b, 8)]
    elif style == 'off': p = [(0, 4), (b, 2), (0, 2), (0, 4), (c, 2), (0, 2)][:8 if half == 8 else 3 if half == 4 else 0] if half != 6 else [(0, 4), (b, 3), (0, 1), (c, 3), (0, 1)]
    elif style == 'chug': p = [(0, 2), (b, 1), (0, 1), (c, 1), (0, 1), (b, 1), (0, 1)] * (half // 4)
    elif style == 'pluck': p = [(0, 4), (b, 4), (0, 4), (c, 4)] if half == 8 else [(0, 4), (c, 4)]
    elif style == 'tango': p = [(0, 6), (b, 2), (c, 4), (b, 2), (0, 2)] if half == 8 else [(0, 4), (b, 2), (0, 2)]
    assert sum(d for _, d in p) == half * 2, (style, half, p)
    return p


def bassline(style, ch, half, bar):
    r, _, f = chord(ch)
    lo = note('G2', 2); r = near(r, lo); f = near(f, lo)
    if style == 'long': p = [(r, half * 2 - 1), (0, 1)]
    elif style == 'root5': p = [(r, 7), (0, 1), (f, 7), (0, 1)] if half == 8 else [(r, 7), (0, 1)] if half == 4 else [(r, 5), (0, 1), (f, 5), (0, 1)]
    elif style == 'waltz': p = [(r if bar % 2 == 0 else f, 4), (0, 8)] if half == 6 else None
    elif style == 'walk': p = [(r, 3), (0, 1), (f, 3), (0, 1)] * (half // 4)
    elif style == 'heart': p = [(r, 1), (0, 1), (r, 3), (0, 7)]             # a heartbeat
    elif style == 'tango': p = [(r, 5), (0, 1), (f, 1), (0, 1), (r + 12 if r < 13 else r, 3), (0, 1), (f, 3), (0, 1)] if half == 8 else [(r, 5), (0, 1), (r, 1), (0, 1)]
    elif style == 'drive': p = [(r, 3), (0, 1), (r, 1), (0, 1), (r, 1), (0, 1)] * (half // 4)
    elif style == 'pulse': p = [(r, 1), (0, 3), (r, 1), (0, 3)] * (half // 4)
    assert sum(d for _, d in p) == half * 2, (style, half, p)
    return p


def accomp(f, style, chords, per):
    out = []
    for i, c in enumerate(chords.split()):
        cs = c.split(',')
        out.append([x for k in cs for x in f(style, k, per // len(cs), i)])
    assert len(out) == 16, len(out)
    return out


SONGS, BY = [], {}


def song(name, unit, per, chords, mel, harmony, bass, env, henv, duty=0x80, hduty=0x40, drums=None):
    s = dict(name=name, unit=unit, per=per, chords=chords, m=bars(mel, per), h=accomp(harm, harmony, chords, per),
             b=accomp(bassline, bass, chords, per), d=drums, env=env, henv=henv, duty=duty, hduty=hduty)
    SONGS.append(s); BY[name] = s


def think(src, name, unit, harmony='slow', env=0x65, henv=0x44):
    """a tune one can think to: slower, a slow broken chord, and the melody only in every other phrase"""
    t = BY[src]; rest = [(0, t['per'] * 2)]
    m = [t['m'][i] if i % 8 < 4 else rest for i in range(16)]
    m[4] = [(t['m'][4][0][0], t['per']), (0, t['per'])]          # the phrase ends on the note that would come next
    SONGS.append(dict(t, name=name, unit=unit, m=m, h=accomp(harm, harmony, t['chords'], t['per']),
                      b=accomp(bassline, 'long', t['chords'], t['per']), d=None, env=env, henv=henv, duty=0x80, hduty=0x80))


# envelopes: volume * 16 + pace (larger: the note fades more slowly)
# ---- the world map: calm, wide, pentatonic; the counting motif G A B D. 81 beats a minute
song('map', 11, 8, 'G Em C D G Em C,D G C G Am D C Bm Am,D G', '''
  G4 A4 B4 D5:3 B4:2 | A4:2 G4:4 r:2 | G4 A4 B4 E5:3 D5:2 | A4:6 r:2 |
  G4 A4 B4 D5:3 G5:2 | E5:4 D5:2 B4:2 | E5:2 D5:2 B4:2 A4:2 | G4:6 r:2 |
  G5:3 E5 D5:2 E5:2 | D5:4 B4:4 | C5:3 D5 E5:2 C5:2 | D5:6 r:2 |
  G5:3 E5 D5:2 E5:2 | F#5:4 D5:4 | E5:2 C5:2 B4:2 A4:2 | G4:6 r:2''', 'arp', 'root5', 0x96, 0x43)
# ---- the title: the motif at its plainest, bright and friendly
song('title', 8, 8, 'C Am F G C Am F,G C F C Dm G F Em Dm,G C', '''
  C5 D5 E5 G5:3 E5:2 | C5 D5 E5 A5:3 G5:2 | A5:2 G5 F5 E5:2 F5:2 | D5:6 r:2 |
  C5 D5 E5 G5:3 E5:2 | C5 D5 E5 C6:3 A5:2 | A5:2 F5:2 E5:2 D5:2 | C5:6 r:2 |
  A5:3 C6 A5:2 F5:2 | G5:3 E5 C5:2 E5:2 | F5:3 A5 F5:2 D5:2 | G5:6 r:2 |
  A5:3 C6 A5:2 F5:2 | G5:3 B5 G5:2 E5:2 | F5:2 D5:2 E5:2 D5:2 | C5:6 r:2''', 'arp', 'walk', 0xA5, 0x53)
# ---- the last level of a world: E minor, a driving bass, the motif turned dark (E F# G), the flat second degree before the end
song('boss', 7, 8, 'Em C Am B Em C Am,B Em C G D B Am Em F B', '''
  E5:6 F#5 G5 | E5:4 C5:4 | A5:6 G5 E5 | F#5:4 D#5:4 |
  E5:6 F#5 G5 | C6:4 G5:4 | A5:2 C6:2 B5:2 D#5:2 | E5:6 r:2 |
  G5:3 E5 G5:2 C6:2 | B5:6 r:2 | A5:3 F#5 A5:2 D6:2 | B5:6 r:2 |
  C6:4 A5:4 | B5:4 G5:4 | A5:4 F5:2 C5:2 | B4:2 D#5:2 F#5:2 B5:2''', 'chug', 'drive', 0xB6, 0x62, 0x80, 0x40,
     drums=[[(1, 8), (2, 8)]] * 7 + [[(1, 8), (2, 4), (3, 2), (3, 2)]] + [[(1, 6), (1, 2), (2, 8)]] * 7 + [[(1, 4), (3, 4), (3, 2), (3, 2), (2, 4)]])
# ---- the files: the title once more, half asleep
think('title', 'files', 11)
# ---- the hero's house: the motif by the fireside
song('house', 10, 8, 'F Dm Bb C F Dm Gm,C F Bb F Gm C Bb Am Gm,C F', '''
  F5 G5 A5 C6:3 A5:2 | A5:2 F5:4 r:2 | D5:2 F5:2 Bb5:3 A5 | G5:6 r:2 |
  F5 G5 A5 C6:3 A5:2 | A5:2 F5:2 D5:4 | Bb4:2 D5:2 E5:2 G5:2 | F5:6 r:2 |
  D5:3 F5 Bb5:4 | A5:3 F5 C5:4 | D5:3 G5 Bb5:4 | G5:6 r:2 |
  D5:3 F5 Bb5:4 | E5:2 C5:2 A4:4 | Bb4:2 D5:2 G5:2 E5:2 | F5:6 r:2''', 'slow', 'root5', 0x86, 0x54)
think('house', 'library', 13)
# ---- the trophy room: a small procession
song('trophy', 9, 8, 'Eb Bb Cm Ab Eb Bb Ab,Bb Eb Ab Eb Fm Bb Ab Gm Fm,Bb Eb', '''
  Eb5:3 Eb5 G5:2 Bb5:2 | F5:4 D5:4 | Eb5:3 Eb5 G5:2 Eb5:2 | C5:6 r:2 |
  Eb5:3 Eb5 G5:2 Bb5:2 | Bb5:3 Ab5 F5:4 | Ab5:2 C5:2 D5:2 F5:2 | Eb5:6 r:2 |
  C5:3 Eb5 Ab5:4 | G5:3 Eb5 Bb4:4 | F5:3 G5 Ab5:4 | F5:6 r:2 |
  C5:3 Eb5 Ab5:4 | G5:3 D5 Bb4:4 | C5:2 F5:2 D5:2 F5:2 | Eb5:6 r:2''', 'sus', 'root5', 0x96, 0x57)
# ---- the shop: Alfons enters to a tango
song('shop', 8, 8, 'Cm G G Cm Cm Fm G Cm Ab Eb Fm G Ab Eb Fm,G Cm', '''
  G5:3 Eb5 C5:2 Eb5:2 | D5:3 B4 G4:4 | F5:3 D5 B4:2 D5:2 | Eb5:6 r:2 |
  G5:3 Eb5 C5:2 G5:2 | Ab5:3 G5 F5:4 | F5:2 D5:2 G5:2 B4:2 | C5:6 r:2 |
  C5:3 Eb5 Ab5:4 | G5:3 Eb5 Bb4:4 | Ab5:3 F5 C5:4 | G5:6 r:2 |
  C5:3 Eb5 Ab5:4 | G5:3 Bb5 G5:4 | Ab5:2 F5:2 D5:2 B4:2 | C5:6 r:2''', 'tango', 'tango', 0x94, 0x52, 0x40)
# ---- the sandbox: open and unhurried
song('sandbox', 12, 8, 'C Am F G C Em F G Am Em F C Dm Em F,G C', '''
  E5:4 G5:4 | C5:6 r:2 | A5:4 E5:4 | D5:6 r:2 |
  G5:3 E5 G5:4 | B5:6 r:2 | A5:3 G5 F5:2 C5:2 | D5:6 r:2 |
  C5:2 E5:2 A5:4 | G5:4 B4:4 | A4:2 C5:2 F5:2 A5:2 | G5:6 r:2 |
  F5:4 A5:4 | G5:4 E5:4 | C5:4 D5:4 | E5:6 r:2''', 'slow', 'long', 0x76, 0x44)

# ---- the worlds
# the school: upright, a little ceremonious
song('tutorial', 9, 8, 'D G Em A D Bm Em,A D A D Bm Em G D Em,A D', '''
  D5:2 F#5:2 A5:2 F#5:2 | B5:3 A5 G5:2 F#5:2 | E5:2 G5:2 B5:2 G5:2 | A5:6 r:2 |
  D5:2 F#5:2 A5:2 F#5:2 | B5:3 A5 F#5:2 D5:2 | G5:2 F#5:2 E5:2 C#5:2 | D5:6 r:2 |
  E5:2 C#5:2 A4:2 C#5:2 | F#5:3 E5 D5:4 | F#5:2 D5:2 B4:2 D5:2 | G5:3 F#5 E5:4 |
  B5:2 A5:2 G5:2 F#5:2 | A5:3 F#5 D5:4 | E5:2 G5:2 E5:2 C#5:2 | D5:6 r:2''', 'off', 'root5', 0x95, 0x52)
# the hospital: a cradle song over a quiet heartbeat
song('addition', 10, 6, 'F C Dm C Bb F Gm C F C Dm Bb Gm C F C', '''
  C5:2 F5:2 A5:2 | G5:4 E5:2 | F5:2 E5:2 D5:2 | C5:5 r | D5:2 F5:2 Bb5:2 | A5:4 F5:2 | G5:2 F5:2 D5:2 | E5:5 r |
  C5:2 F5:2 A5:2 | G5:4 E5:2 | F5:2 A5:2 G5:2 | F5:4 D5:2 | Bb5:2 A5:2 G5:2 | E5:4 C5:2 | F5:5 r | r:6''', 'slow', 'heart', 0x86, 0x44)
# the mill: the wheel goes round and round
song('multiplication', 7, 6, 'G C G D G C D G Em Bm C G Em C D G', '''
  G4 B4 D5 G5:2 D5 | E5:2 D5 C5:3 | B4 D5 G5 B5:2 G5 | A5:5 r | G4 B4 D5 G5:2 D5 | E5:2 G5 E5:3 | D5 E5 F#5 A5:2 F#5 | G5:5 r |
  E5:2 F#5 G5:3 | F#5:2 D5 B4:3 | C5:2 E5 G5:2 E5 | D5:5 r | E5:2 F#5 G5:2 B5 | G5:2 E5 C5:3 | D5:2 E5 F#5:2 A5 | G5:5 r''', 'arp', 'root5', 0x94, 0x43)
# the dojo: plucked strings, five notes, much silence
song('power', 11, 8, 'Am F Am E5 Am F E5 A5 F C F E5 Am F E5 A5', '''
  A4:2 B4 C5 E5:4 | F5:2 E5:2 C5:4 | B4 C5 B4 A4 E5:4 | B4:6 r:2 |
  A4:2 B4 C5 E5:2 A5:2 | F5 E5 C5:2 A4:4 | B4:2 C5:2 E5:2 B4:2 | A4:6 r:2 |
  A5:3 F5 E5:4 | E5:3 C5 B4:4 | A5:3 F5 E5:2 C5:2 | B4:6 r:2 |
  C5:2 E5:2 F5:2 E5:2 | A5:4 F5:2 E5:2 | B4:2 C5 B4 E5:2 B4:2 | A4:6 r:2''', 'pluck', 'long', 0xA3, 0x53, 0x40, 0x40)
# the station: wheels on the rails, and a tune that calls and answers
song('implication', 9, 8, 'Bb Gm Eb F Bb Gm Cm,F Bb Eb Bb Cm Dm Eb Bb Cm,F Bb', '''
  F5:2 D5:2 F5:4 | G5:2 F5:2 D5:4 | G5:2 Eb5:2 G5:2 Bb5:2 | A5:6 r:2 |
  F5:2 D5:2 F5:4 | Bb5:2 A5:2 G5:4 | Eb5:2 G5:2 F5:2 C5:2 | Bb4:6 r:2 |
  G5:3 F5 Eb5:2 G5:2 | F5:3 Eb5 D5:4 | Eb5:3 D5 C5:2 Eb5:2 | D5:4 A4:4 |
  G5:3 F5 Eb5:2 G5:2 | D5:2 F5:2 Bb5:4 | G5:2 Eb5:2 C5:2 A4:2 | Bb4:6 r:2''', 'chug', 'root5', 0x95, 0x42)
# the castle: an old song of knights, dorian
song('advadd', 9, 6, 'Dm C Dm Am Dm G C Dm F C Dm Am F G Am Dm', '''
  D5:3 E5 F5:2 | E5:2 C5:2 G4:2 | A4:2 D5:2 F5:2 | E5:5 r | D5:3 E5 F5:2 | G5:2 B5:2 G5:2 | E5:3 D5 C5:2 | D5:5 r |
  A5:3 G5 F5:2 | G5:2 E5:2 C5:2 | F5:3 E5 D5:2 | E5:5 r | A5:3 G5 F5:2 | G5:2 D5:2 B4:2 | C5:2 E5:2 C5:2 | D5:5 r''', 'off', 'root5', 0xA5, 0x53)
# the observatory: far away and very small, lydian
song('le', 11, 8, 'F G F Em F G Am F Dm Em F G Dm Em F,G C', '''
  C5:3 E5 G5:4 | B5:3 A5 G5:4 | A5:2 G5:2 E5:2 C5:2 | B4:6 r:2 | C5:3 E5 G5:4 | B5:3 D6 B5:4 | C6:2 B5:2 A5:2 E5:2 | G5:6 r:2 |
  A5:3 F5 D5:4 | B5:3 G5 E5:4 | C6:3 A5 F5:2 A5:2 | B5:6 r:2 | A5:3 F5 D5:4 | G5:3 E5 B4:4 | A4:2 C5:2 D5:2 B4:2 | C5:6 r:2''', 'arp', 'long', 0x76, 0x43)
# the laboratory: on tiptoe between the flasks
song('advmul', 9, 8, 'Em Em Am B Em Em Am,B Em C G Am B C G Am,B Em', '''
  E5 r G5 r F#5 r B4 r | E5 F#5 G5 A5 B5:3 r | C6 r A5 r B5 r E5 r | D#5:2 F#5:2 B4:3 r |
  E5 r G5 r F#5 r B4 r | E5 F#5 G5 A5 B5:3 r | C6:2 A5:2 F#5:2 D#5:2 | E5:6 r:2 |
  G5:3 E5 C5:4 | G5:3 D5 B4:4 | A5 G5 E5 C5 A4:2 C5:2 | B4 r D#5 r F#5:3 r |
  G5:3 E5 C5:4 | D5:3 G5 B5:4 | A5:2 E5:2 F#5:2 D#5:2 | E5:6 r:2''', 'pluck', 'pulse', 0x93, 0x52, 0x40)
# the computer hall: an even pulse, long notes above it
song('algorithm', 8, 8, 'Am F C G Am F Dm E F G Em Am F G F,G Am', '''
  E5:6 C5 D5 | C5:4 A4:4 | G5:6 E5 F5 | D5:6 r:2 | E5:6 C5 D5 | A5:4 F5:4 | A5:2 G5:2 F5:2 D5:2 | E5:6 r:2 |
  A5:6 G5 F5 | G5:4 D5:4 | G5:6 E5 D5 | E5:6 r:2 | A5:6 G5 F5 | B5:4 G5:4 | A5:2 F5:2 G5:2 D5:2 | A5:6 r:2''', 'arp', 'pulse', 0x96, 0x42, 0x40, 0x00)
# the bakery: a waltz from around the corner
song('divisibility', 7, 6, 'G G G D D D D G G E Am Am C G D G', '''
  D5:2 G5:2 B5:2 | A5 B5 A5 G5 D5:2 | B4:2 D5:2 G5:2 | F#5:5 r | D5:2 F#5:2 A5:2 | G5 A5 G5 F#5 D5:2 | A4:2 D5:2 F#5:2 | G5:5 r |
  D5:2 G5:2 B5:2 | B5:4 G#5:2 | A5:2 E5:2 C5:2 | E5:5 r | G5:2 E5:2 C5:2 | B4:2 D5:2 G5:2 | A5:2 F#5:2 D5:2 | G5:5 r''', 'off', 'waltz', 0x95, 0x52, 0x40)
# the temple: a slow hymn
song('prime', 12, 8, 'Dm C Bb A5 Dm C Gm Dm F C Bb F Gm Dm C Dm', '''
  D5:4 A5:4 | G5:4 E5:4 | F5:4 D5:4 | E5:6 r:2 | D5:4 A5:4 | C6:4 G5:4 | Bb5:4 G5:4 | A5:6 r:2 |
  A5:4 C6:4 | G5:6 E5:2 | F5:4 Bb5:4 | A5:6 r:2 | G5:4 D5:4 | F5:4 A4:4 | E5:2 D5:2 E5:4 | D5:6 r:2''', 'sus', 'root5', 0x97, 0x57)
WORLDS = ['tutorial', 'addition', 'multiplication', 'power', 'implication', 'advadd', 'le', 'advmul', 'algorithm', 'divisibility', 'prime']
for w, u in zip(WORLDS, (12, 13, 12, 14, 12, 12, 14, 12, 12, 12, 14)): think(w, w + '_t', u, 'pluck' if w == 'power' else 'slow')

# ---- jingles: (note, frames) for melody, harmony and bass; all from the motif
def j(text, low=3): return [(note(t.split(':')[0], low), int(t.split(':')[1])) for t in text.split()]
JINGLES = [
 ('clear', 'C5:6 D5:6 E5:6 G5:12 C6:28', 'E4:18 G4:12 E5:28', 'C3:18 G3:12 C3:28'),
 ('world', 'C5:7 D5:7 E5:7 G5:14 A5:7 B5:7 C6:14 B5:7 C6:7 D6:14 C6:54', 'E4:21 E4:14 F4:14 E4:14 G4:14 F4:14 E4:54', 'C3:21 C3:14 F3:14 A3:14 G3:14 G3:14 C3:54'),
 ('start', 'C5:6 D5:6 E5:6 G5:28', 'r:18 E5:28', 'C3:18 C3:28'),
 ('perfect', 'G5:5 A5:5 B5:5 D6:26', 'r:15 B5:26', 'G3:15 G3:26'),
 ('unlock', 'r:6 G4:5 A4:5 B4:5 D5:5 G5:28', 'r:26 B4:28', 'r:6 G3:20 G3:28'),
 ('go', 'G4:6 A4:6 B4:6 D5:24', 'r:18 B4:24', 'G3:18 G3:24'),
 ('medal', 'C5:8 C5:4 D5:4 E5:12 G5:12 F5:8 E5:8 F5:8 A5:12 G5:8 C6:50', 'E4:16 C4:12 E4:12 A4:24 C5:12 B4:8 E5:50', 'C3:16 C3:12 C3:12 F3:24 F3:12 G3:8 C3:50')]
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
        assert len(m) == len(h) == len(b) == 32 * s['per'], s['name']
        bad = sum(1 for i in range(0, len(m), 4) if m[i] and (h[i] and (m[i] - h[i]) % 12 in (1, 6) or b[i] and (m[i] - b[i]) % 12 in (1, 6)))
        notes = sum(1 for bar in s['m'] for n, _ in bar if n)
        sec = len(m) * s['unit'] / 59.7
        print(f"{s['name']:18} {sec:5.1f} s  {900 * 4 / s['unit'] / 4 * 59.7 / 60:4.0f} bpm  {notes / sec:4.1f} notes/s  clashes {bad}")


if __name__ == '__main__':
    pats, out = {}, []
    assert all(d * s['unit'] < 256 for s in SONGS for v in 'mhb' for bar in s[v] for _, d in bar)
    def pat(data, name=None):
        k = bytes(x for n, d in data for x in (n, d)) + b'\xff'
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
    for n, m, h, b in JINGLES:
        m, h, b = j(m), j(h), j(b, 2); assert len({sum(d for _, d in x) for x in (m, h, b)}) == 1, (n, [sum(d for _, d in x) for x in (m, h, b)])
        jing.append(f"    {{{{{o([m])}, {o([h])}, {o([b])}, 0}}, 1, 0xB4, 0x63, 0x80, 0x40}},    /* {n} */")
    with open('gb/music.c', 'w') as f:
        f.write('#pragma bank 12\n/* generated by gen_music.py. A bar is (note, length) pairs up to 0xFF; a voice is a list of bars. player.c plays them. */\n'
                '#include <stdint.h>\n#include "common.h"\n' + '\n'.join(out) + '\n')
        for n, t in SFX.items(): f.write(f'const uint8_t s_{n}[] = {{' + ','.join(f'{a},{d}' for a, d in j(t)) + ',0xFF};\n')
        for n, t in NSEQ.items(): f.write(f'const uint8_t n_{n}[] = {{' + ','.join(x.replace(':', ',') for x in t.split()) + ',0xFF};\n')
        f.write('const uint8_t noises[][2] = {' + ','.join(f'{{0x{a:02X},0x{b:02X}}}' for a, b in NOISES) + '};\n')
        f.write('const Song songs[] = {      /* by M_* */\n' + '\n'.join(songs) + '\n};\nconst Song jingles[] = {    /* by JG_* */\n' + '\n'.join(jing) + '\n};\n')
    check()
    size = sum(map(len, pats)) + sum(2 * (len(eval(k)) + 1) for k in orders) + 13 * len(songs)
    print(len(SONGS), 'songs,', len(pats), 'bars,', size, 'bytes')
