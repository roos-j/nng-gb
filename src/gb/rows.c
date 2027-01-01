#pragma bank 31
/* The text screen: which rows show proportional text and how, and what becomes of the inverse font meanwhile (see view.c) */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
extern uint8_t vw_nc, vw_col, vw_is_small, vw_small, vw_paged;
extern uint32_t vw_drawn;
void vw_font(void) BANKED;
/* ------------------------------------------------------------ what the rows of the screen look like (VR_*, common.h) */
static uint8_t vs_m, vs_a, vs_n;            /* the region on the screen; vs_m 2: the inverse font is gone */
static void rows_now(uint8_t *k) {
    const uint8_t *p = vw_next;
    uint8_t r, c = VR_FONT;
    if (!p) { memset(k, VR_FONT, 18); return; }
    c = p[1]; p += 2;
    for (r = 0; r < 18; r++) {
        if (r * 8 - 1 == *p) { c = p[1]; p += 2; }
        k[r] = c;
    }
}
static void show_rows(const uint8_t *k) {
    uint8_t *t = vw_next == vw_tab[0] ? vw_tab[1] : vw_tab[0], *p = t, r;
    if (vw_cur == t) wait_vbl_done();       /* still in use */
    p[0] = 0; p[1] = k[0]; p += 2;
    for (r = 1; r < 18; r++) if (k[r] != k[r - 1] && p < t + VR_LEN - 2) { p[0] = r * 8 - 1; p[1] = k[r]; p += 2; }
    *p = 0xFF;
    CRITICAL { vw_next = t; }
}
/* white until the next flush: rows a to e - 1 */
static void white(uint8_t a, uint8_t e) {
    uint8_t k[18];
    rows_now(k);
    for (; a < e; a++) k[a] = VR_WHITE;
    vw_on = 2;
    show_rows(k); wait_vbl_done();
}
/* the 16 tiles at 0x8F00 */
uint8_t vw_odd[16];                         /* (the tests read it) */
static uint16_t odd_used, odd_shown;        /* on the screen being made, and on the one before */
extern const uint8_t font1bpp[], font1bpp_small[];
static uint8_t odd(uint8_t c) {
    uint8_t i, g[8], t[16];
    uint16_t b;
    uint8_t top = cheat_on ? 15 : 16;       /* (the mark has the last one) */
    for (i = 0, b = 1; i < top; i++, b <<= 1) if (vw_odd[i] == c) { odd_used |= b; return 0xF0 + i; }
    for (i = 0, b = 1; i < top; i++, b <<= 1) if (!((odd_used | odd_shown) & b)) break;
    if (i == top) for (i = 0, b = 1; i < top; i++, b <<= 1) if (!(odd_used & b)) break;
    if (i == top) return c;
    odd_used |= b; vw_odd[i] = c;
    far_copy(g, (vw_is_small ? font1bpp_small : font1bpp) + (uint16_t)c * 8, 8, 8);
    for (c = 0; c < 8; c++) t[2 * c] = t[2 * c + 1] = ~g[c];
    set_sprite_data(0xF0 + i, 1, t);        /* (always counts from 0x8000) */
    return 0xF0 + i;
}
void vw_begin(uint8_t row, uint8_t rows) BANKED {
    static uint8_t mode;                    /* what the tiles hold */
    uint8_t r, c, t = 0, m = vw_plain == 1 || vw_big || (opts & OPT_PLAIN) ? 1 : vw_plain == 3 ? 3 : 2;
    if (rows > 12) rows = 12;
    vw_font(); vw_big = vw_small = vw_plain = vw_paged = 0;
    vw_last = (vw_is_small ? (uint8_t)(rows * 8 - 2) / 7 : rows) - 1;
    vw_a = row; vw_n = rows; vw_want = m; vw_drawn = 0; vw_nc = 0; vw_col = 0;
    if (!vw_on) vs_m = vs_n = 0;
    /* the tiles of what is on the screen are about to change: blank until the next flush */
    if (m != vs_m && (m >= 2 || vs_m >= 2)) {
        white(0, 18);
        if (m == 2) { for (c = 0; c < 16; c++) vw_odd[c] = vs_m == 3 ? 0xFF : 0x70 + c; vs_m = 2; vs_n = 0; odd_shown = 0; }   /* (the last ones of the inverse font, if it is there) */
    } else if (vw_on == 1 && (vw_a != vs_a || vw_n != vs_n)) white(vs_a, vs_a + vs_n);
    if (m != mode) { mode = m; vw_forget(); }
    for (r = 0; r < rows; r++) {
        if (r == 6 && m == 1) t = 0;
        for (c = 0; c < 20; c++) scr[row + r][c] = t++;
    }
}
/* in the place of the inverse font; the display is off */
static void grey_font(void) {
    uint8_t g[64], i, *d = (uint8_t *)0x8800;
    uint16_t c;
    for (c = 0; c < 1024; c += 64) {
        far_copy(g, font1bpp + c, 64, 8);
        for (i = 0; i < 64; i++) { *d++ = 0; *d++ = g[i]; }
    }
}
/* cheat mode's mark: on a black footer it is white, with a black edge, else the other way round */
extern uint8_t face_on;
static void mark_text(uint8_t m) {
    if (!cheat_on) return;
    mark_set(m == 2 ? (face_on ? MARK_FACE : 255) : m == 3 ? K_S | INV : C_ZEROP | INV, S_PALETTE | (scr[17][19] >> 7));
    if (m == 2 && !face_on) vw_odd[15] = 0xFF;
    OBP0_REG = 0xE4; OBP1_REG = 0xD0; SHOW_SPRITES;
}
/* the whole text screen. When proportional text appears, goes away or moves, the rows where it was and those where it will be
   stay blank until the new screen is complete: a cell means something else in the other half of the tile memory */
