"""Build 52: rw grows with the Tutorial, generalizing comes with its level, A runs and START adds inputs, rwa, the two windows of
the proof view, coming in by the door, running."""
import sys; from paths import ROOT
from tests.debug_at import *; from tests.drive2 import sym
from PIL import Image
from tests import gb_maps as G
ok = True; N = len(RP.LEVELS); shots = []
def check(name, c, gb):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c: print('\n'.join(gb.text())); print(gb.hud())
def shot(gb): gb.shot('/tmp/x.png'); shots.append(Image.open('/tmp/x.png').convert('RGB'))
def at_level(i, others=0):
    """level i with the ones before it done (others: the later ones, too)"""
    w = RP.LEVELS[i]['world']; drive2.CUR_WORLD[0] = w
    gb = G.boot([1 if k < i or (others and k != i) else 0 for k in range(N)], last_world=w); f = [k for k in range(N) if RP.LEVELS[k]['world'] == w][0]
    gb.press('a', 60); gb.tick(300)
    for _ in range(12):
        if gb.p.memory[0xFF4A] == 120: break
        gb.press('b', 60)
    check(f'  into world {w} by the door', 'A:talk' in gb.hud()[1], gb)
    walk_to(gb, i - f + 1); gb.press('a', 40)
    for _ in range(20):
        if gb.has('A:tactic') and gb.p.memory[sym('split_on')] != 3: break          # (A during the animation would only end it)
        gb.tick(20)
    return gb
def tac(gb, name):
    gb.press('a', 24)
    for _ in range(30):
        if drive2.tac_row(gb)[0] == name: break
        gb.press('down', 8)
    gb.press('a', 30)
gb = at_level(1); tac(gb, 'rw'); t = gb.text()
check('rw at first: no arrow, no inputs', gb.has('A:run') and not gb.has('START:inputs') and '[' not in t[0] and not gb.has(':←'), gb)
gb.press('left', 10); check('  the pad does nothing', gb.has('A:run') and '←' not in gb.text()[0], gb)
ran = lambda gb: gb.has('A:tactic') and any('7' in r and '⊢' in r for r in gb.text())
gb.press('a', 30); check('  A runs it, without asking where', ran(gb), gb)
gb = at_level(1); gb.press('a', 24); gb.press('down', 8); gb.press('start', 30); check('START chooses in the list of tactics, too', gb.has('A:run'), gb); gb.press('start', 30); check('  and runs it', ran(gb), gb)
gb = at_level(3); tac(gb, 'rw'); check('rewriting backwards brings the arrow', gb.has(':←') and not gb.has('START:inputs'), gb)
gb = at_level(5); tac(gb, 'rw')
for _ in range(20):
    if 'add_zero' in gb.text()[0]: break
    gb.press('down', 8)
check('Precision rewriting brings the inputs', gb.has('START:inputs'), gb); shot(gb)
gb.press('start', 30); check('  START asks for the first one at once', gb.has('a number...') and gb.has('(placeholder)'), gb)
gb.press('a', 40); check('  a number', gb.has('number input'), gb)
gb.press('a', 40); check('  then A runs', gb.has('A:run') and gb.has('add_zero a'), gb); shot(gb)
gb.press('a', 40); check('  in the Tutorial not at a hypothesis', gb.has('A:tactic'), gb)
gb = at_level(9); tac(gb, 'induction'); gb.press('down', 10); gb.press('a', 40); check('induction without generalizing', gb.has('A:tactic') and not gb.has('generalizing'), gb)
gb = at_level(71, 1); tac(gb, 'induction'); gb.press('a', 40); check('and with it where it is needed', gb.has('generalizing?'), gb)
# ---- rwa
os.environ['SHOP'] = '0x400'; i = 33; drive2.CUR_WORLD[0] = 4; gb = gb_with_progress(i); goto_level(gb, i); av = gb_avail(i) + ['rwa']
a = RP.run_source(i)[0].actions; P = Player(gb); P.level_start(); P.do(a[0][:-1], av, a[0][-1], None); gb.tick(30)
P.choose_tactic(av, 'rwa'); _, enc, rev, li, cx = a[1][:-1]; P.term(enc, cx, a[1][-1], rev); P.choose_index(li); gb.tick(60)
check('rwa: the last rw and exact in one', gb.has('LEVEL CLEAR'), gb); gb.tick(500); shot(gb)
gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); before = gb.text()[1:5]
P.choose_tactic(av, 'rwa'); _, enc, rev, li, cx = a[0][:-1]; P.term(enc, cx, a[0][-1], rev); P.choose_index(li); gb.tick(60)
check('  nothing changes if no hypothesis fits', gb.text()[1:5] == before and gb.has('no such hypothesis'), gb); os.environ['SHOP'] = '0'
# ---- the inputs: the builder with the context below, the hypotheses to choose from
i = 35; drive2.CUR_WORLD[0] = 4; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); av = gb_avail(i)
P.choose_tactic(av, 'exact'); P.cursor_to(1, 99); gb.press('start', 60); t = gb.text()
check('exact with inputs: term, what it proves, the context, the choices', 'succ_inj' in t[1] and gb.has('proves:') and any(r.startswith('⊢ x=3') for r in t[1:13]) and any(r.startswith('h : ') for r in t[1:13]) and gb.has('a number...'), gb); shot(gb)
gb.press('a', 40); check('  the number builder shows the context, too', gb.has('number input') and gb.has('⊢ x=3') and gb.has('Next: a number'), gb); shot(gb)
gb.press('a', 60); gb.press('start', 60); gb.press('a', 40); gb.press('a', 60); gb.press('start', 60)
check('  a proof: hypotheses, theorems, _', gb.has('a theorem...') and gb.has('►h') and gb.has('(placeholder)') and gb.has('⊢ x=3'), gb); shot(gb)
gb.press('b', 40); check('  B: back in the builder', gb.has('START:input') and gb.has('⊢ x=3'), gb)
# ---- the two windows
i = 30; drive2.CUR_WORLD[0] = 3; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start()
for x in RP.run_given(i)[0].actions[:11]: P.do(x[:-1], gb_avail(i), x[-1], None); gb.tick(40)
t = gb.text(); check('the newest steps are in view, the context stays', '─' in ''.join(t[2:8]) and any('⊢' in r for r in t[1:5]), gb); shot(gb)
gb.press('up', 30); u = gb.text(); check('  the pad moves the steps when only they move', any('⊢' in r for r in u[1:5]) and u[12] != t[12], gb)
i = 58; drive2.CUR_WORLD[0] = 6; gb = gb_with_progress(i); goto_level(gb, i)
for n in range(9):
    tac(gb, 'have'); gb.press('a', 30)                    # a new fact 0 = 0
    enter_term = drive2.enter_term; enter_term(gb, [drive2.EQ, drive2.ZERO, drive2.ZERO], 1, ['x', 'y']); gb.tick(20)
    tac(gb, 'rfl'); gb.tick(30)
