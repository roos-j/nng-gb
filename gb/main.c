#pragma bank 2
/* Natural Number Game - Game Boy Edition: UI */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include <stdint.h>
#include "engine.h"
#include "data.h"
#include "common.h"
#include "elab.h"
#include "npc.h"
uint8_t cheat(uint8_t lvl) BANKED;      /* screens.c */

uint16_t text_copy(uint16_t id, uint16_t off, char *dst, uint16_t max);
uint16_t text_len(uint16_t id);
uint16_t blob_copy(uint16_t id, uint8_t *dst, uint16_t max);

/* The mode memory is the first data of this module: everything after it up to the sandbox globals
   (this module's data, the level engine, the world map, ...) doubles as the sandbox stack. */
#include "modemem.h"
#include "view.h"
ModeMem MM;
uint8_t cur_level;

/* ------------------------------------------------------------ save data in SRAM */
static uint8_t vl_ok;     /* the proof view lines match the state */
/* ------------------------------------------------------------ text pages */
#define tbuf ((char *)MM.p.vlines)   /* 420 chars; the proof lines and map buffer are rebuilt after a text page */
/* show a text id with paging. returns 1 if SELECT pressed (when allowed), 0 otherwise */
static uint8_t text_pages(uint16_t id, const char *title, const char *footer, uint8_t allow_sel) {
    /* DOWN (or A) shows the next page, UP the previous one */
    uint16_t off = 0, total = text_len(id), prev[16];
    uint8_t np = 0, who = narrator, pre;
    if (!total) return 0;
    vl_ok = 0;
    while (1) {
        uint16_t n, used;
    shorter:
        cls(); header(title);
        pre = 0;
        if (who != 255) {                /* the portrait, the name, and what the person begins with */
            if (!off) {                  /* (only on the first page) */
                npc_name(tbuf, who); strcat(tbuf, ": "); pre = strlen(tbuf);
                if (narr_line != 255) { npc_line(tbuf + pre, who, narr_line); pre = strlen(tbuf); tbuf[pre++] = C_NL; }
            }
            wrap_in = 6;
        }
        if (opts & OPT_SMALL) {
            n = pre + text_copy(id, off, tbuf + pre, PAGE_MAX - pre);
            used = vw_page(tbuf, n, who, 0) - pre;
        } else {
            n = pre + text_copy(id, off, tbuf + pre, 419 - pre);
            used = wrap_buf(tbuf, n, 2, 16) - pre;
        }
        wrap_in = 0;
        if (off + used < total && who != 255 && !off && narr_line != 255) {         /* rather one page without the opening words */
            uint16_t pr = pre;
            npc_name(tbuf, who); pre = strlen(tbuf) + 2;
            if (off + used + pr - pre - 4 >= total) { narr_line = 255; goto shorter; }
        }
        uint8_t more = off + used < total;
        bar(17);
        put(1, 17, more ? (allow_sel ? "A:more  SEL:hint" : "A:more  B:back") : footer, INV);
        if (np) putc_at(18, 17, C_UP | INV);
        if (more) putc_at(19, 17, C_DOWN | INV);
        if (opts & OPT_SMALL) vw_page(tbuf, n, who, narrator != 255 ? 2 : 1);
        if (who == 255) flush();
        else {
            uint8_t k = opts & OPT_SMALL ? page_key : type_page(who, narrator != 255);
            narrator = 255;
            if (k & J_B) { sfx(SFX_BACK); return 0; }
            if ((k & J_SELECT) && allow_sel) { sfx(SFX_MOVE); return 1; }
        }
        wait_release();
        while (1) {
            uint8_t k = getkey();
            if (k & (J_A | J_START | J_DOWN)) {
                if (!more) { if (k & J_DOWN) continue; return 0; }
                sfx(SFX_PAGE); break;
            }
            if ((k & J_UP) && np) { sfx(SFX_PAGE); off = prev[--np]; goto again; }
            if (k & J_B) { sfx(SFX_BACK); return 0; }
            if ((k & J_SELECT) && allow_sel) { sfx(SFX_MOVE); return 1; }
        }
        if (np == 16) { memmove(prev, prev + 1, 30); np--; }      /* long texts: UP goes back at most 16 pages */
        prev[np++] = off;
        off += used;
        while (off < total) {
            text_copy(id, off, tbuf, 1);
            if (tbuf[0] == ' ' || (uint8_t)tbuf[0] == C_PARA || (uint8_t)tbuf[0] == C_NL) off++; else break;
        }
    again:;
    }
}
uint8_t page_text(uint16_t id, const char *title, const char *footer, uint8_t allow_sel) {
    uint8_t who = narrator, r = text_pages(id, title, footer, allow_sel);
    if (who != 255) { narrator = 255; face_hide(); }
    return r;
}
void show_text_b(uint16_t id, const char *title, const char *footer) BANKED { page_text(id, title, footer, 0); }   /* via show_text_id (common.c) */


