#pragma bank 55
/* Proportional text and the proof view.
   The font's letters are 6 pixels wide in 8-pixel cells. Here every glyph takes only the room it needs, and a space
   is 4 pixels, so formulas get about a third more on a line. A region of up to 12 text rows is a bitmap in the 120
   tiles at 0x8000 (six rows per bit plane); common.c switches to it with raster interrupts (vw_on). */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "engine.h"
#include "data.h"
#include "modemem.h"
#include "view.h"

/* from vwf.h (gen_vwf.py): pixels to advance per character */
#include "vwf.h"

/* work space: the tauto atoms, idle whenever something is drawn */
#define LB ((uint8_t *)MM.p.atoms)          /* the row being drawn: 21 columns of 8 bytes */
#define CH (LB + 168)                       /* its characters */
#define XP (CH + 80)                        /* and their x positions */
#define MAXC 80
static uint8_t nc;
static uint16_t rowsum[17];                 /* what each row shows (a checksum; 0: unknown) */
static uint32_t drawn;                      /* rows drawn since vw_begin */
uint8_t vw_last, vw_big;
static uint8_t vw_small;                    /* 1 before vw_begin: the small font whatever the settings say */
/* the font: the normal one on lines of 8 pixels, or the small one on lines of 7 */
static uint8_t small;
static const uint8_t *adv = vw_adv;
static void pick_font(void) {
    uint8_t s = vw_small || ((opts & OPT_SMALL) && !vw_big);
    if (s == small) return;
    small = s; adv = s ? vw_adv6 : vw_adv;
    vw_forget();
}

void vw_forget(void) BANKED { memset(rowsum, 0, sizeof(rowsum)); }
void vw_begin(uint8_t row, uint8_t rows) BANKED {
    uint8_t r, c, t = 0;
    if (rows > 12) rows = 12;
    pick_font(); vw_big = vw_small = 0;
    vw_last = (small ? (uint8_t)(rows * 8 - 2) / 7 : rows) - 1;
    vw_a = row; vw_n = rows; vw_want = 1; drawn = 0; nc = 0;
    vw_hide();                                      /* if the region moves: blank until the next flush */
    for (r = 0; r < rows; r++) {
        if (r == 6) t = 0;
        for (c = 0; c < 20; c++) scr[row + r][c] = t++;
    }
}
uint8_t vw_width(const uint8_t *s, uint8_t n) BANKED {
    uint8_t w = 0, a;
    while (n--) { a = adv[*s++ & 0x7F]; if (w > 255 - a) return 255; w += a; }       /* (one title is 285 pixels wide) */
    return w;
}
/* n characters (13 at most) drawn anywhere: into columns of 8 bytes at line, in the font of the settings */
void vw_text(const uint8_t *s, uint8_t n, uint8_t *line) BANKED {
    uint8_t x[13], i, w = 0;
    pick_font();
    for (i = 0; i < n; i++) { x[i] = w; w += adv[s[i] & 0x7F]; }
    if (small) vw_glyphs6(s, x, n, line + 1); else vw_glyphs(s, x, n, line);
}
void vw_add(uint8_t x, const uint8_t *s, uint8_t n) BANKED {
    while (n-- && nc < MAXC) {
        uint8_t c = *s++, a = adv[c & 0x7F];
        if (x + a > VW_W + 1 || x + a < x) break;
        CH[nc] = c; XP[nc] = x; nc++;
        x += a;
    }
}
/* copy the line buffer to one bit plane of a row of tiles: every second byte, when the screen lets us */
static void blit(uint8_t *vram, const uint8_t *src) __naked {
    vram; src;
__asm
    ld h, d
    ld l, e
    ld d, b
    ld e, c
    ld b, #80
1$:
    ldh a, (_STAT_REG)
    and a, #0x02
    jr NZ, 1$
    ld a, (de)
    ld (hl+), a
    inc hl
    inc de
    ld a, (de)
    ld (hl+), a
    inc hl
    inc de
    dec b
    jr NZ, 1$
    ret
__endasm;
}
/* one scan line of the small font: one byte into each of 20 tiles */
static void blit1(uint8_t *vram, const uint8_t *src) __naked {
    vram; src;
__asm
    ld h, d
    ld l, e
    ld d, #20
2$:
    ldh a, (_STAT_REG)
    and a, #0x02
    jr NZ, 2$
    ld a, (bc)
    ld (hl), a
    ld a, l
    add a, #16
    ld l, a
    jr NC, 3$
    inc h
3$:
    ld a, c
    add a, #8
    ld c, a
    jr NC, 4$
    inc b
4$:
    dec d
    jr NZ, 2$
    ret
__endasm;
}
void vw_row(uint8_t row) BANKED {
    uint16_t sum = 1;
    uint8_t i, j, x;
    for (i = 0; i < nc; i++) sum = (sum << 5) - sum + CH[i] + ((uint16_t)XP[i] << 8);
    if (!sum) sum = 1;
    drawn |= 1UL << row;
    if (sum != rowsum[row]) {
        rowsum[row] = sum;
        memset(LB, 0, 168);
        if (small) vw_glyphs6(CH, XP, nc, LB); else vw_glyphs(CH, XP, nc, LB);
        for (i = 0; i < nc; i++) if (CH[i] & INV) {          /* light on dark, from one pixel before the glyph */
            uint8_t a = adv[CH[i] & 0x7F];
            x = XP[i];
            if (x && !(i && (CH[i - 1] & INV))) { x--; a++; }
            while (a) {
                uint8_t *p = LB + (x & 0xF8), m = 0x80 >> (x & 7);
                uint8_t b = 0;
                while (a && m) { b |= m; m >>= 1; a--; x++; }
                for (j = small ? 7 : 8; j; j--) *p++ ^= b;
            }
        }
        /* small lines begin two pixels down; what is left below the last one is a blank line that ends in these two */
        if (small) for (j = 0, x = row * 7 + 2; j < (row > vw_last ? 8 : 7); j++, x++) {
            if (x == vw_n * 8) x = 0;
            if (row > vw_last && x == 2) break;
            uint8_t y = x < 48 ? x : x - 48;
            blit1((uint8_t *)0x8000 + (uint16_t)(y >> 3) * 320 + (y & 7) * 2 + (x < 48 ? 0 : 1), LB + j);
        } else blit((uint8_t *)0x8000 + (uint16_t)(row < 6 ? row : row - 6) * 320 + (row < 6 ? 0 : 1), LB);
    }
    nc = 0;
}
void vw_put(uint8_t row, uint8_t x, const uint8_t *s, uint8_t n) BANKED { vw_add(x, s, n); vw_row(row); }
void vw_end(void) BANKED { 
    uint8_t n = vw_last + (small ? 2 : 1);
    for (uint8_t r = 0; r < n; r++) if (!((drawn >> r) & 1)) vw_row(r);
}