t = gb.text(); check('a long context: seven rows, the goal in view, four rows of steps', '⊢' in t[7] and '─' in t[8] and t[12].strip() == 'rfl', gb); shot(gb)
c = lambda: gb.text()[1:8]; s = lambda: gb.text()[9:13]; c0, s0 = c(), s()
gb.press('up', 30); check('  up and down: the context', c() != c0 and s() == s0, gb); c1 = c()
gb.press('right', 30); gb.press('up', 30); check('  after right: the steps', c() == c1 and s() != s0, gb); shot(gb)
gb.press('left', 30); gb.press('down', 30); check('  after left: the context again', c() == c0, gb)
# ---- texts, results, panels
gb = G.boot([1] * N, last_world=2); gb.press('a', 500); gb.press('select', 25); a = sum(len(r.strip()) for r in gb.text()[2:16]); gb.tick(60); b = sum(len(r.strip()) for r in gb.text()[2:16])
check('the explanation appears letter by letter', 20 < b and a < b, gb); gb.press('a', 20); d = gb.text(); check('  A shows the rest', sum(len(r.strip()) for r in d[2:17]) > b + 40 and 'Der' in ''.join(d[2:4]), gb); shot(gb)
if gb.has('A:more'): gb.press('a', 30); gb.press('a', 30); check('  the name only on the first page', not any('ller:' in r for r in gb.text()), gb); shot(gb)
gb = G.boot([100 if k % 3 else 55 for k in range(N)], last_world=1); gb.press('a', 400); walk_to(gb, 2); check('stars, score and buttons on a circle', __import__('re').fullmatch('\x1c+ (55|100)\tA:play SEL:info', gb.hud()[1]), gb); print(gb.hud()); shot(gb)
# ---- running: as many frames as it takes to get along
def frames(gb, keys):
    n = 0; h = gb.hud()[0]
    for k, t in keys: gb.p.button_press(k); gb.tick(t[0]); gb.p.button_release(k); gb.tick(t[1]); n += sum(t)
    while gb.hud()[0] == h and n < 400: gb.tick(); n += 1
    return n
gb.press('right', 200); a = frames(gb, [('right', (4, 4))]); gb.tick(30); b = frames(gb, [('right', (4, 4)), ('right', (4, 0))]); print('walk', a, 'run', b); check('the direction twice: running', b < a / 2, gb)
gb.press('b', 300); gb.press('a', 400); gb.p.button_press('right'); gb.tick(4); gb.p.button_release('right'); gb.tick(4); gb.p.button_press('right'); gb.tick(160); gb.p.button_release('right'); gb.tick(30)
check('  held down: on to the last level', gb.hud()[0].startswith('5 '), gb); shot(gb)
W = Image.new('RGB', (4 * 325, 295 * ((len(shots) + 3) // 4)), 'red')
for k, m in enumerate(shots): W.paste(m, (k % 4 * 325, k // 4 * 295))
W.save('/tmp/features.png'); print('ALL OK' if ok else 'SOME FAILED')
