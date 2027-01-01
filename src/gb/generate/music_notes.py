"""The longer pieces, note by note: melody, accompaniment, bass, in the notation of gen_music.py, which sets the tempo and the sound."""
# Air from the third orchestral suite: first violin, second violin, continuo; an 'eighth' is a sixteenth here. Bars 1 to 5, the second ending, then the second part
AIR = ['F#5:16 | ~:2 B5 G5:0.5 F#5:0.5 E5 D5 C#5 D5 C#5:3.5 B4:0.5 A4:4 | A5:9 F#5 C5 B4 E5 Eb5 A5 G5 | G5:9 E5 B4 A4 D5 C#5 G5 F#5 | F#5:6 Ab5 A5 D5:2 '
     'D5:0.5 E5:0.5 F#5:2 E5 E5 D5 | C#5 B4 B4:0.5 C#5:0.5 D5:3 C#5 B4 A4:8 | C#5:5 D5:0.5 C#5:0.5 B4:0.5 C#5:0.5 A4 A5:6 C5:2 | B4:2 B5:3 A5 G5 F#5 G5:4.5 '
     'F#5:0.5 E5:0.5 D5:0.5 C#5 B4 | Bb4 B4 C#5:3 D5 E5:3 F#5 G5:4 F#5:2 | E5 D5 C#5 B4 C#5 D5:0.5 E5:0.5 D5:2 B4:8 | D5:5 F#5 E5 D5 B5:6 A5 Ab5:0.5 '
     'F#5:0.5 | E5 A5 A4:2 B4:3 C#5:0.5 D5:0.5 C#5:3 B4 A4:4 | D5:6 F#5 E5 E5:6 G5 F#5 | F#5:6 A5 G5 G5:8 | A4:5 C#5 E5 G5 G5 E5 F#5:5 G5:0.5 A5:0.5 | D5:5 '
     'F#5 A5 C6 B5:6 D5:2 | C#5 E5 G5:4 B4:2 A4:2 E5 F#5:0.5 G5:1.5 F#5:2 E5 | D5:0.5 C#5:0.5 B4:2 C#5 D5:2 C#5 D5 D5:8',
    'D5:16 | ~:4 B4:4 A4:8 | ~:2 C5 B4 C5:2 A5 C5 B4:2 r:6 | B4:2 E5 D5 E5 F#5 G5 E5 A4:2 r:6 | A4:10 Ab4 A4 B4:2 Ab4:2 | A4:2 A4:2 A4:2 Ab4:2 E4:8 | A4:9 '
     'B4 C5:3 B4 A4 G4 | F#4:6 Eb5:2 E5:8 | ~:9 D5 C#5 B4 Bb4 B4 C#5:2 | B4:2 B4:2 B4:2 Bb4:2 F#4:8 | E4:4 F#4:4 B3:2 E4 F#4 Ab4 A4 B4:2 | ~:2 A4:4 Ab4:2 '
     'A4:8 | ~:2 B4 C5 B4 C#5 D5:4 C#5 B4 C#5 Eb5 E5:2 | ~:2 Eb5 C#5 Eb5 E5 F#5:3 Eb5 E5 B4 E4:4 | ~ C#4 E4 A4 C#5:2 A4:4 C#5 D5 D4:4 | ~:2 E4:2 F#4:4 G4:8 '
     '| ~:2 B4:2 E5:5 D5 C#5 B4 A4:2 B4:2 | A4:4 G4 F#4 G4:2 F#4:8',
    'D3:2 D4:2 C#4:2 C#3:2 B2:2 B3:2 A3:2 A2:2 | G2:2 G3:2 Ab3:2 Ab2:2 A2:2 A3:2 G3:2 G2:2 | F#2:2 F#3:2 E3:2 E2:2 Eb2:2 Eb3:2 B2:2 B3:2 | E2:2 E3:2 D3:2 '
     'D2:2 C#2:2 C#3:2 A2:2 A3:2 | D3:2 D4:2 C#4:2 C#3:2 B2:2 B3:2 Ab3:2 E3:2 | A3:2 D3:2 E3:2 E2:2 A2:8 | A2:2 A3:2 G3:2 G2:2 F#2:2 F#3:2 E3:2 E2:2 | '
     'Eb2:2 Eb3:2 F#3:2 B2:2 E3:2 E4:2 D4:2 D3:2 | C#3:2 C#4:2 B3:2 B2:2 Bb2:2 B2:2 C#3:2 Bb2:2 | B2:2 G3:2 E3:2 F#3:2 B2:2 B3:2 A3:2 A2:2 | Ab2:2 Ab3:2 '
     'F#3:2 F#2:2 E2:2 E3:2 D3:2 D2:2 | C#2:2 C#3:2 D3:2 E3:2 A2:2 A3:2 G3:2 G2:2 | F#2:2 F#3:2 G3:2 G2:2 Ab2:2 Ab3:2 A3:2 A2:2 | Bb2:2 Bb3:2 B3:2 B2:2 '
     'E3:2 E4:2 D4:2 D3:2 | C#3:2 C#4:2 A3:2 C#4:2 D4:2 D3:2 C3:2 C4:2 | B3:2 B2:2 A2:2 A3:2 G3:2 G2:2 F#2:2 F#3:2 | E3:2 E2:2 D2:2 D3:2 C#3:2 A2:2 D3:2 '
     'G3:2 | A3:2 G3:2 A3:2 A2:2 D2:8']
