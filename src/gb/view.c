#pragma bank 55
/* Proportional text and the proof view.
   The font's letters are 6 pixels wide in 8-pixel cells. Here every glyph takes only the room it needs, and a space
   is 4 pixels, so formulas get about a third more on a line. A region of up to 12 text rows is a bitmap in the
   tiles at 0x8000; common.c switches to it with raster interrupts (vw_tab).
   With one shade (vw_want 1) it takes 120 tiles, six rows per bit plane. With two (2: the proof, unless the settings say no) every row has
   tiles of its own, 240 of them, and the inverse font has to go: rows that are mostly inverse are then written with the normal font and inverted by
   their palette, and what inverse letters are left (or, in such a row, normal ones) get one of the last 16 tiles each.
   Pages of text in the normal font are the third case (3): letters with bit 7 are grey, from a grey font in the place of the inverse one; the title and the last
   row are inverted by their palette, and a listing of up to six rows may stand below, in two shades. */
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
#define CO (XP + 80)                        /* and their shades: 0 black, 1 grey */
#define MAXC 80
#define LG (MM.p.abuf)                      /* the row's grey letters, like LB */
uint8_t vw_nc;
uint16_t rowsum[17];                 /* what each row shows (a checksum; 0: unknown) */
uint32_t vw_drawn;                      /* rows drawn since vw_begin */
uint8_t vw_last, vw_big, vw_plain;
uint8_t vw_col;                         /* the shade for vw_add */
uint8_t vw_paged;                       /* it is a text: bit 7 of a letter is its shade (else it is inverse) */
uint8_t vw_small;                    /* 1 before vw_begin: the small font whatever the settings say */
/* the font: the normal one on lines of 8 pixels, or the small one on lines of 7 */
uint8_t vw_is_small;
static const uint8_t *adv = vw_adv;
void vw_font(void) BANKED {
    uint8_t s = vw_small || ((opts & OPT_SMALL) && !vw_big);
    if (s == vw_is_small) return;
    vw_is_small = s; adv = s ? vw_adv6 : vw_adv;
    vw_forget();
}

void vw_forget(void) BANKED { memset(rowsum, 0, sizeof(rowsum)); }

uint8_t vw_width(const uint8_t *s, uint8_t n) BANKED {
    uint8_t w = 0, a;
    while (n--) { a = adv[*s++ & 0x7F]; if (w > 255 - a) return 255; w += a; }       /* (one title is 285 pixels wide) */
    return w;
}
/* n characters (13 at most) drawn anywhere: into columns of 8 bytes at line, in the font of the settings */
void vw_text(const uint8_t *s, uint8_t n, uint8_t *line) BANKED {
    uint8_t x[13], i, w = 0;
    vw_font();
    for (i = 0; i < n; i++) { x[i] = w; w += adv[s[i] & 0x7F]; }
    if (vw_is_small) vw_glyphs6(s, x, n, line + 1); else vw_glyphs(s, x, n, line);
}
void vw_add(uint8_t x, const uint8_t *s, uint8_t n) BANKED {
    while (n-- && vw_nc < MAXC) {
        uint8_t c = *s++, a = adv[c & 0x7F], g = vw_col;
        if (x + a > VW_W + 1 || x + a < x) break;
        if (vw_paged) { g = c & 0x80; c &= 0x7F; }
        CH[vw_nc] = c; XP[vw_nc] = x; CO[vw_nc] = g && !(c & INV); vw_nc++;
        x += a;
    }
}
/* copy the line buffer to one bit plane of a row of tiles: every second byte, when the screen lets us. One byte for every look at STAT: an interrupt
   may come in between, and what is left of the time after it is enough for one only (a second write was lost now and then) */
