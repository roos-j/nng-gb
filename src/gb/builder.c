#pragma bank 51
/* Formulas: printing them, and the builder for numbers and statements with its copying helper. */
#include <gb/gb.h>
#include <string.h>
#include <stdint.h>
#include "engine.h"
#include "data.h"
#include "common.h"
#include "elab.h"
#include "modemem.h"
#include "view.h"
#include "builder.h"
extern uint8_t cur_level;

/* ------------------------------------------------------------ expression printer */
#define pb (MM.p.pb)
uint8_t pbl;
uint8_t pr_metaq;
uint8_t pr_off;                             /* the variables of a theorem are a, b, ...; n, o, ... if one of those is behind a quantifier in it */
static void letters(const uint8_t *e) {
    uint8_t i, j, n = tlen(e);
    pr_off = 0;
    for (i = 0; i < n; i++) if (e[i] == T_EX || e[i] == T_ALL) for (j = 0; j < n; j++) if (e[j] == e[i + 1] - 32 && ISMETA(e[j])) { pr_off = 'n' - 'a'; return; }
}
static const uint8_t *pr_sel;               /* this part of the expression is shown light on dark */
#define C_NOT 20
static void pch(uint8_t c) { if (pbl < sizeof(pb)) pb[pbl++] = c; }
static void pstr(const char *s) { while (*s) pch(*s++); }
static void pnum(const uint8_t *e) {
    uint16_t n = num_val(e);
    uint8_t h = 0;
    while (n >= 100) { n -= 100; h++; }
    if (h) pch('0' + h);
    if (h || n >= 10) pch('0' + (uint8_t)n / 10);
    pch('0' + (uint8_t)n % 10);
}
/* right: bit 0: the right operand; bit 1: more follows without a bracket (a quantifier then needs one) */
static uint8_t is_not(const uint8_t *e) { return *e == T_IMP && e[1 + tlen(e + 1)] == T_FALSE; }       /* (apart from pr: that one's stack counts many times) */
static const uint8_t *pr(const uint8_t *e, uint8_t ctx, uint8_t right) {
    uint8_t t = *e, par = 0, prec = 0, assoc = 0, sym = 0;
    const uint8_t *r;
    uint8_t from = pbl;
    if (t == T_ZERO) { pch('0'); r = e + 1; }
    else if (t == C_HOLE) { pch(C_HOLE); r = e + 1; }
    else if (t == HOLE_TOK) { pch('_'); r = e + 1; }
    else if (ISNUM(t)) { pnum(e); r = e + tlen(e); }
    else if (ISVAR(t)) { pch(t); r = e + 1; }
    else if (ISMETA(t)) { if (pr_metaq) pch('?'); pch(t + 32 + pr_off); r = e + 1; }
    else if (t >= BTOK && t < BTOK + 5) { pch('a' + t - BTOK); r = e + 1; }
    else if (t == T_TRUE) { pstr("True"); r = e + 1; }
    else if (t == T_FALSE) { pstr("False"); r = e + 1; }
    else if (t == T_FACT) { r = pr(e + 1, 100, 1); pch('!'); }
    else if (t == T_SUCC || t == T_PRED || t == T_ISZERO || t == T_PRIME) {
        par = ctx > 90;
        if (par) pch('(');
        pstr(t == T_SUCC ? "S " : t == T_PRED ? "pred " : t == T_PRIME ? "prime " : "is_zero ");
        r = pr(e + 1, 100, 1);
        if (par) pch(')');
    }
    else if (t == T_EX || t == T_ALL) {
        par = ctx > 0 && right != 1;
        if (par) pch('(');
        pch(t == T_EX ? C_EX : C_ALL); pr(e + 1, 0, 0); pch(','); pch(' ');
        r = pr(e + 2, 0, 1);
        if (par) pch(')');
    }
    else if (is_not(e)) {          /* not P, as Lean writes it */
        par = ctx > 40;
        if (par) pch('(');
        pch(C_NOT); r = pr(e + 1, 40, par ? 1 : 1 | (right & 2)) + 1;
        if (par) pch(')');
    }
    else {
        switch (t) {
            case T_ADD: prec = 65; sym = '+'; assoc = 1; break;
            case T_MUL: prec = 70; sym = '*'; assoc = 1; break;
            case T_POW: prec = 75; sym = '^'; assoc = 2; break;
            case T_EQ: prec = 50; sym = '='; break;
            case T_NE: prec = 50; sym = C_NE; break;
            case T_LE: prec = 50; sym = C_LE; break;
            case T_LT: prec = 50; sym = '<'; break;
            case T_DVD: prec = 50; sym = '|'; break;
            case T_AND: prec = 35; sym = C_AND; assoc = 2; break;
            case T_OR: prec = 30; sym = C_OR; assoc = 2; break;
            default: prec = 25; sym = C_RARR; assoc = 2; break;
        }
        if (assoc == 1) par = ctx > prec || (ctx == prec && (right & 1));
        else if (assoc == 2) par = ctx > prec || (ctx == prec && !(right & 1));
        else par = ctx >= prec;
        if (par) pch('(');
        r = pr(e + 1, prec, 2);
        /* + = ≠ ≤ have built-in side margins: no space cells, so more fits on a line */
        if (t == T_MUL || t == T_POW || t == T_ADD || t == T_EQ || t == T_NE || t == T_LE || t == T_LT || t == T_DVD) pch(sym);
        else { pch(' '); pch(sym); pch(' '); }
        r = pr(r, prec, par ? 1 : 1 | (right & 2));
        if (par) pch(')');
    }
    if (e == pr_sel) for (par = from; par < pbl; par++) pb[par] |= INV;
    return r;
}
void render_expr(const uint8_t *e) BANKED { pbl = 0; letters(e); pr(e, 0, 0); }

