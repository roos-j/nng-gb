#pragma bank 27
/* The score of a proof, 1 to 100, its coins, and the screen that shows them.
   Up to 50 points are for the steps (par / steps, never more than all) and up to 50 for the style marks; without style marks the steps count
   100. A proof with claude gets a quarter of its points for the steps. The screen is drawn pixel by pixel into the font's tiles: every cell that shows something gets a tile of its own (cell). The text is
   in scr as well, where the tests read it (res_on). */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "draft.h"
#include "npc.h"
#include "modemem.h"
#include "vwf.h"

extern uint32_t last_feat;     /* main.c: style features of the winning proof */
extern uint8_t last_blame;     /* and the automation in it */
extern const uint8_t digit_px[10][69];       /* digits.c */
#define DIGIT_BANK 13
#include "digit_w.h"
void text_mode_b(void) BANKED;
uint16_t text_len(uint16_t id);
uint8_t res_on;                /* this screen is up */

/* ------------------------------------------------------------ scores */
uint8_t avg_score(const Save *s, uint8_t w) BANKED {
    uint8_t i = w < NWORLDS ? worlds[w].first : 0, n = w < NWORLDS ? worlds[w].count : NLEVELS, k;
    uint16_t c = 0;
    for (k = n; k; k--) c += s->done[i++];
    return c / n;
}
/* ------------------------------------------------------------ the canvas */
#define CELL MM.p.scratch                               /* 18 x 20: the tile each cell shows */
#define USED (CELL + 360)                               /* 256: this tile is taken */
#define LN (CELL + 616)                                 /* a line of text: 22 columns of 8 bytes */
#define BN (CELL + 800)                                 /* the big number: 7 columns of 24 bytes */
#define LINE(k) ((char *)CELL + 968 + (uint16_t)(k) * 40)         /* the lines at the bottom */
#define PX (CELL + 1128)                                /* a digit, 69 bytes */
#define SPARE ((uint8_t *)MM.p.vlines)                    /* 21 tiles for the big number's next value */
#define BLANK ' '
static uint8_t *cell_at(uint8_t c, uint8_t r) { return CELL + (uint16_t)r * 20 + c; }
static uint8_t lowest;                                  /* below it no tile is free */
static uint8_t alloc(uint8_t c, uint8_t r) {
    uint8_t t = lowest;
    while (USED[t]) if (!++t) return BLANK;             /* (none left: this cell stays empty) */
    USED[t] = 1; lowest = t; *cell_at(c, r) = t;
    return t;
}
/* what a tile holds (get_bkg_data would go to bank 0, which is full) */
static void peek(uint8_t t, uint8_t *b) {
    const uint8_t *v = (const uint8_t *)((t & 0x80 ? 0x8000 : 0x9000) + ((uint16_t)t << 4));
    for (uint8_t k = 16; k; k--) { while (STAT_REG & 2) ; *b++ = *v++; }
}
/* eight lines of eight pixels, black, on top of what the cell shows, or in place of it */
static void cell(uint8_t c, uint8_t r, const uint8_t *px, uint8_t put_) {
    uint8_t b[16], k, t = *cell_at(c, r), fresh = t == BLANK;
    if (fresh) { t = alloc(c, r); if (t == BLANK) return; }
    if (fresh || put_) memset(b, 0, 16); else peek(t, b);
    for (k = 0; k < 16; k += 2) { b[k] |= *px; b[k + 1] |= *px++; }
    set_bkg_data(t, 1, b);
    if (fresh) set_bkg_tile_xy(c, r, t);
}
static uint8_t width(const char *s) { uint8_t w = 0; while (*s) w += vw_adv[(uint8_t)*s++ & 0x7F]; return w; }
static void line_of(uint8_t x, const char *s) {
    uint8_t c[1], p[1];
    memset(LN, 0, 176);
    for (; *s; s++) { c[0] = *s; p[0] = x; if (x > 156) break; vw_glyphs(c, p, 1, LN); x += vw_adv[(uint8_t)*s & 0x7F]; }
}
/* text anywhere: x, y in pixels */
static void text(uint8_t x, uint8_t y, const char *s) {
    uint8_t c, e = (uint8_t)(x + width(s)) >> 3, k, sh = y & 7, r = y >> 3, b[16], any;
    const uint8_t *p;
    line_of(x, s);
    if (e > 19) e = 19;
    for (c = x >> 3; c <= e; c++) {
        p = LN + (c << 3);
        memset(b, 0, 16); any = 0;
        for (k = 0; k < 8; k++) { b[sh + k] = p[k]; any |= p[k]; }
        if (!any) continue;
        for (any = 0, k = 0; k < 8; k++) any |= b[k];
        if (any) cell(c, r, b, 0);
        for (any = 0; k < 16; k++) any |= b[k];
        if (any) cell(c, r + 1, b + 8, 0);
    }
}
/* text that ends at pixel 151, in a row of cells of its own; its columns c0 to c1 are drawn: it can change without flicker */
static void field(uint8_t c0, uint8_t c1, uint8_t r, const char *s) {
    line_of(152 - width(s), s);
    for (; c0 <= c1; c0++) cell(c0, r, LN + (c0 << 3), 1);
}

