"""Export the built-in library environment (checked by the Python kernel) to Game Boy ROM data.

Node format (8 bytes): byte0 = tag | binfo<<5 | small<<7, byte1 = lbr | hasfv<<7, then a, b, c (uint16 LE).
ROM node ids are 0x8000 | index; 0xFFFF is the empty list."""
import sys, os, struct
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.dirname(__import__('os').path.abspath(__file__)))); from paths import ROOT; sys.setrecursionlimit(20000)
from sandbox.run import session
from sandbox import expr as E, level as L

T_BVAR, T_FVAR, T_MVAR, T_SORT, T_CONST, T_APP, T_LAM, T_PI, T_LET, T_LETB, T_LIT, T_PROJ = range(12)
T_LZERO, T_LSUCC, T_LMAX, T_LIMAX, T_LPARAM, T_LMVAR, T_LCONS = range(12, 19)
NIL = 0xFFFF
KIND = {'axiom': 0, 'defn': 1, 'thm': 2, 'opaque': 3, 'quot': 4, 'induct': 5, 'ctor': 6, 'rec': 7}
BANK0 = 43           # first ROM bank for sandbox data
BANKS = {}           # section -> its bank, where it is not simply the next one


class Exporter:
    def __init__(self):
        self.names = []
        self.name_ix = {}
        self.nodes = []          # 8-byte records
        self.memo = {}
        self.lits = bytearray()

    def name(self, n):
        n = str(n)
        if n not in self.name_ix:
            self.name_ix[n] = len(self.names); self.names.append(n)
        return self.name_ix[n]

    def add(self, b0, b1, a, b, c):
        self.nodes.append(struct.pack('<BBHHH', b0, b1, a & 0xFFFF, b & 0xFFFF, c & 0xFFFF))
        return 0x8000 | (len(self.nodes) - 1)

    def level(self, l):
        key = ('L', l)
        if key in self.memo: return self.memo[key]
        k = l[0]
        if k == 'zero': r = self.add(T_LZERO, 0, 0, 0, 0)
        elif k == 'succ': r = self.add(T_LSUCC, 0, self.level(l[1]), 0, 0)
        elif k == 'max': r = self.add(T_LMAX, 0, self.level(l[1]), self.level(l[2]), 0)
        elif k == 'imax': r = self.add(T_LIMAX, 0, self.level(l[1]), self.level(l[2]), 0)
        elif k == 'param': r = self.add(T_LPARAM, 0, self.name(l[1]), 0, 0)
        else: raise ValueError(l)
        self.memo[key] = r
        return r

    def levels(self, ls):
        r = NIL
        for l in reversed(list(ls)):
            key = ('LC', self.level(l), r)
            if key not in self.memo: self.memo[key] = self.add(T_LCONS, 0, self.level(l), r, 0)
            r = self.memo[key]
        return r

    def expr(self, e):
        key = id(e)
        if key in self.memo: return self.memo[key][0]
        k = e.k
        lbr = min(e.lbr, 127)
        if k == 'bvar': r = self.add(T_BVAR, lbr, e.a, 0, 0)
        elif k == 'sort': r = self.add(T_SORT, 0, self.level(e.a), 0, 0)
        elif k == 'const': r = self.add(T_CONST, 0, self.name(e.a), self.levels(e.b), 0)
        elif k == 'app':
            f = self.expr(e.a); x = self.expr(e.b)
            r = self.add(T_APP, lbr, f, x, 0)
        elif k in ('lam', 'pi'):
            t = self.expr(e.c); body = self.expr(e.d)
            r = self.add((T_LAM if k == 'lam' else T_PI) | (e.b << 5), lbr, t, body, self.name(e.a))
        elif k == 'let':
            t = self.expr(e.b); v = self.expr(e.c); body = self.expr(e.d)
            lb = self.add(T_LETB, lbr, body, self.name(e.a), 0)
            r = self.add(T_LET, lbr, t, v, lb)
        elif k == 'lit':
            n = e.a
            if n < 0x10000: r = self.add(T_LIT | 0x80, 0, n, 0, 0)
            else:
                bs = n.to_bytes((n.bit_length() + 7) // 8, 'little')
                off = len(self.lits); self.lits += bs
                r = self.add(T_LIT, 0, off, len(bs), 0)
        elif k == 'proj':
            x = self.expr(e.c)
            r = self.add(T_PROJ, lbr, self.name(e.a), e.b, x)
        else:
            raise ValueError('cannot export ' + k)
        self.memo[key] = (r, e)      # keep e alive so ids are not reused
        return r


def export(env, out_c, out_h, sess=None):
    ex = Exporter()
    decl_bytes = []
    order = list(env.decls.values())
    for d in order:
        b = bytearray()
        b += struct.pack('<HBB', ex.name(d.name), KIND[d.kind], len(d.lparams))
        for p in d.lparams: b += struct.pack('<H', ex.name(p))
        b += struct.pack('<HHH', ex.expr(d.type), ex.expr(d.value) if d.value is not None and d.kind != 'thm' else NIL,          # (nobody unfolds a theorem; Basic/ and Levels/ have the proofs)
                         min(d.height, 0xFFFF))
        if d.kind == 'induct':
            b += struct.pack('<BBBBB', d.nparams, d.nindices, 1 if d.is_rec else 0, getattr(d, 'nnested', 0), len(d.all))
            for n in d.all: b += struct.pack('<H', ex.name(n))
            b += struct.pack('<B', len(d.ctors))
            for n in d.ctors: b += struct.pack('<H', ex.name(n))
        elif d.kind == 'ctor':
            b += struct.pack('<HBBB', ex.name(d.induct), d.cidx, d.nparams, d.nfields)
        elif d.kind == 'rec':
            b += struct.pack('<BBBBBHB', d.nparams, d.nindices, d.nmotives, d.nminors, 1 if d.k else 0,
                             ex.name(d.major_induct), len(d.rules))
            for cn, (nf, rhs) in d.rules.items():
                b += struct.pack('<HBH', ex.name(cn), nf, ex.expr(rhs))
        elif d.kind == 'quot':
            b += struct.pack('<B', ['Quot', 'Quot.mk', 'Quot.lift', 'Quot.ind'].index(d.name))
        decl_bytes.append(bytes(b))
    # layout: names, nodes, decls, lits — each in ROM banks starting at BANK0
    blobs = []
    nodes = b''.join(ex.nodes)
    names = b''.join(n.encode('utf-8') + b'\0' for n in ex.names)
    name_off = []
    o = 0
    for n in ex.names: name_off.append(o); o += len(n.encode('utf-8')) + 1
    decls = b''.join(decl_bytes)
    decl_off = []
    o = 0
    for d in decl_bytes: decl_off.append(o); o += len(d)
    sections = [('sb_nodes', nodes), ('sb_names', names), ('sb_decls', decls), ('sb_lits', bytes(ex.lits) or b'\0')]
    # each section gets its own bank(s); nodes may span banks (1024 per bank... 16KB/8 = 2048 per bank)
    files = []
    bank = BANK0
    info = {}
    for nm, data in sections:
        chunks = [data[i:i + 16384] for i in range(0, max(len(data), 1), 16384)]
        info[nm] = (bank, len(chunks), len(data))
        for ci, ch in enumerate(chunks):
            files.append((bank, '%s_%d' % (nm, ci), ch))
            bank += 1
    tbank = bank
    with open(out_c, 'w') as f:
        f.write('/* generated by sandbox/gen_sbenv.py: the built-in library, checked by the Python kernel */\n')
        f.write('#pragma bank %d\n#include <stdint.h>\n' % (tbank,))
        f.write('const uint16_t sb_name_off[%d] = {%s};\n' % (len(name_off), ','.join(map(str, name_off))))
        from sandbox import tokens as TK
        nts = []
        if sess is not None:
            for tok, alts in sess.notations.infix.items():
                for kind, prec, fn in alts:
                    nts.append((TK.TOK_INDEX[tok], {'infixl': 0, 'infixr': 1, 'infix': 2}[kind], prec, ex.name(fn)))
            for tok, alts in sess.notations.prefix.items():
                for prec, fn in alts:
                    nts.append((TK.TOK_INDEX[tok], 3, prec, ex.name(fn)))
        nb = []
        for t_, k_, p_, f_ in nts: nb += [t_, k_, p_ & 255, p_ >> 8, f_ & 255, f_ >> 8]
        f.write('const uint8_t sb_notations[%d] = {%s};\n' % (max(len(nb), 1), ','.join(map(str, nb)) or '0'))
        export.nnot = len(nts)
        f.write('const uint16_t sb_decl_off[%d] = {%s};\n' % (len(decl_off), ','.join(map(str, decl_off))))
        # ROM name hash (open addressing, same hash as sb_core.c name_hash): id + 1, 0 = empty
        RNH = 2048
        assert len(ex.names) * 2 <= RNH
        tab = [0] * RNH
        for i, nm in enumerate(ex.names):
            h = 5381
            for ch in nm.encode('utf-8'): h = (h * 33 + ch) & 0xFFFF
            h &= RNH - 1
            while tab[h]: h = (h + 1) & (RNH - 1)
            tab[h] = i + 1
        f.write('const uint16_t sb_name_hash[%d] = {%s};\n' % (RNH, ','.join(map(str, tab))))
        # name id -> ROM decl index (0xFFFF: none), decl index -> module
        nd = [0xFFFF] * len(ex.names)
        for i, d in enumerate(order): nd[ex.name(d.name)] = i
        f.write('const uint16_t sb_name_decl[%d] = {%s};\n' % (len(nd), ','.join(map(str, nd))))
        mods = [0] * len(order)
        for i in range(len(order)):
            mods[i] = next(k for k, b in enumerate(MODULE_ENDS) if i < b)
        f.write('const uint8_t sb_decl_mod[%d] = {%s};\n' % (len(mods), ','.join(map(str, mods))))
        # what #print axioms says: a bit for each of AXIOMS
        from sandbox.commands import axioms_of
        ax = [sum(1 << AXIOMS.index(a) for a in axioms_of(env, d.name)) for d in order]
        f.write('const uint8_t sb_decl_ax[%d] = {%s};\n' % (len(ax), ','.join(map(str, ax))))
        f.write('const uint16_t sb_axioms[%d] = {%s};\n' % (len(AXIOMS), ','.join(str(ex.name(a)) for a in AXIOMS)))
        # modules: name, what is visible once it is imported
        def closure(m): return {m}.union(*map(closure, MODULE_DEPS[m]))
        f.write('const char sb_mod_name[%d][20] = {%s};\n' % (len(MODULES), ','.join('"%s"' % m for m in MODULES)))
        f.write('const uint32_t sb_mod_mask[%d] = {%s};\n' % (len(MODULES), ','.join('%dUL' % sum(1 << MODULES.index(k) for k in closure(m)) for m in MODULES)))
    for bank, nm, ch in files:
        with open(os.path.join(os.path.dirname(out_c), 'sbd_%s.c' % nm), 'w') as f:
            f.write('#pragma bank %d\n#include <stdint.h>\nconst uint8_t %s[%d] = {\n' % (bank, nm, len(ch)))
            for i in range(0, len(ch), 32): f.write(','.join(str(x) for x in ch[i:i + 32]) + ',\n')
            f.write('};\n')
    with open(out_h, 'w') as f:
        f.write('/* generated */\n#include <stdint.h>\n')
        f.write('#define SB_NNODES %d\n#define SB_NNAMES %d\n#define SB_NDECLS %d\n#define SB_NNOTATIONS %d\n' % (len(ex.nodes), len(ex.names), len(decl_bytes), export.nnot))
        for nm, (bank, nch, ln) in info.items():
            f.write('#define %s_BANK %d\n#define %s_LEN %d\n' % (nm.upper(), bank, nm.upper(), ln))
        f.write('extern const uint16_t sb_name_off[];\nextern const uint16_t sb_decl_off[];\nextern const uint16_t sb_name_hash[];\n#define SB_RNH 2048\n')
        f.write('extern const uint8_t sb_notations[];   /* SB_NNOTATIONS records of 6 bytes (Notation) */\n')
        for bank, nm, ch in files: f.write('extern const uint8_t %s[];\n' % nm)
        f.write('#define SB_TABLES_BANK %d\n#define SB_FIRST_CODE_BANK %d\n' % (tbank, tbank + 1))
        f.write('extern const uint16_t sb_name_decl[];\nextern const uint8_t sb_decl_mod[], sb_decl_ax[];\nextern const uint16_t sb_axioms[];\nextern const char sb_mod_name[][20];\nextern const uint32_t sb_mod_mask[];\n')
        f.write('#define SB_NAXIOMS %d\n' % len(AXIOMS))
        f.write('#define SB_NMODULES %d\n' % len(MODULES))
        for i, m in enumerate(MODULES): f.write('#define MOD_%s %d\n' % (m.upper(), i))
        f.write('/* well-known names */\n')
        for n in KNOWN:
            assert n in ex.name_ix, 'known name missing: ' + n
            f.write('#define N_%s %d\n' % (n.replace('.', '_'), ex.name_ix[n]))
    return ex, info, files


from sandbox.gen_levels import DEPS as LEVEL_DEPS
MODULES = ['Prelude', 'Logic', 'Nat', 'MyNat', 'Arith', 'Game', 'Tutorial', 'Addition', 'Multiplication', 'Power', 'Implication', 'Algorithm', 'AdvAddition', 'LessOrEqual', 'AdvMultiplication', 'Divisibility', 'Prime']
MODULE_DEPS = {'Prelude': [], 'Logic': ['Prelude'], 'Nat': ['Prelude'], 'MyNat': ['Prelude'], 'Arith': ['Prelude', 'Nat'], 'Game': ['MyNat'], **{w: d or ['Game'] for w, d in LEVEL_DEPS.items()}}
from sandbox.commands import AXIOMS
MODULE_ENDS = []
KNOWN = '''Eq Eq.refl Eq.symm Eq.mpr Eq.mp Eq.rec congrArg propext Iff Iff.refl Iff.symm HEq HEq.refl Ne Ne.symm
False False.elim True True.intro And Exists sorryAx Nat Nat.zero Nat.succ PProd PProd.mk PUnit PUnit.unit Prod
Prod.mk Bool Bool.true Bool.false Quot
Not Or Or.inl Or.inr Or.elim And.intro And.left And.right Iff.intro Iff.mp Iff.mpr congr Eq.trans Classical.em Classical.byContradiction Tauto.imp Tauto.not_and Tauto.not_imp
of_eq_true eq_true eq_false Nat.ne_of_beq Nat.beq Nat.add Nat.mul Nat.pow MyNat MyNat.zero MyNat.succ MyNat.ofNat MyNat.add MyNat.mul MyNat.pow MyNat.fact MyNat.pred
MyNat.ofNat_add MyNat.ofNat_mul MyNat.ofNat_pow MyNat.ofNat_ne MyNat.induction_on MyNat.cases_on MyNat.strong_rec
eq_self ne_self and_true true_and and_false false_and or_true true_or or_false false_or not_true not_false MyNat.add_zero MyNat.zero_add Nat.add_zero Nat.zero_add
MyNat.add_assoc MyNat.add_left_comm MyNat.add_comm Nat.add_assoc Nat.add_left_comm Nat.add_comm'''.split()


if __name__ == '__main__':
    s = session()
    for m in MODULES:
        s.run('import ' + m)
        MODULE_ENDS.append(len(s.env.decls))
    errs = [m for m in s.messages if m[0] == 'error']
    assert not errs, errs
    out = sys.argv[1] if len(sys.argv) > 1 else ROOT + '/gb/sb'
    os.makedirs(out, exist_ok=True)
    ex, info, files = export(s.env, os.path.join(out, 'sbenv.c'), os.path.join(out, 'sbenv.h'), s)
    print('nodes', len(ex.nodes), 'names', len(ex.names), 'decls', len(s.env.decls), 'banks', [(f[0], f[1], len(f[2])) for f in files])
