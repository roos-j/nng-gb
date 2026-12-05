#pragma bank 2
/* Natural Number Game - Game Boy Edition: UI */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include <stdint.h>
#include "engine.h"
#include "data.h"
#include "common.h"

uint16_t text_copy(uint16_t id, uint16_t off, char *dst, uint16_t max);
uint16_t text_len(uint16_t id);
uint16_t blob_copy(uint16_t id, uint8_t *dst, uint16_t max);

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
void drop_undo(void) {   /* discard the last pushed snapshot (tactic failed) */
    if (!undo_cnt) return;
    undo_top = (undo_top + UNDO_N - 1) % UNDO_N; undo_cnt--;
}

/* ------------------------------------------------------------ text pages */
static char tbuf[420];
/* render wrapped text from buf into rows y0..y1; returns chars consumed */
uint16_t wrap_buf(const char *s, uint16_t n, uint8_t y0, uint8_t y1) {
    uint8_t x = 0, y = y0;
    uint16_t i = 0;
    while (i < n && s[i]) {
        uint8_t c = (uint8_t)s[i];
        if (c == C_PARA) { i++; if (x || y > y0) { y += 2; x = 0; } if (y > y1) return i; continue; }
        if (c == C_NL) { i++; y++; x = 0; if (y > y1) return i; continue; }
        if (c == ' ') { i++; if (x > 0 && x < 20) x++; continue; }
        uint8_t wl = 0;
        while (i + wl < n && s[i + wl] && s[i + wl] != ' ' && (uint8_t)s[i + wl] != C_PARA && (uint8_t)s[i + wl] != C_NL) wl++;
        if (i + wl >= n && s[i + wl] && n == sizeof(tbuf) - 1) {
            /* word may continue beyond buffer: stop here */
            if (wl < 20) return i;
        }
        if (x > 0 && x + wl > 20) { y++; x = 0; }
        if (y > y1) return i;
        for (uint8_t k = 0; k < wl; k++) {
            if (x >= 20) { y++; x = 0; if (y > y1) return i + k; }
            scr[y][x++] = (uint8_t)s[i + k];
        }
        i += wl;
    }
    return i;
}

/* show a text id with paging. returns 1 if SELECT pressed (when allowed), 0 otherwise */
uint8_t page_text(uint16_t id, const char *title, const char *footer, uint8_t allow_sel) {
    uint16_t off = 0, total = text_len(id);
    if (!total) return 0;
    while (1) {
        uint16_t n = text_copy(id, off, tbuf, sizeof(tbuf) - 1);
        cls(); header(title);
        uint16_t used = wrap_buf(tbuf, n, 2, 16);
        uint8_t more = off + used < total;
        bar(17);
        put(1, 17, more ? (allow_sel ? "A:more  SEL:hint" : "A: more  B: back") : footer, INV);
        flush(); wait_release();
        while (1) {
            uint8_t k = getkey();
            if (k & (J_A | J_START)) { sfx(SFX_PAGE); break; }
            if (k & J_B) { sfx(SFX_BACK); return 0; }
            if ((k & J_SELECT) && allow_sel) { sfx(SFX_MOVE); return 1; }
        }
        if (!more) return 0;
        off += used;
        while (off < total) {
            text_copy(id, off, tbuf, 1);
            if (tbuf[0] == ' ' || (uint8_t)tbuf[0] == C_PARA || (uint8_t)tbuf[0] == C_NL) off++; else break;
        }
    }
}
void show_text_id(uint16_t id, const char *title, const char *footer) BANKED { page_text(id, title, footer, 0); }