void flush_b(void) BANKED {
    uint8_t k[18], b[20], r, x, c, inv, m = vw_want, change;
    if (!vw_on) { vs_m = vs_n = 0; if (!m) { set_bkg_tiles(0, 0, 20, 18, &scr[0][0]); mark_text(0); return; } }
    change = vw_on != 1 || m != vs_m || vw_a != vs_a || vw_n != vs_n;
    if (change) {
        if (m != vs_m && (m >= 2 || vs_m >= 2)) white(0, 18);
        else {
            uint8_t a = m ? vw_a : vs_a, e = a + (m ? vw_n : vs_n);
            if (vs_n && vs_a < a) a = vs_a;
            if (vs_n && vs_a + vs_n > e) e = vs_a + vs_n;
            white(a, e);
        }
        if (m == 3 ? vs_m != 3 : m < 2 && vs_m >= 2) { lcd_off(); if (m == 3) grey_font(); else gfx_font(1); lcd_on(); vw_forget(); }     /* (a page without a listing never called vw_begin) */
    }
    odd_used = 0;
    if (m < 2) set_bkg_tiles(0, 0, 20, 18, &scr[0][0]);
    for (r = 0; r < 18; r++) {
        const uint8_t *s = scr[r];
        k[r] = VR_FONT;
        if (m && r >= vw_a && r < vw_a + vw_n) {
            k[r] = m >= 2 ? VR_TWO : r - vw_a < 6 ? VR_PLANE0 : VR_PLANE1;
            if (m >= 2 && change) set_bkg_tiles(0, r, 20, 1, s);
        } else if (m == 3) {
            if (r && r != 17) { set_bkg_tiles(0, r, 20, 1, s); continue; }
            for (x = 0; x < 20; x++) b[x] = s[x] & 0x7F;
            k[r] = VR_INVERSE; set_bkg_tiles(0, r, 20, 1, b);
        } else if (m == 2) {
            uint8_t *d = b;
            inv = (s[0] & s[9]) | (s[9] & s[18]);              /* (a title is shorter than that) */
            inv &= INV;
            if (inv) k[r] = VR_INVERSE;
            for (x = 20; x; x--) { c = *s++ ^ inv; if (c & 0x80) c = odd(c & 0x7F); *d++ = c; }
            set_bkg_tiles(0, r, 20, 1, b);
        }
    }
    odd_shown = odd_used;
    mark_text(m);
    show_rows(k);
    if (change) wait_vbl_done();
    if (!m) { CRITICAL { vw_next = 0; } vw_on = 0; vs_m = vs_n = 0; return; }
    vw_on = 1; vs_m = m; vs_a = vw_a; vs_n = vw_n;
}

