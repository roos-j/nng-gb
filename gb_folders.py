"""The sandbox's file manager: folders of the user's own, moving, renaming, deleting, and the files of builds up to 73 (no folders) taken over."""
import sys, os; sys.path.insert(0, '/home/claude/nng2')
from gb_maps import *
from sandbox import gen_sbfiles as SF
ok = True
def check(name, c, info=''):
    global ok; ok = ok and bool(c); print(('PASS ' if c else 'FAIL ') + name, '' if c else info, flush=True)
def as_before(data):
    """a file as builds up to 74 wrote it: two tokens fewer in their table"""
    out = []; i = 0
    while i < len(data) and data[i]:
        n = data[i]
        if n in (1, 2, 4): k = 2 if n == 1 else 2 + data[i + 1]; out += data[i:i + k]
        elif n == 3:
            k = 2
            while data[i + k - 1] & 0x80: k += 1
            out += data[i:i + k]
        else: n -= 16; assert n not in (39, 90 - 1); out.append(16 + (n - 2 if n >= 90 else n - 1 if n >= 40 else n)); k = 1
        i += k
    return bytes(out) + bytes(data[i:])
def sandbox(files=(), magic='F'):
    """the file manager; files: (name, bytes) as an old build left them"""
    gb = GB.__new__(GB); gb.p = PyBoy(os.environ.get('ROM', '/home/claude/nng2/gb/nng4.gb'), window='null', sound_emulated=False); gb.p.set_emulation_speed(0); m = gb.p.memory
    data = [ord(c) for c in 'NGBG'] + [ord(c) for c in 'SB\0'] + [0] * 6 + [1] * N + [5] * N + [0xFF, 0x0F, 255, 0, 0xFF, 0x7F, 0, 0, 0] + [0] * 24
    for i, b in enumerate(data): m[0, 0xA010 + i] = b
    if files and magic in 'GH':                           # as build 74 left them, and as this one does
        a = 0xA004 + 20 * 17 + 8 * 12; m[15, 0xA000] = ord('S'); m[15, 0xA001] = ord(magic); m[15, 0xA002] = len(files)
        for k in range(96): m[15, a - 96 + k] = 0
        for i, (n, d) in enumerate(files):
            for j, c in enumerate(n.encode().ljust(12, b'\0') + bytes([a & 255, a >> 8, len(d) & 255, len(d) >> 8, 0])): m[15, 0xA004 + 17 * i + j] = c
            for c in (as_before(d) if magic == 'G' else d): m[15, a] = c; a += 1
        assert a <= 0xB714
    elif files:
        a = 0xA0A4; m[15, 0xA000] = ord('S'); m[15, 0xA001] = ord(magic); m[15, 0xA002] = len(files)
        for i, (n, d) in enumerate(files):
            for j, c in enumerate(n.encode().ljust(12, b'\0') + bytes([a & 255, a >> 8, len(d) & 255, len(d) >> 8])): m[15, 0xA004 + 16 * i + j] = c
            for c in (as_before(d) if magic == 'F' else d): m[15, a] = c; a += 1
        assert a <= 0xB600
    gb.tick(90)
    for _ in range(10):
        if gb.has('PICK A FILE'): break
        gb.press('start', 40)
    gb.tick(60); gb.press('a', 300)
    for b in ('right', 'up', 'right'): gb.press(b, 200)
    gb.press('a', 200); gb.sandbox = 1; return gb
rows = lambda gb: [r.strip() for r in gb.text()[2:16] if r.strip()]
def go(gb, s):
    """the cursor to the row that says s"""
    for _ in range(40):
        t = gb.text(); r = [k for k in range(2, 16) if t[k].strip('\x03► ').strip() == s]
        cur = next((k for k in range(2, 16) if gb.p.memory[0x9800 + 32 * k] == 3), 0)
        if r and r[0] == cur: return
        gb.press('down', 12)
    raise SystemExit('no row %r in %r' % (s, gb.text()))
