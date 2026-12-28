"""The token table for the C side: gb/sb/sbtok.[ch], from tokens.py. The files of the user hold token numbers: whoever inserts a token before the last ones has
to take them over (fs_convert in gb/sb/sb_ui2.c)."""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from sandbox import tokens as TK
NAME = {'at': 'KW_AT', 'axiom': 'KW_AXIOM', '#check': 'H_CHECK', '#reduce': 'H_REDUCE', '#eval': 'H_EVAL', '#print': 'H_PRINT', '#print axioms': 'H_AXIOMS',
        '::': 'DCOLON', ':=': 'ASSIGN', '=>': 'DARROW', '→': 'ARROW', '←': 'LARROW', '∀': 'FORALL', '∃': 'SYM_EX', 'λ': 'LAMBDA', '⟨': 'LANGLE', '⟩': 'RANGLE',
        '·': 'CDOT', '(': 'LPAREN', ')': 'RPAREN', '{': 'LBRACE', '}': 'RBRACE', '[': 'LBRACK', ']': 'RBRACK', ',': 'COMMA', ':': 'COLON', '|': 'BAR', '@': 'AT',
        '_': 'UNDER', '?': 'QUEST', '.': 'DOT', ';': 'SEMI', '×': 'TIMES', '<;>': 'THEN', '⊢': 'TURNSTILE', '+': 'PLUS', '-': 'MINUS', '*': 'STAR', '/': 'SLASH',
        '%': 'PERCENT', '^': 'CARET', '=': 'EQ', '≠': 'NE', '≤': 'LE', '<': 'LT', '≥': 'GE', '>': 'GT', '∧': 'AND', '∨': 'OR', '↔': 'IFF', '¬': 'NOT', '∘': 'COMP',
        '•': 'BULLET', '⊕': 'OPLUS', '≈': 'APPROX', '⋆': 'STARO', '∣': 'DVD'}
c = lambda t: '"' + ''.join(chr(b) if 32 <= b < 127 else '\\x%02x' % b for b in t.encode()) + '"'
if __name__ == '__main__':
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'gb', 'sb'); n = len(TK.TOKENS)
    with open(out + '/sbtok.h', 'w') as f:
        f.write('/* generated from sandbox/tokens.py */\n#ifndef SBTOK_H\n#define SBTOK_H\n#define NTOK %d\n' % n)
        for i, t in enumerate(TK.TOKENS): f.write('#define K_%s %d\n' % (NAME.get(t, t.upper()), i))
        f.write('#define TOK_FIRST_SYM %d\n#define TOK_FIRST_TAC %d\nextern const char * const sb_tok_str[NTOK];\n#endif\n' % (len(TK.KEYWORDS), len(TK.KEYWORDS + TK.SYMBOLS)))
    open(out + '/sbtok.c', 'w').write('/* generated from sandbox/tokens.py */\n#pragma bank 28\n#include <stdint.h>\n#include "sbtok.h"\nconst char * const sb_tok_str[NTOK] = {\n' + ','.join(map(c, TK.TOKENS)) + '};\n')
    print('tokens', n)