/* ------------------------------------------------------------ term builder */
/* Formulas are entered from the outside in: first the symbol, then its parts. The palette shows what can stand in the
   next gap: symbols of statements where a statement belongs, else numbers and variables. */
static uint8_t tb_tok[ML];
static uint8_t tb_n;
#define tb_len (MM.p.pbuf[2])      /* at the first symbol of each entry: how many symbols it has (a quantifier and its letter, or what was copied) */
#define PAL_MAX 40
#define W_DIV 9      /* first world with ∣ and prime */
#define MAXGAPS 12
#define T_DIAL 23                             /* in the palette: a number of up to three digits, entered digit by digit */
#define GAP_STMT 0x80
static uint8_t pal[PAL_MAX];
static uint8_t npal;
/* open gaps, the next one last: GAP_STMT, and how many quantifiers it is under; bvar: their variables */
static uint8_t gap[MAXGAPS + 2], ngap, bvar[8];
static const char *pal_label(uint8_t t, char *b) {
    b[1] = 0;
    if (ISVAR(t)) { b[0] = t; return b; }
    if (t == T_ZERO) { b[0] = '0'; return b; }
    if (ISNUM(t)) { b[0] = '0' + (t - NUM0); return b; }
    if (t == HOLE_TOK) return "_";
    if (t == T_DIAL) return "10+";
    switch (t) {
        case T_ADD: return "+"; case T_MUL: return "*"; case T_POW: return "^";
        case T_SUCC: return "S";
        case T_EQ: return "=";
        case T_NE: b[0] = C_NE; return b;
        case T_LE: b[0] = C_LE; return b;
        case T_LT: return "<";
        case T_DVD: return "|";
        case T_PRIME: return "prime";
        case T_FACT: return "!";
        case T_IMP: b[0] = C_RARR; return b;
        case T_AND: b[0] = C_AND; return b;
        case T_OR: b[0] = C_OR; return b;
        case T_NOT: b[0] = C_NOT; return b;
        case T_ALL: b[0] = C_ALL; return b;
        case T_EX: b[0] = C_EX; return b;
        case T_FALSE: return "False";
    }
    return "?";
}
#define IS_REL(t) ((t) == T_EQ || (t) == T_NE || (t) == T_LE || (t) == T_LT || (t) == T_DVD)
#define IS_QUANT(t) ((t) == T_ALL || (t) == T_EX)
/* the gaps left by the symbols entered so far */
static void tb_scan(uint8_t mode) {
    uint8_t i, t, d, g;
    ngap = 1; gap[0] = mode == 1 ? GAP_STMT : 0;
    for (i = 0; i < tb_n; i++) {
        t = tb_tok[i]; g = gap[--ngap]; d = g & 0x7F;
        if (tb_len[i] > 1 && !IS_QUANT(t)) { i += tb_len[i] - 1; continue; }        /* copied: complete */
        if (IS_QUANT(t)) {
            if (tb_len[i] > 2) { i += tb_len[i] - 1; continue; }
            bvar[d] = tb_tok[++i]; gap[ngap++] = g + 1;
        }
        else if (IS_REL(t)) { gap[ngap++] = d; gap[ngap++] = d; }
        else if (t == T_PRIME) gap[ngap++] = d;
        else for (t = arity(t); t; t--) gap[ngap++] = g;
    }
}
static void tb_palette(uint8_t mode, const char *vs, uint8_t nv) {
    uint8_t i, wl = levels[cur_level].world, g = gap[ngap - 1];
    npal = 0;
    if (g & GAP_STMT) {
        static const uint8_t s[] = {T_EQ, T_NE, T_LE, T_LT, T_IMP, T_AND, T_OR, T_NOT, T_ALL, T_EX, T_FALSE};
        for (i = 0; i < sizeof(s); i++) if (s[i] != T_LT || cur_level >= LT_LEVEL) pal[npal++] = s[i];
        if (wl >= W_DIV) { pal[npal++] = T_DVD; pal[npal++] = T_PRIME; }
        return;
    }
    for (i = g; i; i--) pal[npal++] = bvar[i - 1];                /* the quantifiers' variables, the nearest first */
    for (i = 0; i < nv; i++) pal[npal++] = vs[i];
    pal[npal++] = T_ZERO;
    for (i = 1; i <= 9; i++) pal[npal++] = NUM0 + i;
    pal[npal++] = T_DIAL;
    pal[npal++] = T_ADD; pal[npal++] = T_MUL; pal[npal++] = T_POW; pal[npal++] = T_SUCC;
    if (cur_level >= FACT_LEVEL) pal[npal++] = T_FACT;
    if (mode == 2) pal[npal++] = HOLE_TOK;
}
/* the number with these three digits, as the next entry */
static void tb_number(const uint8_t *d) {
    uint8_t l = num_put(tb_tok + tb_n, d[0] * 100u + (uint8_t)(d[1] * 10 + d[2]));
    tb_len[tb_n] = l; tb_n += l;
}
/* a letter for a new quantifier: not a variable of the goal, and not used in this statement */
static uint8_t tb_letter(const char *vs, uint8_t nv) {
    static const char pref[] = "xyzwnmkabcdpqrst";
    const char *c;
    uint8_t i;
    for (c = pref; *c; c++) {
        for (i = 0; i < nv && vs[i] != *c; i++) ;
        if (i < nv) continue;
        for (i = 0; i < tb_n && tb_tok[i] != *c; i++) ;
        if (i == tb_n) return *c;
    }
    return 0;
}
/* what was entered, with ¬ P written out as P → False; gaps shown as boxes. Returns the length */
static uint8_t tb_write(uint8_t *out) {
    uint8_t n = tb_n, i, h;
    memcpy(out, tb_tok, tb_n);
    for (h = 0; h < ngap; h++) out[n++] = C_HOLE;
    for (i = n; i--;) if (out[i] == T_NOT) {
        h = i + 1 + tlen(out + i + 1);
        memmove(out + h + 1, out + h, n - h);
        out[h] = T_FALSE; out[i] = T_IMP; n++;
    }
    return n;
}