def pick(gb, s, b='a'): go(gb, s); gb.press(b, 60)
def name(gb, s):
    """a preset name"""
    assert gb.has('Enter a name'), gb.text()
    names = ['x', 'y', 'n', 'm', 'a', 'b', 'c', 'h', 'h1', 'h2', 'p', 'q', 'f', 'k', 'ih', 'hx', 'foo']
    for _ in range(names.index(s)): gb.press('down', 12)
    gb.press('a', 60)
def files(gb):
    m = gb.p.memory; n = m[15, 0xA002]; out = {}
    for i in range(n):
        e = list(m[15, 0xA004 + 17 * i:0xA004 + 17 * i + 17]); o = e[12] | e[13] << 8; l = e[14] | e[15] << 8
        out[bytes(e[:12]).split(b'\0')[0].decode()] = (e[16], bytes(m[15, o:o + l]))
    assert m[15, 0xA000] == ord('S') and m[15, 0xA001] == ord('H'); return out
folders = lambda gb: [bytes(gb.p.memory[15, 0xA004 + 340 + 12 * k:0xA004 + 340 + 12 * k + 12]).split(b'\0')[0].decode() for k in range(8)]
if __name__ == '__main__':
    # ten files, up to the last byte there was
    src = [SF.enc('tests/basics.lean'), SF.enc('tests/mynat.lean'), SF.enc('tests/recursion.lean')]
    old = [('f%d' % i, src[i % 3]) for i in range(9)]; old.append(('last', bytes(5468 - sum(len(d) for _, d in old)))) if sum(len(d) for _, d in old) < 5468 else None
    gb = sandbox(old); gb.shot('/tmp/fo1.png'); f = files(gb)
    check('ten files of an old build: all there, byte for byte', [(n, f[n][1]) for n in f] == old and all(d == 0 for d, _ in f.values()), (len(f), gb.text()))
    check('  and listed', rows(gb)[:10] == [n for n, _ in old] or 'f0' in rows(gb)[0], rows(gb))
    gb.p.stop(save=False)
    gb = sandbox(old, 'G'); f = files(gb); check('and those of build 74', [(n, f[n][1]) for n in f] == old, len(f)); gb.p.stop(save=False)
    gb = sandbox(old[:3]); check('no folders yet', folders(gb) == [''] * 8 and any('+ New folder' in r for r in rows(gb)), rows(gb)); gb.shot('/tmp/fo2.png')
    gb.press('select', 300); t = gb.text(); check('SELECT: what the sandbox is, from Herr K.', gb.has('Herr K.: Here') and gb.has('A:more') and gb.p.memory[0xC001], t)
    gb.press('down', 200); check('  the next page', gb.text() != t, t); gb.press('up', 200); check('  and back', gb.text() == t, gb.text()); gb.press('b', 100); check('  the files again', gb.has('A:open SEL:info START:edit') and not gb.p.memory[0xC000], gb.text())
    pick(gb, 'f1', 'start'); check('START: what to do with a file', all(gb.has(x) for x in ('Move', 'Rename', 'Delete')), gb.text()); gb.press('a', 60); check('  move: no folders yet', gb.has('No folders'), gb.text()); gb.press('b', 60)
    pick(gb, '+ New folder'); name(gb, 'foo'); check('a folder', folders(gb)[:2] == ['foo', ''] and '> foo/' in rows(gb)[0], rows(gb))
    pick(gb, '+ New folder'); name(gb, 'foo'); check('the same again: refused', gb.has('Name taken') and folders(gb)[:2] == ['foo', ''], gb.text()); gb.press('b', 60)
    pick(gb, '+ New folder'); name(gb, 'x'); pick(gb, 'f1', 'start'); gb.press('a', 60); gb.shot('/tmp/fo3.png'); pick(gb, '> x/'); check('moved to x', files(gb)['f1'][0] == 2 and not any(r == 'f1' for r in rows(gb)), rows(gb))
    pick(gb, '> foo/'); check('foo is empty', [r.strip('\x03► ') for r in rows(gb)] == ['+ New file'], rows(gb)); pick(gb, '+ New file'); name(gb, 'y'); gb.tick(60); gb.shot('/tmp/fo4.png')
    gb.press('start', 60); pick(gb, 'Save'); gb.tick(60); check('a file made in foo', files(gb).get('y', (0,))[0] == 1, files(gb).keys()); gb.press('start', 60); pick(gb, 'Close'); gb.tick(60)
    check('back in the folder', gb.text()[0].strip().startswith('foo') and any('y' == r.strip('\x03► ') for r in rows(gb)), gb.text()); gb.shot('/tmp/fo5.png')
    pick(gb, '+ New file'); name(gb, 'y'); check('its name again: it opens', gb.has('exists already'), gb.text()); gb.press('start', 60); pick(gb, 'Close'); gb.tick(60)
    gb.press('b', 60); check('B: the top level, at the folder', gb.has('Sandbox: files') and gb.p.memory[0x9800 + 64] == 3, gb.text())
    pick(gb, '> foo/', 'start'); gb.press('down', 20); gb.press('a', 60); check('a folder with files in it stays', gb.has('Not empty') and folders(gb)[0] == 'foo', gb.text()); gb.press('b', 60)
    pick(gb, '> foo/', 'start'); gb.press('a', 60); name(gb, 'h1'); check('renamed', folders(gb)[:3] == ['h1', 'x', ''], folders(gb))
    pick(gb, '> h1/'); pick(gb, 'y', 'start'); pick(gb, 'Delete'); gb.press('a', 60); check('the file deleted', 'y' not in files(gb) and [f[1] for f in files(gb).values()] == [d for _, d in old[:3]], files(gb).keys()); gb.press('b', 60)
    pick(gb, '> h1/', 'start'); gb.press('down', 20); gb.press('a', 60); gb.press('a', 60); check('the empty folder deleted, the other one keeps its file', folders(gb)[:2] == ['x', ''] and files(gb)['f1'][0] == 1, (folders(gb), gb.text()))
    pick(gb, '> x/'); pick(gb, 'f1', 'start'); gb.press('down', 20); gb.press('a', 60); name(gb, 'k'); check('a file renamed', files(gb)['k'] == (1, src[1]), files(gb).keys())
    pick(gb, 'k'); gb.tick(200); gb.press('start', 60); pick(gb, 'Check file'); gb.tick(12000)
    for _ in range(40):
        if gb.has('good') or gb.has('rrors'): break
        gb.tick(1000)
    check('and it checks', gb.has('All good'), gb.text()); gb.press('start', 60); pick(gb, 'Save as...'); name(gb, 'a'); check('saved in the same folder', files(gb).get('a', (0,))[0] == 1, files(gb).keys())
    gb.press('start', 60); pick(gb, 'Save as...'); [gb.press('b', 60) for _ in range(1)]; gb.press('start', 60); pick(gb, 'Close'); gb.tick(60); gb.press('b', 60)
    pick(gb, '> Basic/'); gb.shot('/tmp/fo6.png'); check('Basic', any('Prelude' in r for r in rows(gb)), rows(gb)); gb.press('b', 60); check('  B: back where one was', gb.has('Sandbox: files'), gb.text())
    # twenty files, eight folders
    for i, n in enumerate(['y', 'n', 'm', 'b', 'c', 'h', 'h1', 'h2']): pick(gb, '+ New folder'); (name(gb, n) if not gb.has('No more') else gb.press('b', 60))
    check('eight folders at most', folders(gb) == ['x', 'y', 'n', 'm', 'b', 'c', 'h', 'h1'], folders(gb))
    m = gb.p.memory
    print('ALL OK' if ok else 'FAILURES')
