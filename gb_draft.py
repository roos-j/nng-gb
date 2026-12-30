"""Drafts: every level up to its last step, left and entered again: all goals, steps, style and the log are as before, undo goes all the way back, and the proof
can be finished. Then what is found by exact? and apply?, repeat, simp, clear; restarting; three files; a full bank; damaged memory; steps that do something else now."""
import os, sys, re; sys.path.insert(0, '/home/claude/nng2')
from debug_at import *
import drive2, struct
from eng import tlen
A = open('/home/claude/nng2/gb/data.c').read(); PAR = [int(re.search(r'(\d+), (\d+)\},?$', l.strip())[1]) for l in A[A.index('const Level levels'):].split('\n')[1:102]]
src = open('/home/claude/nng2/gb/engine.h').read(); C = lambda n: int(re.search(r'#define ' + n + r' (\w+)', src)[1], 0)
ML, MAXH, MAXG, MAXV, WG = map(C, ('ML', 'MAXH', 'MAXG', 'MAXV', 'WG_ADDR')); SIZE = ML + 1 + MAXV + 1 + MAXH * (4 + ML)
MAP = open('/home/claude/nng2/gb/nng4.map').read(); sym = lambda n: int(re.search(r'([0-9A-F]{8})\s+_' + n + r'\b', MAP)[1], 16) & 0xFFFF
MM = drive2.VW['MM'] + 1280; FEAT = MM + 1 + SIZE; STEPS = sym('proof_st'); B = 1            # the bank of the drafts
def goals(gb):
    m = gb.p.memory; out = []
    for g in range(m[MM]):
        q = list(m[MM + 1:MM + 1 + SIZE]) if not g else list(m[0, WG + (g - 1) * SIZE:WG + g * SIZE]); nh = q[ML + 1 + MAXV]; b = ML + 2 + MAXV
        E = lambda e: tuple(e[:tlen(e, 0)])
        out.append((E(q[:ML]), tuple(q[ML + 1:ML + 1 + q[ML]]), tuple((bytes(q[b + (4 + ML) * h:b + (4 + ML) * h + 4]).split(b'\0')[0], E(q[b + (4 + ML) * h + 4:b + (4 + ML) * (h + 1)])) for h in range(nh))))
    return out
def full(gb):
    m = gb.p.memory; n = m[STEPS]
    log = [(bytes(m[14, 0xA000 + 50 * (k % 128):0xA030 + 50 * (k % 128)]).split(b'\0')[0], tuple(m[14, 0xA030 + 50 * (k % 128):0xA032 + 50 * (k % 128)])) for k in range(max(0, n - 128), n)]
    return goals(gb), bytes(m[FEAT:FEAT + 5]), n, log
def drafts(gb):
    m = gb.p.memory; u = m[B, 0xA004] | m[B, 0xA005] << 8; p = 6; out = []
    while p < u: l = m[B, 0xA000 + p] | m[B, 0xA001 + p] << 8; out.append((m[B, 0xA002 + p], m[B, 0xA003 + p], l)); p += l; assert l > 4
    assert p == u and m[B, 0xA000] == ord('D'); return out
def menu(gb, k):
    gb.press('start', 40); [gb.press('down', 12) for _ in range(k)]; t = gb.text(); gb.press('a', 60); return t
def leave(gb):
    t = menu(gb, 3); label = [r for r in t if '►' in r]
    for _ in range(60):
        gb.tick(10)
        if gb.p.memory[0xFF4A] == 120 and gb.hud()[1]: break
    gb.tick(60); return label
