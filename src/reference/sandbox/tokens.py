"""The fixed token set of the sandbox and the token-stream file format (shared with the C side).

File format (bytes): 0x00 end | 0x01 indent : newline with indentation (in spaces)
  | 0x02 len bytes : identifier (UTF-8) | 0x03 varint : number | 0x04 len bytes : string literal
  | 0x10 + i : fixed token TOKENS[i]."""
from . import syntax as S

KEYWORDS = ['def', 'theorem', 'lemma', 'example', 'axiom', 'inductive', 'structure', 'universe', 'variable',
            'namespace', 'section', 'end', 'open', 'import', 'infixl', 'infixr', 'infix', 'prefix',
            'where', 'with', 'match', 'fun', 'let', 'have', 'show', 'from', 'by', 'at', 'Sort', 'Type', 'Prop',
            '#check', '#reduce', '#eval', '#print', 'max', 'imax', 'init_quot', 'generalizing', '#print axioms']
SYMBOLS = ['::', ':=', '=>', '→', '←', '∀', '∃', 'λ', '⟨', '⟩', '·', '(', ')', '{', '}', '[', ']', ',', ':',
           '|', '@', '_', '?', '.', ';', '×', '<;>', '⊢',
           # operator symbols usable in notation declarations
           '+', '-', '*', '/', '%', '^', '=', '≠', '≤', '<', '≥', '>', '∧', '∨', '↔', '¬', '∘', '•', '⊕', '≈', '⋆', '∣']
TACTICS = ['intro', 'intros', 'exact', 'apply', 'refine', 'rw', 'rewrite', 'nth_rewrite', 'rfl', 'symm',
           'induction', 'cases', 'constructor', 'left', 'right', 'exists', 'use', 'exfalso', 'contradiction',
           'assumption', 'trivial', 'unfold', 'change', 'specialize', 'revert', 'case', 'try', 'repeat', 'first',
           'sorry', 'injection', 'clear', 'tauto', 'decide', 'simp', 'simp_add', 'by_cases', 'contrapose', 'strong_induction']
TOKENS = KEYWORDS + SYMBOLS + TACTICS
assert len(TOKENS) <= 240
TOK_INDEX = {t: i for i, t in enumerate(TOKENS)}
KIND = {t: ('kw' if t in KEYWORDS else 'sym' if t in SYMBOLS else 'id') for t in TOKENS}
# tactic names (and sorry) are ordinary identifiers to the parser; they are fixed tokens only to keep files small


def _varint(n):
    out = bytearray()
    while True:
        b = n & 0x7F; n >>= 7
        if n: out.append(b | 0x80)
        else: out.append(b); return bytes(out)


def encode(toks):
    """parser tokens (syntax.Tok) -> bytes; lines/indentation from the token positions"""
    out = bytearray()
    line = None
    for t in toks:
        if t.line != line:
            out += bytes([0x01, min(t.col, 255)])
            line = t.line
        if t.k == 'num': out.append(0x03); out += _varint(t.v)
        elif t.k == 'str':
            b = t.v.encode('utf-8'); out += bytes([0x04, len(b)]) + b
        elif t.v in TOK_INDEX and (t.k != 'id' or t.v in TACTICS):
            out.append(0x10 + TOK_INDEX[t.v])
        else:
            b = t.v.encode('utf-8'); out += bytes([0x02, len(b)]) + b
    out.append(0)
    return bytes(out)


def decode(data):
    """bytes -> syntax.Tok list (line = newline count, col = indentation for the first token of a line,
    then indentation + 2 per token)"""
    toks = []
    i = 0
    line, col = 0, 0
    while i < len(data) and data[i] != 0:
        b = data[i]
        if b == 0x01:
            line += 1; col = data[i + 1]; i += 2; continue
        if b == 0x02:
            n = data[i + 1]; v = data[i + 2:i + 2 + n].decode('utf-8'); i += 2 + n
            toks.append(S.Tok('kw' if v in S.KEYWORDS else 'id', v, line, col))
        elif b == 0x03:
            n = 0; sh = 0; i += 1
            while True:
                x = data[i]; i += 1
                n |= (x & 0x7F) << sh; sh += 7
                if not x & 0x80: break
            toks.append(S.Tok('num', n, line, col))
        elif b == 0x04:
            n = data[i + 1]; v = data[i + 2:i + 2 + n].decode('utf-8'); i += 2 + n
            toks.append(S.Tok('str', v, line, col))
        else:
            v = TOKENS[b - 0x10]; i += 1
            toks.append(S.Tok(KIND[v], v, line, col))
        col += 2
    return toks


def to_text(data):
    """token file -> Lean text (for display and the web)"""
    lines = []
    cur = None
    for t in decode(data):
        if cur is None or t.line != cur[0]:
            cur = [t.line, ' ' * t.col, []]
            lines.append(cur)
        cur[2].append('"%s"' % t.v if t.k == 'str' else str(t.v))
    out = []
    for _, ind, ws in lines:
        s = ''
        for w in ws:
            if s and not (w in (')', ']', '}', '⟩', ',', '.') or s.endswith(('(', '[', '{', '⟨', '@', '.'))): s += ' '
            s += w
        out.append(ind + s)
    return '\n'.join(out) + '\n'
