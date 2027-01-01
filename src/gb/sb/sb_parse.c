#pragma bank 28
/* Sandbox parser (port of src/reference/sandbox/syntax.py): token buffer, syntax arena, recursive descent with
   column-sensitive tactic blocks, and expected-next information for the editor. */
#include <string.h>
#include "sb_syn.h"
#include "sbenv.h"
#include "sbstatic.h"

uint16_t ntoks, nsyn;
Expected sb_expected;
uint8_t parse_incomplete;
uint16_t parse_pos;
static int16_t stop_col;
static uint16_t pos;

/* ---------------------------------------------------------------- token buffer */
void tk_get(uint16_t i, Tk *t) BANKED {
    if (i >= ntoks) { t->k = TK_END; t->v = 0; t->col = 0; t->line = 0xFFFF; return; }
    sb_ram_bank(SYN_BANK);
    memcpy(t, (Tk *)TK_ADDR + i, sizeof(Tk));
}
void tk_set(uint16_t i, const Tk *t) BANKED {
    sb_ram_bank(SYN_BANK);
    memcpy((Tk *)TK_ADDR + i, t, sizeof(Tk));
}
/* decode a token file (format in src/reference/sandbox/tokens.py) from RAM bank/addr */
static uint8_t fb(uint8_t bank, uint16_t addr) { sb_ram_bank(bank); return *(uint8_t *)addr; }
uint16_t tokens_load(uint8_t bank, uint16_t addr, uint16_t len) BANKED { return ntoks = tokens_at(bank, addr, len, 0, 0); }
/* the same from place i on, the first line having this number; returns the place after the last one */
uint16_t tokens_at(uint8_t bank, uint16_t addr, uint16_t len, uint16_t i, uint16_t line) BANKED {
    uint16_t end = addr + len;
    uint8_t col = 0;
    Tk t;
    char buf[40];
    line--;
    while (addr < end) {
        uint8_t b = fb(bank, addr);
        if (b == 0) break;
        if (b == 1) { line++; col = fb(bank, addr + 1); addr += 2; continue; }
        if (line == 0xFFFF) line = 0;
        t.line = line; t.col = col;
        if (b == 2 || b == 4) {
            uint8_t n = fb(bank, addr + 1), k;
            for (k = 0; k < n && k < 39; k++) buf[k] = fb(bank, addr + 2 + k);
            buf[k] = 0;
            addr += 2 + n;
            t.k = b == 2 ? TK_ID : TK_STR;
            t.v = name_intern(buf);
        } else if (b == 3) {
            uint32_t v = 0; uint8_t sh = 0, x;
            uint16_t start = ++addr;
            do { x = fb(bank, addr++); if (sh < 24) v |= (uint32_t)(x & 0x7F) << sh; sh += 7; } while (x & 0x80);
            if (sh > 21 || v > 0xFFFF) { uint16_t ln; t.k = TK_BIG; t.v = big_varint(bank, start, &ln); addr = start + ln; }
            else { t.k = TK_NUM; t.v = (uint16_t)v; }
        } else {
            t.k = TK_FIX; t.v = b - 0x10; addr++;
        }
        if (i >= MAX_TOKS) { sb_fail("file too long"); }
        tk_set(i++, &t);
        col += 2;
    }
    sb_commit();         /* keep big literal nodes */
    return i;
}

/* ---------------------------------------------------------------- syntax arena */
static Syn *synp(S s) { sb_ram_bank(SYN_BANK); return (Syn *)0xA000 + s; }
void syn_reset(void) BANKED { nsyn = 1; }
S syn_mk(uint8_t k, uint8_t a, uint16_t x, uint16_t y, uint16_t z) BANKED {
    Syn *p;
    if (nsyn >= MAX_SYN) sb_fail("command too long");
    p = synp(nsyn);
    p->k = k; p->a = a; p->x = x; p->y = y; p->z = z;
    return nsyn++;
}
void syn_get(S s, Syn *out) BANKED { memcpy(out, synp(s), sizeof(Syn)); }
S syn_cons(S head, S tail) BANKED { return syn_mk(S_CONS, 0, head, tail, 0); }
uint8_t syn_len(S l) BANKED { uint8_t n = 0; Syn c; while (l) { syn_get(l, &c); l = c.y; n++; } return n; }
S syn_nth(S l, uint8_t i) BANKED { Syn c; while (l) { syn_get(l, &c); if (!i--) return c.x; l = c.y; } return 0; }

/* list builder */
typedef struct { S head, tail; } LB;
static void lb_init(LB *b) { b->head = b->tail = 0; }
static void lb_add(LB *b, S x) {
    S c = syn_cons(x, 0);
    if (!b->head) b->head = c;
    else synp(b->tail)->y = c;
    b->tail = c;
}

/* ---------------------------------------------------------------- notations (builtin from ROM + user) */
#define MAXUN_NT 24
#define user_nt (SBS->v.user_nt)
#define n_user_nt (SBS->v.n_user_nt)
uint8_t nt_count(void) BANKED { return SB_NNOTATIONS + n_user_nt; }
void nt_get(uint8_t i, Notation *n) BANKED {
    if (i < SB_NNOTATIONS) { sb_rom_copy(SB_TABLES_BANK, sb_notations + 6 * i, n, sizeof(Notation)); return; }
    *n = user_nt[i - SB_NNOTATIONS];
}
uint8_t nt_add(const Notation *n) BANKED {
    uint8_t i, cnt = nt_count();
    Notation m;
    for (i = 0; i < cnt; i++) {
        nt_get(i, &m);
        if (m.tok == n->tok && m.fn == n->fn) return 1;
        if (m.tok == n->tok && (m.kind == NT_PREFIX) == (n->kind == NT_PREFIX) && m.prec != n->prec) return 0;
    }
    if (n_user_nt >= MAXUN_NT) sb_fail("too many notations");
    user_nt[n_user_nt++] = *n;
    return 1;
}
void nt_reset_user(void) BANKED { n_user_nt = 0; }
static uint8_t infix_prec(uint8_t tok, uint8_t *kind) {
    uint8_t i, cnt = nt_count();
    Notation m;
    for (i = 0; i < cnt; i++) { nt_get(i, &m); if (m.tok == tok && m.kind != NT_PREFIX) { *kind = m.kind; return (uint8_t)(m.prec > 255 ? 255 : m.prec); } }
    return 0;
}
static uint8_t prefix_prec(uint8_t tok) {
    uint8_t i, cnt = nt_count();
    Notation m;
    for (i = 0; i < cnt; i++) { nt_get(i, &m); if (m.tok == tok && m.kind == NT_PREFIX) return m.prec > 255 ? 255 : (uint8_t)m.prec; }
    return 0;
}

