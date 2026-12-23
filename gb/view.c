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
static uint16_t rowsum[12];                 /* what each row shows (a checksum; 0: unknown) */
static uint16_t drawn;                      /* rows drawn since vw_begin */

void vw_forget(void) BANKED { memset(rowsum, 0, sizeof(rowsum)); }
void vw_begin(uint8_t row, uint8_t rows) BANKED {
    uint8_t r, c, t = 0;
    if (rows > 12) rows = 12;
    if (vw_on == 1 && (row != vw_a || rows != vw_n)) vw_on = 2;     /* the region moves: blank until the next flush */
    vw_a = row; vw_n = rows; vw_want = 1; drawn = 0; nc = 0;
    for (r = 0; r < rows; r++) {
        if (r == 6) t = 0;
        for (c = 0; c < 20; c++) scr[row + r][c] = t++;
    }
}
uint8_t vw_width(const uint8_t *s, uint8_t n) BANKED {
    uint8_t w = 0;
    while (n--) w += vw_adv[*s++ & 0x7F];
    return w;
}
void vw_add(uint8_t x, const uint8_t *s, uint8_t n) BANKED {
    while (n-- && nc < MAXC) {
        uint8_t c = *s++, a = vw_adv[c & 0x7F];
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
void vw_row(uint8_t row) BANKED {
    uint16_t sum = 1;
    uint8_t i, j, x;
    for (i = 0; i < nc; i++) sum = (sum << 5) - sum + CH[i] + ((uint16_t)XP[i] << 8);
    if (!sum) sum = 1;
    drawn |= 1U << row;
    if (sum != rowsum[row]) {
        rowsum[row] = sum;
        memset(LB, 0, 168);
        vw_glyphs(CH, XP, nc, LB);
        for (i = 0; i < nc; i++) if (CH[i] & INV) {          /* light on dark, from one pixel before the glyph */
            uint8_t a = vw_adv[CH[i] & 0x7F];
            x = XP[i];
            if (x && !(i && (CH[i - 1] & INV))) { x--; a++; }
            while (a) {
                uint8_t *p = LB + (x & 0xF8), m = 0x80 >> (x & 7);
                uint8_t b = 0;
                while (a && m) { b |= m; m >>= 1; a--; x++; }
                for (j = 0; j < 8; j++) *p++ ^= b;
            }
        }
        blit((uint8_t *)0x8000 + (uint16_t)(row < 6 ? row : row - 6) * 320 + (row < 6 ? 0 : 1), LB);
    }
    nc = 0;
}
void vw_put(uint8_t row, uint8_t x, const uint8_t *s, uint8_t n) BANKED { vw_add(x, s, n); vw_row(row); }
void vw_end(void) BANKED { for (uint8_t r = 0; r < vw_n; r++) if (!((drawn >> r) & 1)) vw_row(r); }

/* how many of the n characters fit when the line starts at x0. Breaks after a space, a comma or an operator when
   there is one in the right half */
static uint8_t fit(const uint8_t *s, uint8_t n, uint8_t x0) {
    uint8_t i, x = x0, best = 0;
    for (i = 0; i < n; i++) {
        uint8_t c = s[i] & 0x7F, a = vw_adv[c];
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
uint8_t nvl, view_scroll;
static uint8_t goal_row;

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
/* the steps so far, below the context: as many of the latest ones as fit */
static void steps_view(void) {
    uint8_t *b = LB, n, i, last = proof_steps, first;
    uint16_t room;
    const char *p;
    if (!last || nvl + 2 > VL) return;
    memset(b, C_HLINE, 20); lines(b, 20);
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
        if (i + 1 >= 100) b[n++] = '0' + (i + 1) / 100;
        if (i + 1 >= 10) b[n++] = '0' + (i + 1) / 10 % 10;
        b[n++] = '0' + (i + 1) % 10; b[n++] = ' ';
        while (*p && n < SL_W + 4) b[n++] = *p++;
        lines(b, n);
    }
    DISABLE_RAM;
}
void build_state_view(void) BANKED {
    Goal *g = &st.g[0];
    uint8_t *b = LB, n, i;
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
    steps_view();
}
void draw_state_area(void) BANKED {
    uint8_t r, top;
    if (view_scroll == AUTO_SCROLL) {      /* after a step: the newest step at the bottom, but keep the goal in view */
        view_scroll = nvl > VIEW_ROWS ? nvl - VIEW_ROWS : 0;
        if (view_scroll > goal_row) view_scroll = goal_row;
    }
    if (view_scroll + VIEW_ROWS > nvl) view_scroll = nvl > VIEW_ROWS ? nvl - VIEW_ROWS : 0;
    top = view_scroll;
    vw_begin(1, VIEW_ROWS);
    for (r = 0; r < VIEW_ROWS && top + r < nvl; r++) {
        uint16_t o = V->off[top + r];
        uint8_t n = V->off[top + r + 1] - o, *p = V->t + o;
        if (n > 1 && p[0] == ' ' && p[1] == ' ') vw_put(r, X1, p + 2, n - 2);
        else vw_put(r, p[0] == C_HLINE ? 0 : X0, p, n);
    }
    vw_end();
}
/* the dividing line under the view, with arrows at its right end when there is more above or below */
void view_rule(void) BANKED {
    hline(13);
    if (view_scroll) scr[13][17] = C_UP;
    if (view_scroll + VIEW_ROWS < nvl) scr[13][18] = C_DOWN;
}