/* ---- copying: a statement of the context, or a part of it, instead of typing it */
static const uint8_t *src(uint8_t i) { return i ? st.g[0].h[i - 1].e : st.g[0].t; }
/* the node that has node i of e as an operand (the body, for a quantifier); 255 for the whole */
static uint8_t cp_up(const uint8_t *e, uint8_t i) {
    uint8_t p = 0, q;
    if (!i) return 255;
    while (1) {                                       /* down from the top to i */
        q = p + (IS_QUANT(e[p]) ? 2 : 1);
        if (i >= q + tlen(e + q)) q += tlen(e + q);
        if (q == i) return p;
        p = q;
    }
}
static uint8_t cp_second(const uint8_t *e, uint8_t p) { return p + 1 + tlen(e + p + 1); }       /* the right operand of p */
#define CHAINS(t) ((t) == T_ADD || (t) == T_MUL || (t) == T_AND || (t) == T_OR || (t) == T_IMP)
#define LEFTY(t) ((t) == T_ADD || (t) == T_MUL)                  /* a + b + c is (a + b) + c, but A and B and C is A and (B and C) */
/* the neighbour of node i in its chain, or the other side; i if there is none */
static uint8_t cp_side(const uint8_t *e, uint8_t i, uint8_t right) {
    uint8_t p = cp_up(e, i), q, t;
    if (p == 255) return i;
    t = e[p];
    if (arity(t) < 2 || IS_QUANT(t)) return i;
    q = cp_second(e, p);
    if (t == T_IMP && e[q] == T_FALSE) return i;          /* not P: there is only P */
    if (right) {
        if (i != q) {                                 /* from the left operand: the first piece on the right */
            if (!LEFTY(t) && CHAINS(t) && e[q] == t && !(t == T_IMP && e[cp_second(e, q)] == T_FALSE)) q++;
            return q;
        }
        if (!LEFTY(t)) return i;
        i = p; p = cp_up(e, i);                       /* a + b + c: from b to c */
        return p != 255 && e[p] == t && i == p + 1 ? cp_second(e, p) : q;
    }
    if (i == q) {                                     /* from the right operand: the last piece on the left */
        p++;
        if (LEFTY(t) && e[p] == t) p = cp_second(e, p);
        return p;
    }
    if (LEFTY(t)) return i;
    q = cp_up(e, p);                                  /* A and (B and C): from B to A */
    return CHAINS(t) && q != 255 && e[q] == t && p == cp_second(e, q) ? q + 1 : i;
}
/* into node i: towards deep, where one was before, or else to its first piece */
static uint8_t cp_down(const uint8_t *e, uint8_t i, uint8_t deep) {
    uint8_t p, t = e[i];
    if (!arity(t)) return i;
    if (deep > i && deep < i + tlen(e + i)) {
        while ((p = cp_up(e, deep)) != i) deep = p;
        return deep;
    }
    if (IS_QUANT(t)) return i + 2;
    for (p = i + 1; LEFTY(t) && e[p] == t; p++) ;
    return p;
}
/* does part i use the variable of a quantifier around it? The place of that variable */
static uint8_t cp_bound(const uint8_t *e, uint8_t i) {
    uint8_t p = i, k, n = tlen(e + i);
    while ((p = cp_up(e, p)) != 255)
        if (IS_QUANT(e[p])) for (k = 0; k < n; k++) if (e[i + k] == e[p + 1]) return p + 1;
    return 0;
}
static void cp_help(void) {
    cls(); header("Copying");
    vw_begin(1, 12);
    {
        static const char *const t[] = {"Pick a statement, then a part of it.", "Down: into it.", "Up: back out.", "Left, right: its neighbours.",
                                        "A: take it.", "B: back."};
        uint8_t i, r = 1, n; char b[40];
        for (i = 0; i < 6; i++) { n = strlen(t[i]); memcpy(b, t[i], n); r = vw_wrap(r, vw_last, (uint8_t *)b, n) + (i == 0 || i == 3); }
    }
    vw_end(); keys(17, "A:back"); flush(); wait_release();
    while (!(getkey() & (J_A | J_B | J_START | J_SELECT))) ;
    sfx(SFX_BACK); wait_release();
}
/* a line of the list of statements, from row r on; returns the row after it */
static uint8_t cp_line(uint8_t i, uint8_t r, uint8_t sel) {
    uint8_t *b = MM.p.pbuf[0], n = 0, k;              /* (two buffers long) */
    if (i) { n = strlen(st.g[0].h[i - 1].name); memcpy(b, st.g[0].h[i - 1].name, n); b[n++] = ' '; b[n++] = ':'; b[n++] = ' '; }
    else { b[n++] = C_TURN; b[n++] = ' '; }
    render_expr(src(i));
    if (pbl > 2 * ML - 8) pbl = 2 * ML - 8;
    memcpy(b + n, pb, pbl); n += pbl;
    if (sel) for (k = 0; k < n; k++) b[k] |= INV;
    return vw_wrap(r, vw_last, b, n);
}
/* returns the length of what was chosen (in out), 0 if nothing */
static uint8_t copy_part(uint8_t stmt, uint8_t *out) {
    uint8_t which = 0, top = 0, n = st.g[0].nh + 1, i, r, k, at, deep, dirty;
    const uint8_t *e;
    char msg[22];
    wait_release();
pick:
    dirty = 1;
    while (1) {
        if (dirty) {
            cls(); header("Copy from stmt");
            if (which < top) top = which;
            do {                                      /* the first one that lets the chosen one be seen whole */
                vw_begin(1, 12);
                for (r = 0, i = top; i < n && r <= vw_last; i++) { r = cp_line(i, r, i == which); if (i == which) at = r; }
                if (which < i && (at <= vw_last || i > which + 1)) break;
            } while (top++ < which);
            if (top > which) top = which;
            vw_end();
            keys(17, "A:choose SEL:help");
            flush(); dirty = 0;
        }
        k = getkey();
        if ((k & J_UP) && which) { which--; dirty = 1; sfx(SFX_MOVE); }
        if ((k & J_DOWN) && which + 1 < n) { which++; dirty = 1; sfx(SFX_MOVE); }
        if (k & J_B) { sfx(SFX_BACK); return 0; }
        if (k & J_SELECT) { cp_help(); dirty = 1; }
        if (k & (J_A | J_START)) { sfx(SFX_MOVE); break; }
    }
    e = src(which); at = deep = 0; msg[0] = 0; dirty = 1;
    while (1) {
        if (dirty) {
            cls(); header(stmt ? "Copy a statement" : "Copy a number");
            pr_sel = e + at; render_expr(e); pr_sel = 0;
            vw_begin(1, 12); vw_wrap(1, vw_last, pb, pbl); vw_end();
            put(0, 14, msg, 0); msg[0] = 0;
            keys(16, "\x08\x09\x07\x03 choose a part"); keys(17, "A:take B:back SEL:help");
            flush(); dirty = 0;
        }
        k = getkey(); i = at;
        if (k & J_UP) { i = cp_up(e, at); if (i == 255) i = at; }
        else if (k & J_DOWN) i = cp_down(e, at, deep);
        else if (k & (J_LEFT | J_RIGHT)) i = deep = cp_side(e, at, (k & J_RIGHT) != 0);
        if (i != at) { at = i; if (i > deep || i + tlen(e + i) <= deep) deep = i; dirty = 1; sfx(SFX_MOVE); }
        if (k & J_B) { sfx(SFX_BACK); goto pick; }
        if (k & J_SELECT) { cp_help(); dirty = 1; }
        if (k & (J_A | J_START)) {
            uint8_t l = tlen(e + at);
            if (is_term_head(e[at]) == (stmt != 0)) strcpy(msg, stmt ? "That is a number." : "That is a statement.");
            else if ((i = cp_bound(e, at)) != 0) { strcpy(msg, "_ belongs to its _."); msg[0] = e[i]; msg[17] = e[i - 1] == T_EX ? C_EX : C_ALL; }
            else { memcpy(out, e + at, l); return l; }
            sfx(SFX_ERR);
            dirty = 1;
        }
    }
}