/* ---------------------------------------------------------------- token helpers */
static Tk cur;                          /* token at pos (refreshed by peek0) */
static void peek(uint16_t k, Tk *t) { tk_get(pos + k, t); }
static uint8_t at_end(void) { return pos >= ntoks; }
static void ex_tok(uint8_t t) { sb_expected.toks[t >> 3] |= 1 << (t & 7); }
static void note(uint8_t cats) { if (at_end()) sb_expected.cats |= cats; }
static void note_tok(uint8_t t) { if (at_end()) ex_tok(t); }
static void fail(const char *msg) {
    parse_pos = pos;
    if (at_end()) { parse_incomplete = 1; sb_fail("unexpected end of input"); }
    sb_fail(msg);
}
static uint8_t stopped(const Tk *t) {
    Tk p;
    if (pos == 0 || stop_col < 0) return 0;
    tk_get(pos - 1, &p);
    return t->line > p.line && (int16_t)t->col <= stop_col;
}
static uint8_t is_tok(uint8_t tk) {
    Tk t;
    peek(0, &t);
    if (t.k == TK_END) { ex_tok(tk); return 0; }
    if (tk != K_BAR && tk != K_CDOT && tk != K_DOT && stopped(&t)) return 0;
    return t.k == TK_FIX && t.v == tk;
}
static uint8_t is_tok_at(uint8_t k, uint8_t tk) { Tk t; peek(k, &t); return t.k == TK_FIX && t.v == tk; }
static uint8_t accept(uint8_t tk) { if (is_tok(tk)) { pos++; return 1; } return 0; }
static void expect(uint8_t tk) { if (accept(tk)) return; fail("unexpected token"); }
/* identifiers: TK_ID, or a fixed tactic-name token (tactic names are identifiers to the grammar) */
static uint8_t tok_is_ident(const Tk *t) { return t->k == TK_ID || (t->k == TK_FIX && t->v >= TOK_FIRST_TAC); }
static uint16_t tok_name(const Tk *t) {
    if (t->k == TK_ID) return t->v;
    return name_intern(sb_tok_str[t->v]);
}
static uint8_t is_ident(void) {
    Tk t; peek(0, &t);
    if (t.k == TK_END) { sb_expected.cats |= EX_IDENT; return 0; }
    return tok_is_ident(&t) && !stopped(&t);
}
static uint16_t ident(void) {
    Tk t; peek(0, &t);
    if (t.k == TK_END) { sb_expected.cats |= EX_IDENT; fail("expected identifier"); }
    if (!tok_is_ident(&t)) fail("expected identifier");
    pos++;
    return tok_name(&t);
}
static uint16_t num(void) {
    Tk t; peek(0, &t);
    if (t.k == TK_END) { sb_expected.cats |= EX_NUM; fail("expected number"); }
    if (t.k != TK_NUM) fail("expected number");
    pos++;
    return t.v;
}
static uint8_t is_cmd_start(const Tk *t) {
    if (t->k != TK_FIX) return 0;
    switch (t->v) {
    case K_DEF: case K_THEOREM: case K_LEMMA: case K_EXAMPLE: case K_KW_AXIOM: case K_INDUCTIVE: case K_STRUCTURE:
    case K_UNIVERSE: case K_VARIABLE: case K_NAMESPACE: case K_SECTION: case K_END: case K_OPEN: case K_IMPORT:
    case K_INFIXL: case K_INFIXR: case K_INFIX: case K_PREFIX: case K_H_CHECK: case K_H_REDUCE: case K_H_EVAL:
    case K_H_PRINT: case K_H_AXIOMS: case K_INIT_QUOT: return 1;
    }
    return 0;
}
static void note_commands(void) {
    static const uint8_t cmds[] = {K_DEF, K_THEOREM, K_EXAMPLE, K_KW_AXIOM, K_INDUCTIVE, K_STRUCTURE, K_UNIVERSE,
        K_VARIABLE, K_NAMESPACE, K_SECTION, K_END, K_OPEN, K_IMPORT, K_INFIXL, K_INFIXR, K_INFIX, K_PREFIX,
        K_H_CHECK, K_H_REDUCE, K_H_EVAL, K_H_PRINT, K_H_AXIOMS};
    uint8_t i;
    if (!at_end()) return;
    sb_expected.cats |= EX_COMMAND;
    for (i = 0; i < sizeof(cmds); i++) ex_tok(cmds[i]);
}
static void note_infix(void) {
    uint8_t i, cnt;
    Notation m;
    if (!at_end()) return;
    ex_tok(K_ARROW); ex_tok(K_TIMES);
    cnt = nt_count();
    for (i = 0; i < cnt; i++) { nt_get(i, &m); if (m.kind != NT_PREFIX) ex_tok(m.tok); }
}

/* ---------------------------------------------------------------- forward declarations */
static S term(uint8_t prec);
static S tactic_block(void);
static S tactic(void);
static S binders(uint8_t allow_bare);
static S match_alts(void);
#define MAX_PREC 255
#define ARROW_PREC 25

/* ---------------------------------------------------------------- levels */
static S level(void);
static S level_atom(void) {
    Tk t; peek(0, &t);
    if (t.k == TK_END) { sb_expected.cats |= EX_LEVEL; fail("expected universe level"); }
    if (t.k == TK_NUM) { pos++; return syn_mk(S_LNUM, 0, t.v, 0, 0); }
    if (tok_is_ident(&t)) { pos++; return syn_mk(S_LPARAM, 0, tok_name(&t), 0, 0); }
    if (accept(K_LPAREN)) { S l = level(); expect(K_RPAREN); return l; }
    fail("expected universe level");
    return 0;
}
static S level(void) {
    if (accept(K_MAX)) { S a = level_atom(), b = level_atom(); return syn_mk(S_LMAX, 0, a, b, 0); }
    if (accept(K_IMAX)) { S a = level_atom(), b = level_atom(); return syn_mk(S_LIMAX, 0, a, b, 0); }
    {
        S l = level_atom();
        while (accept(K_PLUS)) l = syn_mk(S_LSUCC, 0, l, num(), 0);
        return l;
    }
}