/* ------------------------------------------------------------ the pieces */
typedef struct {
    uint8_t lvl, steps, old, score, gain, was, nreq, nok, perfect, over;       /* old: the best score so far; was: its coins */
    uint32_t miss;
} Result;
static Result R;
static uint8_t skip;
#define T_FX 16                     /* sprite tiles: three sizes of a sparkle, the light on the bar (2), on the numbers */
#define SP_BAR 16                   /* sprites */
#define SP_BIG 18
#define SP_NUM 21
#define SP_STAR 22
#define SP_SPARK 23
/* pixel lines */
#define Y_STEPS 72
#define Y_STYLE 84
#define Y_COINS 96
static uint8_t num_x, num_w, shine;          /* the number of steps on the screen; shine: under par and all in style */
static uint8_t num3(char *b, uint8_t v) {
    uint8_t n = 0;
    if (v >= 100) b[n++] = '0' + v / 100;
    if (v >= 10) b[n++] = '0' + v / 10 % 10;
    b[n++] = '0' + v % 10; b[n] = 0;
    return n;
}
static void place(uint8_t s, uint8_t t, uint8_t x, uint8_t y) { set_sprite_tile(s, t); move_sprite(s, x + 8, y + 16); }
static void gone(uint8_t s) { move_sprite(s, 0, 0); }
/* a sparkle at its age in frames: small, middle, big, big, middle, small. Its middle is at x, y */
static void sparkle(uint8_t s, uint8_t x, uint8_t y, uint8_t age, uint8_t big) {
    static const uint8_t ph[2][6] = {{0, 1, 1, 1, 0, 255}, {0, 1, 2, 2, 1, 0}};
    uint8_t p = age < 18 ? ph[big][age / 3] : 255;
    if (p == 255) gone(s); else place(s, T_FX + p, x - 3, y - 3);
}
/* the light runs over the number of steps, and a little star follows: again and again as long as the screen is up */
static void shine_step(void) {
    static uint8_t t;
    uint8_t x;
    if (shine == 1) { t = 0; shine = 2; }
    if (++t == 150) t = 0;
    x = (t / 3) << 1;
    if (x < num_w + 9) place(SP_NUM, T_FX + 5, num_x - 5 + x, Y_STEPS); else gone(SP_NUM);
    sparkle(SP_STAR, num_x + num_w + 1, Y_STEPS, t < 21 ? 255 : t - 21, 0);
}
static uint8_t tick(void) {
    uint8_t k = getkey();
    if (shine) shine_step();
    return k;
}
static void wait(uint8_t n) { while (n-- && !skip) if (tick() & (J_A | J_B | J_START)) skip = 1; }