/* A level begins: the title and the context drop in from above while the bar and the rule come from below. enter_white: nothing to be seen (the proof is drawn
   meanwhile, as always); enter_proof: its rows move, and then they stay (a table for each picture: line, SCY, BGP, LCDC) */
#include "modemem.h"
#define ENTER_N 20
extern volatile uint8_t split_on;
static uint8_t nothing[5];
extern uint16_t rowsum[];                   /* view.c: 1 is a blank row */
extern uint8_t *volatile title_tab;
extern const uint8_t vr_bgp[6];             /* bank 0 */
void enter_white(void) BANKED {
    if (SKIP) return;
    nothing[3] = LCDC_REG; nothing[4] = 0xFF;            /* (the rest is 0: white) */
    CRITICAL { title_tab = nothing; split_on = 3; LYC_REG = 255; IF_REG &= ~LCD_IFLAG; }
    wait_vbl_done();
}
static uint8_t *seg(uint8_t *p, uint8_t *last, uint8_t y, uint8_t scy, uint8_t c) {
    if (y && last[1] == scy && last[4] == c) return p;
    last[1] = scy; last[4] = c;
    p[0] = y - 1; p[1] = scy; p[2] = vr_bgp[c]; p[3] = (LCDC_REG & ~0x10) | (c >= VR_PLANE0 ? 0x10 : 0);
    return p + 4;
}
void enter_proof(void) BANKED {
    uint8_t k[18], last[5], f = 0, t, r, h, o, b, y, z, d, *p, *q;
    if (split_on != 3) return;
    rows_now(k);
    for (r = vw_last; r && rowsum[r] == 1; r--) ;           /* (the rows below are blank) */
    h = (vw_a + 1 + (vw_is_small ? (uint8_t)(r * 7 + 9) >> 3 : r)) << 3;
    for (z = vw_a + vw_n; z < 16 && scr[z][0] == ' '; z++) ;     /* the first row that comes from below: the rule under the context, or the bar */
    d = (18 - z) << 3;
    for (t = 1; t <= ENTER_N; t++) {
        uint8_t e = ENTER_N - t;
        o = (uint16_t)h * e * e / (ENTER_N * ENTER_N); b = d - (uint16_t)d * e * e / (ENTER_N * ENTER_N);
        p = q = MM.p.scratch + (f ^= 128);
        for (r = (o + 1) >> 3; r < h >> 3; r++) { y = r << 3; p = seg(p, last, y > o + 1 ? y - o : 0, o, k[r]); }      /* (no change after line 0) */
        p = seg(p, last, h - o, 0, VR_WHITE);
        for (r = z, y = 144 - b; r < 18 && y < 144; r++, y += 8) p = seg(p, last, y, b - d, k[r]);
        *p = 0xFF;
        CRITICAL { title_tab = q; }
        for (y = (uint8_t)sys_time; (uint8_t)sys_time == y; ) ;     /* (wait_vbl_done would not wait if a refresh was missed, and this one is still in use) */
        if (t < ENTER_N && hurry()) t = ENTER_N - 1;        /* the last step */
    }
    while (LY_REG < 138 || LY_REG > 143) ;                  /* this picture's last change is over, and the next begins as always */
    CRITICAL { split_on = 0; vw_cur = 0; IF_REG &= ~LCD_IFLAG; }
    if (!vw_next) { wait_vbl_done(); BGP_REG = 0xE4; }
}