/* ---------------------------------------------------------------- terms */
static uint8_t starts_arg(const Tk *t) {
    if (t->k == TK_ID || t->k == TK_NUM || t->k == TK_STR || t->k == TK_BIG) return 1;
    if (t->k != TK_FIX) return 0;
    if (t->v >= TOK_FIRST_TAC) return 1;     /* tactic names are identifiers */
    switch (t->v) {
    case K_SORT: case K_TYPE: case K_PROP: case K_LPAREN: case K_LANGLE: case K_UNDER: case K_AT: case K_QUEST:
        return 1;
    }
    return 0;
}

static S postfix(S e) {
    for (;;) {
        Tk n;
        if (!is_tok_at(0, K_DOT)) return e;
        peek(1, &n);
        if (n.k == TK_END) { pos++; sb_expected.cats |= EX_FIELD; fail("expected field"); }
        if (n.k == TK_NUM) { pos += 2; e = syn_mk(S_PROJ, 1, e, n.v, 0); }
        else if (tok_is_ident(&n)) { pos += 2; e = syn_mk(S_PROJ, 0, e, tok_name(&n), 0); }
        else return e;
    }
}

static S term_atom(void) {
    Tk t;
    note(EX_TERM);
    peek(0, &t);
    if (t.k == TK_END) fail("expected term");
    if (t.k == TK_NUM) { pos++; return syn_mk(S_NUM, 0, t.v, 0, 0); }
    if (t.k == TK_BIG) { pos++; return syn_mk(S_NUM, 1, t.v, 0, 0); }
    if (t.k == TK_STR) { pos++; return syn_mk(S_STR, 0, t.v, 0, 0); }
    if (tok_is_ident(&t)) {
        pos++;
        if (t.k == TK_FIX && t.v == K_SORRY) return syn_mk(S_SORRY, 0, 0, 0, 0);
        return syn_mk(S_IDENT, 0, tok_name(&t), 0, 0);
    }
    switch (t.v) {
    case K_PROP: pos++; return syn_mk(S_SORT, 0, 0, 0, 0);
    case K_TYPE: case K_SORT: {
        uint8_t kind = t.v == K_TYPE ? 1 : 2;
        S lvl = 0;
        Tk n;
        pos++;
        peek(0, &n);
        if ((n.k == TK_NUM || (tok_is_ident(&n) && n.line == t.line) || (n.k == TK_FIX && n.v == K_LPAREN)))
            lvl = level_atom();
        return syn_mk(S_SORT, kind, lvl, 0, 0);
    }
    case K_LPAREN: {
        Tk n, n2;
        S e;
        pos++;
        peek(0, &n); peek(1, &n2);
        if (tok_is_ident(&n) && n2.k == TK_FIX && n2.v == K_ASSIGN) {
            pos += 2;
            e = term(0);
            expect(K_RPAREN);
            return syn_mk(S_NAMED, 0, tok_name(&n), e, 0);
        }
        e = term(0);
        if (accept(K_COLON)) { S ty = term(0); expect(K_RPAREN); return syn_mk(S_ASCRIBE, 0, e, ty, 0); }
        if (accept(K_COMMA)) {
            LB b; lb_init(&b); lb_add(&b, e); lb_add(&b, term(0));
            while (accept(K_COMMA)) lb_add(&b, term(0));
            expect(K_RPAREN);
            return syn_mk(S_TUPLE, 0, b.head, 0, 0);
        }
        expect(K_RPAREN);
        return syn_mk(S_PAREN, 0, e, 0, 0);
    }
    case K_LANGLE: {
        LB b; lb_init(&b);
        pos++;
        if (!is_tok(K_RANGLE)) {
            lb_add(&b, term(0));
            while (accept(K_COMMA)) lb_add(&b, term(0));
        }
        expect(K_RANGLE);
        return syn_mk(S_ANON, 0, b.head, 0, 0);
    }
    case K_UNDER: pos++; return syn_mk(S_HOLE, 0, 0, 0, 0);
    case K_QUEST:
        pos++;
        if (accept(K_UNDER)) return syn_mk(S_SYNTH, 0, 0, 0, 0);
        return syn_mk(S_SYNTH, 0, ident(), 0, 0);
    case K_AT: pos++; return syn_mk(S_EXPLICIT, 0, ident(), 0, 0);
    case K_CDOT: pos++; return syn_mk(S_CDOT, 0, 0, 0, 0);
    }
    fail("expected term");
    return 0;
}
static S term_arg(void) { return postfix(term_atom()); }

static uint8_t looks_like_pi_binder(void) {
    Tk t;
    uint16_t j = 1, k;
    int8_t depth = 0;
    for (;;) { peek(j, &t); if (!tok_is_ident(&t)) break; j++; }
    if (j == 1 || !(t.k == TK_FIX && t.v == K_COLON)) return 0;
    for (k = 0;; k++) {
        peek(k, &t);
        if (t.k == TK_END) return 1;
        if (t.k != TK_FIX) continue;
        if (t.v == K_LPAREN || t.v == K_LBRACE || t.v == K_LANGLE) depth++;
        else if (t.v == K_RPAREN || t.v == K_RBRACE || t.v == K_RANGLE) {
            if (--depth == 0) {
                Tk n; peek(k + 1, &n);
                if (n.k == TK_END) return 1;
                if (n.k == TK_FIX && n.v == K_ARROW) return 1;
                if (n.k == TK_FIX && (n.v == K_LPAREN || n.v == K_LBRACE)) continue;
                return 0;
            }
        }
    }
}