/* what: TB_*. A number, one with _ allowed, or a statement. Done as soon as no gap is left. Returns 0 if cancelled */
uint8_t term_builder(uint8_t what, uint8_t *out) BANKED {
    static const char *const prompts[] = {"number input", "use", "have ", "by_cases "};
    uint8_t mode = what == TB_NUM ? 2 : what == TB_USE ? 0 : 1;
    uint8_t cur[2], stmt = 0, dirty = 2, i, n = 0, cols = 4, built = 0, dial = 0, dig[3];      /* dial: the digit that is being chosen, from 1 on */
    char vs[MAXV], lb[3];
    uint8_t nv = goal_sorted_vars(vs), show[ML + MAXGAPS + 4];
    cur[0] = cur[1] = 0;
    tb_n = 0;
    wait_release();
    while (1) {
        if (dirty) {
            if (dirty == 2) {
                i = tb_n;
                if (dial) tb_number(dig);
                tb_scan(mode);
                n = tb_write(show);
                if (dial) tb_n = i;
                else if (!ngap) { memcpy(out, show, n); sfx(SFX_OK); return 1; }
                if (!dial) {
                    tb_palette(mode, vs, nv); stmt = gap[ngap - 1] >> 7;
                    if (cur[stmt] >= npal) cur[stmt] = 0;
                }
                cls();
                {
                    char tl[16];
                    strcpy(tl, prompts[what]);
                    if (what >= TB_HAVE) { new_name(tl + strlen(tl)); strcat(tl, " :"); }
                    header(tl);
                }
                render_expr(show);
                vw_begin(1, 6); view_ctx(vw_wrap(0, vw_last - 1, pb, pbl), built); vw_end();
                built = CTX_BUILT;
                hline(7);
            } else memset(scr[8], ' ', 8 * 20);         /* the cursor moved: only the palette again */
            if (dial) {
                for (i = 0; i < 3; i++) putc_at(8 + i, 11, ('0' + dig[i]) | (i + 1 == dial ? INV : 0));
                put(7 + dial, 10, "\x08", 0); put(7 + dial, 12, "\x09", 0);
                put(1, 14, "\x07\x03:place \x08\x09:digit", 0);
                keys(16, "A:ok   B:back"); keys(17, "Which number?");
                flush(); dirty = 0;
            } else {
            cols = stmt ? 3 : 4;
            for (i = 0; i < npal; i++) {
                uint8_t x = i % cols * (stmt ? 7 : 5), y = 8 + i / cols;
                const char *l = pal_label(pal[i], lb);
                if (i == cur[stmt]) { putc_at(x, y, C_RTRI); }
                put(x + 1, y, l, i == cur[stmt] ? INV : 0);
            }
            keys(16, tb_n ? "A:add B:undo SEL:copy" : "A:add B:back SEL:copy");
            keys(17, stmt ? "Next: a statement" : "Next: a number");
            flush(); dirty = 0;
            }
        }
        uint8_t k = getkey();
        if (dial) {
            uint8_t *d = &dig[dial - 1];
            if (k & J_UP) *d = *d == 9 ? 0 : *d + 1;
            if (k & J_DOWN) *d = *d ? *d - 1 : 9;
            if ((k & J_RIGHT) && dial < 3) dial++;
            if ((k & J_LEFT) && dial > 1) dial--;
            if (k & (J_UP | J_DOWN | J_LEFT | J_RIGHT)) { sfx(SFX_MOVE); dirty = 2; }
            if (k & (J_A | J_START)) tb_number(dig);
            if (k & (J_A | J_START | J_B)) { dial = 0; built = 0; dirty = 2; sfx(SFX_MOVE); }
            continue;
        }
        if (k & (J_LEFT | J_RIGHT | J_UP | J_DOWN)) {
            uint8_t c = cur[stmt];
            if (k & J_LEFT) c = c ? c - 1 : npal - 1;
            if (k & J_RIGHT) c = c + 1 < npal ? c + 1 : 0;
            if (k & J_UP) c = c >= cols ? c - cols : c;
            if (k & J_DOWN) c = c + cols < npal ? c + cols : c;
            cur[stmt] = c;
            sfx(SFX_MOVE); dirty = 1;
        }
        if (k & (J_A | J_START)) {
            uint8_t t = pal[cur[stmt]], v = 0;
            if (t == T_DIAL && n + 4 < ML) { dial = 2; dig[0] = dig[2] = 0; dig[1] = 1; sfx(SFX_MOVE); dirty = 2; wait_release(); continue; }
            uint8_t ok = ngap < MAXGAPS && n + 4 < ML;     /* (closing the gaps never makes it longer than that) */
            if (arity(t) == 0 && t != T_DIAL) ok = 1;
            if (ok && IS_QUANT(t)) { v = tb_letter(vs, nv); if (!v || (gap[ngap - 1] & 0x7F) >= 8) ok = 0; }
            if (ok) { tb_len[tb_n] = v ? 2 : 1; tb_tok[tb_n++] = t; if (v) tb_tok[tb_n++] = v; sfx(SFX_MOVE); dirty = 2; }
            else sfx(SFX_ERR);
        } else if (k & J_SELECT) {                         /* (never both: the last gap may just have been filled) */
            uint8_t l = copy_part(stmt, show);
            if (l && n + l <= ML) { memcpy(tb_tok + tb_n, show, l); tb_len[tb_n] = l; tb_n += l; sfx(SFX_OK); }
            else if (l) sfx(SFX_ERR);
            built = 0; dirty = 2; wait_release();
        } else if (k & J_B) {
            sfx(SFX_MOVE);
            if (!tb_n) return 0;
            for (i = 0; i + tb_len[i] < tb_n; i += tb_len[i]) ;           /* the last entry goes as a whole */
            tb_n = i;
            dirty = 2;
        }
    }
}

/* render an expression into a caller buffer (used by other banks); returns its length */
uint8_t render_to(const uint8_t *e, uint8_t *out, uint8_t max) BANKED {
    render_expr(e);
    if (pbl < max) max = pbl;
    memcpy(out, pb, max);
    return max;
}