/* how many of the n characters fit when the line starts at x0. Breaks after a space, a comma or an operator when
   there is one in the right half */
static uint8_t fit(const uint8_t *s, uint8_t n, uint8_t x0) {
    uint8_t i, x = x0, best = 0;
    for (i = 0; i < n; i++) {
        uint8_t c = s[i] & 0x7F, a = adv[c];
        if (x + a > VW_W + 1 && c != ' ') return best ? best : i;
        x += a;
        if (x > 80 && (c == ' ' || c == ',' || c == '=' || c == '+' || c == '*' || c == C_NE || c == C_LE)) best = i + 1;
    }
    return n;
}
#define X0 1          /* left margin, so that a highlighted first letter keeps its edge */
#define X1 11         /* continuation lines */
uint8_t vw_wrap(uint8_t row, uint8_t last, const uint8_t *s, uint8_t n) BANKED {
    uint8_t x = X0, k;
    while (n && row <= last) {
        k = fit(s, n, x);
        vw_put(row++, x, s, k);
        s += k; n -= k; x = X1;
    }
    return row;
}

/* ------------------------------------------------------------ the proof view */
#define V ((ViewText *)MM.p.vlines)
uint8_t nvl, view_scroll, step_scroll, view_foc;      /* lines; the first one shown of the context, and of the steps; 1: the pad scrolls the steps */
static uint8_t ctx_only, ctx_top;                       /* a builder shows the context alone; its first line there */
static uint8_t goal_row, nctx, ctx_r, step_r;           /* lines of the context, and how many rows each window has */