static S term_lead(uint8_t prec) {
    Tk t;
    note(EX_TERM);
    peek(0, &t);
    if (t.k == TK_END) fail("expected term");
    (void)prec;
    if (t.k == TK_FIX) {
        uint8_t pp = prefix_prec((uint8_t)t.v);
        if (pp && t.v >= TOK_FIRST_SYM && t.v < TOK_FIRST_TAC) {
            S a;
            pos++;
            a = term(pp);
            return syn_mk(S_PREFIX, (uint8_t)t.v, a, 0, 0);
        }
        switch (t.v) {
        case K_FUN: case K_LAMBDA: {
            S bs;
            pos++;
            if (is_tok(K_BAR)) return syn_mk(S_MATCHFUN, 0, match_alts(), 0, 0);
            bs = binders(1);
            if (!bs) fail("expected binder");
            expect(K_DARROW);
            return syn_mk(S_FUN, 0, bs, term(0), 0);
        }
        case K_LET: case K_HAVE: {
            uint16_t name;
            S bs, ty = 0, val, body;
            pos++;
            name = is_ident() ? ident() : (t.v == K_HAVE ? name_intern("this") : ident());
            bs = binders(0);
            if (accept(K_COLON)) ty = term(0);
            expect(K_ASSIGN);
            {
                int16_t old = stop_col;
                if ((int16_t)t.col > old) stop_col = t.col;     /* what stands below the word belongs to the body */
                val = term(0);
                stop_col = old;
            }
            accept(K_SEMI);
            body = term(0);
            return syn_mk(t.v == K_LET ? S_LET : S_HAVE, 0, name, syn_mk(S_PAIR, 0, bs, ty, val), body);
        }
        case K_SHOW: {
            S ty;
            pos++;
            ty = term(0);
            if (accept(K_FROM)) return syn_mk(S_SHOW, 0, ty, term(0), 0);
            if (is_tok(K_BY)) return syn_mk(S_SHOW, 0, ty, term(0), 0);
            return syn_mk(S_SHOW, 0, ty, 0, 0);
        }
        case K_BY: pos++; return syn_mk(S_BY, 0, tactic_block(), 0, 0);
        case K_MATCH: {
            LB b; lb_init(&b);
            pos++;
            lb_add(&b, term(0));
            while (accept(K_COMMA)) lb_add(&b, term(0));
            expect(K_WITH);
            return syn_mk(S_MATCH, 0, b.head, match_alts(), 0);
        }
        case K_FORALL: {
            S bs;
            pos++;
            bs = binders(1);
            if (!bs) fail("expected binder");
            expect(K_COMMA);
            return syn_mk(S_PI, 0, bs, term(0), 0);
        }
        case K_SYM_EX: {
            S bs;
            pos++;
            bs = binders(1);
            if (!bs) fail("expected binder");
            expect(K_COMMA);
            return syn_mk(S_EXISTS, 0, bs, term(0), 0);
        }
        case K_LPAREN: case K_LBRACE:
            if (looks_like_pi_binder()) {
                uint16_t p0 = pos;
                S bs = binders(0);
                if (accept(K_ARROW)) return syn_mk(S_PI, 0, bs, term(ARROW_PREC), 0);
                if (!at_end()) fail("expected arrow");
                pos = p0;                       /* the last thing in the file: a term with its type */
            }
            break;
        }
    }
    return term_arg();
}

static S term_trail(S left, uint8_t prec) {
    uint8_t lp = 255;                           /* how tightly bound left is: a < b < c does not parse, as in Lean */
    for (;;) {
        Tk t;
        peek(0, &t);
        if (t.k == TK_END) { note(EX_TERM); note_infix(); return left; }
        if (stopped(&t)) return left;
        if (t.k == TK_FIX && t.v == K_ARROW && prec <= ARROW_PREC) {
            pos++;
            left = syn_mk(S_ARROW, 0, left, term(ARROW_PREC), 0);
            continue;
        }
        if (t.k == TK_FIX && t.v >= TOK_FIRST_SYM && t.v < TOK_FIRST_TAC) {
            uint8_t kind, p = infix_prec((uint8_t)t.v, &kind);
            if (p) {
                uint8_t rp;
                if (p < prec || lp < (kind == NT_INFIXL ? p : p + 1)) return left;
                pos++;
                rp = (kind == NT_INFIXR) ? p : p + 1; lp = p;
                left = syn_mk(S_BINOP, (uint8_t)t.v, left, term(rp), 0);
                continue;
            }
            if (t.v == K_TIMES && prec <= 35) {
                S r;
                pos++;
                r = term(35);
                left = syn_mk(S_APP, 0, syn_mk(S_IDENT, 0, name_intern("Prod"), 0, 0),
                              syn_cons(left, syn_cons(r, 0)), 0);
                continue;
            }
        }
        if (prec < MAX_PREC && starts_arg(&t)) {
            LB b; Syn l;
            lb_init(&b);
            for (;;) {
                Tk n; peek(0, &n);
                if (n.k == TK_END || !starts_arg(&n) || stopped(&n)) break;
                lb_add(&b, term_arg());
            }
            if (at_end()) { note(EX_TERM); note_infix(); }
            syn_get(left, &l);
            if (l.k == S_APP) {
                /* append to the existing argument list */
                S c = l.y; Syn cs;
                while (c) { syn_get(c, &cs); if (!cs.y) break; c = cs.y; }
                synp(c)->y = b.head;
            } else left = syn_mk(S_APP, 0, left, b.head, 0);
            continue;
        }
        return left;
    }
}
static S term(uint8_t prec) { return term_trail(term_lead(prec), prec); }

