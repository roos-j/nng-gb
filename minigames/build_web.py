"""The web page of the minigames' test ROM: the main game's page (its console and emulator) with this ROM and its own text.
usage: build_web.py <page of the main game> <output>"""
import sys, re, base64, os
HERE = os.path.dirname(os.path.abspath(__file__)); s = open(sys.argv[1], encoding='utf-8').read()
def sub(pat, new, flags=re.S):
    global s
    s, n = re.subn(pat, lambda m: new, s, flags=flags); assert n == 1, (pat, n)
TITLE = 'Natural Number Minigames'
sub(r'<title>.*?</title>(\s*<meta name="claude:search"[^>]*>)?', f'<title>{TITLE}</title>\n<meta name="claude:search" content="Eight small maths arcade games on a playable Game Boy console: rewriting goals, tautologies, catching primes, Euclid\'s algorithm with squares, Nim, stacking blocks, throwing sticks for a dog and domino induction. Play with the on-screen buttons or the keyboard; a retro green handheld look.">')
sub(r'<div class="brand">.*?</div>', '<div class="brand">Natural Number <b>Minigames</b></div>')
sub(r'const ROM_B64 = "[^"]*"', 'const ROM_B64 = "' + base64.b64encode(open(HERE + '/minigames.gb', 'rb').read()).decode() + '"')
sub(r"const SAVE_KEY = '[^']*'", "const SAVE_KEY = 'nng-minigames-extram-1'")           # (a save of its own: both pages may share a browser)
i = s.index('  // once: file 2 is put'); j = s.index('  if (!saved) return;', i); s = s[:i] + s[j:]
s = s.replace('Tap START to begin. Keyboard:', 'Pick a game with the D-pad, A starts it. Keyboard:')
GAMES = [('Rewrite Rush', 'Sensei', 'A goal comes down the lane. Press the arrow of the one theorem that rw can use.'),
 ('Tauto or not?', 'Herr K.', 'A for true, B for false, against the clock. If it is false, he shows you a counterexample.'),
 ('Prime Sieve', 'Octavia', 'Left and right move the basket, B runs. Catch the primes and let the other numbers fall.'),
 ("Euclid's Tiles", 'Max Pain', 'Hold A to open the knife, let go at the largest square that still fits. The last square is the gcd.'),
 ('Nim', 'Gregor', 'Take stones in turns; whoever takes the last one wins. You choose who starts.'),
 ('Successor Stack', 'The Count', 'A drops the swinging block. Whatever sticks out is cut off.'),
 ('Fetch!', 'Little Fermat', 'Five sticks. A throws: as near to the pond as you can, but not into it.'),
 ('Domino Induction', 'Dr. Rieux', 'A sets a small domino (reaches 2), B a tall one (reaches 3), START pushes. All must fall.')]
info = '<section class="info">\n  <h1>Eight minigames on a Game Boy</h1>\n  <p>A test cartridge beside the Natural Number Game Boy. Every game is hosted by someone you know from there.</p>\n  <div class="grid">\n' + ''.join(
    f'    <div class="card"><h3>{a}</h3><p>{c} <small>With {b.rstrip('.')}.</small></p></div>\n' for a, b, c in GAMES) + '''  </div>
  <h2>Controls</h2>
  <div class="keys">
    <span><kbd>D-pad</kbd> / arrows</span><span>Choose, move</span>
    <span><kbd>A</kbd> / <kbd>X</kbd></span><span>Start, act</span>
    <span><kbd>B</kbd> / <kbd>Z</kbd></span><span>Back to the menu; second action in a game</span>
    <span><kbd>START</kbd> / <kbd>Enter</kbd></span><span>Push the dominoes</span>
    <span><kbd>SELECT</kbd> / <kbd>Shift</kbd></span><span>Pause; then B leaves the game</span>
  </div>
  <p><small>Best scores are kept in this browser.</small></p>
</section>'''
sub(r'<section class="info">.*?</section>', info)
open(sys.argv[2], 'w', encoding='utf-8').write(s); print(len(s))