/* add n characters as lines; the second and later lines start with two spaces */
static void lines(const uint8_t *s, uint8_t n) {
    uint8_t x = X0, k, cont = 0;
    uint16_t o = V->off[nvl];
    while (nvl < VL) {
        k = fit(s, n, x);
        if (o + k + 2 > sizeof(V->t)) return;
        if (cont) { V->t[o++] = ' '; V->t[o++] = ' '; }
        memcpy(V->t + o, s, k); o += k;
        V->off[++nvl] = o;
        s += k; n -= k;
        if (!n) return;
        x = X1; cont = 1;
    }
}
/* the steps so far, after the context: as many of the latest ones as fit */
static void steps_view(void) {
    uint8_t *b = LB, n, i, last = proof_steps, first;
    uint16_t room;
    const char *p;
    if (!last || nvl + 2 > VL) return;
    room = sizeof(V->t) - V->off[nvl];
    first = last > SL_N ? last - SL_N : 0;
    if (last - first > VL - nvl) first = last - (VL - nvl);
    ENABLE_RAM; SWITCH_RAM(0);
    for (i = last; i > first; i--) {            /* walk back while they fit (a step may take two lines) */
        uint8_t l = strlen(SLOG + (uint16_t)((i - 1) % SL_N) * SL_W) + 6;
        if (l > room) break;
        room -= l;
    }
    for (; i < last && nvl < VL; i++) {
        p = SLOG + (uint16_t)(i % SL_N) * SL_W;
        n = 0;
        while (*p && n < SL_W) b[n++] = *p++;
        lines(b, n);
    }
    DISABLE_RAM;
}
void build_state_view(void) BANKED {
    Goal *g = &st.g[0];
    uint8_t *b = LB, n, i;
    pick_font();
    nvl = 0; V->off[0] = 0;
    if (g->nv) {
        char vs[MAXV];
        uint8_t k = goal_sorted_vars(vs);
        for (i = 0, n = 0; i < k; i++) { b[n++] = vs[i]; b[n++] = ' '; }
        b[n++] = ':'; b[n++] = ' '; b[n++] = C_NAT;
        lines(b, n);
    }
    for (i = 0; i < g->nh; i++) {
        n = strlen(g->h[i].name);
        memcpy(b, g->h[i].name, n); b[n++] = ' '; b[n++] = ':'; b[n++] = ' ';
        n += render_to(g->h[i].e, b + n, 160);
        lines(b, n);
    }
    b[0] = C_TURN; b[1] = ' ';
    n = 2 + render_to(g->t, b + 2, 160);
    goal_row = nvl;
    lines(b, n);
    nctx = nvl;
    steps_view();
}
/* The view has two windows, the context (variables, hypotheses, goal) and below a line the steps. If they do not fit together, up to
   seven rows of context (eight small ones) are shown whole and the steps get the rest, but at least four */
static void layout(void) {
    uint8_t s = nvl - nctx, n = small ? 13 : 12, few = 4;
    step_r = 0; ctx_r = nctx < n ? nctx : n;
    if (!s) return;
    if (nctx + s >= n && nctx > n - 1 - few) ctx_r = s < few ? n - 1 - s : n - 1 - few;
    step_r = n - 1 - ctx_r;
    if (step_r > s) step_r = s;
}
#define CTX_MOVES (nctx > ctx_r)
#define STEPS_MOVE (nvl - nctx > step_r)
static void rows(uint8_t r, uint8_t n, uint8_t from) {
    for (; n; n--, r++, from++) {
        uint16_t o = V->off[from];
        uint8_t c = V->off[from + 1] - o, *p = V->t + o;
        if (c > 1 && p[0] == ' ' && p[1] == ' ') vw_put(r, X1, p + 2, c - 2);
        else vw_put(r, X0, p, c);
    }
}
/* the ends of the rule under a window: arrows where there is more, and, if both windows move, which one the pad moves */
static void marks(uint8_t *m, uint8_t steps) {
    uint8_t up = steps ? step_scroll : view_scroll, more = steps ? nvl - nctx > step_scroll + step_r : nctx > view_scroll + ctx_r;
    m[0] = CTX_MOVES && STEPS_MOVE && view_foc == steps ? C_RTRI : C_HLINE;
    m[1] = up ? C_UP : C_HLINE; m[2] = more ? C_DOWN : C_HLINE;
}
void draw_state_area(void) BANKED {
    uint8_t s = nvl - nctx;
    layout();
    if (view_scroll == AUTO_SCROLL) {      /* after a step: the goal, and the newest steps */
        view_scroll = nctx - ctx_r; if (view_scroll > goal_row) view_scroll = goal_row;
        step_scroll = s - step_r; view_foc = 0;
    }
    if (view_scroll > nctx - ctx_r) view_scroll = nctx - ctx_r;
    if (step_scroll > s - step_r) step_scroll = s - step_r;
    ctx_only = 0;
    vw_begin(1, VIEW_ROWS);
    rows(0, ctx_r, view_scroll);
    if (step_r) {
        uint8_t b[20], m[3], i;
        memset(b, C_HLINE, 20); marks(m, 0);
        vw_add(0, b, 17);
        for (i = 0; i < 3; i++) vw_add(136 + i * 8, m + i, 1);
        vw_row(ctx_r);
        rows(ctx_r + 1, step_r, nctx + step_scroll);
    }
    vw_end();
}
/* under what a builder shows: a line and the context, from row r of its region on. k: UP or DOWN scroll it, CTX_BUILT: its lines
   are there already */