/* ---------------------------------------------------------------- binders */
static S binders(uint8_t allow_bare) {
    LB b; lb_init(&b);
    for (;;) {
        uint16_t p0 = pos;
        if (is_tok(K_LPAREN)) {
            Tk t; uint16_t j = 1;
            LB nb;
            S ty;
            for (;;) { peek(j, &t); if (!tok_is_ident(&t)) break; j++; }
            if (j == 1 || !(t.k == TK_FIX && t.v == K_COLON)) {
                if (j == 1) { peek(1, &t); if (t.k == TK_END) sb_expected.cats |= EX_IDENT; }
                break;
            }
            pos++;
            lb_init(&nb);
            while (is_ident()) lb_add(&nb, syn_mk(S_IDENT, 0, ident(), 0, 0));
            expect(K_COLON);
            ty = term(0);
            expect(K_RPAREN);
            lb_add(&b, syn_mk(S_BINDER, BI_DEFAULT, nb.head, ty, p0));
        } else if (is_tok(K_LBRACE)) {
            LB nb; S ty = 0;
            pos++;
            lb_init(&nb);
            lb_add(&nb, syn_mk(S_IDENT, 0, ident(), 0, 0));
            while (is_ident()) lb_add(&nb, syn_mk(S_IDENT, 0, ident(), 0, 0));
            if (accept(K_COLON)) ty = term(0);
            expect(K_RBRACE);
            lb_add(&b, syn_mk(S_BINDER, BI_IMPLICIT, nb.head, ty, p0));
        } else if (allow_bare && (is_ident() || is_tok(K_UNDER))) {
            LB nb; S ty = 0;
            lb_init(&nb);
            for (;;) {
                if (accept(K_UNDER)) lb_add(&nb, syn_mk(S_IDENT, 0, name_intern("_"), 0, 0));
                else if (is_ident()) lb_add(&nb, syn_mk(S_IDENT, 0, ident(), 0, 0));
                else break;
            }
            if (accept(K_COLON)) ty = term(0);
            lb_add(&b, syn_mk(S_BINDER, BI_DEFAULT, nb.head, ty, 0));
            break;
        } else break;
    }
    return b.head;
}

/* ---------------------------------------------------------------- match alternatives */
static S match_alts(void) {
    LB b;
    Tk t0;
    int16_t old = stop_col;
    uint8_t col;
    lb_init(&b);
    peek(0, &t0);
    col = t0.col;
    expect(K_BAR);
    for (;;) {
        LB pats; S rhs; Tk n, p;
        stop_col = old;
        lb_init(&pats);
        lb_add(&pats, term(0));
        while (accept(K_COMMA)) lb_add(&pats, term(0));
        expect(K_DARROW);
        stop_col = old > col ? old : col;
        rhs = term(0);
        lb_add(&b, syn_mk(S_ALT, 0, pats.head, rhs, 0));
        peek(0, &n);
        if (n.k == TK_FIX && n.v == K_BAR && pos > 0) {
            tk_get(pos - 1, &p);
            if (n.line > p.line && n.col < col) break;
        }
        if (!accept(K_BAR)) break;
    }
    stop_col = old;
    return b.head;
}

