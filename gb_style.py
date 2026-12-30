"""Full style only for those who follow the level's instructions; error messages fit; the results appear line by line."""
import sys, os, re, copy; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
ok = True
def check(name, c, gb=None):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, flush=True)
    if not c and gb: print('\n'.join(gb.text()))
def play(i, change=lambda a: a):
    os.environ['SHOP'] = '0'; drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']
    gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start(); av = gb_avail(i)
    gb.P, gb.av = P, av
    acts = change(copy.deepcopy(list(RP.run_level(i)[0].actions)))
    for a in acts: P.do(a[:-1], av, a[-1], None); gb.tick(30)
    return gb
def idx(t): return next(i for i, l in enumerate(RP.LEVELS) if l['title'] == t)
S = lambda gb: next((r.split('Style')[1].split()[0].strip('│|') for r in gb.text() if 'Style' in r), '')
for t in ('rewriting backwards', 'Precision rewriting', 'succ_add', 'add_assoc (associativity of addition)', 'add_mul', 'Arguing backwards', 'add_left_cancel',
          'mul_left_ne_zero', 'add_left_comm', 'decide again', 'dvd_fact'):
    gb = play(idx(t)); gb.tick(1200); n, par = map(int, re.search(r'Steps +(\d+) \(par (\d+)\)', '\n'.join(gb.text())).groups())
    check(f'{t}: the usual proof has all of the style, and is perfect when nothing in it is easy to save', S(gb).split('/')[0] == S(gb).split('/')[-1] and gb.has('PERFECT') == (n <= par), gb)
MM = int(re.search(r'([0-9A-F]{8})\s+_MM\b', open('/home/claude/nng2/gb/nng4.map').read())[1], 16) & 0xFFFF
def tip(gb, what):
    """the lines at the bottom, as they are kept in memory (LINE in results.c): the screen's copy has only twenty columns"""
    gb.tick(900); t = ' '.join(bytes(gb.p.memory[MM + 968 + 40 * k + z] for z in range(40)).split(b'\0')[0].decode('latin1').replace('\x02', '←') for k in range(3))
    return not gb.has('PERFECT') and 'tyle' in t and what in t
def plain(a): a[0] = (a[0][0], [a[0][1][0], []], *a[0][2:]); return a
def other(a): a[0][1][1][0] = type(a[0][1][1][0])([98]) if not isinstance(a[0][1][1][0], tuple) else (*a[0][1][1][0][:-1], [98]); return a
i = idx('Precision rewriting'); print(RP.run_level(i)[0].actions[0][:4])
gb = play(i, plain); check('precision rewriting without naming c', tip(gb, 'add_zero c first'), gb); gb.shot('/tmp/st1.png')
gb = play(i, lambda a: [a[0][:1] + ([a[0][1][0], []],) + tuple(a[0][2:]), a[0], a[2]]); check('naming c only afterwards', tip(gb, 'add_zero c first'), gb)
def half(a):          # two = succ 1 forwards, succ 0 = 1 backwards
    x, y, z = a; y = (*y[:2], False, *y[3:]); return [y, x, z]
gb = play(idx('rewriting backwards'), half); check('one rewrite forwards', tip(gb, 'only rw with'), gb)
gb = play(idx('Arguing backwards'), lambda a: list(RP.run_level(idx('Arguing backwards') - 1)[0].actions)); check('changing h instead of the goal', tip(gb, 'leave h as it is'), gb)
# ---- messages
msgs = [m.encode().decode('unicode_escape') for f, p in (('gb/msgs.c', r'const char M\d+\[\] = "(.*?)";'), ('gb/shop.c', r'fail\("(.*?)"\)')) for m in re.findall(p, open('/home/claude/nng2/' + f).read())]
check(f'{len(msgs)} error messages of one line', len(msgs) > 40 and max(map(len, msgs)) <= 20)
# ---- the results, line by line
def seen(gb, frames, press=None):
    first = {}
    for f in range(frames):
        if f == press: gb.p.button_press('a')
        if press is not None and f == press + 4: gb.p.button_release('a')
        gb.p.tick(1, False); t = ' '.join(gb.text())
        for w in ('CLEAR!', 'Steps', 'Style', 'Coins', 'PERFECT', 'New:', ' + '):
            if w == ' + ':
                if w in t: first['counting'] = f
            elif w in t and w not in first: first[w] = f
    return first
i = idx('zero_add')
def last(a): return a[:-1]
for press in (None, 80):
    gb = play(i, last); a = RP.run_level(i)[0].actions[-1]; gb.P.do(a[:-1], gb.av, a[-1], None)
    f = seen(gb, 1000, press); print(press, f)
    order = [f.get(k, -1) for k in (('CLEAR!', 'Steps', 'Style', 'PERFECT', 'Coins') + (('counting',) if press is None else ()) + ('New:',))]
    check('the results one after the other' if press is None else 'A skips to after the counting', -1 not in order and order == sorted(order) and (press is None or f['New:'] <= press + 90), gb)
gb.shot('/tmp/st2.png'); gb.press('a', 200); check('  then A leads to the map', gb.p.memory[0xFF4A] == 120 or gb.hud()[0], gb)
i = idx('succ_add'); gb = play(i, lambda a: []); gb.press('start', 40); gb.shot('/tmp/st3.png'); check('the menu without help', gb.has('Library') and not any(r.strip('► ') == 'Help' for r in gb.text()), gb)
print('ALL OK' if ok else 'SOME FAILED')