void view_ctx(uint8_t r, uint8_t k) BANKED {
    uint8_t b[20], n, m = vw_last - r;
    if (r >= vw_last) return;
    if (!(k & CTX_BUILT)) build_state_view();
    n = nctx < m ? nctx : m;
    ctx_only = 1;
    if (k & J_UP) { if (ctx_top) ctx_top--; }
    else if (k & J_DOWN) ctx_top++;
    else { ctx_top = nctx - n; if (ctx_top > goal_row) ctx_top = goal_row; }         /* the goal in view */
    if (ctx_top > nctx - n) ctx_top = nctx - n;
    memset(b, C_HLINE, 20);
    vw_add(0, b, 17);
    b[1] = ctx_top ? C_UP : C_HLINE; b[2] = ctx_top + n < nctx ? C_DOWN : C_HLINE;
    for (m = 0; m < 3; m++) vw_add(136 + m * 8, b + m, 1);
    vw_row(r);
    rows(r + 1, n, ctx_top);
}
/* the dividing line under the view, with the marks of the lower window */
void view_rule(void) BANKED {
    hline(13);
    if (ctx_only) return;
    marks(&scr[13][17], step_r != 0);
}
/* the pad: up and down scroll the context, or the steps if only they move; left and right change windows if both do */
void view_keys(uint8_t k) BANKED {
    uint8_t *p = &view_scroll, n = nctx - ctx_r;
    if (!CTX_MOVES || !STEPS_MOVE) view_foc = !CTX_MOVES;
    else if (k & (J_LEFT | J_RIGHT)) { view_foc ^= 1; sfx(SFX_MOVE); }
    if (view_foc) { p = &step_scroll; n = nvl - nctx - step_r; }
    if ((k & J_UP) && *p) (*p)--;
    if ((k & J_DOWN) && *p < n) (*p)++;
}

/* ------------------------------------------------------------ pages of text in the small font */
#include "npc.h"
uint8_t page_key;
/* A line that begins with C_CODE is a line of a real Lean listing: the spaces after it count, and what does not fit into one line goes
   on further in. Such a line is not parted between two pages */
static uint8_t only_code, cut_off;       /* stop behind the listing; the text goes on behind the buffer */
static uint16_t flow(const char *s, uint16_t n, uint8_t who, uint8_t draw) {
    uint16_t i = 0, from, end, k, start = 0;
    uint8_t r = 0, x, w, c, m, l, fast = SKIP, in = 0;
    while (i < n && r <= vw_last) {
        c = s[i];
        if (c == C_PARA) { if (only_code) return i; in = 0; i++; if (r) r++; continue; }
        if (c == C_NL) { in = 0; i++; r++; continue; }
        x = who != 255 && r < 5 ? 42 : X0;               /* beside the portrait */
        if (c == C_CODE) { start = i++; while (i < n && s[i] == ' ') { x += 5; i++; } in = x + 9; }
        else if (c == ' ') { i++; continue; }
        else if (in) x = in;
        for (from = k = i, end = 0, w = x; ; k++) {
            if (k == n) { end = n; break; }
            c = s[k];
            if (c == C_PARA || c == C_NL || c == C_CODE) { end = k; break; }
            if (w + adv[c & 0x7F] > VW_W + 1 && c != ' ') break;
            w += adv[c & 0x7F];
            if (c == ' ') end = k; else if ((c == '_' || c == ',') && !end) end = 0;
        }
        if (k == n && cut_off) { if (in && start) i = start; break; }     /* the text goes on behind the buffer */
        if (!end) end = k;                               /* a word longer than the line */
        if (in && start && end < n && r == vw_last) {    /* the last row, and the line goes on: all of it on the next page */
            for (k = end; k < n && s[k] == ' '; k++) ;
            if (k < n && s[k] != C_CODE && s[k] != C_PARA) return start;
        }
        l = end - from;
        if (draw) {
            if (who != 255 && !fast) for (m = 3; m < l && !fast; m += 3) {
                vw_put(r, x, (const uint8_t *)s + from, m);
                talk_pitch = npc_pitch(who) + ((s[from + m] & 7) << 3);
                if (m & 1) sfx(SFX_TALK);
                page_key = getkey() & (J_A | J_B | J_START | J_SELECT | J_DOWN);
                fast = page_key != 0;
            }
            vw_put(r, x, (const uint8_t *)s + from, l);
        }
        i = end; r++;
        if (i < n && s[i] == C_NL) i++;
    }
    if (draw) vw_end();
    return i;
}
uint16_t vw_page(const char *s, uint16_t n, uint8_t who, uint8_t draw) BANKED {
    vw_begin(3, 12);
    page_key = 0; only_code = 0; cut_off = n == PAGE_MAX;
    if (draw && who != 255) { vw_end(); flush(); if (draw == 2) face_show(who, 3); wait_release(); }
    return flow(s, n, who, draw);
}
/* with the normal font: the listing at s in the small font, from this row of the screen on */
uint16_t vw_code(const char *s, uint16_t n, uint8_t row, uint8_t more, uint8_t draw) BANKED {
    vw_small = 1;
    vw_begin(row, 17 - row);
    only_code = 1; cut_off = more;
    return flow(s, n, 255, draw);
}