/* ---------------------------------------------------------------- tactics */
static S location(void) {
    LB b; lb_init(&b);
    if (accept(K_KW_AT)) {
        for (;;) {
            if (accept(K_TURNSTILE)) lb_add(&b, 0);
            else if (is_ident()) lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
            else break;
        }
        if (!b.head) fail("expected hypothesis");
    }
    return b.head;
}
static S name_list(void) {
    LB b; lb_init(&b);
    for (;;) {
        if (accept(K_UNDER)) lb_add(&b, syn_mk(S_IDENT, 0, name_intern("_"), 0, 0));
        else if (is_ident()) lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
        else break;
    }
    return b.head;
}
static S seq_inline(void) {
    if (accept(K_LPAREN)) { S b = tactic_block(); expect(K_RPAREN); return b; }
    return syn_mk(T_SEQ, 0, syn_cons(tactic(), 0), 0, 0);
}
static void rw_rules(LB *b) {
    do {
        uint8_t rev = accept(K_LARROW);
        lb_add(b, syn_mk(T_RWRULE, rev, term(0), 0, 0));
    } while (accept(K_COMMA));
}
static S tactic_body(uint8_t tok, const Tk *t) {
    switch (tok) {
    case K_INTRO: case K_INTROS: {
        LB b; lb_init(&b);
        for (;;) {
            if (accept(K_UNDER)) lb_add(&b, syn_mk(S_IDENT, 0, name_intern("_"), 0, 0));
            else if (accept(K_LANGLE)) {
                LB p; lb_init(&p);
                lb_add(&p, syn_mk(S_IDENT, 0, ident(), 0, 0));
                while (accept(K_COMMA)) lb_add(&p, syn_mk(S_IDENT, 0, ident(), 0, 0));
                expect(K_RANGLE);
                lb_add(&b, syn_mk(T_PAT, 0, p.head, 0, 0));
            } else if (is_ident()) lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
            else break;
        }
        return syn_mk(T_INTRO, tok == K_INTROS, b.head, 0, 0);
    }
    case K_EXACT: return syn_mk(T_EXACT, 0, term(0), 0, 0);
    case K_APPLY: { S e = term(0); return syn_mk(T_APPLY, 0, e, location(), 0); }
    case K_TAUTO: return syn_mk(T_TAUTO, 0, 0, 0, 0);
    case K_DECIDE: return syn_mk(T_DECIDE, 0, 0, 0, 0);
    case K_SIMP_ADD: return syn_mk(T_SIMPADD, 0, 0, location(), 0);
    case K_SIMP: {
        LB b; lb_init(&b);
        if (accept(K_LBRACK)) {
            rw_rules(&b);
            expect(K_RBRACK);
        }
        return syn_mk(T_SIMP, 0, b.head, location(), 0);
    }
    case K_CONTRAPOSE: return syn_mk(T_CONTRAPOSE, 0, ident(), 0, 0);
    case K_BY_CASES: { uint16_t n = ident(); expect(K_COLON); return syn_mk(T_BYCASES, 0, n, term(0), 0); }
    case K_STRONG_INDUCTION: { uint16_t n = ident(); return syn_mk(T_STRONG, 0, n, accept(K_WITH) ? name_list() : 0, 0); }
    case K_REFINE: return syn_mk(T_REFINE, 0, term(0), 0, 0);
    case K_SPECIALIZE: return syn_mk(T_SPECIALIZE, 0, term(0), 0, 0);
    case K_EXISTS: case K_USE: {
        LB b; lb_init(&b);
        lb_add(&b, term(0));
        while (accept(K_COMMA)) lb_add(&b, term(0));
        return syn_mk(T_EXISTS, tok == K_USE, b.head, 0, 0);
    }
    case K_CHANGE: { S e = term(0); return syn_mk(T_CHANGE, 0, e, location(), 0); }
    case K_RW: case K_REWRITE: case K_NTH_REWRITE: {
        uint16_t n = 0;
        LB b;
        S loc;
        if (tok == K_NTH_REWRITE) n = num();
        expect(K_LBRACK);
        lb_init(&b);
        rw_rules(&b);
        expect(K_RBRACK);
        loc = location();
        return syn_mk(T_RW, tok == K_REWRITE, b.head, loc, n);
    }
    case K_RFL: return syn_mk(T_RFL, 0, 0, 0, 0);
    case K_SYMM: return syn_mk(T_SYMM, 0, location(), 0, 0);
    case K_CONSTRUCTOR: return syn_mk(T_CONSTRUCTOR, 0, 0, 0, 0);
    case K_LEFT: return syn_mk(T_LEFT, 0, 0, 0, 0);
    case K_RIGHT: return syn_mk(T_RIGHT, 0, 0, 0, 0);
    case K_EXFALSO: return syn_mk(T_EXFALSO, 0, 0, 0, 0);
    case K_CONTRADICTION: return syn_mk(T_CONTRADICTION, 0, 0, 0, 0);
    case K_ASSUMPTION: return syn_mk(T_ASSUMPTION, 0, 0, 0, 0);
    case K_TRIVIAL: return syn_mk(T_TRIVIAL, 0, 0, 0, 0);
    case K_SORRY: return syn_mk(T_SORRY, 0, 0, 0, 0);
    case K_INDUCTION: case K_CASES: {
        S target = term(0), gen = 0;
        LB alts;
        uint8_t acol = 0;
        if (accept(K_GENERALIZING)) gen = name_list();
        lb_init(&alts);
        if (accept(K_WITH)) {
            if (is_ident() || is_tok(K_UNDER)) {          /* names for what comes out, as in the game */
                S names = name_list();
                if (accept(K_GENERALIZING)) gen = name_list();
                return syn_mk(tok == K_INDUCTION ? T_INDUCTION : T_CASES, 1, target, gen, names);
            }
            for (;;) {
                uint16_t c;
                Tk n;
                peek(0, &n);                              /* (further left than the first one: an alternative of what is around this) */
                if ((n.k != TK_END && n.col < acol) || !accept(K_BAR)) break;
                if (!alts.head) acol = n.col;
                c = ident();
                S names = name_list();
                expect(K_DARROW);
                lb_add(&alts, syn_mk(T_ALTC, 0, c, names, tactic_block()));
            }
        }
        return syn_mk(tok == K_INDUCTION ? T_INDUCTION : T_CASES, 0, target, gen, alts.head);
    }
    case K_HAVE: {
        uint16_t name = is_ident() ? ident() : name_intern("this");
        S ty = 0, val = 0;
        if (accept(K_COLON)) ty = term(0);
        if (accept(K_ASSIGN)) val = term(0);
        return syn_mk(T_HAVE, 0, name, ty, val);
    }
    case K_SHOW: return syn_mk(T_SHOW, 0, term(0), 0, 0);
    case K_UNFOLD: {
        LB b; lb_init(&b);
        lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
        while (is_ident()) lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
        return syn_mk(T_UNFOLD, 0, b.head, location(), 0);
    }
    case K_REVERT: case K_CLEAR: {
        LB b; lb_init(&b);
        lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
        while (is_ident()) lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
        return syn_mk(tok == K_REVERT ? T_REVERT : T_CLEAR, 0, b.head, 0, 0);
    }
    case K_CASE: {
        uint16_t tag = ident();
        S names = name_list();
        expect(K_DARROW);
        return syn_mk(T_CASE, 0, tag, names, tactic_block());
    }
    case K_TRY: return syn_mk(T_TRY, 0, seq_inline(), 0, 0);
    case K_REPEAT: return syn_mk(T_REPEAT, 0, seq_inline(), 0, 0);
    case K_FIRST: {
        LB b; lb_init(&b);
        while (accept(K_BAR)) lb_add(&b, seq_inline());
        return syn_mk(T_FIRST, 0, b.head, 0, 0);
    }
    case K_INJECTION: {
        S e = term(0), names = 0;
        if (accept(K_WITH)) names = name_list();
        return syn_mk(T_INJECTION, 0, e, names, 0);
    }
    }
    (void)t;
    fail("unknown tactic");
    return 0;
}
static S tactic(void) {
    Tk t;
    S res;
    note(EX_TACTIC);
    peek(0, &t);
    if (t.k == TK_END) fail("expected tactic");
    if (t.k == TK_FIX && (t.v == K_CDOT || t.v == K_DOT)) { pos++; return syn_mk(T_FOCUS, 0, tactic_block(), 0, 0); }
    if (!(t.k == TK_FIX && t.v >= TOK_FIRST_TAC) && !(t.k == TK_FIX && (t.v == K_HAVE || t.v == K_SHOW || t.v == K_EXISTS)))
        fail("expected tactic");
    pos++;
    res = tactic_body((uint8_t)t.v, &t);
    while (accept(K_THEN)) res = syn_mk(T_ALLGOALS, 0, res, tactic(), 0);
    return res;
}
static S tactic_block(void) {
    Tk t;
    LB b;
    int16_t old = stop_col;
    uint8_t col;
    note(EX_TACTIC);
    peek(0, &t);
    if (t.k == TK_END) fail("expected tactic");
    col = t.col;
    stop_col = col;
    lb_init(&b);
    { uint16_t p0 = pos; lb_add(&b, tactic()); synp(b.tail)->z = p0; }
    for (;;) {
        Tk n, p;
        uint16_t p0;
        if (accept(K_SEMI)) { p0 = pos; lb_add(&b, tactic()); synp(b.tail)->z = p0; continue; }
        peek(0, &n);
        if (n.k == TK_END) { note(EX_TACTIC); break; }
        tk_get(pos - 1, &p);
        if (n.col == col && n.line > p.line && !is_cmd_start(&n)) { p0 = pos; lb_add(&b, tactic()); synp(b.tail)->z = p0; continue; }
        break;
    }
    stop_col = old;
    return syn_mk(T_SEQ, 0, b.head, pos, 0);
}