# Toccata in D minor, for the castle: in strict time and without a rest. The three calls over running notes, the cascade, the figures over the repeated A,
# then the beginning of the fugue, up to the dominant that leads back. A sixteenth has the length 3 here, so that triplets fit in
TOCCATA = ['A5:1.5 G5:1.5 A5:15 G5:1.5 F5:1.5 E5:1.5 D5:1.5 C#5:6 D5:18 | A4:1.5 G4:1.5 A4:15 E4:3 F4:3 C#4:6 D4:18 | A3:1.5 G3:1.5 A3:15 G3:1.5 F3:1.5 E3:1.5 '
     'D3:1.5 C#3:6 D3:18 | C#4:3 E4:3 G4:3 Bb4:3 C#5:3 E5:3 G5:3 Bb5:3 A5:3 F#5:3 D5:3 A4:3 F#4:3 A4:3 D5:3 A4:3 | D5:2 E5:2 C#5:2 D5:2 E5:2 C#5:2 D5:2 '
     'E5:2 C#5:2 D5:3 E5:3 F5:2 G5:2 E5:2 F5:2 G5:2 E5:2 F5:2 G5:2 E5:2 F5:3 G5:3 | A5:2 Bb5:2 G5:2 A5:2 Bb5:2 G5:2 A5:2 Bb5:2 G5:2 A5:6 G5:2 Bb5:2 E5:2 '
     'G5:2 Bb5:2 E5:2 F5:2 A5:2 D5:2 F5:2 A5:2 D5:2 | E5:2 G5:2 C5:2 E5:2 G5:2 C5:2 D5:2 F5:2 Bb4:2 D5:2 F5:2 Bb4:2 C5:2 E5:2 A4:2 C5:2 E5:2 A4:2 Bb4:2 '
     'D5:2 G4:2 Bb4:2 D5:2 G4:2 | A4:2 C5:2 F4:2 A4:2 C5:2 F4:2 G4:2 Bb4:2 E4:2 G4:2 Bb4:2 E4:2 F4:2 A4:2 D4:2 F4:2 A4:2 D4:2 E4:2 G4:2 C#4:2 E4:2 G4:2 '
     'C#4:2 | D4:3 F4:3 A4:3 D5:3 A4:3 F4:3 D4:3 A4:3 D5:3 E5:3 F5:3 D5:3 E5:3 F5:3 G5:3 E5:3 | F5:3 G5:3 A5:3 F5:3 G5:3 A5:3 Bb5:3 G5:3 A5:3 F5:3 G5:3 '
     'E5:3 F5:3 D5:3 E5:3 C#5:3 | D5:3 A4:3 F4:3 A4:3 D4:3 F4:3 A3:3 C#4:3 D4:3 A4:3 G4:3 A4:3 F4:3 A4:3 E4:3 A4:3 | D4:3 A4:3 C#4:3 A4:3 D4:3 A4:3 E4:3 '
     'A4:3 F4:3 A4:3 A3:3 A4:3 B3:3 A4:3 C#4:3 A4:3 | D4:3 A4:3 C#4:3 A4:3 D4:3 A4:3 E4:3 A4:3 F4:3 D5:3 C5:3 D5:3 Bb4:3 D5:3 A4:3 D5:3 | G4:3 D5:3 F#4:3 '
     'D5:3 G4:3 D5:3 A4:3 D5:3 Bb4:3 D5:3 D4:3 D5:3 E4:3 D5:3 F#4:3 D5:3 | G4:3 D5:3 F#4:3 D5:3 G4:3 D5:3 A4:3 D5:3 Bb4:3 G4:3 D5:3 G4:3 Bb4:3 G4:3 D5:3 '
     'G4:3 | Eb5:6 G4:6 Eb5:6 G4:6 C5:6 A4:6 C5:6 A4:6 | D5:6 F4:6 D5:6 F4:6 Bb4:6 G4:6 Bb4:6 G4:6 | C#5:6 E4:6 C#5:6 E4:6 A4:6 F4:6 A4:6 F4:6 | G4:6 C#4:6 '
     'G4:6 C#4:6 F4:6 D4:6 F4:6 D4:6 | E4:6 Bb3:6 E4:6 Bb3:6 A3:3 A5:3 G5:3 A5:3 F5:3 A5:3 E5:3 A5:3 | D5:3 A5:3 C#5:3 A5:3 D5:3 A5:3 E5:3 A5:3 F5:3 A5:3 '
     'A4:3 A5:3 B4:3 A5:3 C#5:3 A5:3 | D5:3 A5:3 C#5:3 A5:3 D5:3 A5:3 E5:3 A5:3 F5:3 A5:3 E5:3 A5:3 D5:3 A5:3 C5:3 A5:3 | Bb4:3 A5:3 C5:3 A5:3 D5:3 G5:3 '
     'Bb4:3 G5:3 E5:3 G5:3 D5:3 G5:3 C5:3 G5:3 Bb4:3 G5:3 | A4:3 G5:3 Bb4:3 G5:3 C5:3 F5:3 A4:3 F5:3 D5:3 F5:3 C5:3 F5:3 Bb4:3 F5:3 A4:3 F5:3 | G4:3 F5:3 '
     'A4:3 F5:3 Bb4:3 E5:3 G4:3 E5:3 C#5:3 E5:3 Bb4:3 E5:3 A4:3 E5:3 G4:3 E5:3 | F4:3 E5:3 G4:3 E5:3 A4:3 D5:3 F4:3 D5:3 E4:3 E5:3 E4:3 E5:3 F4:3 D5:3 F4:3 '
     'D5:3 | Bb4:3 C#5:3 Bb4:3 C#5:3 A4:3 D5:3 F4:3 D5:3 E4:3 E5:3 E4:3 E5:3 F4:3 D5:3 F4:3 D5:3 | E4:3 D5:3 C#5:3 D5:3 B4:3 D5:3 C#5:3 B4:3 C#5:12 E4:3 '
     'G4:3 F4:3 E4:3',
    'F3:3 A3:3 D4:3 A3:3 F3:3 A3:3 D4:3 A3:3 E3:3 C#4:3 F3:3 A3:3 D4:3 A3:3 D4:3 A3:3 | F3:3 A3:3 D4:3 A3:3 F3:3 A3:3 D4:3 A3:3 E3:3 C#4:3 F3:3 A3:3 D4:3 '
     'A3:3 D4:3 A3:3 | D4:3 F4:3 A4:3 F4:3 D4:3 F4:3 A4:3 F4:3 E4:3 A4:3 D4:3 F4:3 A4:3 F4:3 A4:3 F4:3 | Bb3:3 G3:3 Bb3:3 G3:3 Bb3:3 G3:3 Bb3:3 G3:3 F#3:3 '
     'A3:3 D4:3 A3:3 F#3:3 A3:3 D4:3 A3:3 | D4:2 E4:2 C#4:2 D4:2 E4:2 C#4:2 D4:2 E4:2 C#4:2 D4:3 E4:3 F4:2 G4:2 E4:2 F4:2 G4:2 E4:2 F4:2 G4:2 E4:2 F4:3 '
     'G4:3 | A4:2 Bb4:2 G4:2 A4:2 Bb4:2 G4:2 A4:2 Bb4:2 G4:2 A4:6 G4:2 Bb4:2 E4:2 G4:2 Bb4:2 E4:2 F4:2 A4:2 D4:2 F4:2 A4:2 D4:2 | E4:2 G4:2 C4:2 E4:2 G4:2 '
     'C4:2 D4:2 F4:2 Bb3:2 D4:2 F4:2 Bb3:2 C4:2 E4:2 A3:2 C4:2 E4:2 A3:2 Bb3:2 D4:2 G3:2 Bb3:2 D4:2 G3:2 | A3:2 C4:2 F3:2 A3:2 C4:2 F3:2 G3:2 Bb3:2 E3:2 '
     'G3:2 Bb3:2 E3:2 A3:6 A3:6 G3:6 G3:6 | A3:6 A3:6 A3:6 A3:6 ~:1.5 A4:3 A4:3 A4:3 A4:3 A4:3 A4:3 A4:3 A4:1.5 | ~:1.5 A4:3 A4:3 A4:3 A4:3 A4:3 A4:3 A4:3 '
     'A4:3 A4:3 A4:3 A4:3 A4:3 A4:3 A4:3 A4:3 A4:1.5 | F4:12 F3:6 G3:6 F3:12 A3:12 | F3:12 E3:12 F3:12 E3:12 | ~:30 F#4:6 G4:6 C4:6 | Bb3:6 A3:6 Bb3:6 C4:6 '
     'D4:12 G3:6 A3:6 | Bb3:6 A3:6 Bb3:12 G3:6 G3:6 D4:6 D4:6 | C4:3 Eb4:3 C4:3 Eb4:3 C4:3 Eb4:3 C4:3 Eb4:3 C4:3 F4:3 C4:3 F4:3 C4:3 F4:3 C4:3 F4:3 | Bb3:3 '
     'D4:3 Bb3:3 D4:3 Bb3:3 D4:3 Bb3:3 D4:3 Bb3:3 E4:3 Bb3:3 E4:3 Bb3:3 E4:3 Bb3:3 E4:3 | A3:3 C#4:3 A3:3 C#4:3 A3:3 C#4:3 A3:3 C#4:6 D4:6 D4:6 D4:6 D4:3 | '
     '~:3 Bb3:6 Bb3:6 Bb3:6 Bb3:6 A3:6 A3:6 A3:6 A3:3 | ~:3 G3:6 G3:6 G3:6 G3:9 A3:6 A3:6 A3:6 | A3:6 A3:6 A3:6 A3:6 A3:6 A3:6 A3:6 A3:6 | A3:6 A3:6 A3:6 '
     'A3:6 A3:12 D4:12 | D4:24 C4:12 C4:12 | C4:24 Bb3:12 Bb3:12 | Bb3:24 A3:12 A3:12 | A3:18 D4:6 C#4:6 C#4:6 D4:6 D4:6 | E4:18 D4:6 C#4:6 C#4:6 D4:6 D4:6 '
     '| Ab3:27 A4:3 G4:3 A4:15',
    'D3:12 D3:12 A2:6 D3:6 D3:12 | D3:12 D3:12 A2:6 D3:6 D3:12 | D3:12 D3:12 A2:6 D3:6 D3:12 | D3:12 D3:12 D3:12 D3:12 | D3:12 D3:12 D3:12 D3:12 | A2:12 '
     'A2:12 E3:12 D3:12 | C3:12 Bb2:12 A2:12 G2:12 | F2:12 E2:12 D2:12 A2:12 | D3:12 D3:12 D3:12 D3:12 | D3:12 A2:12 D3:12 A2:12 | D3:12 A2:12 D3:12 D3:12 '
     '| D3:12 A2:12 D3:12 A2:12 | D3:12 A2:12 D3:12 G2:12 | G2:12 D3:12 G2:12 D3:12 | G2:12 D3:12 G2:12 D3:12 | C3:24 F2:24 | Bb2:24 E3:24 | A2:24 D3:24 | '
     'E3:6 E3:6 E3:6 E3:6 D3:6 D3:6 D3:6 D3:6 | E3:6 E3:6 E3:6 E3:6 F3:6 E3:6 D3:6 G3:6 | F3:6 E3:6 F3:6 C#3:6 D3:6 C#3:6 D3:6 E3:6 | F3:6 E3:6 F3:6 C#3:6 '
     'D3:12 F3:12 | G3:24 C3:12 E3:12 | F3:24 Bb2:12 D3:12 | E3:24 A2:12 C#3:12 | D3:18 F3:6 Bb3:6 Bb3:6 A3:6 A3:6 | G3:18 A3:6 Bb3:6 Bb3:6 A3:6 A3:6 | '
     'E3:12 E3:12 A2:12 A2:12']
