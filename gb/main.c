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

uint16_t text_copy(uint16_t id, uint16_t off, char *dst, uint16_t max);
uint16_t text_len(uint16_t id);
uint16_t blob_copy(uint16_t id, uint8_t *dst, uint16_t max);

/* The mode memory is the first data of this module: everything after it up to the sandbox globals
   (this module's data, the level engine, the world map, ...) doubles as the sandbox stack. */
#include "modemem.h"
ModeMem MM;
uint8_t cur_level;

/* ------------------------------------------------------------ save data in SRAM */
#define SRAM ((uint8_t *)0xA000)
#define UNDO_N 16
#define PER_BANK 6
uint8_t undo_top, undo_cnt;

static uint8_t *undo_slot(uint8_t i) {
    SWITCH_RAM(1 + i / PER_BANK);
    return SRAM + (uint16_t)(i % PER_BANK) * sizeof(State);
}
void push_undo(void) {
    ENABLE_RAM; memcpy(undo_slot(undo_top), &st, sizeof(State)); DISABLE_RAM;
    undo_top = (undo_top + 1) % UNDO_N;
    if (undo_cnt < UNDO_N) undo_cnt++;
}
uint8_t pop_undo(void) {
    if (!undo_cnt) return 0;
    undo_top = (undo_top + UNDO_N - 1) % UNDO_N; undo_cnt--;
    ENABLE_RAM; memcpy(&st, undo_slot(undo_top), sizeof(State)); DISABLE_RAM;
    return 1;
}
static void peek_undo(void) {   /* back to the last pushed snapshot, keeping it */
    ENABLE_RAM; memcpy(&st, undo_slot((undo_top + UNDO_N - 1) % UNDO_N), sizeof(State)); DISABLE_RAM;
}
void drop_undo(void) {   /* discard the last pushed snapshot (tactic failed) */
    if (!undo_cnt) return;
    undo_top = (undo_top + UNDO_N - 1) % UNDO_N; undo_cnt--;
}

/* ------------------------------------------------------------ text pages */
static char tbuf[420];
/* show a text id with paging. returns 1 if SELECT pressed (when allowed), 0 otherwise */
uint8_t page_text(uint16_t id, const char *title, const char *footer, uint8_t allow_sel) {
    /* DOWN (or A) shows the next page, UP the previous one */
    uint16_t off = 0, total = text_len(id), prev[16];
    uint8_t np = 0;
    if (!total) return 0;
    while (1) {
        uint16_t n = text_copy(id, off, tbuf, sizeof(tbuf) - 1);
        cls(); header(title);
        uint16_t used = wrap_buf(tbuf, n, 2, 16);
        uint8_t more = off + used < total;
        bar(17);
        put(1, 17, more ? (allow_sel ? "A:more  SEL:hint" : "A: more  B: back") : footer, INV);
        if (np) putc_at(18, 17, C_UP | INV);
        if (more) putc_at(19, 17, C_DOWN | INV);
        flush(); wait_release();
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
        if (np < 16) prev[np++] = off;
        off += used;
        while (off < total) {
            text_copy(id, off, tbuf, 1);
            if (tbuf[0] == ' ' || (uint8_t)tbuf[0] == C_PARA || (uint8_t)tbuf[0] == C_NL) off++; else break;
        }
    again:;
    }
}
void show_text_id(uint16_t id, const char *title, const char *footer) BANKED { page_text(id, title, footer, 0); }

/* ------------------------------------------------------------ expression printer */
#define pb (MM.p.pb)
static uint8_t pbl;
static const uint8_t *pbase;
static uint8_t pr_metaq;
static const uint8_t *hlmask;
static void pch(uint8_t c) { if (pbl < sizeof(pb)) pb[pbl++] = c; }
static void pstr(const char *s) { while (*s) pch(*s++); }
static const uint8_t *pr(const uint8_t *e, uint8_t ctx, uint8_t right) {
    uint8_t t = *e, start = pbl, par = 0, prec = 0, assoc = 0, sym = 0;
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
        par = ctx > 0 && !right;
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
        if (assoc == 1) par = ctx > prec || (ctx == prec && right);
        else if (assoc == 2) par = ctx > prec || (ctx == prec && !right);
        else par = ctx >= prec;
        if (par) pch('(');
        r = pr(e + 1, prec, 0);
        /* + = ≠ ≤ have built-in side margins: no space cells, so more fits on a line */
        if (t == T_MUL || t == T_POW || t == T_ADD || t == T_EQ || t == T_NE || t == T_LE || t == T_DVD) pch(sym);
        else { pch(' '); pch(sym); pch(' '); }
        r = pr(r, prec, 1);
        if (par) pch(')');
    }
    if (hlmask) {
        uint8_t pos = (uint8_t)(e - pbase);
        if (hlmask[pos >> 3] & (1 << (pos & 7)))
            for (uint8_t i = start; i < pbl; i++) pb[i] |= INV;
    }
    return r;
}
void render_expr(const uint8_t *e, const uint8_t *mask) {
    pbl = 0; pbase = e; hlmask = mask; pr(e, 0, 0);
}

