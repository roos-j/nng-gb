"""Tokens and parser for the sandbox's Lean subset.

The parser works on a token list (the Game Boy editor produces tokens
directly; text files go through `lex`). It is predictive, so running it on a
prefix that ends early reports which tokens may come next (`expected_next`)."""
import re

KEYWORDS = {
    'def', 'theorem', 'lemma', 'example', 'axiom', 'inductive', 'structure', 'universe', 'variable',
    'namespace', 'section', 'end', 'open', 'import', 'infixl', 'infixr', 'infix', 'prefix', 'notation',
    'where', 'with', 'match', 'fun', 'let', 'have', 'show', 'from', 'by', 'at', 'Sort', 'Type', 'Prop',
    '#check', '#reduce', '#eval', '#print', '#print axioms', 'max', 'imax', 'deriving', 'init_quot', 'generalizing',
}
CMD_START = {'def', 'theorem', 'lemma', 'example', 'axiom', 'inductive', 'structure', 'universe', 'variable',
             'namespace', 'section', 'end', 'open', 'import', 'infixl', 'infixr', 'infix', 'prefix', 'notation',
             '#check', '#reduce', '#eval', '#print', '#print axioms', 'init_quot'}
SYMBOLS = ['⊢', '::', ':=', '=>', '->', '<-', '<;>', '..', '→', '←', '∀', '∃', 'λ', '⟨', '⟩', '·', '(', ')', '{', '}',
           '[', ']', ',', ':', '|', '@', '_', '?', '.', ';', '×']
TACTICS = {'intro', 'intros', 'exact', 'apply', 'refine', 'rw', 'rewrite', 'nth_rewrite', 'rfl', 'symm',
           'induction', 'cases', 'constructor', 'left', 'right', 'exists', 'use', 'have', 'show',
           'exfalso', 'contradiction', 'assumption', 'trivial', 'unfold', 'change', 'specialize', 'revert',
           'case', 'try', 'repeat', 'first', 'exact?', 'sorry', 'calc', 'obtain', 'clear', 'subst', 'injection', 'tauto', 'decide', 'simp', 'simp_add',
           'by_cases', 'contrapose', 'strong_induction'}


class Tok:
    __slots__ = ('k', 'v', 'line', 'col')

    def __init__(self, k, v, line=0, col=0):
        self.k, self.v, self.line, self.col = k, v, line, col

    def __repr__(self): return '%s:%r' % (self.k, self.v)


class ParseError(Exception):
    def __init__(self, msg, tok=None):
        super().__init__(msg); self.tok = tok


class Incomplete(Exception):
    """input ended; `expected` is the set of token descriptions that may come next"""
    def __init__(self, expected):
        super().__init__('unexpected end of input'); self.expected = expected


_ID_START = re.compile(r"[A-Za-z_α-ωΑ-Ωᴀ-ᶿ℀-⅏]")
_ID_CHAR = re.compile(r"[A-Za-z0-9_'!?α-ωΑ-Ω₀-₉ᴀ-ᶿ℀-⅏]")


def lex(src, op_tokens=()):
    """text -> tokens. op_tokens: extra symbol tokens from notation declarations."""
    syms = sorted(set(SYMBOLS) | set(op_tokens), key=len, reverse=True)
    toks = []
    i, line, col0 = 0, 1, 0
    n = len(src)
    while i < n:
        c = src[i]
        if c == '\n': line += 1; col0 = i + 1; i += 1; continue
        if c in ' \t\r': i += 1; continue
        if src.startswith('--', i):
            while i < n and src[i] != '\n': i += 1
            continue
        if src.startswith('/-', i):
            depth = 0
            while i < n:
                if src.startswith('/-', i): depth += 1; i += 2; continue
                if src.startswith('-/', i):
                    depth -= 1; i += 2
                    if depth == 0: break
                    continue
                if src[i] == '\n': line += 1; col0 = i + 1
                i += 1
            continue
        col = i - col0
        if c == '"':
            j = src.index('"', i + 1)
            toks.append(Tok('str', src[i + 1:j], line, col)); i = j + 1; continue
        if c.isdigit():
            j = i
            while j < n and src[j].isdigit(): j += 1
            toks.append(Tok('num', int(src[i:j]), line, col)); i = j; continue
        if c == '#':
            m = re.match(r'#print axioms\b|#[a-z]+', src[i:])
            if m: toks.append(Tok('kw', m.group(0), line, col)); i += len(m.group(0)); continue
        if _ID_START.match(c) and not (c == '_' and (i + 1 >= n or not _ID_CHAR.match(src[i + 1]))):
            j = i + 1
            while j < n and (_ID_CHAR.match(src[j]) or (src[j] == '.' and j + 1 < n and _ID_START.match(src[j + 1]))):
                j += 1
            w = src[i:j]
            if w.endswith('?') and w[:-1] in TACTICS: w = w  # exact?
            toks.append(Tok('kw' if w in KEYWORDS else 'id', w, line, col)); i = j; continue
        for s in syms:
            if src.startswith(s, i):
                toks.append(Tok('sym', s, line, col)); i += len(s); break
        else:
            raise ParseError('unexpected character %r at line %d' % (c, line))
    return toks