# Tarrega, Capricho arabe, for the shop: the part in D minor and F; an 'eighth' is a sixteenth here
CAPRICHO = ['r:16 | r:15.5 F4:0.5 | A4:4 A4:6 G4 A4 Bb4 A4 Bb4 C5 | A4:4 A4:6 G4 A4 Bb4 A4 Bb4 C5:0.5 C5:0.5 | A4:4 A4:6 Ab4 A4 B4 C#5 D5 E5 | F5:2 F5 E5 D5:5 C#5 '
     'E5 C#5 Bb4 G4 E4 C#4 | A4:4 A4:6 G4 F4 E4 F4 G4 E4:0.5 D4:0.5 | F4:4 F#4:5 A3 C4 F#4 A4 C5 Eb5:1.5 C5:0.5 | D5:2 Bb4:2 A4:2 G4:2 Bb4 A4 D5 C#5 E5 D5 '
     'F5 E5 | G5 E5 D5 C#5 E5 D5 Bb4 A4 C5 Bb4 G4 E4 D4 Bb3 C#4 A3 | ~:2 D4:4 D4:4 Eb4:6 | ~:2 D4:4 D4:4 Eb4:6 | ~:2 D4:4 D4:10 | C4:2 A4:2 C4:2 A4:2 C4 D4 '
     'E4 F4 E4 C4 D4 E4:0.5 D4:0.5 | E4:10 G4 A4:0.5 Bb4:0.5 C5:2 A4 G4:0.5 A4:0.5 | C5:4 F4:6 D4 E4:0.5 F4:0.5 G4:2 E4 D4:0.5 G4:0.5 | A4:2 C4:2 C4:2 '
     'Bb3:3 Bb3 D4 E4 D4 C4 Bb3:2 | C4:2 A4:2 C4:2 A4:2 C4 D4 E4 F4 E4 C4 D4 E4:0.5 D4:0.5 | E4:9 Bb3 C4 D4 E4 F4 G4 Bb4 | A4:9 D5 Bb4 G4 E4 D4 Bb3 G3 | ~ '
     'E3 A3 C#4 E4 A4 C#5 E5:2 Bb4 G4 E4 D4 Bb3:2 E3',
    'r:2 A3 D4:3 A3 D4:3 A3 C#4:3 A3 C#4 | ~:2 A3 D4:3 A3 D4:3 A3 C#4:3 A3 C#4 | ~:2 A3 F4:3 A3 F4 r:8 | ~:2 A3 F4:3 A3 F4 r:8 | ~:2 A3 F4:3 A3 F4 r:8 | '
     '~:2 A4:4 F4 A4 r:8 | ~:2 A3:4 A3 D4 r:8 | ~:2 A3 D4:3 A3 C4 r:8 | C5:2 G4:2 Bb3:2 E4:2 r:8 | ~:16 | ~:14 A3 C#4 | r:14 A3 C#4 | r:10 Bb3 D4:3 Bb3 E4 '
     '| ~:2 F4:4 F4:2 r:8 | D4:2 A3 C4:3 A3 C4 r:4 Bb4:2 r:2 | ~:2 A3 C4:3 A3 C4 r:4 F4:4 | G4:2 r:14 | ~:2 F4:4 F4:2 r:8 | D4:2 A3 C4:3 A3 C4 r:8 | ~:2 '
     'C#4 E4 A3:2 C#4 E4 r:8 | ~:16',
    'D2:4 F3:4 E3:4 A2:2 G3:2 | D2:4 F3:4 E3:4 A2:2 G3:2 | D2:4 F3:4 E3:4 A2:4 | D2:4 F3:4 E3:4 A2:4 | D2:4 F3:4 E3:4 A2:4 | D2:4 A2:4 E3:4 A2:4 | D2:4 '
     'F3:4 E3:4 A2:4 | D2:8 D3:8 | G3:8 A2:8 | A2:14 A2:2 | D2:2 F3:2 Bb2:2 F3:2 Eb2:2 G3:2 A2:2 E3:2 | D2:2 F3:2 Bb2:2 F3:2 Eb2:2 G3:2 A2:2 E3:2 | D2:2 '
     'F3:2 Bb2:2 F3:2 G2:4 C3:2 G3:2 | F2:4 C3:4 G3:4 C3:4 | F2:4 C3:4 G3:8 | A2:8 D3:4 G2:4 | C3:6 E3:2 C3:7 C3 | F2:4 C3:4 G3:4 C3:4 | F2:4 C3:4 G2:4 '
     'G3:4 | A2:8 A2:8 | A2:8 A2:6 G3 r']