/* ------------------------------------------------------------ proof state view (virtual lines) */
#define VL 40
#define vlines (MM.p.vlines)
static uint8_t nvl;
static uint8_t scroll;
static uint8_t hl_row;   /* first row with highlight, to auto-scroll */

static void vl_new(void) { if (nvl < VL) { memset(vlines[nvl], ' ', 20); nvl++; } }
/* write prefix + expression with wrap */
static void vl_expr(const char *prefix, const uint8_t *e, const uint8_t *mask) {
    uint8_t x = 0, i;
    vl_new();
    uint8_t row = nvl - 1;
    while (*prefix && x < 20) vlines[row][x++] = (uint8_t)*prefix++;
    render_expr(e, mask);
    for (i = 0; i < pbl; i++) {
        if (x >= 20) {
            vl_new(); row = nvl - 1; x = 2;
            if (pb[i] == ' ') continue;
        }
        if ((pb[i] & INV) && hl_row == 255) hl_row = row;
        vlines[row][x++] = pb[i];
    }
}

static uint8_t hl_loc = 255;
static uint8_t hl_mask[8];

void build_state_view(void) {
    Goal *g = &st.g[0];
    char pre[10];
    nvl = 0; hl_row = 255;
    if (g->nv) {
        char vs[MAXV]; uint8_t n = goal_sorted_vars(vs), x = 0;
        vl_new();
        for (uint8_t i = 0; i < n && x < 16; i++) { vlines[0][x++] = vs[i]; vlines[0][x++] = ' '; }
        vlines[0][x++] = ':'; vlines[0][x++] = ' '; vlines[0][x] = C_NAT;
    }
    for (uint8_t i = 0; i < g->nh; i++) {
        strcpy(pre, g->h[i].name); strcat(pre, " : ");
        vl_expr(pre, g->h[i].e, hl_loc == i + 1 ? hl_mask : 0);
    }
    pre[0] = C_TURN; pre[1] = ' '; pre[2] = 0;
    vl_expr(pre, g->t, hl_loc == 0 ? hl_mask : 0);
}

#define VIEW_ROWS 12
void draw_state_area(void) {
    if (hl_row != 255) {
        if (hl_row < scroll) scroll = hl_row;
        if (hl_row >= scroll + VIEW_ROWS) scroll = hl_row - VIEW_ROWS + 1;
    }
    if (scroll + VIEW_ROWS > nvl) scroll = nvl > VIEW_ROWS ? nvl - VIEW_ROWS : 0;
    for (uint8_t r = 0; r < VIEW_ROWS; r++) {
        if (scroll + r < nvl) memcpy(scr[1 + r], vlines[scroll + r], 20);
        else memset(scr[1 + r], ' ', 20);
    }
    if (scroll > 0) scr[1][19] = C_UP;
    if (scroll + VIEW_ROWS < nvl) scr[12][19] = C_DOWN;
}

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

void draw_proof(void) {
    cls();
    level_header();
    build_state_view();
    draw_state_area();
    hline(13);
}

/* ------------------------------------------------------------ hints */
#define abuf (MM.p.abuf)
static uint8_t hint_match[24];
static uint8_t nhm;
static uint8_t has_hidden;