# ---------------------------------------------------------------- notation table
class Notations:
    """infix/prefix operators: token -> list of (kind, prec, function name)"""
    def __init__(self):
        self.infix = {}       # tok -> [(assoc, prec, fname)]
        self.prefix = {}      # tok -> [(prec, fname)]

    def copy(self):
        n = Notations()
        n.infix = {k: list(v) for k, v in self.infix.items()}
        n.prefix = {k: list(v) for k, v in self.prefix.items()}
        return n

    def tokens(self): return set(self.infix) | set(self.prefix)


MAX_PREC = 1024
ARROW_PREC = 25


class Parser:
    def __init__(self, toks, notations=None):
        self.toks = toks
        self.i = 0
        self.nt = notations or Notations()
        self.expected = set()
        self.stop_col = -1          # a token on a new line at or left of this column ends a term

    # ------------------------------------------------------------ token helpers
    def peek(self, k=0):
        j = self.i + k
        return self.toks[j] if j < len(self.toks) else None

    def at_end(self): return self.i >= len(self.toks)

    def note(self, *descs):
        if self.at_end(): self.expected.update(descs)

    def is_(self, v, k=0):
        t = self.peek(k)
        if t is None:
            if k == 0: self.expected.add(v)
            return False
        if k == 0 and v not in ('|', '·', '.') and self.stopped(t): return False
        return t.v == v and t.k in ('sym', 'kw', 'id')

    def accept(self, v):
        if self.is_(v): self.i += 1; return True
        return False

    def expect(self, v):
        if self.is_(v): self.i += 1; return
        self.fail('expected %r' % v)

    def fail(self, msg):
        if self.at_end(): raise Incomplete(self.expected)
        raise ParseError(msg + ' near %r (line %d)' % (self.peek().v, self.peek().line), self.peek())

    def ident(self, what='identifier'):
        t = self.peek()
        if t is None: self.expected.add('<' + what + '>'); self.fail('expected ' + what)
        if t.k != 'id': self.fail('expected ' + what)
        self.i += 1
        return t.v

    def is_ident(self):
        t = self.peek()
        if t is None: self.expected.add('<identifier>'); return False
        return t.k == 'id' and not self.stopped(t)

    # ------------------------------------------------------------ commands
    def commands(self):
        cmds = []
        while not self.at_end():
            self.expected = set()
            cmds.append(self.command())
        return cmds

    def command(self):
        t = self.peek()
        start = self.i
        self.note(*sorted(CMD_START))
        if t is None: self.fail('expected command')
        v = t.v
        if t.k == 'kw' and v in ('def', 'theorem', 'lemma', 'example', 'axiom'):
            self.i += 1
            name = None if v == 'example' else self.ident('name')
            binders = self.binders(allow_bare=False)
            ty = None
            if v == 'axiom' or self.is_(':'):
                self.expect(':'); ty = self.term()
            if v == 'axiom': return ('axiom', name, binders, ty)
            if self.is_('|'):
                alts = self.match_alts()
                return (v if v != 'lemma' else 'theorem', name, binders, ty, ('match_fun', alts))
            self.expect(':=')
            val = self.term()
            return (v if v != 'lemma' else 'theorem', name, binders, ty, val)
        if v == 'inductive':
            self.i += 1
            name = self.ident('name')
            binders = self.binders(allow_bare=False)
            ty = None
            if self.accept(':'): ty = self.term()
            self.accept('where')
            ctors = []
            while self.accept('|'):
                cn = self.ident('constructor name')
                cb = self.binders(allow_bare=False)
                ct = None
                if self.accept(':'): ct = self.term()
                ctors.append((cn, cb, ct))
            return ('inductive', name, binders, ty, ctors)
        if v == 'structure':
            self.i += 1
            name = self.ident('name')
            binders = self.binders(allow_bare=False)
            ty = None
            if self.accept(':'): ty = self.term()
            self.expect('where')
            cname = 'mk'
            if self.is_ident() and self.is_('::', 1):
                cname = self.ident(); self.i += 1
            fields = []
            col = None
            old = self.stop_col
            while True:
                self.stop_col = old
                if not (self.is_ident() and self.peek().v not in CMD_START): break
                t0 = self.peek()
                if col is None: col = t0.col
                if t0.col != col: break
                names = [self.ident()]
                while self.is_ident(): names.append(self.ident())
                self.expect(':')
                self.stop_col = col
                ft = self.term()
                for n in names: fields.append((n, ft))
            self.stop_col = old
            return ('structure', name, binders, ty, cname, fields)
        if v == 'universe':
            self.i += 1
            us = [self.ident('universe name')]
            while self.is_ident(): us.append(self.ident())
            return ('universe', us)
        if v == 'variable':
            self.i += 1
            b = self.binders(allow_bare=False)
            if not b: self.fail('expected binder')
            return ('variable', b)
        if v in ('namespace', 'section'):
            self.i += 1
            n = self.ident() if (v == 'namespace' or self.is_ident()) else None
            return (v, n)
        if v == 'end':
            self.i += 1
            n = self.ident() if self.is_ident() and self.peek().v not in CMD_START else None
            return ('end', n)
        if v == 'open':
            self.i += 1
            ns = [self.ident('namespace')]
            while self.is_ident(): ns.append(self.ident())
            return ('open', ns)
        if v == 'import':
            self.i += 1
            return ('import', self.ident('file name'))
        if v in ('infixl', 'infixr', 'infix', 'prefix'):
            self.i += 1
            self.expect(':')
            prec = 1024 if self.accept('max') else self.num()
            tok = self.peek()
            if tok is None: self.expected.add('<string>'); self.fail('expected notation string')
            if tok.k != 'str': self.fail('expected notation string')
            self.i += 1
            self.expect('=>')
            fn = self.ident('function')
            return ('notation', v, prec, tok.v.strip(), fn)
        if v == 'init_quot':
            self.i += 1
            return ('init_quot',)
        if v == '#print axioms': self.i += 1; return ('#axioms', ('ident', self.ident()))
        if v in ('#check', '#reduce', '#eval', '#print'):
            self.i += 1
            return (v, self.term())
        self.fail('expected command')

    def num(self):
        t = self.peek()
        if t is None: self.expected.add('<number>'); self.fail('expected number')
        if t.k != 'num': self.fail('expected number')
        self.i += 1
        return t.v

    # ------------------------------------------------------------ binders
    def binders(self, allow_bare):
        """(x y : T) {x : T}; bare identifiers (optionally with one ': T' for all) if allow_bare"""
        bs = []
        while True:
            if self.is_('(') and not self.is_('⟨'):
                # distinguish binder group from a term in parentheses: ( ident+ :
                j = 1
                while self.peek(j) is not None and self.peek(j).k == 'id': j += 1
                if j == 1 or not (self.peek(j) is not None and self.peek(j).v == ':'):
                    if allow_bare: break
                    if self.peek(1) is None: self.expected.add('<identifier>')
                    break
                self.i += 1
                names = []
                while self.is_ident(): names.append(self.ident())
                self.expect(':')
                t = self.term()
                self.expect(')')
                bs.append((names, t, 'default'))
            elif self.is_('{'):
                self.i += 1
                names = [self.ident()]
                while self.is_ident(): names.append(self.ident())
                t = None
                if self.accept(':'): t = self.term()
                self.expect('}')
                bs.append((names, t, 'implicit'))
            elif allow_bare and (self.is_ident() or self.is_('_')):
                names = []
                while self.is_ident() or self.is_('_'):
                    if self.accept('_'): names.append('_')
                    else: names.append(self.ident())
                t = None
                if self.accept(':'): t = self.term()
                bs.append((names, t, 'default'))
                break
            else:
                break
        return bs

    # ------------------------------------------------------------ terms
    def term(self, prec=0):
        left = self.term_lead(prec)
        return self.term_trail(left, prec)

    def stopped(self, t):
        return self.i > 0 and t.line > self.toks[self.i - 1].line and t.col <= self.stop_col

    def term_trail(self, left, prec):
        lp = MAX_PREC                           # how tightly bound left is: a < b < c does not parse, as in Lean
        while True:
            t = self.peek()
            if t is None:
                self.note('<infix operator>', '<argument>')
                return left
            if self.stopped(t): return left
            if t.v in ('→', '->') and t.k == 'sym' and prec <= ARROW_PREC:
                self.i += 1
                right = self.term(ARROW_PREC)
                left = ('arrow', left, right)
                continue
            if t.k in ('sym', 'id', 'kw') and t.v in self.nt.infix:
                alts = self.nt.infix[t.v]
                assoc, p, _ = alts[0]
                if p < prec or (p == prec and assoc != 'infixr' and prec > 0 and False): return left
                if p < prec or lp < (p if assoc == 'infixl' else p + 1): return left
                self.i += 1
                rp = p + 1 if assoc in ('infixl', 'infix') else p
                right = self.term(rp)
                left = ('binop', t.v, left, right); lp = p
                continue
            if t.k == 'sym' and t.v == '×' and prec <= 35:
                self.i += 1
                right = self.term(35)
                left = ('app', ('ident', 'Prod'), [left, right])
                continue
            if prec <= MAX_PREC - 1 and self.starts_arg(t):
                args = []
                while self.peek() is not None and self.starts_arg(self.peek()) and not self.stopped(self.peek()):
                    args.append(self.term_arg())
                if self.at_end(): self.note('<argument>', '<infix operator>')
                if left[0] == 'app': left = ('app', left[1], left[2] + args)
                else: left = ('app', left, args)
                continue
            return left

    def starts_arg(self, t):
        if t.k in ('id', 'num', 'str'): return t.v not in CMD_START or t.k != 'kw'
        if t.k == 'kw': return t.v in ('Sort', 'Type', 'Prop')
        return t.v in ('(', '⟨', '_', '@', '?', '·')

    def term_arg(self):
        t = self.term_atom()
        return self.postfix(t)

    def postfix(self, t):
        while self.peek() is not None and self.peek().v == '.' and self.peek().k == 'sym':
            nxt = self.peek(1)
            if nxt is None: self.i += 1; self.expected.add('<field>'); self.fail('expected field')
            if nxt.k == 'num': self.i += 2; t = ('proj', t, nxt.v)
            elif nxt.k == 'id': self.i += 2; t = ('proj', t, nxt.v)
            else: break
        return t

    def term_lead(self, prec):
        t = self.peek()
        self.note('<term>')
        if t is None: self.fail('expected term')
        v = t.v
        if t.k == 'sym' and v in self.nt.prefix:
            p, fn = self.nt.prefix[v][0]
            self.i += 1
            a = self.term(p)
            return ('prefix', v, a)
        if t.k == 'kw':
            if v == 'fun' or v == 'λ':
                self.i += 1
                if self.is_('|'):
                    return ('match_fun', self.match_alts())
                bs = self.binders(allow_bare=True)
                if not bs: self.fail('expected binder')
                self.expect('=>')
                return ('fun', bs, self.term())
            if v == 'let' or v == 'have':
                self.i += 1
                name = self.ident() if self.is_ident() else ('this' if v == 'have' else self.ident())
                bs = self.binders(allow_bare=False)
                ty = None
                if self.accept(':'): ty = self.term()
                self.expect(':=')
                old = self.stop_col; self.stop_col = max(old, t.col)     # what stands below the word belongs to the body
                val = self.term()
                self.stop_col = old
                self.accept(';')
                body = self.term()
                return (v, name, bs, ty, val, body)
            if v == 'show':
                self.i += 1
                ty = self.term()
                if self.accept('from'): return ('show', ty, self.term())
                if self.is_('by'): return ('show', ty, self.term())
                return ('show', ty, None)
            if v == 'by':
                self.i += 1
                return ('by', self.tactic_block())
            if v == 'match':
                self.i += 1
                ds = [self.term()]
                while self.accept(','): ds.append(self.term())
                self.expect('with')
                return ('match', ds, self.match_alts())
        if t.k == 'sym' and v in ('∀', 'λ'):
            self.i += 1
            if v == 'λ':
                bs = self.binders(allow_bare=True); self.expect('=>'); return ('fun', bs, self.term())
            bs = self.binders(allow_bare=True)
            if not bs: self.fail('expected binder')
            self.expect(',')
            return ('pi', bs, self.term())
        if t.k == 'sym' and v == '∃':
            self.i += 1
            bs = self.binders(allow_bare=True)
            if not bs: self.fail('expected binder')
            self.expect(',')
            return ('exists', bs, self.term())
        if t.k == 'sym' and (v == '(' or v == '{') and self.looks_like_pi_binder():
            i0 = self.i; bs = self.binders(allow_bare=False)
            if self.accept('→') or self.accept('->'):
                return ('pi', bs, self.term(ARROW_PREC))
            if not self.at_end(): self.fail('expected →')
            self.i = i0                                   # (the last thing in the file: a term with its type)
        a = self.term_arg()
        return a

    def looks_like_pi_binder(self):
        j = 1
        while self.peek(j) is not None and self.peek(j).k == 'id': j += 1
        if j == 1 or self.peek(j) is None or self.peek(j).v != ':': return False
        # find matching close, then check for an arrow
        depth = 0
        k = 0
        while self.peek(k) is not None:
            v = self.peek(k).v
            if v in ('(', '{', '⟨'): depth += 1
            elif v in (')', '}', '⟩'):
                depth -= 1
                if depth == 0:
                    nxt = self.peek(k + 1)
                    if nxt is None: return True
                    if nxt.v in ('→', '->'): return True
                    if nxt.v in ('(', '{'): k += 1; continue
                    return False
            k += 1
        return True

    def term_atom(self):
        t = self.peek()
        self.note('<term>')
        if t is None: self.fail('expected term')
        v = t.v
        if t.k == 'num': self.i += 1; return ('num', v)
        if t.k == 'str': self.i += 1; return ('str', v)
        if t.k == 'id':
            self.i += 1
            if v == 'sorry': return ('sorry',)
            return ('ident', v)
        if t.k == 'kw':
            if v == 'Prop': self.i += 1; return ('sort', 'Prop', None)
            if v in ('Type', 'Sort'):
                self.i += 1
                lvl = None
                nt = self.peek()
                if nt is not None and (nt.k == 'num' or (nt.k == 'id' and nt.line == t.line) or nt.v == '(') \
                        and self.level_follows():
                    lvl = self.level_atom()
                return ('sort', v, lvl)
            self.fail('unexpected keyword %r' % v)
        if v == '(':
            self.i += 1
            nt, nt2 = self.peek(), self.peek(1)
            if nt is not None and nt.k == 'id' and nt2 is not None and nt2.v == ':=':
                self.i += 2
                e = self.term()
                self.expect(')')
                return ('named', nt.v, e)
            e = self.term()
            if self.accept(':'):
                ty = self.term(); self.expect(')'); return ('ascribe', e, ty)
            if self.accept(','):
                rest = [self.term()]
                while self.accept(','): rest.append(self.term())
                self.expect(')')
                return ('tuple', [e] + rest)
            self.expect(')')
            return ('paren', e)
        if v == '⟨':
            self.i += 1
            es = []
            if not self.is_('⟩'):
                es.append(self.term())
                while self.accept(','): es.append(self.term())
            self.expect('⟩')
            return ('anon', es)
        if v == '_': self.i += 1; return ('hole',)
        if v == '?':
            self.i += 1
            if self.accept('_'): return ('synth_hole', None)
            return ('synth_hole', self.ident())
        if v == '@':
            self.i += 1
            return ('explicit', self.ident())
        if v == '·':
            self.i += 1
            return ('cdot',)
        self.fail('expected term')

    def level_follows(self):
        nt = self.peek()
        return nt is not None and (nt.k == 'num' or nt.k == 'id' or nt.v == '(')

    def level_atom(self):
        t = self.peek()
        if t is None: self.expected.add('<universe>'); self.fail('expected universe level')
        if t.k == 'num': self.i += 1; return ('lnum', t.v)
        if t.k == 'id': self.i += 1; return ('lparam', t.v)
        if t.v == '(':
            self.i += 1
            l = self.level()
            self.expect(')')
            return l
        self.fail('expected universe level')

    def level(self):
        if self.accept('max'):
            a = self.level_atom(); b = self.level_atom(); return ('lmax', a, b)
        if self.accept('imax'):
            a = self.level_atom(); b = self.level_atom(); return ('limax', a, b)
        l = self.level_atom()
        while self.is_('+') or (self.peek() is not None and self.peek().v == '+'):
            self.i += 1
            n = self.num()
            l = ('lsucc', l, n)
        return l

    # ------------------------------------------------------------ match
    def match_alts(self):
        alts = []
        t0 = self.peek()
        col = t0.col if t0 is not None else 0
        self.expect('|')
        old = self.stop_col
        while True:
            self.stop_col = old
            pats = [self.term()]
            while self.accept(','): pats.append(self.term())
            self.expect('=>')
            self.stop_col = max(old, col)
            rhs = self.term()
            alts.append((pats, rhs))
            nt = self.peek()
            # an alternative of an enclosing match (further left) ends this one
            if nt is not None and nt.v == '|' and nt.line > self.toks[self.i - 1].line and nt.col < col: break
            if not self.accept('|'): break
        self.stop_col = old
        return alts

    # ------------------------------------------------------------ tactics
    def tactic_block(self):
        """tactics at the column of the first one; ';' also separates"""
        t = self.peek()
        self.note('<tactic>')
        if t is None: self.fail('expected tactic')
        col = t.col
        line = t.line
        old = self.stop_col
        self.stop_col = col
        try:
            return self._tactic_block(col)
        finally:
            self.stop_col = old

    def _tactic_block(self, col):
        tacs = [self.tactic()]
        while True:
            if self.accept(';'):
                tacs.append(self.tactic()); continue
            t = self.peek()
            if t is None:
                self.note('<tactic>')
                break
            if t.col == col and t.line > self.toks[self.i - 1].line and not (t.k == 'kw' and t.v in CMD_START):
                tacs.append(self.tactic()); continue
            break
        return ('seq', tacs)

    def tactic(self):
        t = self.peek()
        self.note('<tactic>')
        if t is None: self.fail('expected tactic')
        v = t.v
        if v == '·' or v == '.':
            self.i += 1
            return ('focus', self.tactic_block())
        if t.k not in ('id', 'kw'): self.fail('expected tactic')
        self.i += 1
        res = self.tactic_body(v, t)
        while self.accept('<;>'):
            res = ('all_goals_then', res, self.tactic())
        return res

    def tactic_body(self, v, t):
        if v in ('intro', 'intros'):
            names = []
            while self.is_ident() or self.is_('_') or self.is_('⟨'):
                if self.accept('_'): names.append('_')
                elif self.accept('⟨'):
                    ps = [self.ident()]
                    while self.accept(','): ps.append(self.ident())
                    self.expect('⟩')
                    names.append(('pat', ps))
                else: names.append(self.ident())
            return (v, names)
        if v in ('exact', 'apply', 'refine', 'exists', 'use', 'change', 'specialize'):
            es = [self.term()]
            if v in ('exists', 'use'):
                while self.accept(','): es.append(self.term())
            loc = self.location() if v in ('change', 'apply') else None
            return (v, es, loc) if v != 'change' else ('change', es[0], loc)
        if v in ('rw', 'rewrite', 'nth_rewrite'):
            n = None
            if v == 'nth_rewrite':
                n = self.num()
            self.expect('[')
            rules = [self.rw_rule()]
            while self.accept(','): rules.append(self.rw_rule())
            self.expect(']')
            loc = self.location()
            return ('rw', rules, loc, n, v == 'rewrite')
        if v == 'injection':
            e = self.term()
            names = []
            if self.accept('with'):
                while self.is_ident(): names.append(self.ident())
            return ('injection', e, names)
        if v in ('rfl', 'symm', 'constructor', 'left', 'right', 'exfalso', 'contradiction', 'assumption',
                 'trivial', 'sorry'):
            loc = self.location() if v == 'symm' else None
            return (v, loc) if v == 'symm' else (v,)
        if v in ('induction', 'cases'):
            target = self.term()
            gen = []
            if self.accept('generalizing'):
                while self.is_ident(): gen.append(self.ident())
            alts = []
            flat = None
            if self.accept('with'):
                if self.is_ident() or self.is_('_'):          # names for what comes out, as in the game
                    flat = []
                    while (self.is_ident() or self.is_('_')):
                        flat.append(None if self.accept('_') else self.ident())
                    if self.accept('generalizing'):
                        while self.is_ident(): gen.append(self.ident())
                acol = None
                while flat is None and self.is_('|') and (acol is None or self.peek().col >= acol):       # (further left than the first one: an alternative of what is around this)
                    if acol is None: acol = self.peek().col
                    self.i += 1
                    cname = self.ident('constructor')
                    names = []
                    while self.is_ident() or self.is_('_'):
                        if self.accept('_'): names.append('_')
                        else: names.append(self.ident())
                    self.expect('=>')
                    alts.append((cname, names, self.tactic_block()))
            return (v, target, gen, alts, flat)
        if v in ('tauto', 'decide', 'simp_add'): return (v, self.location() if v == 'simp_add' else None)
        if v == 'simp':
            rules = []
            if self.accept('['):
                rules.append(self.rw_rule())
                while self.accept(','): rules.append(self.rw_rule())
                self.expect(']')
            return ('simp', rules, self.location())
        if v == 'clear':
            names = [self.ident()]
            while self.is_ident(): names.append(self.ident())
            return ('clear', names)
        if v == 'contrapose': return (v, self.ident())
        if v == 'by_cases':
            name = self.ident(); self.expect(':'); return (v, name, self.term())
        if v == 'strong_induction':
            n = self.ident(); names = []
            if self.accept('with'):
                while self.is_ident(): names.append(self.ident())
            return (v, n, names)
        if v == 'have':
            name = self.ident() if self.is_ident() else 'this'
            ty = None
            if self.accept(':'): ty = self.term()
            val = None
            if self.accept(':='): val = self.term()
            return ('have', name, ty, val)
        if v == 'show':
            return ('show', self.term())
        if v == 'unfold':
            names = [self.ident()]
            while self.is_ident() and self.peek().v != 'at': names.append(self.ident())
            return ('unfold', names, self.location())
        if v == 'revert':
            names = [self.ident()]
            while self.is_ident(): names.append(self.ident())
            return ('revert', names)
        if v == 'case':
            tag = self.ident()
            names = []
            while self.is_ident(): names.append(self.ident())
            self.expect('=>')
            return ('case', tag, names, self.tactic_block())
        if v in ('try', 'repeat'):
            return (v, self.tactic_seq_inline())
        if v == 'first':
            alts = []
            while self.accept('|'): alts.append(self.tactic_seq_inline())
            return ('first', alts)
        self.fail('unknown tactic %r' % v)

    def tactic_seq_inline(self):
        if self.accept('('):
            b = self.tactic_block(); self.expect(')'); return b
        return ('seq', [self.tactic()])

    def rw_rule(self):
        rev = self.accept('←') or self.accept('<-')
        return (rev, self.term())

    def location(self):
        if self.accept('at'):
            hs = []
            while self.is_ident() or self.is_("⊢"):
                if self.accept('⊢'): hs.append('⊢')
                else: hs.append(self.ident())
            if not hs: self.fail('expected hypothesis')
            return hs
        return None


def parse(src, notations=None):
    nt = notations or Notations()
    return Parser(lex(src, nt.tokens()), nt).commands()


def expected_next(toks, notations=None):
    """the set of things that may follow a token prefix (for the editor)"""
    p = Parser(toks, notations)
    try:
        p.commands()
    except Incomplete as e:
        return e.expected
    except ParseError:
        return None
    return p.expected | set(CMD_START)