static void show_row(uint8_t y) { set_bkg_tiles(0, y, 20, 1, &scr[y][0]); }
static void head(uint8_t perfect) {
    bar(0);
    put(!perfect ? 4 : R.over ? 5 : 6, 0, !perfect ? "LEVEL CLEAR!" : R.over ? "PERFECT+!" : "PERFECT!", INV);
    show_row(0);
}
/* the bar: pixels 10 to 149 of lines 42 to 49, with a rim; F: so many pixels are full. Quarters are marked below it, and the old best */
extern uint8_t bar_at, bar_end;               /* common.c: it grows in the vertical blank */
static uint8_t full, grey;
static void bar_cell(uint8_t c) {
    uint8_t x = c << 3, i, m = 0x80, out = 0, in = 0, edge = 0, fil = 0, tk = 0, mk[5], ox = 10 + (uint16_t)139 * R.old / 100, b[16], d;
    memset(mk, 0, 5);
    for (i = 0; i < 8; i++, x++, m >>= 1) {
        if (x >= 8 && x <= 151) out |= m;
        if (x == 8 || x == 151) edge |= m;
        if (x >= 10 && x <= 149) { in |= m; if (full && x <= 10 + full) fil |= m; }
        if (x == 44 || x == 79 || x == 114) tk |= m;
        d = x > ox ? x - ox : ox - x;
        if (R.old && d < 4) { if (!d) mk[0] |= m; if (d < 2) mk[1] |= m; if (d < 2) mk[2] |= m; if (d < 3) mk[3] |= m; mk[4] |= m; }
    }
#define ROW(k, p, q) b[(k) * 2] = p; b[(k) * 2 + 1] = q
    m = grey ? edge | (in & ~fil) : edge | in;
    ROW(0, out, out); ROW(1, edge, edge);
    for (i = 2; i < 8; i++) { ROW(i, m, edge | fil); }
    set_bkg_data(*cell_at(c, 5), 1, b);
    for (i = 0; i < 2; i++) { ROW(i, m, edge | fil); }
    ROW(2, edge, edge); ROW(3, out, out); ROW(4, tk, tk);
    for (i = 0; i < 3; i++) { d = mk[i] | (i ? 0 : tk); ROW(5 + i, d, d); }
    set_bkg_data(*cell_at(c, 6), 1, b);
    if (mk[4] && !full) { memset(b, 0, 8); b[0] = mk[3]; b[1] = mk[4]; cell(c, 7, b, 0); }
}
static void bar_to(uint8_t f) {
    uint8_t a = (uint8_t)(10 + full) >> 3, e = (uint8_t)(10 + f) >> 3;
    full = f;
    for (; a <= e; a++) if (a) bar_cell(a);
}
/* the big number: ends at pixel 154 with three digits, else it is centred on 136. A new one takes several calls, so that others get their turn:
   digit by digit, then its 21 tiles in three parts, which take the place of the others in one go. busy: there is one under way */