static uint8_t anchor_matches(uint16_t aid) {
    uint16_t n = blob_copy(aid, abuf, sizeof(abuf));
    Goal *g = &st.g[0];
    uint8_t *p = abuf, l = tlen(p), nh, used[MAXH];
    (void)n;
    if (!eq_bytes(p, g->t)) return 0;
    p += l; nh = *p++;
    if (nh != g->nh) return 0;
    memset(used, 0, MAXH);
    for (uint8_t i = 0; i < nh; i++) {
        uint8_t ok = 0;
        for (uint8_t j = 0; j < g->nh; j++) if (!used[j] && eq_bytes(p, g->h[j].e)) { used[j] = 1; ok = 1; break; }
        if (!ok) return 0;
        p += tlen(p);
    }
    return 1;
}
void hint_get(uint16_t i, Hint *out) BANKED;   /* house.c */
void compute_hints(void) {
    const Level *lv = &levels[cur_level];
    nhm = 0; has_hidden = 0;
    if (!st.ng) return;
    for (uint8_t i = 0; i < lv->nhint && nhm < 24; i++) {
        Hint hh; hint_get(lv->hint0 + i, &hh); const Hint *h = &hh;
        if (anchor_matches(h->anchor)) { hint_match[nhm++] = lv->hint0 + i; if (h->hidden) has_hidden = 1; }
    }
}
void show_hints(void) {
    uint8_t pass, i, any = 0;
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < nhm; i++) {
            Hint hh; hint_get(hint_match[i], &hh); const Hint *h = &hh;
            if (h->hidden != pass) continue;
            any = 1;
            show_text_id(h->text, pass ? "More help" : "Hint", "A: ok");
        }
        if (pass == 0 && has_hidden) {
            cls(); header("Hint");
            put(1, 6, "Show more help?", 0);
            put(1, 9, "A: yes   B: no", 0);
            flush(); wait_release();
            while (1) {
                uint8_t k = getkey();
                if (k & J_A) { sfx(SFX_MOVE); break; }
                if (k & J_B) { sfx(SFX_MOVE); return; }
            }
        }
    }
    if (!any) {
        cls(); header("Hint"); put(1, 6, "No hint for this", 0); put(1, 7, "position.", 0);
        put(1, 10, "B: undo some steps", 0); flush(); wait_release();
        while (!(getkey() & (J_A | J_B)));
    }
}