def enter(gb, wait=6000):
    gb.press('a', 60)
    for _ in range(wait // 10):
        if gb.has('A:tactic') and gb.p.memory[0xFF4A] != 120: break
        gb.tick(10)
    gb.tick(60)
def start(i):
    drive2.CUR_WORLD[0] = RP.LEVELS[i]['world']; gb = gb_with_progress(i); goto_level(gb, i); P = Player(gb); P.level_start()
    while not gb.has('A:tactic'): gb.press('b', 40)
    return gb, P
if __name__ == '__main__':
    ok = True
    def check(name, c, x=''):
        global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else x, flush=True)
    FLT = next(i for i, l in enumerate(RP.LEVELS) if 'Fermat' in l['title'])
    if sys.argv[1:]:                                       # these levels
        for i in map(int, sys.argv[1:]):
            acts = RP.run_level(i)[0].actions
            if i == FLT or len(acts) < 2: continue
            os.environ['SHOP'] = '0'; gb, P = start(i)
            P = Player(gb); P.level_start()
            for a in acts[:-1]: P.do(a[:-1], None, a[-1], None); gb.tick(60)
            a = full(gb); lab = leave(gb); d = drafts(gb); h = gb.hud(); enter(gb); b = full(gb); msg = gb.has('Draft loaded.')
            c = a == b and 'Save and leave' in lab[-1] and len(d) == 1 and d[0][:2] == (0, i) and 'draft' in h[1] and msg
            check(f'level {i}: {len(acts) - 1} steps, {d[0][2] if d else 0} bytes', c, (a == b, msg, lab, d, h, gb.text()))
            for _ in range(a[2] + 1): gb.press('b', 30)
            check('  undone up to the beginning', gb.p.memory[STEPS] == 0 and gb.has('Nothing to undo'), gb.text()); lab = leave(gb); check('  nothing done: no draft', 'Back to map' in lab[-1] and not drafts(gb), (lab, drafts(gb)))
            enter(gb)
            P = Player(gb); P.level_start()
            for a in acts[:-1]: P.do(a[:-1], None, a[-1], None); gb.tick(60)
            leave(gb); enter(gb); P = Player(gb); P.level_start(); a = acts[-1]; P.do(a[:-1], None, a[-1], None); gb.tick(500)
            check('  finished: perfect, and the draft is gone', gb.has('PERFECT' if len(acts) <= PAR[i] else 'LEVEL CLEAR') and not drafts(gb), (gb.text(), drafts(gb)))
            gb.p.stop(save=False)
        print('ALL OK' if ok else 'FAILED'); sys.exit()
    os.environ['SHOP'] = '0xFFFF'; idx = lambda t: next(i for i, l in enumerate(RP.LEVELS) if t in l['title'])
    def round_trip(name, gb):
        a = full(gb); leave(gb); enter(gb); b = full(gb); check(f'{name} ({drafts(gb)[0][2] if drafts(gb) else 0} bytes)', a == b and gb.has('Draft loaded.'), (a, b, gb.text()))
    # ---- what our own proofs do not use
    gb, P = start(idx('dvd_bounds')); P.choose_tactic(None, 'constructor'); gb.tick(60); P.choose_tactic(None, 'clear'); P.choose_index(0); gb.tick(60); P.choose_tactic(None, 'exfalso'); gb.tick(60); round_trip('constructor, clear, exfalso', gb)
    n = gb.p.memory[STEPS]; check('  clear is still free', int(gb.text()[17].split()[-1]) == n - 1, gb.text())
    gb.press('b', 60); P.choose_tactic(None, 'apply?'); gb.tick(900); gb.press('a', 200); check('  the list of steps says what it found', any(r.startswith('apply ') for r in gb.text()), gb.text()); round_trip('apply?', gb)
    gb, P = start(idx('dvd_bounds')); P.choose_tactic(None, 'constructor'); gb.tick(60); P.choose_tactic(None, 'have'); P.choose_index(0); gb.tick(40)
    drive2.enter_term(gb, [drive2.IMP, drive2.EQ, ord('a'), drive2.ZERO, drive2.IMP, drive2.EQ, ord('b'), drive2.ZERO, drive2.EQ, ord('b'), drive2.ZERO], 1, ['a', 'b']); gb.tick(60)
    P.choose_tactic(None, 'intros'); gb.tick(60); n = len(goals(gb)); P.choose_tactic(None, 'exact?'); gb.tick(1500); gb.press('a', 300); check('exact? has proved it', len(goals(gb)) == n - 1, gb.text()); round_trip('have, intros, exact?', gb)
    i = idx('intro practice'); gb, P = start(i); rules = RP.available(i)[1]; P.choose_tactic(None, 'repeat_rw'); gb.tick(20); P.cursor_to(rules.index('two_eq_succ_one'), len(rules)); gb.press('a', 60); gb.press('a', 60) if gb.has('where?') else None; round_trip('repeat rw', gb)
    i = idx('dvd_antisymm'); gb, P = start(i); P.choose_tactic(None, 'cases'); P.choose_index(0); gb.tick(60); P.choose_tactic(None, 'simp_all'); gb.tick(900); a = full(gb); round_trip(f'cases, simp_all ({a[2]} steps)', gb)
    # ---- restart
    menu(gb, 2); gb.tick(60); check('restarted, but still kept', gb.has('Restarted.') and drafts(gb)); lab = leave(gb); check('  left without a step: gone', not drafts(gb) and 'draft' not in gb.hud()[1], (drafts(gb), gb.hud()))
    # ---- a step does something else now: the draft ends before it
    gb, P = start(98); acts = RP.run_level(98)[0].actions
    for a in acts[:8]: P.do(a[:-1], None, a[-1], None); gb.tick(60)
    leave(gb); m = gb.p.memory; p = 0xA006 + 4; q = p; n = 0
    ends = []; e = 0xA006 + (m[B, 0xA006] | m[B, 0xA007] << 8)
    while e > p: ends.append(e); e -= m[B, e - 1]
    ends = ends[::-1]; s = e if len(ends) < 6 else ends[4]; m[B, s + 2] ^= 0x55; enter(gb); check('five steps are left', m[STEPS] == 5 and gb.has('The draft works') and len(goals(gb)) > 0, (m[STEPS], gb.text()))
    a = full(gb); leave(gb); enter(gb); check('  and these are a draft', full(gb) == a and gb.has('Draft loaded.'), gb.text())
    # ---- damaged: no crash
    for what, f in (('no letters', lambda: m.__setitem__((B, 0xA000), 0)), ('other levels', lambda: m.__setitem__((B, 0xA002), m[B, 0xA002] ^ 1)), ('a wrong length', lambda: m.__setitem__((B, 0xA007), 0x40)), ('all of it', lambda: [m.__setitem__((B, k), k * 7 & 255) for k in range(0xA000, 0xC000)])):
        P.choose_tactic(None, 'exfalso') if not full(gb)[2] else None; gb.tick(60); leave(gb); check(f'{what}: there was a draft', len(drafts(gb)) == 1); f(); enter(gb); check('  the level begins anew', m[STEPS] == 0 and not gb.has('Draft'), gb.text())
    # ---- full: the oldest go; other files' drafts are theirs
    P.choose_tactic(None, 'exfalso'); gb.tick(60); leave(gb); own = [m[B, k] for k in range(0xA006, 0xA006 + (m[B, 0xA006] | m[B, 0xA007] << 8))]
    def put(ds):
        k = 0xA006
        for sl, lv, l in ds:
            for j, v in enumerate([l & 255, l >> 8, sl, lv] + [0] * (l - 4)): m[B, k + j] = v
            k += l
        for j, v in enumerate(own): m[B, k + j] = v
        k += len(own); m[B, 0xA004], m[B, 0xA005] = k & 255, (k >> 8) - 0xA0
    ds = [(1, 98, 3000), (2, 5, 3000), (1, 7, 2100)]; put(ds); enter(gb); check('three files, one bank', gb.has('Draft loaded.') and m[STEPS] == 1, gb.text())
    P.choose_tactic(None, 'have'); P.choose_index(1); gb.tick(40); gb.press('a', 60); leave(gb); d = drafts(gb); check('full: the oldest one is gone', [x[:2] for x in d] == [(2, 5), (1, 7), (0, 98)], d)
    enter(gb); check('  and this one is there', m[STEPS] == 2 and gb.has('Draft loaded.'), gb.text())
    # ---- erasing a file: its drafts go, the others stay
    gb = gb_with_progress(30); gb.tick(200); m = gb.p.memory
    for k in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    k = 0xA006
    for sl, lv, l in ((1, 98, 50), (0, 5, 60), (2, 7, 40), (0, 6, 30)):
        for j, v in enumerate([l & 255, l >> 8, sl, lv] + [0] * (l - 4)): m[B, k + j] = v
        k += l
    m[B, 0xA000], m[B, 0xA001], m[B, 0xA004], m[B, 0xA005] = 68, 82, k & 255, (k >> 8) - 0xA0; sig = int(re.search(r'DRAFT_SIG (\w+)u', open('gb/data.h').read())[1], 16); m[B, 0xA002], m[B, 0xA003] = sig & 255, sig >> 8
    gb.tick(60); gb.press('select', 60); check('erase?', gb.has('Erase file'), gb.text()); gb.press('select', 100); check('  its drafts are gone, the others stay', drafts(gb) == [(1, 98, 50), (2, 7, 40)], drafts(gb))
    print('ALL OK' if ok else 'FAILED')