static uint8_t busy, next, shown;
static void big_step(uint8_t v) {
    static char d[4];
    static uint8_t n, x;
    uint8_t i, k, c, r, w, sh, b[16];
    uint8_t *p;
    const uint8_t *g;
    if (!busy) {
        if (v == shown) return;
        next = v; n = num3(d, v); memset(BN, 0, 168);
        for (i = 0, w = 0; i < n; i++) w += digit_w[d[i] - '0'] + 3;
        x = (n > 2 ? 130 : 136) - ((uint8_t)(w - 3) >> 1) - 104;
        busy = 1;
    } else if (busy <= n) {
        i = d[busy - 1] - '0';
        far_copy(PX, digit_px[i], 69, DIGIT_BANK); g = PX; sh = x & 7; p = BN + (uint8_t)((x >> 3) * 24) + 1;
        for (k = 0; k < 23; k++, p++) for (c = 0, r = 0; c < 3; c++, r += 24) {
            uint16_t q;
            if (!*g) { g++; continue; }                     /* (nor does anything end up behind the last column) */
            q = (uint16_t)(*g++ << 8) >> sh;
            p[r] |= q >> 8; if ((uint8_t)q) p[r + 24] |= (uint8_t)q;
        }
        x += digit_w[i] + 3;
        if (++busy > n) busy = 10;
    } else {
        i = (busy - 10) * 7; p = BN + (uint8_t)(i << 3);
        for (w = i + 7; i < w; i++) {
            for (k = 0; k < 16; k += 2) b[k] = b[k + 1] = *p++;
            set_bkg_data(SPARE[i], 1, b);
        }
        if (++busy < 13) return;
        for (c = 13, i = 0; c < 20; c++) for (r = 1; r < 4; r++, i++) { p = cell_at(c, r); k = SPARE[i]; SPARE[i] = *p; *p = k; }
        for (r = 1; r < 4; r++) set_bkg_tiles(13, r, 7, 1, cell_at(13, r));
        put(15, 1, "   ", 0); put(15, 1, d, 0);
        shown = next; busy = 0;
    }
}
static void big(uint8_t v) {
    while (busy) big_step(0);
    do big_step(v); while (busy);
}
static void steps_line(uint8_t n) {
    char b[20];
    uint8_t w;
    num3(b, n); w = width(b);
    strcat(b, " (par "); num3(b + strlen(b), levels[R.lvl].par); strcat(b, ")");
    num_w = w - 1; num_x = 152 - width(b);
    /* the first time all of it, then only the number and what is left of it */
    field(8, n ? (uint8_t)(num_x + w) >> 3 : 18, Y_STEPS >> 3, b);
    put(1, 8, "Steps              ", 0); put(19 - strlen(b), 8, b, 0);
}
/* one dot per style mark, k of n full; big: the last one is a little larger for a moment */
static void dots(uint8_t k, uint8_t big_) {
    static const uint8_t f[7] = {0x38, 0x7C, 0xFE, 0xFE, 0xFE, 0x7C, 0x38}, e[7] = {0x38, 0x44, 0x82, 0x82, 0x82, 0x44, 0x38},
                         g[9] = {0x1C, 0x3E, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x3E, 0x1C};
    uint8_t i, j, x, c, b[16], l[9];
    char t[8];
    if (big_ != 2) {
        i = k ? k - 1 : 0; j = k ? k : R.nreq;               /* the last one, or at first all of them */
    } else { i = 0; j = R.nreq; }
    for (; i < j; i++) {
        x = 152 - (R.nreq - i) * 9;                        /* a dot and the pixels around it: x .. x + 8, lines Y_STYLE - 1 to Y_STYLE + 7 */
        memset(l, 0, 9);
        if (i < k) { if (big_ == 1 && i == k - 1) { for (c = 0; c < 9; c++) l[c] = g[c]; } else for (c = 0; c < 7; c++) l[c + 1] = f[c] >> 1; }
        else for (c = 0; c < 7; c++) l[c + 1] = e[c] >> 1;
        for (c = x >> 3; c <= (uint8_t)(x + 8) >> 3; c++) {
            uint8_t sh = x & 7, r, t0, m = c == x >> 3 ? 0xFF >> sh : (uint8_t)(0xFF << (7 - sh)), y;
            for (r = (Y_STYLE - 1) >> 3; r <= (Y_STYLE + 7) >> 3; r++) {
                t0 = *cell_at(c, r);
                if (t0 == BLANK) { t0 = alloc(c, r); if (t0 == BLANK) continue; memset(b, 0, 16); set_bkg_data(t0, 1, b); set_bkg_tile_xy(c, r, t0); }
                peek(t0, b);
                for (y = 0; y < 9; y++) {
                    uint8_t yy = Y_STYLE - 1 + y, q = c == x >> 3 ? l[y] >> sh : sh ? (uint8_t)(l[y] << (8 - sh)) : 0;
                    if (yy >> 3 != r) continue;
                    yy = (yy & 7) << 1;
                    b[yy] = b[yy + 1] = (b[yy] & ~m) | q;
                }
                set_bkg_data(t0, 1, b);
            }
        }
    }
    num3(t, k); strcat(t, "/"); num3(t + strlen(t), R.nreq);
    put(1, 9, "Style             ", 0); put(19 - strlen(t), 9, t, 0);
}
static void coins_line(uint8_t c, uint8_t g) {
    char b[16];
    num3(b, c);
    if (g) { strcat(b, " + "); num3(b + strlen(b), g); }
    put(1, 11, "Coins              ", 0); put(17 - strlen(b), 11, b, 0); putc_at(18, 11, C_COIN);
    strcat(b, " \x1b");
    field(8, 18, Y_COINS >> 3, b);
}