/* ---------------------------------------------------------------- commands */
static S cmd_def(uint8_t v) {
    uint16_t name = 0;
    S bs, ty = 0, val;
    uint8_t kind = v == K_EXAMPLE ? DK_EXAMPLE : (v == K_THEOREM || v == K_LEMMA) ? DK_THEOREM : DK_DEF;
    if (v != K_EXAMPLE) name = ident();
    bs = binders(0);
    if (v == K_KW_AXIOM || is_tok(K_COLON)) { expect(K_COLON); ty = term(0); }
    if (v == K_KW_AXIOM) return syn_mk(C_AXIOM, 0, name, bs, ty);
    if (is_tok(K_BAR)) val = syn_mk(S_MATCHFUN, 0, match_alts(), 0, 0);
    else { expect(K_ASSIGN); val = term(0); }
    return syn_mk(C_DEF, kind, name, bs, syn_mk(S_PAIR, 0, ty, val, 0));
}
static S cmd_inductive(void) {
    uint16_t name = ident();
    S bs = binders(0), ty = 0;
    LB ctors;
    if (accept(K_COLON)) ty = term(0);
    accept(K_WHERE);
    lb_init(&ctors);
    while (accept(K_BAR)) {
        uint16_t cn = ident();
        S cb = binders(0), ct = 0;
        if (accept(K_COLON)) ct = term(0);
        lb_add(&ctors, syn_mk(C_CTOR, 0, cn, cb, ct));
    }
    return syn_mk(C_INDUCTIVE, 0, name, bs, syn_mk(S_PAIR, 0, ty, ctors.head, 0));
}
static S cmd_structure(void) {
    uint16_t name = ident(), cname;
    S bs = binders(0), ty = 0;
    LB fields;
    int16_t old = stop_col;
    int16_t col = -1;
    if (accept(K_COLON)) ty = term(0);
    expect(K_WHERE);
    cname = name_intern("mk");
    if (is_ident() && is_tok_at(1, K_DCOLON)) { cname = ident(); pos++; }
    lb_init(&fields);
    for (;;) {
        Tk t0;
        LB names;
        S ft, c;
        stop_col = old;
        if (!is_ident()) break;
        peek(0, &t0);
        if (col < 0) col = t0.col;
        if (t0.col != col) break;
        lb_init(&names);
        lb_add(&names, syn_mk(S_IDENT, 0, ident(), 0, 0));
        while (is_ident()) lb_add(&names, syn_mk(S_IDENT, 0, ident(), 0, 0));
        expect(K_COLON);
        stop_col = col;
        ft = term(0);
        for (c = names.head; c;) { Syn cs, ns; syn_get(c, &cs); syn_get(cs.x, &ns); lb_add(&fields, syn_mk(C_FIELD, 0, ns.x, ft, 0)); c = cs.y; }
    }
    stop_col = old;
    return syn_mk(C_STRUCTURE, 0, name, bs, syn_mk(S_PAIR, 0, ty, syn_mk(S_PAIR, 0, cname, fields.head, 0), 0));
}
S parse_command(void) BANKED {
    Tk t;
    syn_reset();
    stop_col = -1;
    note_commands();
    peek(0, &t);
    if (t.k == TK_END) fail("expected command");
    if (t.k != TK_FIX) fail("expected command");
    switch (t.v) {
    case K_DEF: case K_THEOREM: case K_LEMMA: case K_EXAMPLE: case K_KW_AXIOM: pos++; return cmd_def((uint8_t)t.v);
    case K_INDUCTIVE: pos++; return cmd_inductive();
    case K_STRUCTURE: pos++; return cmd_structure();
    case K_UNIVERSE: {
        LB b; lb_init(&b);
        pos++;
        lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
        while (is_ident()) lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
        return syn_mk(C_UNIVERSE, 0, b.head, 0, 0);
    }
    case K_VARIABLE: { S bs; pos++; bs = binders(0); if (!bs) fail("expected binder"); return syn_mk(C_VARIABLE, 0, bs, 0, 0); }
    case K_NAMESPACE: pos++; return syn_mk(C_NAMESPACE, 0, ident(), 0, 0);
    case K_SECTION: pos++; return syn_mk(C_SECTION, 0, is_ident() ? ident() : 0, 0, 0);
    case K_END: {
        Tk n;
        pos++;
        peek(0, &n);
        return syn_mk(C_END, 0, (tok_is_ident(&n) && !is_cmd_start(&n) && n.line == t.line) ? ident() : 0, 0, 0);
    }
    case K_OPEN: {
        LB b; lb_init(&b);
        pos++;
        lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0));
        for (;;) { Tk n, p; peek(0, &n); tk_get(pos - 1, &p); if (!tok_is_ident(&n) || n.line != p.line) break; lb_add(&b, syn_mk(S_IDENT, 0, ident(), 0, 0)); }
        return syn_mk(C_OPEN, 0, b.head, 0, 0);
    }
    case K_IMPORT: pos++; return syn_mk(C_IMPORT, 0, ident(), 0, 0);
    case K_INFIXL: case K_INFIXR: case K_INFIX: case K_PREFIX: {
        uint8_t kind = t.v == K_INFIXL ? NT_INFIXL : t.v == K_INFIXR ? NT_INFIXR : t.v == K_INFIX ? NT_INFIX : NT_PREFIX;
        uint16_t prec;
        Tk s;
        pos++;
        expect(K_COLON);
        prec = accept(K_MAX) ? 1024 : num();
        peek(0, &s);
        if (s.k == TK_END) { sb_expected.cats |= EX_STR; fail("expected notation"); }
        if (s.k != TK_STR) fail("expected notation string");
        pos++;
        expect(K_DARROW);
        return syn_mk(C_NOTATION, kind, prec, s.v, ident());
    }
    case K_H_CHECK: pos++; return syn_mk(C_CHECK, 0, term(0), 0, 0);
    case K_H_REDUCE: pos++; return syn_mk(C_REDUCE, 0, term(0), 0, 0);
    case K_H_EVAL: pos++; return syn_mk(C_EVAL, 0, term(0), 0, 0);
    case K_H_PRINT: pos++; return syn_mk(C_PRINT, 0, term(0), 0, 0);
    case K_H_AXIOMS: pos++; return syn_mk(C_AXIOMS, 0, ident(), 0, 0);
    case K_INIT_QUOT: pos++; return syn_mk(C_INITQUOT, 0, 0, 0, 0);
    }
    fail("expected command");
    return 0;
}
void parse_begin(void) BANKED { pos = 0; }
uint8_t parse_at_end(void) BANKED { parse_pos = pos; return pos >= ntoks; }

