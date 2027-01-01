#pragma bank 19
/* The title screen (gen_title.py makes the pictures): all levels with their proofs run up the screen, for three minutes, and again; a bank of clouds brings the title down.
   Four strips, each scrolling on its own (title_tab, common.c): the bank and its edge from the first tile map, the code from the second, which it
   goes round and round in, and the bar at the bottom. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "titledata.h"
#include "vwf.h"

#define ROWS 18                                /* rows of code from the top of the screen to the one that is written next */
#define TOP_L 0xC7                             /* sprites 8 x 16, tiles at 0x9000, the first map; the window has the second one, as everywhere in the game */
#define CODE_L 0xCF                            /* the second map */
#define BAR_Y 135
static uint8_t *put_strip(uint8_t *p, uint8_t y, uint8_t row, uint8_t scx, uint8_t lcdc) {      /* from line y on: line row of its map */
    p[0] = y ? y - 1 : 0; p[1] = row - y; p[2] = scx; p[3] = lcdc;
    return p + 4;
}
/* the strips when h pixels of the bank are to be seen, in frame t */
static void strips(uint8_t h, uint16_t t) {
    static uint8_t which;
    uint8_t *tab = MM.p.scratch + (which ? 32 : 0), *p = tab;
    which ^= 1;
    if (h > TL_EDGE) p = put_strip(p, 0, 72 - (h - TL_EDGE), 0, TOP_L);
    if (h) p = put_strip(p, h > TL_EDGE ? h - TL_EDGE : 0, h > TL_EDGE ? 72 : 72 + TL_EDGE - h, (uint8_t)(t >> 1), TOP_L);
    p = put_strip(p, h, (uint8_t)t + h, 0, CODE_L);
    p = put_strip(p, BAR_Y, 72 + 15, 0, TOP_L);          /* one black line, then the row with the text */
    *p = 0xFF;
    CRITICAL { title_tab = tab; }
}
/* the next line of the code, out of its bank (gen_title.py has packed it), and after the last one the first */
static uint16_t code_at;
static uint8_t *cell;
static void sym(uint8_t s) {
    while (s > TL_NSYM) { const uint8_t *p = tl_pair + ((uint16_t)(uint8_t)(s - TL_NSYM - 1) << 1); sym(p[0]); s = p[1]; }
    *cell++ = tl_sym[s - 1];
}
static void code_row(uint8_t row) {
    uint8_t in[21], out[20], *s = in;
    far_copy(in, tl_code + code_at, 21, TL_CODE_BANK);
    memset(out, TL_BLANK, 20); cell = out;
    while (*s) sym(*s++);
    code_at += (uint8_t)(s - in) + 1;
    if (code_at == TL_CODE) code_at = 0;
    set_tiles(0, row & 31, 20, 1, (uint8_t *)0x9C00, out);
}
/* "build N" in the small font, top right, into tiles of its own */
static void build_no(void) {
    uint8_t b[9] = "build ", x[9], t[16], line[56], n = BUILD_NO, i = 6, k, w = 0;
    if (n >= 100) b[i++] = '0' + n / 100;
    if (n >= 10) b[i++] = '0' + n / 10 % 10;
    b[i++] = '0' + n % 10;
    for (k = 0; k < i; k++) w += vw_adv6[b[k]];
    w = 39 - w;                                          /* flush right in five tiles */
    for (k = 0; k < i; k++) { x[k] = w; w += vw_adv6[b[k]]; }
    memset(line, 0, 56);
    vw_glyphs6(b, x, i, line + 1);
    for (k = 0; k < 5; k++) {
        for (i = 0; i < 8; i++) { t[2 * i] = 0; t[2 * i + 1] = line[k * 8 + i]; }        /* grey */
        set_bkg_data(TL_NTILES + k, 1, t);
        t[0] = TL_NTILES + k; set_bkg_tiles(15 + k, 0, 1, 1, t);
    }
}
void title_screen_b(void) BANKED {
    const uint8_t *m = tl_move;
    uint8_t h = 0, i, n, old = 0, black[20];
    uint16_t t = 0, a = SKIP ? TL_FIRST : 0;             /* how far the code has run; frames of the film, which SKIP leaves out */
    if (a) h = TL_DEEP;
    lcd_off();
    memset(shadow_OAM, 0, 160);
    set_bkg_data(0, TL_NTILES, tl_tiles); set_sprite_data(0, TL_NSPR, tl_spr);
    set_bkg_tiles(0, 0, 20, 9, tl_bank);
    set_bkg_tiles(0, 9, 16, 2, tl_edge); set_bkg_tiles(16, 9, 16, 2, tl_edge);
    memset(black, TL_BLACK, 20); set_bkg_tiles(0, 11, 20, 1, black);
    build_no();
    code_at = 0;
    for (i = 0; i < ROWS; i++) code_row(i);
    BGP_REG = 0xE4; OBP0_REG = 0xE0;
    strips(h, 0);
    split_set(2);
    lcd_on();
    music(M_TITLE);
    wait_release();
    while (1) {
        if (a < TL_FIRST) {
            uint8_t *o = (uint8_t *)shadow_OAM;
            h = *m++; n = *m++;
            for (i = 0; i < n; i++) { *o++ = *m++; *o++ = *m++; *o++ = *m++; *o++ = 0; }
            for (; i < old; i++) { *o = 0; o += 4; }
            old = n;
        }
        strips(h, t);
        if (getkey() & (J_START | J_A)) {
            if (a >= TL_FIRST) break;
            a = TL_FIRST; h = TL_DEEP;                    /* during the film: on to the finished title */
            for (i = 0; i < 40; i++) shadow_OAM[i].y = 0;
        }
        if (!(t & 7)) code_row((uint8_t)(t >> 3) + ROWS);
        if (a >= TL_FIRST && !((uint8_t)(a - TL_FIRST) & 31)) set_tiles(0, 11, 20, 1, (uint8_t *)0x9800, (uint8_t)(a - TL_FIRST) & 32 ? black : tl_bar);
        t++;
        if (++a == TL_FIRST + 64) a = TL_FIRST;
    }
    music(M_FILES); jingle(JG_START);
    for (i = 0; i < 12; i++) wait_vbl_done();
    BGP_REG = 0; OBP0_REG = 0;                           /* white, before the tiles change */
    split_set(0);
    HIDE_SPRITES; SPRITES_8x8;
    memset(shadow_OAM, 0, 160);
}