/* ------------------------------------------------------------ the lines at the bottom: what is missing for full style, then what is new */
#define LW 143                  /* a line, in pixels */
static uint8_t nl;
static void say(const char *s) {
    char *d;
    uint8_t w, i, l, a;
    while (*s && nl < 4) {
        d = LINE(nl++); w = 0; l = 0;
        while (*s) {
            for (i = 0, a = 0; s[i] && s[i] != ' '; i++) a += vw_adv[(uint8_t)s[i] & 0x7F];       /* a word */
            if (w + (l ? 4 : 0) + a > LW || l + i > 38) {
                if (l && a <= LW) break;
                /* longer than a line: up to an underscore */
                for (i = 0, a = 0; s[i] && s[i] != ' '; i++) {
                    uint8_t j = i, q = a;
                    do q += vw_adv[(uint8_t)s[j] & 0x7F]; while (s[j] && s[j] != ' ' && s[j++] != '_');
                    if (w + (l ? 4 : 0) + q > LW || l + j > 38) break;
                    a = q; i = j - 1;
                }
                if (!i) { if (l) break; i = 12; }
                if (l) d[l++] = ' ';
                memcpy(d + l, s, i); l += i; s += i;
                break;
            }
            if (l) { d[l++] = ' '; w += 4; }
            memcpy(d + l, s, i); l += i; w += a; s += i;
            while (*s == ' ') s++;
        }
        d[l] = 0;
    }
}
static void hint(uint8_t brief) {
    char *b = (char *)BN;                                  /* (the number is done) */
    uint8_t t;
    LevelStyle ls;
    nl = 0;
    level_style(R.lvl, &ls);
    if (last_feat & F_SHOP) { strcpy(b, "Try without "); strcat(b, tactic_names[last_blame]); say(b); return; }
    for (t = 0; t < 32; t++) {
        if (!((R.miss >> t) & 1)) continue;
        strcpy(b, brief ? "Try " : "For full style, use ");
        if (t == 27) {
            static const char *const rule[] = {"no induction", "only rw with \x02", "leave h as it is", "no simp", "add_zero c first"};
            strcpy(b, brief ? "Style: " : "For full style: "); strcat(b, rule[ls.rule - 1]);
        } else strcat(b, t == 23 ? "rw with \x02" : !t ? tactic_names[TAC_SPECIALIZE] : t < 24 ? tactic_names[t] :         /* (no level asks for xyzzy, which is 23, too) */
            t == 24 ? "rw or apply at" : t == 25 ? "generalizing" : lemmas[ls.keylem[t - 28]].name);
        say(b);
        return;
    }
}
static void news(void) {
    char *b = (char *)BN;
    const Level *lv = &levels[R.lvl];
    uint8_t t;
    if (R.old) return;
    strcpy(b, "New: ");
    for (t = 0; t < NTACTICS; t++) if (tactic_intro_level(t) == R.lvl && !TACTIC_HIDDEN(t) && t != TAC_RFL) {
        if (b[5]) strcat(b, ", ");
        strcat(b, tactic_names[t]);
    }
    if (lv->thm[0]) { if (b[5]) strcat(b, ", "); strcat(b, lv->thm); }
    if (b[5]) say(b);
}
static void facts(void) {
    uint8_t i, y;
    /* three lines have room */
    for (y = 0; y < 2; y++) { nl = 0; hint(y); i = nl; news(); if (nl < 4) break; }
    if (!nl) return;
    if (nl > i && !skip) sfx(SFX_NEW);
    { static const uint8_t l[8] = {0, 0, 0, 0xFF}; for (i = 1; i < 19; i++) cell(i, 13, l, 0); }
    for (i = 0, y = nl > 2 ? 111 : 113; i < nl; i++, y += nl > 2 ? 8 : 10) { put(0, 12 + i, LINE(i), 0); text(8, y, LINE(i)); }
}

