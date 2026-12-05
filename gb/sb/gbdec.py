"""decode sandbox nodes / names from a running PyBoy (test ROMs)"""
import re
TAGS = 'BVAR FVAR MVAR SORT CONST APP LAM PI LET LETB LIT PROJ LZERO LSUCC LMAX LIMAX LPARAM LMVAR LCONS'.split()
class Dec:
    def __init__(self, p, hdr='sbenv.h'):
        self.p = p
        h = open(hdr).read()
        self.nnames = int(re.search(r'SB_NNAMES (\d+)', h).group(1))
        nb = int(re.search(r'SB_NAMES_BANK (\d+)', h).group(1))
        ln = int(re.search(r'SB_NAMES_LEN (\d+)', h).group(1))
        raw = bytes(p.memory[nb, 0x4000 + i] for i in range(ln))
        self.rom_names = [s.decode('utf-8', 'replace') for s in raw.split(b'\0')]
    def rd(self, e):
        m = self.p.memory
        if e & 0x8000:
            i = e & 0x7FFF; b = 16 + (i >> 11); a = 0x4000 + (i & 2047) * 8
        else:
            b = 1 + (e >> 10); a = 0xA000 + (e & 1023) * 8
        d = [m[b, a + k] for k in range(8)]
        return d[0], d[1], d[2] | d[3] << 8, d[4] | d[5] << 8, d[6] | d[7] << 8
    def name(self, n):
        if n == 0xFFFF: return '<none>'
        if n < self.nnames: return self.rom_names[n]
        m = self.p.memory
        i = n - self.nnames
        off = m[13, 0xA010 + 2 * i] | m[13, 0xA011 + 2 * i] << 8
        s = bytearray()
        while True:
            c = m[13, 0xA400 + off + len(s)]
            if c == 0 or len(s) > 40: break
            s.append(c)
        return s.decode('utf-8', 'replace')
    def show(self, e, depth=0):
        if e in (0, 0xFFFF): return '_' if e == 0 else 'nil'
        if depth > 12: return '…'
        t, f, a, b, c = self.rd(e)
        tag = TAGS[t & 31] if (t & 31) < len(TAGS) else '?%d' % t
        if tag == 'BVAR': return '#%d' % a
        if tag == 'FVAR': return 'f%d' % a
        if tag == 'MVAR': return '?m%d' % a
        if tag == 'LMVAR': return '?u%d' % a
        if tag == 'LIT': return str(a) if t & 0x80 else 'big'
        if tag == 'CONST': return self.name(a) + ('.{%s}' % self.show(b, depth + 1) if b != 0xFFFF else '')
        if tag == 'SORT': return 'Sort(%s)' % self.show(a, depth + 1)
        if tag == 'APP': return '(%s %s)' % (self.show(a, depth + 1), self.show(b, depth + 1))
        if tag in ('LAM', 'PI'): return '(%s %s:%s, %s)' % ('λ' if tag == 'LAM' else 'Π', self.name(c), self.show(a, depth + 1), self.show(b, depth + 1))
        if tag == 'PROJ': return '%s.%d' % (self.show(c, depth + 1), b)
        if tag == 'LZERO': return '0'
        if tag == 'LSUCC': return 's(%s)' % self.show(a, depth + 1)
        if tag in ('LMAX', 'LIMAX'): return '%s(%s,%s)' % (tag.lower(), self.show(a, depth + 1), self.show(b, depth + 1))
        if tag == 'LPARAM': return self.name(a)
        if tag == 'LCONS': return self.show(a, depth + 1) + (',' + self.show(b, depth + 1) if b != 0xFFFF else '')
        if tag == 'LET': return '(let %s %s)' % (self.show(b, depth + 1), self.show(c, depth + 1))
        return tag
