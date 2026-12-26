#pragma bank 27
/* The score of a proof, 1 to 100, its coins, and the screen that shows them.
   Up to 50 points are for the steps (par / steps, never more than all) and up to 50 for the style marks; without style marks the steps count
   100. The screen is drawn pixel by pixel into the font's tiles: every cell that shows something gets a tile of its own (cell). The text is
   in scr as well, where the tests read it (res_on). */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "npc.h"
#include "modemem.h"
#include "vwf.h"

extern uint32_t last_feat;     /* main.c: style features of the winning proof */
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
#define LINE(k) ((char *)CELL + 968 + (uint16_t)(k) * 26)         /* 12 lines of what the person says */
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
static void clear(uint8_t c0, uint8_t r0, uint8_t c1, uint8_t r1) {
    for (; r0 <= r1; r0++) for (uint8_t c = c0; c <= c1; c++) {
        uint8_t *p = cell_at(c, r0);
        if (*p != BLANK) { USED[*p] = 0; if (*p < lowest) lowest = *p; *p = BLANK; set_bkg_tile_xy(c, r0, BLANK); }
    }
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
/* text that ends at pixel 151, in a row of cells of its own from column c0 on: it can change without flicker */
static void field(uint8_t c0, uint8_t r, const char *s) {
    line_of(152 - width(s), s);
    for (; c0 < 19; c0++) cell(c0, r, LN + (c0 << 3), 1);
}

/* ------------------------------------------------------------ the pieces */
typedef struct {
    uint8_t lvl, steps, old, score, gain, was, nreq, nok, perfect, over, half;       /* old: the best score so far; was: its coins */
    uint32_t miss;
} Result;
static Result R;
static uint8_t skip;
#define T_FX 16                     /* sprite tiles: three sizes of a sparkle, the light on the bar (2), on the numbers */
#define SP_BAR 16                   /* sprites: the face has 0-15 */
#define SP_BIG 18
#define SP_NUM 21
#define SP_STAR 22
#define SP_SPARK 23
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
    if (x < num_w + 9) place(SP_NUM, T_FX + 5, num_x - 5 + x, 64); else gone(SP_NUM);
    sparkle(SP_STAR, num_x + num_w + 1, 64, t < 21 ? 255 : t - 21, 0);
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
    put(perfect ? 6 : 4, 0, perfect ? "PERFECT!" : "LEVEL CLEAR!", INV);
    show_row(0);
}
/* the bar: pixels 10 to 149 of lines 42 to 49, with a rim; F: so many pixels are full. Quarters are marked below it, and the old best */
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
/* the big number: ends at pixel 154 with three digits, else it is centred on 136 */
static void big(uint8_t v) {
    char d[4];
    uint8_t n = num3(d, v), i, k, w = 0, x, sh, c, r, b[16], px[69];
    uint8_t *p;
    const uint8_t *g;
    memset(BN, 0, 168);
    for (i = 0; i < n; i++) w += digit_w[d[i] - '0'] + 3;
    w -= 3;
    x = (n > 2 ? 130 : 136) - (w >> 1) - 104;
    for (i = 0; i < n; i++) {
        far_copy(px, digit_px[d[i] - '0'], 69, DIGIT_BANK); g = px; sh = x & 7; p = BN + (uint8_t)((x >> 3) * 24) + 1;
        for (k = 0; k < 23; k++, p++) for (c = 0, r = 0; c < 3; c++, r += 24) {
            uint16_t q;
            if (!*g) { g++; continue; }                     /* (nor does anything end up behind the last column) */
            q = (uint16_t)(*g++ << 8) >> sh;
            p[r] |= q >> 8; if ((uint8_t)q) p[r + 24] |= (uint8_t)q;
        }
        x += digit_w[d[i] - '0'] + 3;
    }
    /* into the spare tiles, which then take the place of the others in one go */
    p = BN; i = 0;
    for (c = 13; c < 20; c++) for (r = 1; r < 4; r++, i++) {
        for (k = 0; k < 16; k += 2) b[k] = b[k + 1] = *p++;
        k = SPARE[i];
        set_bkg_data(k, 1, b);
        SPARE[i] = *cell_at(c, r); *cell_at(c, r) = k;
    }
    wait_vbl_done();
    for (r = 1; r < 4; r++) set_bkg_tiles(13, r, 7, 1, cell_at(13, r));
    put(15, 1, "   ", 0); put(15, 1, d, 0);
}
/* v: 64 to a point */
static void level_to(uint16_t v) {
    uint8_t s = v >> 6;
    if (s > R.score) s = R.score;
    bar_to((uint16_t)(v >> 5) * 139 / 200);
    big(s);
}
static void steps_line(uint8_t n) {
    char b[20];
    uint8_t w;
    num3(b, n); w = width(b);
    strcat(b, " (par "); num3(b + strlen(b), levels[R.lvl].par); strcat(b, ")");
    num_w = w - 1; num_x = 152 - width(b);
    field(8, 8, b);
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
        x = 152 - (R.nreq - i) * 9;                        /* a dot and the pixels around it: x .. x + 8, lines 75 to 83 */
        memset(l, 0, 9);
        if (i < k) { if (big_ == 1 && i == k - 1) { for (c = 0; c < 9; c++) l[c] = g[c]; } else for (c = 0; c < 7; c++) l[c + 1] = f[c] >> 1; }
        else for (c = 0; c < 7; c++) l[c + 1] = e[c] >> 1;
        for (c = x >> 3; c <= (uint8_t)(x + 8) >> 3; c++) {
            uint8_t sh = x & 7, r, t0, m = c == x >> 3 ? 0xFF >> sh : (uint8_t)(0xFF << (7 - sh)), y;
            for (r = 9; r < 11; r++) {
                t0 = *cell_at(c, r);
                if (t0 == BLANK) { t0 = alloc(c, r); if (t0 == BLANK) continue; memset(b, 0, 16); set_bkg_data(t0, 1, b); set_bkg_tile_xy(c, r, t0); }
                peek(t0, b);
                for (y = 0; y < 9; y++) {
                    uint8_t yy = 75 + y, q = c == x >> 3 ? l[y] >> sh : sh ? (uint8_t)(l[y] << (8 - sh)) : 0;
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
    field(8, 11, b);
}

/* ------------------------------------------------------------ what the person says: the hint first, then what is new */
#define LW 118                  /* a line, in pixels */
static uint8_t nl;
static void say(const char *s) {
    char *d;
    uint8_t w, i, l, a;
    while (*s && nl < 12) {
        d = LINE(nl++); w = 0; l = 0;
        while (*s) {
            for (i = 0, a = 0; s[i] && s[i] != ' '; i++) a += vw_adv[(uint8_t)s[i] & 0x7F];       /* a word */
            if (w + (l ? 4 : 0) + a > LW || l + i > 24) {
                if (l && a <= LW) break;
                /* longer than a line: up to an underscore */
                for (i = 0, a = 0; s[i] && s[i] != ' '; i++) {
                    uint8_t j = i, q = a;
                    do q += vw_adv[(uint8_t)s[j] & 0x7F]; while (s[j] && s[j] != ' ' && s[j++] != '_');
                    if (w + (l ? 4 : 0) + q > LW || l + j > 24) break;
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
static uint8_t hint(void) {
    char b[120];
    uint8_t t;
    LevelStyle ls;
    nl = 0;
    level_style(R.lvl, &ls);
    if (last_feat & F_SHOP) { say("Automation gives no style marks."); return 1; }
    for (t = 0; t < 32; t++) {
        if (!((R.miss >> t) & 1)) continue;
        strcpy(b, "For full style, use ");
        if (t == 27) {
            static const char *const rule[] = {"no induction", "only rw with \x02", "leave h as it is", "no simp", "add_zero c first"};
            strcpy(b, "For full style: "); strcat(b, rule[ls.rule - 1]);
        } else strcat(b, t < NCORE_TAC ? tactic_names[t] : t == 23 ? "rw with \x02" : t == 24 ? "rw or apply at" : t == 25 ? "generalizing" : lemmas[ls.keylem[t - 28]].name);
        say(b);
        return 1;
    }
    npc_line(b, levels[R.lvl].world, NL_DONE);
    say(b);
    return 0;
}
static void news(void) {
    char b[40];
    const Level *lv = &levels[R.lvl];
    uint8_t t;
    if (R.old) return;
    strcpy(b, "New: ");
    if (lv->thm[0]) { strcpy(b + 5, lv->thm); say(b); }
    for (t = 0; t < NTACTICS; t++) if (tactic_intro_level(t) == R.lvl && !tactic_hidden[t] && t != TAC_RFL) { strcpy(b + 5, tactic_names[t]); say(b); }
}
static void rule(void) { static const uint8_t l[8] = {0xFF}; for (uint8_t c = 0; c < 20; c++) cell(c, 12, l, 0); }
/* lines a to e (at most four), letter by letter */
static void type(uint8_t a, uint8_t e) {
    uint8_t y = e - a > 2 ? 99 : 102, x, t = 0, r = 12;
    uint16_t pitch = npc_pitch(levels[R.lvl].world);
    clear(5, 12, 19, 16); rule();
    for (x = 12; x < 17; x++) memset(scr[x], ' ', 20);
    for (; a <= e; a++, y += 9, r++) {
        const char *s = LINE(a);
        char c[2];
        put(0, r, s, 0);
        if (!memcmp(s, "New:", 4) && !skip) { sfx(SFX_NEW); wait(10); }
        if (skip) { text(41, y, s); continue; }
        c[1] = 0;
        for (x = 41; *s; s++) {
            c[0] = *s;
            if (*s != ' ') {
                text(x, y, c);
                if (!(t++ & 1)) { talk_pitch = pitch + ((*s & 7) << 3); sfx(SFX_TALK); }
                wait(1);
            }
            x += vw_adv[(uint8_t)*s & 0x7F];
        }
    }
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
    OBP0_REG = 0xE4; OBP1_REG = 0x10;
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
    USED[BLANK] = 1; lowest = 0;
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
    for (c = 1; c < 19; c++) { cell(c, 5, (uint8_t *)b, 1); cell(c, 6, (uint8_t *)b, 1); }
    for (c = 0, i = 0; c < 21; c++) { while (USED[i]) i++; USED[i] = 1; SPARE[c] = i; }
    full = 0; grey = 0;
    for (c = 1; c < 19; c++) bar_cell(c);
    big(0);
    if (R.old) {
        strcpy(b, "best "); num3(b + 5, R.old); put(1, 7, b, 0);
        c = 10 + (uint16_t)139 * R.old / 100;
        text(c > 90 ? c - 6 - width(b) : c + 6, 56, b);
    }
}
static void show(void) {
    const Level *lv = &levels[R.lvl];
    uint8_t i, k, n, h, who = lv->world, read = text_len(lv->concl) != 0, tip;
    uint16_t v, top = 6400, part;      /* top: what the steps are worth, 64 to a point */
    if (R.steps > lv->par) { v = (uint16_t)100 * lv->par; top = (v / R.steps << 6) + (v % R.steps << 6) / R.steps; }
    shine = 0;
    begin();
    wait_release();
    while (jingle_busy() && !skip) wait(1);
    text(8, 64, "Steps");
    if (!skip) { steps_line(0); wait(8); }
    for (i = 1; i <= R.steps && !skip; i++) { steps_line(i); if (R.steps < 24 || i & 1) { sfx(SFX_TYPE); wait(3); } }
    steps_line(R.steps);
    if (R.over && !SKIP) shine = 1;
    if (R.half) top >>= 1;
    for (i = 1; i <= 14 && !skip; i++) { level_to(top / 14 * i); if (i & 1) sfx(SFX_BLING); wait(1); }
    v = top;
    if (!skip) { level_to(v); wait(18); }
    if (R.half) {
        text(8, 76, "Style");
        dots(0, 0);
        wait(18);
        part = top / R.nreq;
        for (i = 1; i <= R.nok && !skip; i++) {
            sfx(i == R.nreq ? SFX_FAIR + 2 : SFX_FAIR + 1);
            dots(i, 1);
            for (k = 1; k < 5 && !skip; k++) { level_to(v + (part >> 2) * k); wait(1); if (k == 2) dots(i, 0); }
            v += part;
            wait(10);
        }
        dots(R.nok, 2);
    }
    bar_to((uint16_t)139 * R.score / 100); big(R.score);
    if (R.perfect) {
        head(1);
        if (!SKIP && skip != 2) jingle(JG_PERFECT);
        for (i = 0; i < 6 && !skip; i++) { grey = !(i & 1); for (k = 1; k < 19; k++) bar_cell(k); wait(5); }
        if (grey) { grey = 0; for (k = 1; k < 19; k++) bar_cell(k); }
        while (jingle_busy() && !skip) wait(1);
        if (R.over) bonus();
    }
    text(8, 88, "Coins");
    {
        uint8_t c = R.was, g = R.gain;
        if (!skip) { coins_line(c, g); wait(12); }
        while (g && !skip) { k = R.gain > 18 && g > 1 ? 2 : 1; c += k; g -= k; coins_line(c, g); sfx(g ? SFX_BLING : SFX_COIN); wait(3); }
        coins_line(R.was + R.gain, 0);
    }
    wait(16);
    lowest = 0;
    for (i = 0; i < 21; i++) USED[SPARE[i]] = 0;           /* the number stays as it is */
    rule();
    face_show(who, 12);
    for (i = 0; i < 16; i++) scroll_sprite(i, 0, 3);
    tip = hint(); h = nl; news(); n = nl;
    if (n <= 4) type(0, n - 1);
    else {                                                  /* the hint gives way to what is new */
        type(0, h > 4 ? 3 : h - 1);
        for (; h < n; h += 4) { for (k = 0; k < 2; k++) wait(60); type(h, h + 3 < n ? h + 3 : n - 1); }
    }
    keys(17, read ? "A:map  SEL:read" : "A:map"); show_row(17);
    music(M_LVL + who);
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
            face_hide();
            text_mode_b();
            narrate(who, tip ? NL_DONE : 255);
            show_text_id(lv->concl, lv->title, "A:back");
            wait_release();
            skip = 2;                                       /* and all of it again, at once */
            return;
        }
    }
    skip = 0; shine = 0; res_on = 0;
    face_hide();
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
    if (last_feat & F_SHOP) { R.miss = F_SHOP; if (!R.nreq) R.nreq = 1; R.nok = 0; }   /* automation: no style marks */
    R.half = R.nreq != 0;
    R.score = R.half ? (uint16_t)100 * lv->par * (R.nreq + R.nok) / ((uint16_t)most * 2 * R.nreq) : (uint16_t)100 * lv->par / most;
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
    if (!quiet) {
        music_stop(); jingle(JG_CLEAR);
        skip = SKIP;
        do show(); while (skip == 2);
    }
    return sv.done[lvl];
}