/* ------------------------------------------------------------ the screen */
static const uint8_t burst[4][3] = {{60, 101, 13}, {75, 157, 33}, {90, 101, 32}, {102, 157, 12}};      /* when, where: around the big number */
/* the light runs along the bar, then over the big number, with a few sparkles */
static void bonus(void) {
    uint8_t t, k, x;
    for (t = 0; t < 126 && !skip; t++) {
        x = 10 + (uint8_t)(t / 3) * 7 + (t % 3) * 2;
        if (t < 54) { place(SP_BAR, T_FX + 3, x, 42); place(SP_BAR + 1, T_FX + 4, x + 8, 42); } else { gone(SP_BAR); gone(SP_BAR + 1); }
        if (t == 36) sfx(SFX_MAGIC);
        x = 98 + (uint8_t)(t - 36) + ((uint8_t)(t - 36) >> 1);
        for (k = 0; k < 3; k++) if (t >= 36 && t < 78) place(SP_BIG + k, T_FX + 5, x + 8 - (k << 2), 10 + (k << 3)); else gone(SP_BIG + k);
        for (k = 0; k < 4; k++) if (t >= burst[k][0]) sparkle(SP_SPARK + k, burst[k][1], burst[k][2], t - burst[k][0], 1);
        wait(1);
    }
    for (k = SP_BAR; k < SP_NUM; k++) gone(k);
    for (k = 0; k < 4; k++) gone(SP_SPARK + k);
}
static void load_fx(void) {
    static const uint8_t s[4][8] = {{0, 0, 0, 0x10, 0, 0, 0, 0}, {0, 0, 0x10, 0x38, 0x10, 0, 0, 0}, {0, 0x10, 0x10, 0x7C, 0x10, 0x10, 0, 0}};
    uint8_t t[16], k, i;
    uint16_t w, g;
    for (k = 0; k < 3; k++) { for (i = 0; i < 8; i++) t[i * 2] = t[i * 2 + 1] = s[k][i]; set_sprite_data(T_FX + k, 1, t); }
    for (k = 0; k < 2; k++) {                /* on the bar: three white pixels between light grey ones, slanting (colour 1: white, 2: light grey) */
        for (i = 0; i < 8; i++) {
            w = 0x7000 >> ((7 - i) >> 1); g = 0x8C00 >> ((7 - i) >> 1);
            t[i * 2] = k ? (uint8_t)w : w >> 8; t[i * 2 + 1] = k ? (uint8_t)g : g >> 8;
        }
        set_sprite_data(T_FX + 3 + k, 1, t);
    }
    for (i = 0; i < 8; i++) { t[i * 2] = 0xC0 >> ((7 - i) >> 1); t[i * 2 + 1] = 0; }        /* on a number: two white ones */
    set_sprite_data(T_FX + 5, 1, t);
    OBP0_REG = 0xE4; OBP1_REG = 0xD0;
    for (k = 0; k < 40; k++) { gone(k); set_sprite_prop(k, k >= SP_BAR && k <= SP_NUM ? S_PALETTE : 0); }
    SHOW_SPRITES;
}
/* what stands there from the beginning */
static void begin(void) {
    const Level *lv = &levels[R.lvl];
    char b[48];
    uint8_t i, c;
    const char *s = "LEVCAR!PFTmapskiredu ";
    text_mode_b();
    memset(CELL, BLANK, 360); memset(USED, 0, 256);
    USED[BLANK] = 1; USED[C_ZEROP | INV] = 1; lowest = 0;       /* (the mark of cheat mode) */
    for (; *s; s++) USED[(uint8_t)*s | INV] = 1;
    USED[K_A | INV] = USED[K_S | INV] = USED[K_E | INV] = 1;
    load_fx();
    cls(); bar(0); put(4, 0, "LEVEL CLEAR!", INV); keys(17, "A:skip"); flush();
    res_on = 1;
    for (i = 0; i < 47 && lv->title[i]; i++) b[i] = lv->title[i];
    b[i] = 0; fit_title(b, 20);
    put(1, 2, b, 0);
    for (i = strlen(b); width(b) > 94; b[i] = 0) b[--i - 1] = '.';        /* (room for three digits) */
    text(8, 12, b);
    for (i = 0; i < lv->diff; i++) { b[i] = C_STAR; } b[i] = 0;
    put(1, 3, b, 0); text(8, 24, b);
    memset(b, 0, 16);
    for (c = 13; c < 20; c++) for (i = 1; i < 4; i++) cell(c, i, (uint8_t *)b, 1);
    /* the bar: the two tiles of a column follow each other, for bar_vbl */
    for (c = 1, i = 0; c < 19; c++) {
        while (USED[i] || USED[i + 1] || i == 127) i++;
        USED[i] = USED[i + 1] = 1; *cell_at(c, 5) = i; *cell_at(c, 6) = i + 1;
        bar_tab[c] = (uint8_t *)((i & 0x80 ? 0x8000 : 0x9000) + ((uint16_t)i << 4)) + 4;
    }
    for (c = 0, i = 0; c < 21; c++) { while (USED[i]) i++; USED[i] = 1; SPARE[c] = i; }
    full = 0; grey = 0;
    for (c = 1; c < 19; c++) { bar_cell(c); set_bkg_tile_xy(c, 5, *cell_at(c, 5)); set_bkg_tile_xy(c, 6, *cell_at(c, 6)); }
    busy = 0; shown = 255; big(0);
    if (R.old) {
        strcpy(b, "best "); num3(b + 5, R.old); put(1, 7, b, 0);
        c = 10 + (uint16_t)139 * R.old / 100;
        text(c > 90 ? c - 6 - width(b) : c + 6, 56, b);
    }
}
/* the bar grows in one go. On its way the steps are counted, and a style mark is full when the bar has got its share */
static void count_up(uint16_t top) {            /* top: what the steps are worth, 64 to a point */
    uint8_t fin = (uint16_t)139 * R.score / 100 + 1, h, f, n, steps = 0, marks = 0, pop = 0, turn = 0;
    top >>= 1;
    h = (uint16_t)(top >> 5) * 139 / 200;                      /* so far for the steps */
    if (h > fin) h = fin;
    if (!skip) CRITICAL { bar_at = 10; bar_end = 10 + fin; }
    while (!skip) {
        f = bar_at - 10;
        big_step((uint16_t)f * R.score / fin);
        if (!busy) {
            n = f >= h ? R.steps : (uint16_t)f * R.steps / h;
            if (pop) { dots(marks, 0); pop = 0; }
            else if (marks < R.nok && f >= h + (uint8_t)((uint16_t)(fin - h) * (marks + 1) / R.nok)) {
                dots(++marks, 1); pop = 1; sfx(marks == R.nreq ? SFX_FAIR + 2 : SFX_FAIR + 1);
            } else if (n != steps) { steps = n; steps_line(n); sfx(SFX_BLING); }
            else if (f == fin && shown == R.score && marks == R.nok) break;
        }
        if (!(++turn & 3) && (tick() & (J_A | J_B | J_START))) skip = 1;      /* (a tick lasts until the next frame) */
    }
    CRITICAL { bar_end = bar_at; }
    full = 0;
    bar_to(fin - 1); big(R.score); if (skip) { steps_line(0); steps_line(R.steps); }
    dots(R.nok, 2);
}
static void show(void) {
    const Level *lv = &levels[R.lvl];
    uint8_t i, k, who = lv->world, read = text_len(lv->concl) != 0;
    uint16_t v, top = 6400;
    if (R.steps > lv->par) { v = (uint16_t)100 * lv->par; top = (v / R.steps << 6) + (v % R.steps << 6) / R.steps; }
    shine = 0;
    begin();
    wait_release();
    text(8, Y_STEPS, "Steps"); steps_line(0);
    text(8, Y_STYLE, "Style"); dots(0, 0);
    while (jingle_busy() && !skip) wait(1);
    count_up(top);
    if (R.over && !SKIP) shine = 1;
    if (R.perfect) {
        head(1);
        if (!SKIP && skip != 2) jingle(JG_PERFECT);
        for (i = 0; i < 6 && !skip; i++) { grey = !(i & 1); for (k = 1; k < 19; k++) bar_cell(k); wait(5); }
        if (grey) { grey = 0; for (k = 1; k < 19; k++) bar_cell(k); }
        while (jingle_busy() && !skip) wait(1);
        if (R.over) bonus();
    }
    text(8, Y_COINS, "Coins");
    {
        uint8_t c = R.was, g = R.gain;
        if (!skip) { coins_line(c, g); wait(12); }
        while (g && !skip) { k = R.gain > 18 && g > 1 ? 2 : 1; c += k; g -= k; coins_line(c, g); sfx(g ? SFX_BLING : SFX_COIN); wait(3); }
        coins_line(R.was + R.gain, 0);
    }
    wait(16);
    lowest = 0;
    for (i = 0; i < 21; i++) USED[SPARE[i]] = 0;           /* the number stays as it is */
    facts();
    keys(17, read ? "A:map  SEL:read" : "A:map"); show_row(17);
    wait_release();
    for (i = 0, k = 0; ; ) {
        uint8_t b = tick();
        if (R.over) {                                       /* now and then a sparkle */
            if (++i == 60) { i = 0; if (++k == 4) k = 0; }
            sparkle(SP_SPARK, burst[k][1], burst[k][2], i, 1);
        }
        if (b & (J_A | J_START | J_B)) { sfx(SFX_OK); break; }
        if ((b & J_SELECT) && read) {
            shine = 0; res_on = 0;
            text_mode_b();
            narrate(who);
            show_text_id(lv->concl, lv->title, "A:back");
            wait_release();
            skip = 2;                                       /* and all of it again, at once */
            return;
        }
    }
    skip = 0; shine = 0; res_on = 0;
    music(M_LVL + who);
    for (i = SP_BAR; i < 40; i++) { gone(i); set_sprite_prop(i, 0); }
}
static uint8_t popc(uint32_t m) { uint8_t n = 0; while (m) { n += (uint8_t)(m & 1); m >>= 1; } return n; }
/* old: the best score so far, 0: the first proof. Returns the score now */
uint8_t level_result(uint8_t lvl, uint8_t steps, uint8_t old, uint8_t quiet) BANKED {
    const Level *lv = &levels[lvl];
    uint8_t b, o, c, most = steps < lv->par ? lv->par : steps;
    uint32_t feat = last_feat;
    LevelStyle ls;
    level_style(lvl, &ls);
    R.lvl = lvl; R.steps = steps; R.old = old;
    if (ls.rule != R_FIRST) feat ^= F_RULE;                /* the other rules are kept as long as they are not broken */
    R.miss = ls.style & ~feat;
    R.nreq = popc(ls.style); R.nok = R.nreq - popc(R.miss);
    if (!R.nreq) R.nreq = R.nok = 1;                       /* nothing in particular is asked for: one mark for a proof without automation */
    if (last_feat & F_SHOP) { R.miss = F_SHOP; R.nok = 0; }                            /* automation: no style marks */
    R.score = (uint16_t)100 * lv->par * (R.nreq + R.nok) / ((uint16_t)most * 2 * R.nreq);
    if ((last_feat & F_SHOP) && last_blame == TAC_CLAUDE) R.score >>= 1;       /* a quarter */
    if (!R.score) R.score = 1;
    R.perfect = R.score == PERFECT;
    R.over = R.perfect && steps < lv->par;
    c = lv->diff * R.score / 10;
    if (!c) c = 1;
    if (R.over) { uint16_t c2 = c + (uint16_t)BONUS * (lv->par - steps); c = c2 > 230 ? 230 : (uint8_t)c2; }
    R.was = sv.coins[lvl]; R.gain = c > R.was ? c - R.was : 0;
    sv.coins[lvl] = R.was + R.gain;
    /* the best number of steps; one with automation only counts while there is none without */
    b = steps > 127 ? 127 : steps; o = sv.best[lvl];
    if (last_feat & F_SHOP) b |= BEST_SHOP;
    if (!o || b < o) sv.best[lvl] = b;
    sv.done[lvl] = R.score > old ? R.score : old;
    slot_write();          /* before the show: switching off during it must not lose the level */
    draft_drop(cur_slot, lvl);
    if (!quiet) {
        music_stop(); music(M_VICTORY);
        skip = SKIP;
        do show(); while (skip == 2);
    }
    return sv.done[lvl];
}
