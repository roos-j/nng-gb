/* Sandbox syntax: tokens, syntax trees (bank 14) and the parser (sb_parse.c). */
#ifndef SB_SYN_H
#define SB_SYN_H
#include "sb.h"
#include "sbtok.h"

/* ---------------------------------------------------------------- tokens (bank 14 @0xB400) */
enum { TK_END, TK_FIX, TK_ID, TK_NUM, TK_STR, TK_BIG };   /* TK_BIG: v = literal node */
typedef struct { uint8_t k, col; uint16_t v; uint16_t line; } Tk;
#define SYN_BANK 14
#define TK_ADDR 0xB000
#define MAX_TOKS 680
extern uint16_t ntoks;
void tk_get(uint16_t i, Tk *t) BANKED;
void tk_set(uint16_t i, const Tk *t) BANKED;
uint16_t tokens_load(uint8_t bank, uint16_t addr, uint16_t len) BANKED;
uint16_t tokens_at(uint8_t bank, uint16_t addr, uint16_t len, uint16_t i, uint16_t line) BANKED;   /* decode a token file */
uint16_t tokens_save(uint8_t rb, uint16_t addr, uint16_t maxlen) BANKED;
void tk_insert(uint16_t i, const Tk *t) BANKED;
void tk_delete(uint16_t i) BANKED;
void tk_fix_cols(void) BANKED;
void tk_shift_lines(uint16_t from, int16_t d) BANKED;

/* ---------------------------------------------------------------- syntax nodes (bank 14 @0xA000) */
typedef struct { uint8_t k, a; uint16_t x, y, z; } Syn;
typedef uint16_t S;
#define MAX_SYN 512
enum {
    S_NONE, S_CONS,
    /* terms */
    S_IDENT, S_NUM, S_STR, S_SORT, S_HOLE, S_SYNTH, S_EXPLICIT, S_APP, S_FUN, S_PI, S_ARROW, S_EXISTS,
    S_BINOP, S_PREFIX, S_PAREN, S_ASCRIBE, S_TUPLE, S_ANON, S_PROJ, S_LET, S_HAVE, S_SHOW, S_BY, S_MATCH,
    S_ALT, S_MATCHFUN, S_NAMED, S_SORRY, S_CDOT, S_BINDER, S_PAIR,
    /* levels */
    S_LNUM, S_LPARAM, S_LSUCC, S_LMAX, S_LIMAX,
    /* tactics */
    T_SEQ, T_INTRO, T_EXACT, T_APPLY, T_REFINE, T_EXISTS, T_CHANGE, T_SPECIALIZE, T_RW, T_RWRULE,
    T_RFL, T_SYMM, T_CONSTRUCTOR, T_LEFT, T_RIGHT, T_EXFALSO, T_CONTRADICTION, T_ASSUMPTION, T_TRIVIAL,
    T_SORRY, T_INDUCTION, T_CASES, T_ALTC, T_HAVE, T_SHOW, T_UNFOLD, T_REVERT, T_CASE, T_TRY, T_REPEAT,
    T_FIRST, T_FOCUS, T_ALLGOALS, T_INJECTION, T_CLEAR, T_PAT, T_TAUTO, T_DECIDE, T_SIMP, T_SIMPADD, T_BYCASES, T_CONTRAPOSE, T_STRONG,
    /* commands */
    C_DEF, C_AXIOM, C_INDUCTIVE, C_CTOR, C_STRUCTURE, C_FIELD, C_UNIVERSE, C_VARIABLE, C_NAMESPACE,
    C_SECTION, C_END, C_OPEN, C_IMPORT, C_NOTATION, C_CHECK, C_REDUCE, C_EVAL, C_PRINT, C_INITQUOT, C_AXIOMS,
    /* match compilation (sb_match.c) */
    P_CTOR, P_ROW, P_BIND, P_CAPP
};
/* def kinds in Syn.a of C_DEF */
#define DK_DEF 0
#define DK_THEOREM 1
#define DK_EXAMPLE 2
extern uint16_t nsyn;
void syn_reset(void) BANKED;
S syn_mk(uint8_t k, uint8_t a, uint16_t x, uint16_t y, uint16_t z) BANKED;
void syn_get(S s, Syn *out) BANKED;
S syn_cons(S head, S tail) BANKED;
uint8_t syn_len(S list) BANKED;
S syn_nth(S list, uint8_t i) BANKED;
void syn_set_y(S s, S y) BANKED;

/* ---------------------------------------------------------------- notations */
#define NT_INFIXL 0
#define NT_INFIXR 1
#define NT_INFIX 2
#define NT_PREFIX 3
typedef struct { uint8_t tok, kind; uint16_t prec, fn; } Notation;
uint8_t nt_count(void) BANKED;
void nt_get(uint8_t i, Notation *n) BANKED;
uint8_t nt_add(const Notation *n) BANKED;     /* 0: precedence clash */
uint8_t tok_of_name(uint16_t nm) BANKED;
S parse_binder_at(uint16_t p) BANKED;
void tok_text(uint8_t t, char *buf, uint8_t max) BANKED;
uint16_t parse_get_pos(void) BANKED;
void parse_set_pos(uint16_t p) BANKED;
void parse_skip_bad(uint16_t start) BANKED;    /* 0xFF if no fixed token */
void nt_reset_user(void) BANKED;

/* ---------------------------------------------------------------- parser */
/* expected-next information (when the input ends early) */
#define EX_IDENT 1
#define EX_NUM 2
#define EX_TERM 4
#define EX_TACTIC 8
#define EX_COMMAND 16
#define EX_STR 32
#define EX_FIELD 64
#define EX_LEVEL 128
typedef struct { uint8_t cats; uint8_t toks[(NTOK + 7) / 8]; } Expected;
extern Expected sb_expected;
extern uint8_t parse_incomplete;
extern uint16_t parse_pos;           /* token position of the error */
uint8_t parse_expected(uint16_t n) BANKED;  /* fills sb_expected for the tokens [0, n) */
S parse_command(void) BANKED;        /* parses from parse_pos; fails (sb_fail) on error */
uint8_t parse_at_end(void) BANKED;
void parse_begin(void) BANKED;       /* reset to token 0 */
/* the editor: what may follow the first n tokens */
uint8_t parse_expected(uint16_t n) BANKED;   /* 1 if incomplete with sb_expected filled */
#endif