/* ------------------------------------------------------------ expression printer */
static uint8_t pb[160];
static uint8_t pbl;
static const uint8_t *pbase;
static const uint8_t *hlmask;
static void pch(uint8_t c) { if (pbl < sizeof(pb)) pb[pbl++] = c; }
static void pstr(const char *s) { while (*s) pch(*s++); }
static const uint8_t *pr(const uint8_t *e, uint8_t ctx, uint8_t right) {
    uint8_t t = *e, start = pbl, par = 0, prec = 0, assoc = 0, sym = 0;
    const uint8_t *r;
    if (t == T_ZERO) { pch('0'); r = e + 1; }
    else if (t == C_HOLE) { pch(C_HOLE); r = e + 1; }
    else if (ISNUM(t)) {
        uint8_t n = t - NUM0;
        if (n >= 100) pch('0' + n / 100);
        if (n >= 10) pch('0' + (n / 10) % 10);
        pch('0' + n % 10); r = e + 1;
    }
    else if (ISVAR(t)) { pch(t); r = e + 1; }
    else if (ISMETA(t)) { pch(t + 32); r = e + 1; }
    else if (t == T_TRUE) { pstr("True"); r = e + 1; }
    else if (t == T_FALSE) { pstr("False"); r = e + 1; }
    else if (t == T_SUCC || t == T_PRED || t == T_ISZERO) {
        par = ctx > 90;
        if (par) pch('(');
        pstr(t == T_SUCC ? "S " : t == T_PRED ? "pred " : "is_zero ");
        r = pr(e + 1, 100, 1);
        if (par) pch(')');
    }
    else if (t == T_EX || t == T_ALL) {
        par = ctx > 0 && !right;
        if (par) pch('(');
        pch(t == T_EX ? C_EX : C_ALL); pch(e[1]); pch(','); pch(' ');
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
            case T_AND: prec = 35; sym = C_AND; assoc = 2; break;
            case T_OR: prec = 30; sym = C_OR; assoc = 2; break;
            default: prec = 25; sym = C_RARR; assoc = 2; break;
        }
        if (assoc == 1) par = ctx > prec || (ctx == prec && right);
        else if (assoc == 2) par = ctx > prec || (ctx == prec && !right);
        else par = ctx >= prec;
        if (par) pch('(');
        r = pr(e + 1, prec, 0);
        if (t == T_MUL || t == T_POW) pch(sym);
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
static uint8_t vlines[VL][20];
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
    char h[21]; uint8_t n;
    strcpy(h, worlds[lv->world].shortname);
    n = strlen(h); h[n++] = ' ';
    if (lv->num >= 10) h[n++] = '0' + lv->num / 10;
    h[n++] = '0' + lv->num % 10; h[n++] = ' '; h[n] = 0;
    header(h);
    if (st.ng > 1) {
        put(1 + n, 0, "Goal 1/", INV); putc_at(8 + n, 0, ('0' + st.ng) | INV);
    } else put(1 + n, 0, lv->title, INV);
}

void draw_proof(void) {
    cls();
    level_header();
    build_state_view();
    draw_state_area();
    hline(13);
}