/* expected-next for the editor: parse all commands of the first n tokens */
uint8_t parse_expected(uint16_t n) BANKED {
    uint16_t saved = ntoks;
    volatile uint8_t r = 0;
    ntoks = n;
    pos = 0;
    memset(&sb_expected, 0, sizeof(sb_expected));
    parse_incomplete = 0;
    SB_CATCH_BEGIN
        while (pos < ntoks) { memset(&sb_expected, 0, sizeof(sb_expected)); parse_command(); }
        /* complete: a new command (or more of the last term/tactic) may follow */
        note_commands();
        r = 1;
    SB_CATCH_ELSE
        r = parse_incomplete;
    SB_CATCH_END
    ntoks = saved;
    return r;
}

/* fixed token whose text equals name nm (0xFF if none) */
uint8_t tok_of_name(uint16_t nm) BANKED {
    char buf[16], *b = buf;
    uint8_t i, l;
    name_str(nm, buf, sizeof buf);
    while (*b == ' ') b++;
    l = strlen(b);
    while (l && b[l - 1] == ' ') b[--l] = 0;
    for (i = 0; i < NTOK; i++) if (!strcmp(b, sb_tok_str[i])) return i;
    return 0xFF;
}

/* re-parse the binder group starting at token p (variables of the current file) */
S parse_binder_at(uint16_t p) BANKED {
    uint16_t sp = pos; int16_t sc = stop_col;
    S r;
    Syn c;
    pos = p; stop_col = -1;
    r = binders(0);
    pos = sp; stop_col = sc;
    if (!r) sb_fail("bad variable");
    syn_get(r, &c);
    return c.x;
}
void tok_text(uint8_t t, char *buf, uint8_t max) BANKED {
    const char *s = sb_tok_str[t];
    uint8_t i = 0;
    while (s[i] && i + 1 < max) { buf[i] = s[i]; i++; }
    buf[i] = 0;
}
uint16_t parse_get_pos(void) BANKED { return pos; }
void parse_set_pos(uint16_t p) BANKED { pos = p; }
void syn_set_y(S s, S y) BANKED { synp(s)->y = y; }
void parse_skip_bad(uint16_t start) BANKED {
    Tk t;
    if (pos < start + 1) pos = start + 1;
    while (pos < ntoks) { tk_get(pos, &t); if (is_cmd_start(&t)) break; pos++; }
}

/* ---------------------------------------------------------------- editing support */
void tk_insert(uint16_t i, const Tk *t) BANKED {
    if (ntoks >= MAX_TOKS) sb_fail("file too long");
    sb_ram_bank(SYN_BANK);
    memmove((Tk *)TK_ADDR + i + 1, (Tk *)TK_ADDR + i, (ntoks - i) * sizeof(Tk));
    memcpy((Tk *)TK_ADDR + i, t, sizeof(Tk));
    ntoks++;
}
void tk_delete(uint16_t i) BANKED {
    if (i >= ntoks) return;
    sb_ram_bank(SYN_BANK);
    memmove((Tk *)TK_ADDR + i, (Tk *)TK_ADDR + i + 1, (ntoks - i - 1) * sizeof(Tk));
    ntoks--;
}
/* columns: first token of a line keeps its indentation, the others follow at +2 */
void tk_fix_cols(void) BANKED {
    uint16_t i, line = 0xFFFF;
    uint8_t col = 0;
    Tk *t;
    sb_ram_bank(SYN_BANK);
    for (i = 0; i < ntoks; i++) {
        t = (Tk *)TK_ADDR + i;
        if (t->line != line) { line = t->line; col = t->col; }
        else t->col = col;
        col += 2;
    }
}
void tk_shift_lines(uint16_t from, int16_t d) BANKED {
    uint16_t i;
    sb_ram_bank(SYN_BANK);
    for (i = from; i < ntoks; i++) ((Tk *)TK_ADDR + i)->line += d;
}
/* write the token buffer in the token-file format to SRAM bank rb at addr; returns the length */
static uint16_t sv_p, sv_max; static uint8_t sv_b;
static void sv8(uint8_t v) {
    if (sv_p >= sv_max) sb_fail("no room to save");
    sb_ram_bank(sv_b); *(uint8_t *)sv_p = v; sv_p++;
}
uint16_t tokens_save(uint8_t rb, uint16_t addr, uint16_t maxlen) BANKED {
    uint16_t i, line = 0xFFFF;
    Tk t;
    char buf[48];
    sv_p = addr; sv_max = addr + maxlen; sv_b = rb;
    for (i = 0; i < ntoks; i++) {
        tk_get(i, &t);
        if (t.line != line) { sv8(1); sv8(t.col); line = t.line; }
        switch (t.k) {
        case TK_FIX: sv8(0x10 + t.v); break;
        case TK_ID: case TK_STR: {
            uint8_t n, k;
            name_str(t.v, buf, 48);
            n = strlen(buf);
            sv8(t.k == TK_ID ? 2 : 4); sv8(n);
            for (k = 0; k < n; k++) sv8(buf[k]);
            break;
        }
        case TK_NUM: {
            uint16_t v = t.v;
            sv8(3);
            do { uint8_t x = v & 0x7F; v >>= 7; sv8(v ? x | 0x80 : x); } while (v);
            break;
        }
        case TK_BIG: {
            sv8(3);
            sv_p += big_write_varint(t.v, sv_b, sv_p, sv_max - sv_p);
            break;
        }
        }
    }
    sv8(0);
    return sv_p - addr;
}