/* ------------------------------------------------------------ expression printer */
#define pb (MM.p.pb)
static uint8_t pbl;
static uint8_t pr_metaq;
static void pch(uint8_t c) { if (pbl < sizeof(pb)) pb[pbl++] = c; }
static void pstr(const char *s) { while (*s) pch(*s++); }
/* right: bit 0: the right operand; bit 1: more follows without a bracket (a quantifier then needs one) */
static const uint8_t *pr(const uint8_t *e, uint8_t ctx, uint8_t right) {
    uint8_t t = *e, par = 0, prec = 0, assoc = 0, sym = 0;
    const uint8_t *r;
    if (t == T_ZERO) { pch('0'); r = e + 1; }
    else if (t == C_HOLE) { pch(C_HOLE); r = e + 1; }
    else if (t == HOLE_TOK) { pch('_'); r = e + 1; }
    else if (ISNUM(t)) {
        uint8_t n = t - NUM0;
        if (n >= 100) pch('0' + n / 100);
        if (n >= 10) pch('0' + (n / 10) % 10);
        pch('0' + n % 10); r = e + 1;
    }
    else if (ISVAR(t)) { pch(t); r = e + 1; }
    else if (ISMETA(t)) { if (pr_metaq) pch('?'); pch(t + 32); r = e + 1; }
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
    else {
        switch (t) {
            case T_ADD: prec = 65; sym = '+'; assoc = 1; break;
            case T_MUL: prec = 70; sym = '*'; assoc = 1; break;
            case T_POW: prec = 75; sym = '^'; assoc = 2; break;
            case T_EQ: prec = 50; sym = '='; break;
            case T_NE: prec = 50; sym = C_NE; break;
            case T_LE: prec = 50; sym = C_LE; break;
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
        if (t == T_MUL || t == T_POW || t == T_ADD || t == T_EQ || t == T_NE || t == T_LE || t == T_DVD) pch(sym);
        else { pch(' '); pch(sym); pch(' '); }
        r = pr(r, prec, par ? 1 : 1 | (right & 2));
        if (par) pch(')');
    }
    return r;
}
void render_expr(const uint8_t *e) { pbl = 0; pr(e, 0, 0); }

static const char *msg;

void level_header(void) {
    const Level *lv = &levels[cur_level];
    header("");
    if (st.ng > 1) {
        put(1, 0, "Goal 1/", INV); putc_at(8, 0, ('0' + st.ng) | INV);
    } else {
        /* just the level name, abbreviated once per level (fit_title is slow for long titles) */
        static char t[20]; static uint8_t tl = 0xFF;
        if (tl != cur_level) {
            char b[48]; uint8_t i;
            for (i = 0; i < 47 && lv->title[i]; i++) b[i] = lv->title[i];
            b[i] = 0;
            fit_title(b, 19);
            strcpy(t, b);
            tl = cur_level;
        }
        put(1, 0, t, INV);
    }
}

/* vl_ok: vlines match the state (cleared by every step, undo, restart and text page) */
void draw_proof(void) {
    cls();
    level_header();
    if (!vl_ok) { build_state_view(); vl_ok = 1; }
    draw_state_area();
    view_rule();
}

void show_hints(void) BANKED;        /* hints.c */

/* ------------------------------------------------------------ generic list chooser (bottom area) */
/* items via callback; returns index or 255 */
typedef void (*item_fn)(uint8_t i, char *out);
static uint8_t in_editor;
uint8_t choose_bottom(const char *title, uint8_t n, item_fn fn, uint8_t start) {
    uint8_t cur = start < n ? start : 0, top = 0, dirty = 2;
    char buf[21];
    wait_release();
    while (1) {
        if (dirty) {
            if (dirty == 2 && !in_editor) draw_proof();     /* (over the term editor, that stays) */  /* the proof once; cursor moves redraw only the list */
            memset(scr[13], ' ', 5 * 20);
            view_rule();
            put(0, 13, title, INV);
            if (cur < top) top = cur;
            if (cur >= top + 4) top = cur - 3;
            for (uint8_t i = 0; i < 4 && top + i < n; i++) {
                fn(top + i, buf);
                if (top + i == cur) { bar(14 + i); putc_at(0, 14 + i, C_RTRI | INV); }
                put(1, 14 + i, buf, top + i == cur ? INV : 0);
            }
            if (top > 0) putc_at(19, 14, C_UP);
            if (top + 4 < n) putc_at(19, 17, C_DOWN);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : n - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur + 1 < n ? cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_B) { sfx(SFX_MOVE); return 255; }
        if (k & J_A) { sfx(SFX_MOVE); return cur; }
    }
}

/* ------------------------------------------------------------ tactic list */
static uint8_t tac_avail[NTACTICS];
static uint8_t ntac;
void build_tactics(void) {
    ntac = 0;
    for (uint8_t i = 0; i < NTACTICS; i++) if (tactic_available(i, cur_level) && !tactic_hidden[i]) tac_avail[ntac++] = i;
}
static void tac_item(uint8_t i, char *out) { strcpy(out, tactic_names[tac_avail[i]]); }

/* ------------------------------------------------------------ location chooser */
static void loc_item(uint8_t i, char *out) {
    if (i == 0) { out[0] = C_TURN; strcpy(out + 1, " goal"); }
    else { strcpy(out, "at "); strcat(out, st.g[0].h[i - 1].name); }
}
uint8_t choose_loc(void) {
    if (st.g[0].nh == 0) return 0;
    return choose_bottom("where?", st.g[0].nh + 1, loc_item, 0);
}
static void hyp_item(uint8_t i, char *out) { strcpy(out, st.g[0].h[i].name); }

/* ------------------------------------------------------------ rule chooser (full screen) */
static uint8_t rw_cur, rw_top;
/* what rw can do grows with the Tutorial: each of these comes with the level that explains it */
static uint8_t knows(uint8_t lvl) { return cur_level >= lvl || done_flags[lvl]; }
/* head/argument chooser. with_hole: item 0 is "_" (returns 254). A takes it as it is, START (returns 0x80 | index) adds inputs,
   which flags & CH_ARGS allows; CH_FLIP: left and right turn the direction */
#define CH_FLIP 1
#define CH_ARGS 2
static const uint8_t hole_stmt[1] = {0};
uint8_t choose_rule(const char *verb, uint8_t flags, uint8_t *rev, uint8_t with_hole) {
    uint8_t dirty = 1, n, i, args = 0;
    const uint8_t can_flip = flags & CH_FLIP;
    build_rules();
    n = nrules + with_hole;
    if (rw_cur >= n) { rw_cur = 0; rw_top = 0; }
    wait_release();
    while (1) {
        if (dirty) {
            uint8_t ri = rw_cur - with_hole, ishole = with_hole && rw_cur == 0;
            const char *nm = ishole ? "_" : rule_name(ri);
            cls(); bar(0);
            uint8_t x = 1;
            put(x, 0, verb, INV); x += strlen(verb);
            putc_at(x++, 0, ' ' | INV);
            if (can_flip) putc_at(x++, 0, '[' | INV);
            if (can_flip && *rev) { putc_at(x++, 0, C_LARR | INV); putc_at(x++, 0, ' ' | INV); }
            put(x, 0, nm, INV);
            x += strlen(nm);
            if (can_flip && x < 20) putc_at(x, 0, ']' | INV);
            if (rw_cur < rw_top) rw_top = rw_cur;
            if (rw_cur >= rw_top + 10) rw_top = rw_cur - 9;
            for (i = 0; i < 10 && rw_top + i < n; i++) {
                uint8_t it = rw_top + i;
                const char *lab = (with_hole && it == 0) ? "_ (placeholder)" : rule_name(it - with_hole);
                if (it == rw_cur) { bar(1 + i); putc_at(0, 1 + i, C_RTRI | INV); }
                put(1, 1 + i, lab, it == rw_cur ? INV : 0);
            }
            if (rw_top > 0) putc_at(19, 1, C_UP);
            if (rw_top + 10 < n) putc_at(19, 10, C_DOWN);
            hline(11);
            args = 0;
            if (!ishole) {
                const uint8_t *e = rule_stmt(ri);
                args = (flags & CH_ARGS) && (*e == T_IMP || *e == T_ALL || *e == T_NE || (rule_is_lemma[ri] && lemmas[rule_idx[ri]].nvars));
                render_expr(e);
                vw_begin(12, 4); vw_wrap(0, vw_last, pb, pbl); vw_end();
            }
            keys(16, with_hole ? "A:ok" : args ? "A:run  START:inputs" : "A:run");
            keys(17, can_flip ? "B:back SEL:doc \x07\x03:\x02" : "B:back SEL:doc");
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { rw_cur = rw_cur ? rw_cur - 1 : n - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { rw_cur = rw_cur + 1 < n ? rw_cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if ((k & (J_LEFT | J_RIGHT)) && can_flip) { *rev ^= 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_SELECT) {
            uint8_t ri = rw_cur - with_hole;
            if (!(with_hole && rw_cur == 0) && rule_is_lemma[ri] && lemmas[rule_idx[ri]].doc != 0xFFFF) {
                show_text_id(lemmas[rule_idx[ri]].doc, lemmas[rule_idx[ri]].name, "A:back");
                wait_release();
            } else sfx(SFX_ERR);
            dirty = 1;
        }
        if (k & J_B) { sfx(SFX_MOVE); return 255; }
        if (k & J_A) { sfx(SFX_MOVE); return (with_hole && rw_cur == 0) ? 254 : rw_cur - with_hole; }
        if ((k & J_START) && !with_hole) { if (args) { sfx(SFX_MOVE); return 0x80 | rw_cur; } sfx(SFX_ERR); }
    }
}

/* ------------------------------------------------------------ term builder */
/* Formulas are entered from the outside in: first the symbol, then its parts. The palette shows what can stand in the
   next gap: symbols of statements where a statement belongs, else numbers and variables. */
static uint8_t tb_tok[ML];
static uint8_t tb_n;
#define PAL_MAX 40
#define W_DIV 9      /* first world with ∣ and prime; factorial from W_DIV + 1 */
#define C_NOT 20
#define MAXGAPS 12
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
    switch (t) {
        case T_ADD: return "+"; case T_MUL: return "*"; case T_POW: return "^";
        case T_SUCC: return "S";
        case T_EQ: return "=";
        case T_NE: b[0] = C_NE; return b;
        case T_LE: b[0] = C_LE; return b;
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
#define IS_REL(t) ((t) == T_EQ || (t) == T_NE || (t) == T_LE || (t) == T_DVD)
#define IS_QUANT(t) ((t) == T_ALL || (t) == T_EX)
/* the gaps left by the symbols entered so far */
static void tb_scan(uint8_t mode) {
    uint8_t i, t, d, g;
    ngap = 1; gap[0] = mode == 1 ? GAP_STMT : 0;
    for (i = 0; i < tb_n; i++) {
        t = tb_tok[i]; g = gap[--ngap]; d = g & 0x7F;
        if (IS_QUANT(t)) { bvar[d] = tb_tok[++i]; gap[ngap++] = g + 1; }
        else if (IS_REL(t)) { gap[ngap++] = d; gap[ngap++] = d; }
        else if (t == T_PRIME) gap[ngap++] = d;
        else for (t = arity(t); t; t--) gap[ngap++] = g;
    }
}
static void tb_palette(uint8_t mode, const char *vs, uint8_t nv) {
    uint8_t i, wl = levels[cur_level].world, g = gap[ngap - 1];
    npal = 0;
    if (g & GAP_STMT) {
        static const uint8_t s[] = {T_EQ, T_NE, T_LE, T_IMP, T_AND, T_OR, T_NOT, T_ALL, T_EX, T_FALSE};
        for (; npal < sizeof(s); npal++) pal[npal] = s[npal];
        if (wl >= W_DIV) { pal[npal++] = T_DVD; pal[npal++] = T_PRIME; }
        return;
    }
    for (i = g; i; i--) pal[npal++] = bvar[i - 1];                /* the quantifiers' variables, the nearest first */
    for (i = 0; i < nv; i++) pal[npal++] = vs[i];
    pal[npal++] = T_ZERO;
    for (i = 1; i <= 9; i++) pal[npal++] = NUM0 + i;
    pal[npal++] = T_ADD; pal[npal++] = T_MUL; pal[npal++] = T_POW; pal[npal++] = T_SUCC;
    if (wl > W_DIV) pal[npal++] = T_FACT;
    if (mode == 2) pal[npal++] = HOLE_TOK;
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

/* mode 0: term, mode 1: statement, mode 2: term with _ allowed */
uint8_t term_builder(const char *prompt, uint8_t mode, uint8_t *out) {
    uint8_t cur[2], stmt = 0, dirty = 2, i, n = 0, cols = 4, built = 0;
    char vs[MAXV], lb[3];
    uint8_t nv = goal_sorted_vars(vs), show[ML + MAXGAPS + 4];
    cur[0] = cur[1] = 0;
    tb_n = 0;
    wait_release();
    while (1) {
        if (dirty) {
            if (dirty == 2) {
                tb_scan(mode);
                if (ngap) { tb_palette(mode, vs, nv); stmt = gap[ngap - 1] >> 7; }
                n = tb_write(show);
                if (cur[stmt] >= npal) cur[stmt] = 0;
                cls(); header(prompt);
                render_expr(show);
                vw_begin(1, 6); view_ctx(vw_wrap(0, vw_last - 1, pb, pbl), built); vw_end();
                built = CTX_BUILT;
                hline(7);
            } else memset(scr[8], ' ', 8 * 20);         /* the cursor moved: only the palette again */
            cols = stmt ? 3 : 4;
            for (i = 0; i < npal && ngap; i++) {
                uint8_t x = i % cols * (stmt ? 7 : 5), y = 8 + i / cols;
                const char *l = pal_label(pal[i], lb);
                if (i == cur[stmt]) { putc_at(x, y, C_RTRI); }
                put(x + 1, y, l, i == cur[stmt] ? INV : 0);
            }
            keys(16, !ngap ? "B:delete" : tb_n ? "A:add  B:delete" : "A:add  B:cancel");
            keys(17, ngap ? stmt ? "Next: a statement" : "Next: a number" : "START:done");
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (ngap && (k & (J_LEFT | J_RIGHT | J_UP | J_DOWN))) {
            uint8_t c = cur[stmt];
            if (k & J_LEFT) c = c ? c - 1 : npal - 1;
            if (k & J_RIGHT) c = c + 1 < npal ? c + 1 : 0;
            if (k & J_UP) c = c >= cols ? c - cols : c;
            if (k & J_DOWN) c = c + cols < npal ? c + cols : c;
            cur[stmt] = c;
            sfx(SFX_MOVE); dirty = 1;
        }
        if (k & J_A) {
            uint8_t t = pal[cur[stmt]], v = 0, ok = ngap && ngap < MAXGAPS && n + 4 < ML;     /* (closing the gaps never makes it longer than that) */
            if (ngap && arity(t) == 0) ok = 1;
            if (ok && IS_QUANT(t)) { v = tb_letter(vs, nv); if (!v || (gap[ngap - 1] & 0x7F) >= 8) ok = 0; }
            if (ok) { tb_tok[tb_n++] = t; if (v) tb_tok[tb_n++] = v; sfx(SFX_MOVE); dirty = 2; }
            else sfx(SFX_ERR);
        }
        if (k & J_B) {
            sfx(SFX_MOVE);
            if (!tb_n) return 0;
            tb_n--;
            if (tb_n && IS_QUANT(tb_tok[tb_n - 1])) tb_n--;      /* a quantifier goes together with its variable */
            dirty = 2;
        }
        if (k & J_START) {
            if (!ngap) { memcpy(out, show, n); sfx(SFX_OK); return 1; }
            sfx(SFX_ERR);
        }
    }
}

/* ------------------------------------------------------------ term editor (Lean application terms) */
#define TBIT(n) (1U << (n))
static void tmark(uint8_t n, uint16_t *m) {
    TNode *t = &TT->tn[n];
    *m |= TBIT(n);
    if (t->kind == TK_HYP || t->kind == TK_LEM) for (uint8_t i = 0; i < t->nargs; i++) tmark(t->arg[i], m);
}
static uint8_t node_alloc(void) {
    uint16_t m = 0;
    tmark(0, &m);
    for (uint8_t i = 1; i < MAXTN; i++) if (!(m & TBIT(i))) { TT->tn[i].kind = TK_HOLE; TT->tn[i].nargs = 0; return i; }
    return 255;
}
/* store a number term for node n (repacks the pool) */
static uint8_t store_num(uint8_t n, const uint8_t *e) {
    uint8_t tmp[96], tp = 0, l = tlen(e), i;
    uint16_t m = 0;
    TT->tn[n].kind = TK_HOLE;
    tmark(0, &m);
    for (i = 0; i < MAXTN; i++) if ((m & TBIT(i)) && TT->tn[i].kind == TK_NAT) {
        uint8_t *src = TT->numpool + TT->tn[i].ref, sl = tlen(src);
        memcpy(tmp + tp, src, sl); TT->tn[i].ref = tp; tp += sl;
    }
    memcpy(TT->numpool, tmp, tp);
    if (tp + l > sizeof(TT->numpool)) return 0;
    memcpy(TT->numpool + tp, e, l);
    TT->tn[n].kind = TK_NAT; TT->tn[n].ref = tp;
    return 1;
}

/* cursor positions: (node, slot); slot == nargs is the "new input" box */
#define MAXPOS 24
/* editor buffers live in the shared scratch area after the term tree (saves stack room) */
typedef struct {
    uint8_t pos_n[MAXPOS], pos_s[MAXPOS];
    uint8_t more[MAXTN];
    uint8_t rb[128];
    uint8_t slot_ty[ML + 8], res[ML + 8];
    uint8_t num[ML];
} EdBuf;
#define EB ((EdBuf *)(MM.p.scratch + sizeof(TermTree)))
#define pos_n (EB->pos_n)
#define pos_s (EB->pos_s)
#define more (EB->more)
#define rb (EB->rb)
#define ed_slot_ty (EB->slot_ty)
#define ed_res (EB->res)
static uint8_t npos, ed_node, ed_slot, rbl, ed_kind, ed_ok;

static void collect(uint8_t n) {
    TNode *t = &TT->tn[n];
    uint8_t k;
    for (uint8_t i = 0; i < t->nargs; i++) {
        if (npos < MAXPOS) { pos_n[npos] = n; pos_s[npos] = i; npos++; }
        k = TT->tn[t->arg[i]].kind;
        if (k == TK_HYP || k == TK_LEM) collect(t->arg[i]);
    }
    elab_preview(n, t->nargs, &k, ed_slot_ty, ed_res);
    more[n] = k != 0;
    if (more[n] && npos < MAXPOS) { pos_n[npos] = n; pos_s[npos] = t->nargs; npos++; }
}
static void rch(uint8_t c) { if (rbl < 128) rb[rbl++] = c; }
static void rstr(const char *s) { while (*s) rch(*s++); }
static void rnode(uint8_t n) {
    TNode *t = &TT->tn[n];
    rstr(t->kind == TK_HYP ? st.g[0].h[t->ref].name : lemmas[t->ref].name);
    for (uint8_t i = 0; i <= t->nargs; i++) {
        uint8_t st0, sel = (n == ed_node && i == ed_slot);
        if (i == t->nargs) {
            if (sel) { rch(' '); rch(C_HOLE | INV); }
            break;
        }
        TNode *a = &TT->tn[t->arg[i]];
        rch(' '); st0 = rbl;
        if (a->kind == TK_HOLE) rch('_');
        else if (a->kind == TK_NAT) {
            const uint8_t *e = TT->numpool + a->ref;
            uint8_t par = tlen(e) > 1;
            render_expr(e);
            if (par) rch('(');
            for (uint8_t j = 0; j < pbl; j++) rch(pb[j]);
            if (par) rch(')');
        } else {
            uint8_t par = a->nargs > 0 || (ed_node == t->arg[i] && ed_slot == 0);
            if (par) rch('(');
            rnode(t->arg[i]);
            if (par) rch(')');
        }
        if (sel) for (uint8_t j = st0; j < rbl; j++) rb[j] |= INV;
    }
}
/* a label and then a message, or the expression e when there is none; uses rb */
static uint8_t labelled(uint8_t row, uint8_t last, const char *label, const char *text, const uint8_t *e) {
    rbl = 0; rstr(label);
    if (text) rstr(text);
    else { render_expr(e); for (uint8_t i = 0; i < pbl; i++) rch(pb[i]); }
    return vw_wrap(row, last, rb, rbl);
}
/* parent of node n (and arg index) */
static uint8_t parent_of(uint8_t n, uint8_t *idx) {
    uint16_t m = 0;
    tmark(0, &m);
    for (uint8_t p = 0; p < MAXTN; p++) if (m & TBIT(p)) {
        TNode *t = &TT->tn[p];
        if (t->kind != TK_HYP && t->kind != TK_LEM) continue;
        for (uint8_t i = 0; i < t->nargs; i++) if (t->arg[i] == n) { *idx = i; return p; }
    }
    return 255;
}

/* edit TT (root already set). Returns 1 to run, 0 cancelled. */
static void input_item(uint8_t i, char *out);
uint8_t term_editor(const char *verb) {
    uint8_t dirty = 1, cur = 0, i, k = 0, built = 0, first = 1;      /* first: the first input is asked for at once */
    ed_node = 0; ed_slot = 0;
    wait_release();
    while (1) {
        if (dirty) {
            npos = 0; collect(0);
            cur = 0;
            for (i = 0; i < npos; i++) if (pos_n[i] == ed_node && pos_s[i] == ed_slot) cur = i;
            if (npos) { ed_node = pos_n[cur]; ed_slot = pos_s[cur]; }
            ed_ok = elab_preview(ed_node, ed_slot, &ed_kind, ed_slot_ty, ed_res);
            /* result of the whole term */
            { uint8_t kk, tmp[ML + 8]; ed_ok = elab_preview(0, 0, &kk, tmp, ed_res); }
            dirty = 0;
            if (first && !st.g[0].nh) { k = J_START; goto start; }          /* the number builder comes at once: nothing to see here yet */
            cls(); header(verb);
            pr_metaq = 1;
            rbl = 0; rnode(0);
            vw_begin(1, 12);
            i = vw_wrap(0, vw_last - 7, rb, rbl);
            memset(rb, C_HLINE, 20); vw_put(i, 0, rb, 20);
            i = labelled(i + 1, vw_last - 3, "input: ", npos ? (ed_kind == 1 ? "a number" : ed_kind == 2 ? 0 : "") : "none", ed_slot_ty);
            i = labelled(i, vw_last, "proves: ", ed_ok ? 0 : err_msg ? err_msg : "?", ed_res);
            view_ctx(i, (k & (J_UP | J_DOWN)) | built);
            built = CTX_BUILT;
            vw_end();
            pr_metaq = 0;
            keys(16, "A:run  START:input");
            keys(17, "\x07\x03:move B:del SEL:doc");
            if (!first) flush();
        }
        k = first ? J_START : getkey();
    start:
        first = 0;
        if (!k) continue;
        if (k & J_LEFT) { if (npos) { cur = cur ? cur - 1 : npos - 1; ed_node = pos_n[cur]; ed_slot = pos_s[cur]; } sfx(SFX_MOVE); dirty = 1; }
        if (k & J_RIGHT) { if (npos) { cur = cur + 1 < npos ? cur + 1 : 0; ed_node = pos_n[cur]; ed_slot = pos_s[cur]; } sfx(SFX_MOVE); dirty = 1; }
        if (k & (J_UP | J_DOWN)) dirty = 1;
        if (k & J_A) { sfx(SFX_MOVE); return 1; }
        if (k & J_SELECT) {
            TNode *t = &TT->tn[ed_node];
            if (t->kind == TK_LEM && lemmas[t->ref].doc != 0xFFFF) { show_text_id(lemmas[t->ref].doc, lemmas[t->ref].name, "A:back"); wait_release(); }
            else sfx(SFX_ERR);
            dirty = 1; built = 0;
        }
        if (k & J_START) {
            TNode *t = &TT->tn[ed_node];
            uint8_t n, kind = ed_kind;
            dirty = 1; built = 0;
            if (!npos || !kind) { sfx(SFX_ERR); continue; }
            if (ed_slot == t->nargs) {
                if (t->nargs >= MAXARG || (n = node_alloc()) == 255) { sfx(SFX_ERR); continue; }
            } else n = t->arg[ed_slot];
            if ((kind == 2 || ed_slot == t->nargs) && st.g[0].nh) {
                /* the hypotheses, with the term and the context still in view. For a number input choosing one fills this and the
                   following number inputs with _ and puts the hypothesis into the next proof input (succ_inj _ _ h) */
                uint8_t c, node = ed_node;
                in_editor = 1; c = choose_bottom("input", st.g[0].nh + kind, input_item, kind - 1); in_editor = 0;
                if (c == 255) continue;
                if (kind == 2) {
                    if (c) {
                        TT->tn[n].kind = c > st.g[0].nh ? TK_HOLE : TK_HYP; TT->tn[n].ref = c - 1; TT->tn[n].nargs = 0;
                        goto put_in;
                    }
                } else if (c > 0) {
                    uint8_t kk, ok2 = 0;
                    while (TT->tn[node].nargs < MAXARG) {
                        elab_preview(node, TT->tn[node].nargs, &kk, ed_slot_ty, ed_res);
                        if (kk == 0) break;
                        if ((n = node_alloc()) == 255) break;
                        if (kk == 2) {
                            TT->tn[n].kind = TK_HYP; TT->tn[n].ref = c - 1; TT->tn[n].nargs = 0;
                            TT->tn[node].arg[TT->tn[node].nargs++] = n; ok2 = 1; break;
                        }
                        TT->tn[n].kind = TK_HOLE; TT->tn[n].nargs = 0;
                        TT->tn[node].arg[TT->tn[node].nargs++] = n;
                    }
                    if (!ok2) { sfx(SFX_ERR); }
                    npos = 0; collect(0);
                    cur = npos ? npos - 1 : 0;
                    if (npos) { ed_node = pos_n[cur]; ed_slot = pos_s[cur]; }
                    continue;
                }
            }
            if (kind == 1) {
                uint8_t *num = EB->num;
                if (!term_builder("number input", 2, num)) continue;
                if (num[0] == HOLE_TOK) TT->tn[n].kind = TK_HOLE;
                else if (!store_num(n, num)) { sfx(SFX_ERR); continue; }
            } else {
                uint8_t rev = 0, ri = choose_rule("input", 0, &rev, 1);
                if (ri == 255) continue;
                if (ri == 254) { TT->tn[n].kind = TK_HOLE; TT->tn[n].nargs = 0; }
                else {
                    TT->tn[n].kind = rule_is_lemma[ri] ? TK_LEM : TK_HYP;
                    TT->tn[n].ref = rule_idx[ri]; TT->tn[n].nargs = 0;
                }
            }
        put_in:
            if (ed_slot == t->nargs) { t->arg[t->nargs++] = n; }
            /* move on to the next position */
            npos = 0; collect(0);
            for (i = 0; i < npos; i++) if (pos_n[i] == ed_node && pos_s[i] == ed_slot) break;
            if (i + 1 < npos) { ed_node = pos_n[i + 1]; ed_slot = pos_s[i + 1]; }
        }
        if (k & J_B) {
            TNode *t = &TT->tn[ed_node];
            dirty = 1; sfx(SFX_BACK);
            if (ed_slot < t->nargs) { t->nargs = ed_slot; continue; }      /* drop this input and the ones after it */
            if (t->nargs) { t->nargs--; ed_slot = t->nargs; continue; }
            if (ed_node == 0) return 0;
            { uint8_t idx, p = parent_of(ed_node, &idx); if (p != 255) { TT->tn[p].nargs = idx; ed_node = p; ed_slot = idx; } }
        }
    }
}

static void input_item(uint8_t i, char *out) {
    if (i == 0) strcpy(out, ed_kind == 2 ? "a theorem..." : "a number...");
    else if (i > st.g[0].nh) strcpy(out, "_ (placeholder)");
    else strcpy(out, st.g[0].h[i - 1].name);
}
/* choose the head and edit; returns 1 to run */
static uint8_t get_term(const char *verb, uint8_t can_flip, uint8_t *rev) {
    uint8_t ri = choose_rule(verb, can_flip, rev, 0), go = 1;
    if (ri == 255) return 0;
    if (ri & 0x80) { ri &= 0x7F; go = 0; }
    TT->tn[0].kind = rule_is_lemma[ri] ? TK_LEM : TK_HYP;
    TT->tn[0].ref = rule_idx[ri]; TT->tn[0].nargs = 0;
    if (go) return 1;
    {
        /* a head that takes no inputs needs no editor: just continue */
        uint8_t kk, tmp[ML + 8];
        elab_preview(0, 0, &kk, tmp, ed_res);
        if (!kk) return 1;
    }
    {
        char vb[16];
        strcpy(vb, verb);
        if (*rev) { uint8_t l = strlen(vb); vb[l] = ' '; vb[l + 1] = C_LARR; vb[l + 2] = 0; }
        return term_editor(vb);
    }
}

/* ------------------------------------------------------------ tactic runner */
static uint8_t last_tac;
void report(uint8_t r) {
    if (r == E_OK) { msg = 0; }
    else if (r == E_CANCEL) { msg = 0; sfx(SFX_BACK); }
    else { sfx(SFX_ERR); msg = err_msg ? err_msg : "failed"; }
}

static char ilist[MAXV + 1];
static uint8_t nilist;
static void char_item(uint8_t i, char *out) { out[0] = ilist[i]; out[1] = 0; }
static void gen_item(uint8_t i, char *out) {
    if (i == 0) strcpy(out, "(none)");
    else { out[0] = ilist[i - 1]; out[1] = 0; }
}
static void cases_item(uint8_t i, char *out) {
    Goal *g = &st.g[0];
    if (i < g->nh) { strcpy(out, g->h[i].name); }
    else { out[0] = ilist[i - g->nh]; out[1] = 0; }
}
static const char *const have_opts[2] = {"a new fact (:)", "a lemma (:=)"};
static void have_item(uint8_t i, char *out) { strcpy(out, have_opts[i]); }

/* a tactic is configured once (UI), then executed; repeat re-executes the same configuration */
TacCfg cf;
uint8_t rw_rev;                /* the last direction of rw, until the level ends (not static: the tests read it) */
static void nth_item(uint8_t i, char *out) { out[0] = '1' + i; out[1] = 0; }
static void rep_item(uint8_t i, char *out) { strcpy(out, tactic_names[tac_avail[i]]); }

static void obtain_item(uint8_t i, char *out) { strcpy(out, i < st.g[0].nh ? st.g[0].h[i].name : "all"); }
static uint8_t configure(uint8_t t) {
    const char *name = tactic_names[t];
    uint8_t k;
    cf.t = t; cf.loc = 0; cf.rev = 0;
    switch (t) {
    case TAC_RW: case TAC_NTH: case TAC_RWA:
        if (t == TAC_NTH) {
            k = choose_bottom("nth_rewrite n: n=?", 9, nth_item, 0);
            if (k == 255) return 0;
            cf.nth = k + 1;
        } else cf.nth = 0;
        cf.rev = rw_rev;
        if (!get_term(name, (knows(RW_REV_LEVEL) ? CH_FLIP : 0) | (knows(RW_ARG_LEVEL) ? CH_ARGS : 0), &cf.rev)) return 0;
        rw_rev = cf.rev;
        if (knows(RW_AT_LEVEL) && (cf.loc = choose_loc()) == 255) return 0;
        return 1;
    case TAC_EXACT:
        return get_term(name, CH_ARGS, &cf.rev);
    case TAC_APPLY:
        if (!get_term(name, CH_ARGS, &cf.rev)) return 0;
        return (cf.loc = choose_loc()) != 255;
    case TAC_SYMM:
        return (cf.loc = choose_loc()) != 255;
    case TAC_INDUCTION: {
        nilist = goal_sorted_vars(ilist);
        if (!nilist) { err_msg = "no variables"; return 2; }
        k = choose_bottom("induction on?", nilist, char_item, 0);
        if (k == 255) return 0;
        cf.v = ilist[k]; cf.gen = 0;
        if (cur_level != GEN_LEVEL && !done_flags[GEN_LEVEL]) return 1;        /* "generalizing" comes with the level that needs it */
        {
            uint8_t j = 0;
            char all[MAXV]; uint8_t na = goal_sorted_vars(all);
            for (uint8_t i = 0; i < na; i++) if (all[i] != cf.v) ilist[j++] = all[i];
            nilist = j;
        }
        k = choose_bottom("generalizing?", nilist + 1, gen_item, 0);
        if (k == 255) return 0;
        if (k) cf.gen = ilist[k - 1];
        return 1;
    }
    case TAC_CASES:
        nilist = goal_sorted_vars(ilist);
        k = choose_bottom("cases on?", st.g[0].nh + nilist, cases_item, 0);
        if (k == 255) return 0;
        cf.k = k; return 1;
    case TAC_USE:
        return term_builder("use", 0, cf.term);
    case TAC_CONTRAPOSE:
        if (!st.g[0].nh) { err_msg = "no hypothesis"; return 2; }
        k = choose_bottom("contrapose which?", st.g[0].nh, hyp_item, 0);
        if (k == 255) return 0;
        cf.k = k; return 1;
    case TAC_HAVE:
        k = choose_bottom("have", 2, have_item, 0);
        if (k == 255) return 0;
        cf.k = k;
        if (k == 0) return term_builder("have h :", 1, cf.term);
        return get_term("have h :=", CH_ARGS, &cf.rev);
    case TAC_BY_CASES:
        return term_builder("by_cases h :", 1, cf.term);
    case TAC_STRONG:
        nilist = goal_sorted_vars(ilist);
        if (!nilist) { err_msg = "no variables"; return 2; }
        k = choose_bottom("strong_induction on?", nilist, char_item, 0);
        if (k == 255) return 0;
        cf.v = ilist[k]; return 1;
    case TAC_OBTAIN:
        if (!st.g[0].nh) { err_msg = "no hypothesis"; return 2; }
        k = choose_bottom("obtain from?", st.g[0].nh + 1, obtain_item, 0);
        if (k == 255) return 0;
        cf.k = k == st.g[0].nh ? 0 : k + 1; return 1;
    case TAC_NORM_NUM: case TAC_PUSH_NEG:
        return (cf.loc = choose_loc()) != 255;
    default: return 1;
    }
}

extern const char *info_msg;
uint8_t x_search(uint8_t exact) BANKED;   /* shop.c */

/* the current term as text (for the step log in shop.c) */
uint8_t term_text(uint8_t *out, uint8_t max) BANKED {
    rbl = 0; ed_node = 255; rnode(0);
    if (rbl < max) max = rbl;
    memcpy(out, rb, max);
    return max;
}

static uint8_t execute(void) {
    err_msg = 0;
    switch (cf.t) {
    case TAC_RFL: return t_rfl();
    case TAC_INTRO: return t_intro();
    case TAC_LEFT: return t_left(0);
    case TAC_RIGHT: return t_left(1);
    case TAC_TAUTO: return t_tauto();
    case TAC_TRIVIAL: return x_trivial();
    case TAC_DECIDE: return x_decide();
    case TAC_SIMP: case TAC_SIMP_ADD: return t_simp();
    case TAC_XYZZY: return t_xyzzy();
    case TAC_RW: case TAC_NTH: return x_rw(cf.rev, cf.loc, cf.nth);
    case TAC_RWA: {       /* rw, then assumption; both or nothing */
        uint8_t r = x_rw(cf.rev, cf.loc, 0);
        if (r != E_OK) return r;
        r = x_assumption();
        if (r != E_OK) { pop_undo(); push_undo(); }
        return r;
    }
    case TAC_EXACT: return x_exact();
    case TAC_APPLY: return x_apply(cf.loc);
    case TAC_SYMM: return t_symm(cf.loc);
    case TAC_INDUCTION: return t_induction(cf.v, cf.gen);
    case TAC_CASES: return t_cases(cf.k);
    case TAC_USE: return t_use(cf.term);
    case TAC_CONTRAPOSE: return t_contrapose(cf.k);
    case TAC_HAVE: return cf.k == 0 ? t_have_prop(cf.term) : x_have();
    case TAC_BY_CASES: return t_by_cases(cf.term);
    case TAC_STRONG: return t_strong(cf.v);
    case TAC_CONSTRUCTOR: return t_constructor();
    case TAC_EXFALSO: return t_exfalso();
    case TAC_NORM_NUM: return t_norm_num(cf.loc);
    case TAC_PUSH_NEG: return t_push_neg(cf.loc);
    case TAC_RING: return t_ring();
    case TAC_EXACTQ: case TAC_APPLYQ:         /* up to two seconds */
        memset(scr[14], ' ', 80); put(0, 14, "Searching...", 0); flush();
        return x_search(cf.t == TAC_EXACTQ);
    case TAC_CLAUDE: return t_claude();
    case TAC_ASSUMPTION: return x_assumption();
    case TAC_CONTRADICTION: return x_contradiction();
    case TAC_OBTAIN: return t_obtain(cf.k);
    }
    return E_FAIL;
}

/* style: features of a successful step (which tactic, ←, at h, generalizing, the level's key theorems) */
uint32_t last_feat;
uint32_t style_features(uint8_t t, uint8_t ct, uint8_t rev, uint8_t loc, uint8_t gen, uint8_t k, uint8_t lvl) BANKED;   /* house.c */
#define step_features(tt_) style_features(tt_, cf.t, cf.rev, cf.loc, (uint8_t)cf.gen, cf.k, cur_level)

/* run tactic t (index in tactic_names) */
uint8_t run_tactic(uint8_t t) {
    uint8_t c;
    err_msg = 0;
    if (t == TAC_REPEAT) {
        uint8_t n = 0, others = st.ng - 1, k;
        k = choose_bottom("repeat which?", ntac, rep_item, 0);
        if (k == 255 || tac_avail[k] == TAC_REPEAT) return E_CANCEL;
        c = configure(tac_avail[k]);
        if (c != 1) return c == 0 ? E_CANCEL : E_FAIL;
        step_text(1);
        /* repeat t: run t until it fails (on the goals it creates); never fails itself */
        while (n < 30 && st.ng > others) {
            push_undo();
            if (execute() != E_OK) { pop_undo(); break; }
            drop_undo();
            n++;
        }
        err_msg = 0;
        return E_OK;
    }
    c = configure(t);
    if (c != 1) return c == 0 ? E_CANCEL : E_FAIL;
    step_text(0);
    return execute();
}

/* ------------------------------------------------------------ proof screen */
static uint8_t tac_cur;
static const char *const pause_items[] = {"Resume", "Tactic help", "Restart level", "Back to map"};
static void pause_item(uint8_t i, char *out) { strcpy(out, pause_items[i]); }

void start_level_state(void) {
    const Level *lv = &levels[cur_level];
    const uint8_t *hp = lv->hyps;
    const char *hn = lv->hnames;
    memset(&st, 0, sizeof(st));
    st.ng = 1;
    Goal *g = &st.g[0];
    memcpy(g->t, lv->goal, tlen(lv->goal));
    g->nv = lv->nvars;
    memcpy(g->v, lv->vars, lv->nvars);
    g->nh = lv->nh;
    for (uint8_t i = 0; i < lv->nh; i++) {
        uint8_t j = 0;
        while (*hn && *hn != ' ') g->h[i].name[j++] = *hn++;
        if (*hn == ' ') hn++;
        memcpy(g->h[i].e, hp, tlen(hp)); hp += tlen(hp);
    }
    undo_reset(); msg = 0; tac_cur = 0; rw_cur = 0; rw_top = 0; rw_rev = 0; view_scroll = AUTO_SCROLL;
}

static uint8_t def_avail[NDEFS], ndef;
static void help_item(uint8_t i, char *out) {
    if (i < ntac) strcpy(out, tactic_names[tac_avail[i]]);
    else strcpy(out, defs[def_avail[i - ntac]].name);
}
void tactic_help(void) {
    build_tactics();
    ndef = 0;
    for (uint8_t i = 0; i < NDEFS; i++) if (def_available(i, cur_level)) def_avail[ndef++] = i;
    uint8_t k = choose_bottom("help on:", ntac + ndef, help_item, 0);
    if (k == 255) return;
    if (k < ntac) {
        uint16_t d = tactic_docs[tac_avail[k]];
        if (d != 0xFFFF) show_text_id(d, tactic_names[tac_avail[k]], "A:back");
    } else {
        uint16_t d = defs[def_avail[k - ntac]].doc;
        if (d != 0xFFFF) show_text_id(d, defs[def_avail[k - ntac]].name, "A:back");
    }
}

uint8_t proof_steps;

/* help screen: level description, SELECT for hints */
void help_screen(void) {
    const Level *lv = &levels[cur_level];
    uint8_t sel;
    if (text_len(lv->intro)) { narrate(lv->world, NL_BEGIN + cur_level % 3); sel = page_text(lv->intro, lv->title, "B:back  SEL:hint", 1); }
    else {
        char b[48];
        cls(); header(lv->title);
        npc_name(b, lv->world); strcat(b, ":"); put(5, 2, b, 0);
        npc_line(b, lv->world, NL_BEGIN + cur_level % 3);
        wrap_in = 6; wrap_buf(b, strlen(b), 3, 5); wrap_in = 0;
        put(0, 7, "Prove:", 0);
        render_expr(lv->goal); wrap_buf((char *)pb, pbl, 9, 15);
        keys(17, "B:back  SEL:hint");
        flush(); face_show(lv->world, 2); wait_release();
        sel = 0;
        while (1) {
            uint8_t k = getkey();
            if (k & (J_A | J_B)) { sfx(SFX_BACK); break; }
            if (k & J_SELECT) { sel = 1; break; }
        }
        face_hide();
    }
    if (sel) show_hints();
}

static const uint8_t konami[10] = {J_UP, J_UP, J_DOWN, J_DOWN, J_LEFT, J_RIGHT, J_LEFT, J_RIGHT, J_B, J_A};
static uint8_t kpos;

/* returns 0 = quit to map, 1 = solved */
uint8_t play_level(uint8_t lvl) BANKED {
    uint8_t dirty = 1;
    cur_level = lvl;
    start_level_state();
    build_tactics();
   
    proof_steps = 0; kpos = 0; vl_ok = 0;
    wait_release();
    while (1) {
        if (st.ng == 0) { last_feat = st.feat; return 1; }
        if (dirty == 2) { draw_state_area(); view_rule(); flush(); dirty = 0; }     /* scrolling: the lines are already built */
        if (dirty) {
            draw_proof();
            /* a message may take two lines */
            if (msg) {
                static char mbuf2[48];
                uint8_t ml;
                strncpy(mbuf2, msg, 47); mbuf2[47] = 0; ml = strlen(mbuf2);      /* RAM copy for the banked wrapper */
                wrap_buf(mbuf2, ml, 14, 15);
            }
            keys(16, "A:tactic B:undo"); keys(17, "SEL:help START:menu");
            put(16, 16, "step", INV); put_num(proof_steps > 99 ? 17 : proof_steps > 9 ? 18 : 19, 17, proof_steps, INV);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (!k) continue;
        dirty = 1;
        /* secret spell */
        if (k == konami[kpos]) kpos++; else kpos = (k == J_UP) ? 1 : 0;
        if (kpos == 10) {
            kpos = 0; vl_ok = 0;
            if (tactic_available(TAC_XYZZY, cur_level) && cur_level != FLT_LEVEL) {   /* only claude proves FLT */
                push_undo(); t_xyzzy(); sfx(SFX_MAGIC); log_step(1); if (proof_steps < 255) proof_steps++;
                msg = "xyzzy!";
                continue;
            }
        }
        if (k & J_A) {
            msg = 0;
            uint8_t c = choose_bottom("tactic:", ntac, tac_item, tac_cur);
            vl_ok = 0;
            if (c != 255) {
                uint8_t ng0 = st.ng;
                tac_cur = c;
                push_undo();
                uint8_t r = run_tactic(tac_avail[c]);
                if (r != E_OK) { drop_undo(); report(r); }
                else {
                    st.feat |= step_features(tac_avail[c]);
                    msg = info_msg; info_msg = 0;
                    log_step(0); if (proof_steps < 255) proof_steps++;
                    sfx(st.ng < ng0 ? SFX_GOAL : SFX_OK);
                }
               
                vl_ok = 0;                 /* the choosers may have built the lines from the state before the step */
                if (r == E_OK) view_scroll = AUTO_SCROLL;
            } else { sfx(SFX_BACK); if (cheat(cur_level)) return 1; }
            wait_release();
        } else if (k & J_B) {
            vl_ok = 0;
            if (pop_undo()) { msg = "Undone."; sfx(SFX_UNDO); if (proof_steps) proof_steps--; view_scroll = AUTO_SCROLL; }
            else { msg = "Nothing to undo"; sfx(SFX_ERR); }
        } else if (k & J_SELECT) {
            sfx(SFX_MOVE); help_screen(); wait_release();
        } else if (k & (J_UP | J_DOWN | J_LEFT | J_RIGHT)) { view_keys(k); dirty = 2; }
        else if (k & J_START) {
            sfx(SFX_MOVE);
            uint8_t c = choose_bottom("menu", 4, pause_item, 0);
            if (c == 1) tactic_help();
            else if (c == 2) { start_level_state(); proof_steps = 0; vl_ok = 0; msg = "Restarted."; }
            else if (c == 3) return 0;
            wait_release();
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