/* ------------------------------------------------------------ hints */
static uint8_t abuf[200];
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
void compute_hints(void) {
    const Level *lv = &levels[cur_level];
    nhm = 0; has_hidden = 0;
    if (!st.ng) return;
    for (uint8_t i = 0; i < lv->nhint && nhm < 24; i++) {
        const Hint *h = &hints[lv->hint0 + i];
        if (anchor_matches(h->anchor)) { hint_match[nhm++] = lv->hint0 + i; if (h->hidden) has_hidden = 1; }
    }
}
void show_hints(void) {
    uint8_t pass, i, any = 0;
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < nhm; i++) {
            const Hint *h = &hints[hint_match[i]];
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
uint8_t choose_rule(const char *verb, uint8_t can_flip, uint8_t *rev) {
    uint8_t dirty = 1;
    build_rules();
    if (rw_cur >= nrules) { rw_cur = 0; rw_top = 0; }
    wait_release();
    while (1) {
        if (dirty) {
            cls(); bar(0);
            uint8_t x = 1;
            put(x, 0, verb, INV); x += strlen(verb);
            putc_at(x++, 0, ' ' | INV);
            if (can_flip) putc_at(x++, 0, '[' | INV);
            if (can_flip && *rev) { putc_at(x++, 0, C_LARR | INV); putc_at(x++, 0, ' ' | INV); }
            put(x, 0, rule_name(rw_cur), INV);
            x += strlen(rule_name(rw_cur));
            if (can_flip && x < 20) putc_at(x, 0, ']' | INV);
            if (rw_cur < rw_top) rw_top = rw_cur;
            if (rw_cur >= rw_top + 10) rw_top = rw_cur - 9;
            for (uint8_t i = 0; i < 10 && rw_top + i < nrules; i++) {
                uint8_t ri = rw_top + i;
                if (ri == rw_cur) { bar(1 + i); putc_at(0, 1 + i, C_RTRI | INV); }
                put(1, 1 + i, rule_name(ri), ri == rw_cur ? INV : 0);
            }
            if (rw_top > 0) putc_at(19, 1, C_UP);
            if (rw_top + 10 < nrules) putc_at(19, 10, C_DOWN);
            hline(11);
            /* statement */
            render_expr(rule_stmt(rw_cur), 0);
            {
                uint8_t r = 12, cx = 0;
                for (uint8_t i = 0; i < pbl && r < 16; i++) {
                    if (cx >= 20) { r++; cx = 1; if (r >= 16) break; }
                    scr[r][cx++] = pb[i];
                }
            }
            put(0, 16, "A:ok B:back SEL:doc", 0);
            if (can_flip) { put(0, 17, "LEFT/RIGHT: flip", 0); putc_at(17, 17, C_LARR); }
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { rw_cur = rw_cur ? rw_cur - 1 : nrules - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { rw_cur = rw_cur + 1 < nrules ? rw_cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if ((k & (J_LEFT | J_RIGHT)) && can_flip) { *rev ^= 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_SELECT) {
            if (rule_is_lemma[rw_cur] && lemmas[rule_idx[rw_cur]].doc != 0xFFFF) {
                show_text_id(lemmas[rule_idx[rw_cur]].doc, lemmas[rule_idx[rw_cur]].name, "A: back");
                wait_release();
            } else sfx(SFX_ERR);
            dirty = 1;
        }
        if (k & J_B) { sfx(SFX_MOVE); return 255; }
        if (k & J_A) { sfx(SFX_MOVE); return rw_cur; }
    }
}

/* ------------------------------------------------------------ term builder */
static uint8_t tb_tok[ML];
static uint8_t tb_n;
static int8_t tb_need;
#define PAL_MAX 26
static uint8_t pal[PAL_MAX];
static uint8_t npal;
static const char *pal_label(uint8_t t, char *b) {
    b[1] = 0;
    if (ISVAR(t)) { b[0] = t; return b; }
    if (t == T_ZERO) { b[0] = '0'; return b; }
    if (ISNUM(t)) { b[0] = '0' + (t - NUM0); return b; }
    switch (t) {
        case T_ADD: return "+"; case T_MUL: return "*"; case T_POW: return "^";
        case T_SUCC: return "S";
        case T_EQ: return "=";
        case T_NE: b[0] = C_NE; return b;
        case T_LE: b[0] = C_LE; return b;
    }
    return "?";
}
static uint8_t tb_complete(void) { return tb_n > 0 && tb_need == 0; }

/* mode 0: term, mode 1: proposition (relation first) */
uint8_t term_builder(const char *prompt, uint8_t mode, uint8_t *out) {
    uint8_t cur = 0, dirty = 1, i;
    char vs[MAXV], lb[3];
    uint8_t nv = goal_sorted_vars(vs);
    npal = 0;
    if (mode) { pal[npal++] = T_EQ; pal[npal++] = T_NE; pal[npal++] = T_LE; }
    for (i = 0; i < nv; i++) pal[npal++] = vs[i];
    pal[npal++] = T_ZERO;
    for (i = 1; i <= 9; i++) pal[npal++] = NUM0 + i;
    pal[npal++] = T_ADD; pal[npal++] = T_MUL; pal[npal++] = T_POW; pal[npal++] = T_SUCC;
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
            uint8_t isrel = (t == T_EQ || t == T_NE || t == T_LE);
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

/* ------------------------------------------------------------ occurrence picker */
static uint8_t occ_cur, occ_one;
/* pick an occurrence; UP/DOWN toggles 'every copy' / 'only this one' */
uint8_t pick_occurrence(const char *verb, uint8_t loc) {
    uint8_t dirty = 1;
    occ_cur = 0; occ_one = 0;
    wait_release();
    while (1) {
        if (dirty) {
            hl_loc = loc; rw_highlight(occ_cur, occ_one, hl_mask);
            draw_proof();
            hl_loc = 255;
            put(0, 14, verb, 0);
            put(4, 14, "spot", 0);
            put_num(9, 14, occ_cur + 1, 0);
            { uint8_t x = occ_cur + 1 >= 10 ? 11 : 10; put(x, 14, "/", 0); put_num(x + 1, 14, nocc, 0); }
            putc_at(0, 15, C_UP); putc_at(1, 15, C_DOWN);
            put(3, 15, occ_one ? "only this one" : "every copy", 0);
            putc_at(0, 16, C_LTRI); putc_at(1, 16, C_RTRI); put(3, 16, "move  A:rewrite", 0);
            put(0, 17, "B:back", 0);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_LEFT) { occ_cur = occ_cur ? occ_cur - 1 : nocc - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_RIGHT) { occ_cur = occ_cur + 1 < nocc ? occ_cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & (J_UP | J_DOWN)) { occ_one ^= 1; sfx(SFX_TYPE); dirty = 1; }
        if (k & J_B) { sfx(SFX_BACK); return 255; }
        if (k & J_A) return occ_cur;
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

/* run tactic t (index in tactic_names) */
uint8_t run_tactic(uint8_t t) {
    uint8_t r = E_FAIL, ri, loc, k, rev = 0;
    static uint8_t rw_rev;
    const char *name = tactic_names[t];
    err_msg = 0;
    switch (t) {
    case TAC_RFL: r = t_rfl(); break;
    case TAC_INTRO: r = t_intro(); break;
    case TAC_LEFT: r = t_left(0); break;
    case TAC_RIGHT: r = t_left(1); break;
    case TAC_TAUTO: r = t_tauto(); break;
    case TAC_TRIVIAL: r = t_trivial(); break;
    case TAC_DECIDE: r = t_decide(); break;
    case TAC_SIMP: case TAC_SIMP_ADD: r = t_simp(); break;
    case TAC_XYZZY: r = t_xyzzy(); break;
    case TAC_RW:
        rev = rw_rev;
        ri = choose_rule(name, 1, &rev);
        rw_rev = rev;
        if (ri == 255) { r = E_CANCEL; break; }
        loc = choose_loc();
        if (loc == 255) { r = E_CANCEL; break; }
        r = rw_prepare(ri, rev, loc);
        if (r) break;
        occ_one = 0;
        if (nocc == 1) k = 0;
        else { k = pick_occurrence(name, loc); if (k == 255) { r = E_CANCEL; break; } }
        r = rw_apply(k, occ_one);
        break;
    case TAC_EXACT:
        ri = choose_rule(name, 0, &rev);
        if (ri == 255) { r = E_CANCEL; break; }
        r = t_exact(ri); break;
    case TAC_APPLY:
        ri = choose_rule(name, 0, &rev);
        if (ri == 255) { r = E_CANCEL; break; }
        loc = choose_loc();
        if (loc == 255) { r = E_CANCEL; break; }
        r = t_apply(ri, loc); break;
    case TAC_SYMM:
        loc = choose_loc();
        if (loc == 255) { r = E_CANCEL; break; }
        r = t_symm(loc); break;
    case TAC_INDUCTION: {
        char v, gen = 0;
        nilist = goal_sorted_vars(ilist);
        if (!nilist) { err_msg = "no variables"; break; }
        k = choose_bottom("induction on?", nilist, char_item, 0);
        if (k == 255) { r = E_CANCEL; break; }
        v = ilist[k];
        /* generalizing: other variables */
        {
            uint8_t j = 0;
            char all[MAXV]; uint8_t na = goal_sorted_vars(all);
            for (uint8_t i = 0; i < na; i++) if (all[i] != v) ilist[j++] = all[i];
            nilist = j;
        }
        k = choose_bottom("generalizing?", nilist + 1, gen_item, 0);
        if (k == 255) { r = E_CANCEL; break; }
        if (k) gen = ilist[k - 1];
        r = t_induction(v, gen);
        break;
    }
    case TAC_CASES:
        nilist = goal_sorted_vars(ilist);
        k = choose_bottom("cases on?", st.g[0].nh + nilist, cases_item, 0);
        if (k == 255) { r = E_CANCEL; break; }
        r = t_cases(k); break;
    case TAC_USE: {
        static uint8_t term[ML];
        if (!term_builder("use", 0, term)) { r = E_CANCEL; break; }
        r = t_use(term); break;
    }
    case TAC_CONTRAPOSE:
        if (!st.g[0].nh) { err_msg = "no hypothesis"; break; }
        k = choose_bottom("contrapose which?", st.g[0].nh, hyp_item, 0);
        if (k == 255) { r = E_CANCEL; break; }
        r = t_contrapose(k); break;
    case TAC_HAVE:
        k = choose_bottom("have", 2, have_item, 0);
        if (k == 255) { r = E_CANCEL; break; }
        if (k == 0) {
            static uint8_t prop[ML];
            if (!term_builder("have h :", 1, prop)) { r = E_CANCEL; break; }
            r = t_have_prop(prop);
        } else {
            ri = choose_rule("have :=", 0, &rev);
            if (ri == 255) { r = E_CANCEL; break; }
            r = t_have_lemma(ri);
        }
        break;
    default: break;
    }
    return r;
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
        if (st.ng == 0) return 1;
        if (dirty) {
            draw_proof();
            if (msg) put(0, 14, msg, 0);
            put(0, 15, "SELECT:help", 0);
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
                    msg = 0; proof_steps++;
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