static void blit(uint8_t *vram, const uint8_t *src) __naked {
    vram; src;
__asm
    ld h, d
    ld l, e
    ld d, b
    ld e, c
    ld b, #160
1$:
    ldh a, (_STAT_REG)
    and a, #0x02
    jr NZ, 1$
    ld a, (de)
    ld (hl+), a
    inc hl
    inc de
    dec b
    jr NZ, 1$
    ret
__endasm;
}
/* both bit planes: grey is colour 1, black colour 2 (VR_TWO) */
static void blit2(uint8_t *vram, const uint8_t *black, const uint8_t *grey) __naked {
    vram; black; grey;
__asm
    ldhl sp, #2
    ld a, (hl+)
    ld h, (hl)
    ld l, a
    push hl
    ld h, d
    ld l, e
    pop de
    ld a, #20
1$:
    push af
    .rept 8
    ldh a, (_STAT_REG)
    and a, #0x02
    jr NZ, .-4
    ld a, (de)
    ld (hl+), a
    inc de
    ldh a, (_STAT_REG)
    and a, #0x02
    jr NZ, .-4
    ld a, (bc)
    ld (hl+), a
    inc bc
    .endm
    pop af
    dec a
    jp NZ, 1$
    pop hl
    pop af
    jp (hl)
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
    uint8_t i, j, x, two = vw_want >= 2;
    for (i = 0; i < vw_nc; i++) sum = (sum << 5) - sum + CH[i] + ((uint16_t)(XP[i] ^ (CO[i] ? 0x55 : 0)) << 8);
    if (!sum) sum = 1;
    vw_drawn |= 1UL << row;
    if (sum != rowsum[row]) {
        rowsum[row] = sum;
        memset(LB, 0, 168);
        if (two) memset(LG, 0, 168);
        for (i = 0; i < vw_nc; i = j) {                         /* runs of one shade */
            uint8_t *to = two && CO[i] ? LG : LB;
            for (j = i + 1; j < vw_nc && CO[j] == CO[i]; j++) ;
            if (vw_is_small) vw_glyphs6(CH + i, XP + i, j - i, to); else vw_glyphs(CH + i, XP + i, j - i, to);
        }
        for (i = 0; i < vw_nc; i++) if (CH[i] & INV) {          /* light on dark, from one pixel before the glyph */
            uint8_t a = adv[CH[i] & 0x7F];
            x = XP[i];
            if (x && !(i && (CH[i - 1] & INV))) { x--; a++; }
            while (a) {
                uint8_t *p = LB + (x & 0xF8), m = 0x80 >> (x & 7);
                uint8_t b = 0;
                while (a && m) { b |= m; m >>= 1; a--; x++; }
                for (j = vw_is_small ? 7 : 8; j; j--) *p++ ^= b;
            }
        }
        /* small lines begin two pixels down; what is left below the last one is a blank line that ends in these two */
        if (vw_is_small) for (j = 0, x = row * 7 + 2; j < (row > vw_last ? 8 : 7); j++, x++) {
            if (x == vw_n * 8) x = 0;
            if (row > vw_last && x == 2) break;
            if (two) {
                uint8_t *v = (uint8_t *)0x8000 + (uint16_t)(x >> 3) * 320 + (x & 7) * 2;
                blit1(v, LG + j); blit1(v + 1, LB + j);
                continue;
            }
            uint8_t y = x < 48 ? x : x - 48;
            blit1((uint8_t *)0x8000 + (uint16_t)(y >> 3) * 320 + (y & 7) * 2 + (x < 48 ? 0 : 1), LB + j);
        } else if (two) blit2((uint8_t *)0x8000 + (uint16_t)row * 320, LB, LG);
        else blit((uint8_t *)0x8000 + (uint16_t)(row < 6 ? row : row - 6) * 320 + (row < 6 ? 0 : 1), LB);
    }
    vw_nc = 0;
}
void vw_put(uint8_t row, uint8_t x, const uint8_t *s, uint8_t n) BANKED { vw_add(x, s, n); vw_row(row); }
void vw_end(void) BANKED { 
    uint8_t n = vw_last + (vw_is_small ? 2 : 1);
    for (uint8_t r = 0; r < n; r++) if (!((vw_drawn >> r) & 1)) vw_row(r);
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
static uint8_t ind;                                     /* how far the lines are indented */
#define IND_W 8                                         /* pixels */
static void lines(const uint8_t *s, uint8_t n) {
    uint8_t x = X0 + ind * IND_W, k, cont = 0;
    uint16_t o = V->off[nvl];
    while (nvl < VL) {
        k = fit(s, n, x);
        if (o + k + 3 > sizeof(V->t)) return;
        if (ind) V->t[o++] = 0x80 + ind;
        if (cont) { V->t[o++] = ' '; V->t[o++] = ' '; }
        memcpy(V->t + o, s, k); o += k;
        V->off[++nvl] = o;
        s += k; n -= k;
        if (!n) return;
        x = X1 + ind * IND_W; cont = 1;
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
    ENABLE_RAM; SWITCH_RAM(LOG_BANK);
    for (i = last; i > first; i--) {            /* walk back while they fit (a step may take two lines) */
        uint8_t l = strlen(LOG_AT(i - 1)) + 9;
        if (l > room) break;
        room -= l;
    }
    for (; i < last && nvl < VL; i++) {
        p = LOG_AT(i);
        for (n = p[SL_W + 1], ind = 0; n; n >>= 1) ind += n & 1;
        n = 0;
        while (*p && n < SL_W) b[n++] = *p++;
        lines(b, n);
    }
    ind = 0;
    DISABLE_RAM;
}
void build_state_view(void) BANKED {
    Goal *g = &st.g[0];
    uint8_t *b = LB, n, i;
    vw_font();
    nvl = 0; V->off[0] = 0;
    if (!st.ng) { static const char none[] = "No goals"; memcpy(b, none, 8); lines(b, 8); goal_row = 0; nctx = nvl; steps_view(); return; }     /* (what apply? would leave) */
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
    uint8_t s = nvl - nctx, n = vw_is_small ? 13 : 12, few = 4;
    step_r = 0; ctx_r = nctx < n ? nctx : n;
    if (!s) return;
    if (nctx + s >= n && nctx > n - 1 - few) ctx_r = s < few ? n - 1 - s : n - 1 - few;
    step_r = n - 1 - ctx_r;
    if (step_r > s) step_r = s;
}
#define CTX_MOVES (nctx > ctx_r)
#define STEPS_MOVE (nvl - nctx > step_r)
/* Syntax highlighting: black are the names, the goal and the tactics; grey what the hypotheses say and what a tactic is given */
static void piece(uint8_t *x, const uint8_t *s, uint8_t n, uint8_t grey) { vw_col = grey; vw_add(*x, s, n); vw_col = 0; *x += vw_width(s, n); }
static uint8_t is_word(const uint8_t *s, uint8_t n, char a, char b, char c, char d) {      /* " at " or " with ": the words between the inputs */
    if (n < 4 || s[0] != ' ' || s[1] != a || s[2] != b) return 0;
    if (!c) return s[3] == ' ' ? 4 : 0;
    return n > 5 && s[3] == c && s[4] == d && s[5] == ' ' ? 6 : 0;
}
static void rows(uint8_t r, uint8_t n, uint8_t from) {
    for (; n; n--, r++, from++) {
        uint16_t o = V->off[from];
        uint8_t c = V->off[from + 1] - o, *p = V->t + o, x = X0, k = 0, w, stmt = from < nctx;
        if (c && (*p & 0x80)) { x += (*p & 7) * IND_W; p++; c--; }
        if (c > 1 && p[0] == ' ' && p[1] == ' ') { x += X1 - X0; p += 2; c -= 2; }
        else for (; k < c && p[k] != (stmt ? ':' : ' '); k++) ;               /* the names, or the tactic */
        if (k == 6 && !stmt && !memcmp(p, "repeat", 6)) while (++k < c && p[k] != ' ') ;             /* repeat and what it repeats belong together */
        if (stmt && from >= goal_row) k = c;
        piece(&x, p, k, 0);
        for (p += k, c -= k; c; p += k, c -= k) {
            for (k = w = 0; k < c; k++) if (!stmt && ((w = is_word(p + k, c - k, 'a', 't', 0, 0)) || (w = is_word(p + k, c - k, 'w', 'i', 't', 'h')))) break;
            piece(&x, p, k, 1);
            if (w) { piece(&x, p + k, w, 0); k += w; }
        }
        vw_row(r);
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