/* ------------------------------------------------------------ generic list chooser (bottom area) */
/* items via callback; returns index or 255 */
typedef void (*item_fn)(uint8_t i, char *out);
uint8_t choose_bottom(const char *title, uint8_t n, item_fn fn, uint8_t start) {
    uint8_t cur = start < n ? start : 0, top = 0, dirty = 1;
    char buf[21];
    wait_release();
    while (1) {
        if (dirty) {
            draw_proof();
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
/* head/argument chooser. with_hole: item 0 is "_" (returns 254). START returns 0x80|index (use without inputs). */
static const uint8_t hole_stmt[1] = {0};
uint8_t choose_rule(const char *verb, uint8_t can_flip, uint8_t *rev, uint8_t with_hole) {
    uint8_t dirty = 1, n, i;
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
            if (!ishole) {
                render_expr(rule_stmt(ri), 0);
                uint8_t r = 12, cx = 0;
                for (i = 0; i < pbl && r < 16; i++) {
                    if (cx >= 20) { r++; cx = 1; if (r >= 16) break; }
                    scr[r][cx++] = pb[i];
                }
            }
            put(0, 16, with_hole ? "A:ok B:back SEL:doc" : "A:edit START:go SEL", 0);
            if (can_flip) { put(0, 17, "LEFT/RIGHT: flip", 0); putc_at(17, 17, C_LARR); }
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { rw_cur = rw_cur ? rw_cur - 1 : n - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { rw_cur = rw_cur + 1 < n ? rw_cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if ((k & (J_LEFT | J_RIGHT)) && can_flip) { *rev ^= 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_SELECT) {
            uint8_t ri = rw_cur - with_hole;
            if (!(with_hole && rw_cur == 0) && rule_is_lemma[ri] && lemmas[rule_idx[ri]].doc != 0xFFFF) {
                show_text_id(lemmas[rule_idx[ri]].doc, lemmas[rule_idx[ri]].name, "A: back");
                wait_release();
            } else sfx(SFX_ERR);
            dirty = 1;
        }
        if (k & J_B) { sfx(SFX_MOVE); return 255; }
        if (k & J_A) { sfx(SFX_MOVE); return (with_hole && rw_cur == 0) ? 254 : rw_cur - with_hole; }
        if ((k & J_START) && !with_hole) { sfx(SFX_MOVE); return 0x80 | rw_cur; }
    }
}

/* ------------------------------------------------------------ term builder */
static uint8_t tb_tok[ML];
static uint8_t tb_n;
static int8_t tb_need;
#define PAL_MAX 32
#define W_DIV 9      /* first world with ∣ and prime; factorial from W_DIV + 1 */
static uint8_t pal[PAL_MAX];
static uint8_t npal;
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
        case T_PRIME: return "prim";
        case T_FACT: return "!";
    }
    return "?";
}
static uint8_t tb_complete(void) { return tb_n > 0 && tb_need == 0; }

/* mode 0: term, mode 1: proposition (relation first), mode 2: term with _ allowed */
uint8_t term_builder(const char *prompt, uint8_t mode, uint8_t *out) {
    uint8_t cur = 0, dirty = 1, i;
    char vs[MAXV], lb[3];
    uint8_t nv = goal_sorted_vars(vs), wl = levels[cur_level].world;
    npal = 0;
    if (mode == 1) {
        pal[npal++] = T_EQ; pal[npal++] = T_NE; pal[npal++] = T_LE;
        if (wl >= W_DIV) { pal[npal++] = T_DVD; pal[npal++] = T_PRIME; }
    }
    for (i = 0; i < nv; i++) pal[npal++] = vs[i];
    pal[npal++] = T_ZERO;
    for (i = 1; i <= 9; i++) pal[npal++] = NUM0 + i;
    pal[npal++] = T_ADD; pal[npal++] = T_MUL; pal[npal++] = T_POW; pal[npal++] = T_SUCC;
    if (wl > W_DIV) pal[npal++] = T_FACT;
    if (mode == 2) { pal[npal++] = HOLE_TOK; mode = 0; }
    tb_n = 0; tb_need = 1;
    wait_release();
    while (1) {
        if (dirty) {
            cls(); header(prompt);
            /* render partial */
            uint8_t show[ML + 8], sn = tb_n;
            memcpy(show, tb_tok, tb_n);
            for (int8_t h = 0; h < tb_need && sn < ML + 6; h++) show[sn++] = C_HOLE;
            if (sn == 0) show[sn++] = C_HOLE;
            render_expr(show, 0);
            {
                uint8_t r = 2, cx = 0;
                for (i = 0; i < pbl && r < 6; i++) { if (cx >= 20) { r++; cx = 0; } scr[r][cx++] = pb[i]; }
            }
            hline(6);
            for (i = 0; i < npal; i++) {
                uint8_t col = i % 4, row = i / 4, x = col * 5, y = 7 + row;
                const char *l = pal_label(pal[i], lb);
                if (i == cur) { putc_at(x, y, C_RTRI); }
                put(x + 1, y, l, i == cur ? INV : 0);
            }
            put(0, 15, "A:add  B:delete", 0);
            put(0, 16, tb_complete() ? "START: done" : "fill every hole", 0);
            put(0, 17, "B on empty: cancel", 0);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_LEFT) { cur = cur ? cur - 1 : npal - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_RIGHT) { cur = cur + 1 < npal ? cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_UP) { cur = cur >= 4 ? cur - 4 : cur; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur + 4 < npal ? cur + 4 : cur; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_A) {
            uint8_t t = pal[cur];
            uint8_t isrel = (t == T_EQ || t == T_NE || t == T_LE || t == T_DVD || t == T_PRIME);
            if (tb_need > 0 && tb_n < ML - 2 && (!mode || (tb_n == 0) == isrel)) {
                tb_tok[tb_n++] = t; tb_need += (int8_t)arity(t) - 1; sfx(SFX_MOVE);
            } else sfx(SFX_ERR);
            dirty = 1;
        }
        if (k & J_B) {
            if (!tb_n) { sfx(SFX_MOVE); return 0; }
            tb_n--; tb_need = 1;
            for (i = 0; i < tb_n; i++) tb_need += (int8_t)arity(tb_tok[i]) - 1;
            sfx(SFX_MOVE); dirty = 1;
        }
        if (k & J_START) {
            if (tb_complete()) { memcpy(out, tb_tok, tb_n); sfx(SFX_OK); return 1; }
            sfx(SFX_ERR);
        }
    }
}

uint8_t ui_ask_term(uint8_t meta, uint8_t *buf) BANKED {
    char p[20];
    strcpy(p, "value for ");
    uint8_t n = strlen(p); p[n] = meta + 32; p[n + 1] = ':'; p[n + 2] = 0;
    return term_builder(p, 0, buf);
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
            render_expr(e, 0);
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
static uint8_t put_wrapped(const uint8_t *b, uint8_t n, uint8_t r, uint8_t r1, uint8_t x0) {
    uint8_t cx = x0;
    for (uint8_t i = 0; i < n && r <= r1; i++) {
        if (cx >= 20) { r++; cx = 1; if (r > r1) break; }
        scr[r][cx++] = b[i];
    }
    return r;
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
static void numhyp_item(uint8_t i, char *out);
uint8_t term_editor(const char *verb) {
    uint8_t dirty = 1, cur = 0, i, k;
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
            cls(); header(verb);
            pr_metaq = 1;
            rbl = 0; rnode(0);
            put_wrapped(rb, rbl, 1, 5, 0);
            hline(6);
            if (npos) {
                put(0, 7, "input:", 0);
                if (ed_kind == 1) put(7, 7, "a number", 0);
                else if (ed_kind == 2) { render_expr(ed_slot_ty, 0); put_wrapped(pb, pbl, 7, 9, 7); }
            } else put(0, 7, "no inputs", 0);
            put(0, 10, "proves:", 0);
            if (ed_ok) { render_expr(ed_res, 0); put_wrapped(pb, pbl, 10, 14, 8); }
            else put_wrapped((const uint8_t *)(err_msg ? err_msg : "?"), strlen(err_msg ? err_msg : "?"), 11, 14, 0);
            pr_metaq = 0;
            putc_at(0, 16, C_LTRI); putc_at(1, 16, C_RTRI); put(2, 16, "move A:set B:del", 0);
            put(0, 17, "START:run  SEL:doc", 0);
            flush(); dirty = 0;
        }
        k = getkey();
        if (!k) continue;
        if (k & J_LEFT) { if (npos) { cur = cur ? cur - 1 : npos - 1; ed_node = pos_n[cur]; ed_slot = pos_s[cur]; } sfx(SFX_MOVE); dirty = 1; }
        if (k & J_RIGHT) { if (npos) { cur = cur + 1 < npos ? cur + 1 : 0; ed_node = pos_n[cur]; ed_slot = pos_s[cur]; } sfx(SFX_MOVE); dirty = 1; }
        if (k & J_START) { sfx(SFX_MOVE); return 1; }
        if (k & J_SELECT) {
            TNode *t = &TT->tn[ed_node];
            if (t->kind == TK_LEM && lemmas[t->ref].doc != 0xFFFF) { show_text_id(lemmas[t->ref].doc, lemmas[t->ref].name, "A: back"); wait_release(); }
            else sfx(SFX_ERR);
            dirty = 1;
        }
        if (k & J_A) {
            TNode *t = &TT->tn[ed_node];
            uint8_t n, kind = ed_kind;
            dirty = 1;
            if (!npos || !kind) { sfx(SFX_ERR); continue; }
            if (ed_slot == t->nargs) {
                if (t->nargs >= MAXARG || (n = node_alloc()) == 255) { sfx(SFX_ERR); continue; }
            } else n = t->arg[ed_slot];
            if (kind == 1 && ed_slot == t->nargs && st.g[0].nh) {
                /* a number input: hypotheses are offered too. Choosing one fills this and the following
                   number inputs with _ and puts the hypothesis into the next proof input (succ_inj _ _ h) */
                uint8_t c = choose_bottom("input", st.g[0].nh + 1, numhyp_item, 0), node = ed_node;
                if (c == 255) continue;
                if (c > 0) {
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

static void numhyp_item(uint8_t i, char *out) {
    if (i == 0) strcpy(out, "a number...");
    else strcpy(out, st.g[0].h[i - 1].name);
}
/* choose the head and edit; returns 1 to run */
static uint8_t get_term(const char *verb, uint8_t can_flip, uint8_t *rev) {
    uint8_t ri = choose_rule(verb, can_flip, rev, 0), go = 0;
    if (ri == 255) return 0;
    if (ri & 0x80) { ri &= 0x7F; go = 1; }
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
        if (can_flip && *rev) { uint8_t l = strlen(vb); vb[l] = ' '; vb[l + 1] = C_LARR; vb[l + 2] = 0; }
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
static struct { uint8_t t, rev, loc, nth, k; char v, gen; uint8_t term[ML]; } cf;
static uint8_t rw_rev;
static void nth_item(uint8_t i, char *out) { out[0] = '1' + i; out[1] = 0; }
static void rep_item(uint8_t i, char *out) { strcpy(out, tactic_names[tac_avail[i]]); }

static uint8_t configure(uint8_t t) {
    const char *name = tactic_names[t];
    uint8_t k;
    cf.t = t; cf.loc = 0; cf.rev = 0;
    switch (t) {
    case TAC_RW: case TAC_NTH:
        if (t == TAC_NTH) {
            k = choose_bottom("nth_rewrite n: n=?", 9, nth_item, 0);
            if (k == 255) return 0;
            cf.nth = k + 1;
        } else cf.nth = 0;
        cf.rev = rw_rev;
        if (!get_term(name, 1, &cf.rev)) return 0;
        rw_rev = cf.rev;
        if ((cf.loc = choose_loc()) == 255) return 0;
        return 1;
    case TAC_EXACT:
        return get_term(name, 0, &cf.rev);
    case TAC_APPLY:
        if (!get_term(name, 0, &cf.rev)) return 0;
        return (cf.loc = choose_loc()) != 255;
    case TAC_SYMM:
        return (cf.loc = choose_loc()) != 255;
    case TAC_INDUCTION: {
        nilist = goal_sorted_vars(ilist);
        if (!nilist) { err_msg = "no variables"; return 2; }
        k = choose_bottom("induction on?", nilist, char_item, 0);
        if (k == 255) return 0;
        cf.v = ilist[k]; cf.gen = 0;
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
        return get_term("have h :=", 0, &cf.rev);
    case TAC_BY_CASES:
        return term_builder("by_cases h :", 1, cf.term);
    case TAC_STRONG:
        nilist = goal_sorted_vars(ilist);
        if (!nilist) { err_msg = "no variables"; return 2; }
        k = choose_bottom("strong_induction on?", nilist, char_item, 0);
        if (k == 255) return 0;
        cf.v = ilist[k]; return 1;
    case TAC_NORM_NUM: case TAC_PUSH_NEG:
        return (cf.loc = choose_loc()) != 255;
    default: return 1;
    }
}

/* exact? / apply?: try every hypothesis and available theorem with apply (number inputs are found by
   unification); exact? then has to close the new goals from the hypotheses. The state before each try
   is the undo snapshot pushed for this step. */
static char found_msg[32];
static const char *info_msg;
static uint8_t x_search(uint8_t exact) {
    uint8_t ri, n, i, ng0 = st.ng, tl = tlen(st.g[0].t), old[ML];
    memcpy(old, st.g[0].t, tl);
    put(0, 15, "searching...", 0); flush();
    build_rules();
    for (ri = 0; ri < nrules; ri++) {
        strcpy(found_msg, exact ? "Found: exact " : "Found: apply ");
        strncat(found_msg, rule_name(ri), 18);
        TT->ntn = 1; TT->tn[0].kind = rule_is_lemma[ri] ? TK_LEM : TK_HYP; TT->tn[0].ref = rule_idx[ri]; TT->tn[0].nargs = 0;
        if (x_apply(0) == E_OK) {
            n = st.ng + 1 - ng0;
            if (exact) {
                for (i = 0; i < n; i++) if (x_trivial() != E_OK) break;
                if (i == n) { info_msg = found_msg; return E_OK; }
            } else if (!(n == 1 && tlen(st.g[0].t) == tl && !memcmp(st.g[0].t, old, tl))) { info_msg = found_msg; return E_OK; }
        }
        peek_undo();
    }
    err_msg = exact ? "exact? found nothing" : "apply? found nothing";
    return E_FAIL;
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
    case TAC_EXACTQ: return x_search(1);
    case TAC_APPLYQ: return x_search(0);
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
    return execute();
}

/* ------------------------------------------------------------ proof screen */
static uint8_t tac_cur;
static const char *const pause_items[] = {"Resume", "Help", "Tactic help", "Restart level", "Back to map"};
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
    undo_top = 0; undo_cnt = 0; msg = 0; tac_cur = 0; rw_cur = 0; rw_top = 0; scroll = 0;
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
        if (d != 0xFFFF) show_text_id(d, tactic_names[tac_avail[k]], "A: back");
    } else {
        uint16_t d = defs[def_avail[k - ntac]].doc;
        if (d != 0xFFFF) show_text_id(d, defs[def_avail[k - ntac]].name, "A: back");
    }
}

uint8_t proof_steps;

/* help screen: level description, SELECT for hints */
void help_screen(void) {
    const Level *lv = &levels[cur_level];
    uint8_t sel;
    if (text_len(lv->intro)) sel = page_text(lv->intro, lv->title, "B:back  SEL:hint", 1);
    else {
        cls(); header(lv->title);
        put(0, 3, "Prove:", 0);
        render_expr(lv->goal, 0);
        {
            uint8_t r = 5, cx = 0;
            for (uint8_t i = 0; i < pbl && r < 15; i++) { if (cx >= 20) { r++; cx = 0; } scr[r][cx++] = pb[i]; }
        }
        bar(17); put(1, 17, "B:back  SEL:hint", INV);
        flush(); wait_release();
        sel = 0;
        while (1) {
            uint8_t k = getkey();
            if (k & (J_A | J_B)) { sfx(SFX_BACK); break; }
            if (k & J_SELECT) { sel = 1; break; }
        }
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
    compute_hints();
    proof_steps = 0; kpos = 0;
    wait_release();
    while (1) {
        if (st.ng == 0) { last_feat = st.feat; return 1; }
        if (dirty) {
            draw_proof();
            /* a message may take two lines (it then covers the SELECT:help line) */
            if (msg) {
                static char mbuf2[48];
                uint8_t ml;
                strncpy(mbuf2, msg, 47); mbuf2[47] = 0; ml = strlen(mbuf2);      /* RAM copy for the banked wrapper */
                if (wrap_buf(mbuf2, ml, 14, 14) < ml) wrap_buf(mbuf2, ml, 14, 15); else put(0, 15, "SELECT:help", 0);
            }
            else put(0, 15, "SELECT:help", 0);
            put(0, 16, "A:tactic   B:undo", 0);
            put(0, 17, "START:menu", 0);
            put(12, 17, "steps", 0); put_num(18, 17, proof_steps, 0);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (!k) continue;
        dirty = 1;
        /* secret spell */
        if (k == konami[kpos]) kpos++; else kpos = (k == J_UP) ? 1 : 0;
        if (kpos == 10) {
            kpos = 0;
            if (tactic_available(TAC_XYZZY, cur_level)) {
                push_undo(); t_xyzzy(); sfx(SFX_MAGIC); proof_steps++; msg = "xyzzy!";
                continue;
            }
        }
        if (k & J_A) {
            msg = 0;
            uint8_t c = choose_bottom("tactic:", ntac, tac_item, tac_cur);
            if (c != 255) {
                uint8_t ng0 = st.ng;
                tac_cur = c;
                push_undo();
                uint8_t r = run_tactic(tac_avail[c]);
                if (r != E_OK) { drop_undo(); report(r); }
                else {
                    st.feat |= step_features(tac_avail[c]);
                    msg = info_msg; info_msg = 0; proof_steps++;
                    sfx(st.ng < ng0 ? SFX_GOAL : SFX_OK);
                }
                compute_hints();
                if (r == E_OK) scroll = 0;
            } else sfx(SFX_BACK);
            wait_release();
        } else if (k & J_B) {
            if (pop_undo()) { msg = "Undone."; sfx(SFX_UNDO); if (proof_steps) proof_steps--; compute_hints(); }
            else { msg = "Nothing to undo"; sfx(SFX_ERR); }
        } else if (k & J_SELECT) {
            sfx(SFX_MOVE); help_screen(); wait_release();
        } else if (k & J_UP) { if (scroll) scroll--; }
        else if (k & J_DOWN) { scroll++; }
        else if (k & J_START) {
            sfx(SFX_MOVE);
            uint8_t c = choose_bottom("menu", 5, pause_item, 0);
            if (c == 1) help_screen();
            else if (c == 2) tactic_help();
            else if (c == 3) { start_level_state(); compute_hints(); proof_steps = 0; msg = "Restarted."; }
            else if (c == 4) return 0;
            wait_release();
        }
    }
}

/* render an expression into a caller buffer (used by other banks); returns its length */
uint8_t render_to(const uint8_t *e, uint8_t *out, uint8_t max) BANKED {
    render_expr(e, 0);
    if (pbl < max) max = pbl;
    memcpy(out, pb, max);
    return max;
}
