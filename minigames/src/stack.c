/* Successor Stack: a tower on a zero; each block that is dropped must rest on the one before */
#include "common.h"
extern const uint8_t stack_t[], stack_s[], stack_bg_t[], stack_bg_m[], stack_bg_n;
uint8_t st_x, st_w, st_bx, st_bw;           /* the block that swings, the one on top */
static uint8_t st_dir, sy;
static uint8_t row_of(uint8_t n) { return (uint8_t)(100 / 8 - 0 - 2 * n - 1) & 31; }       /* the upper row of block n = 1, 2, .. */
static void block(uint8_t row, uint8_t x, uint8_t w, uint8_t shade) {
    uint8_t c = x >> 3, e = (x + w - 1) >> 3, i, t, b = T_GAME + (shade ? 34 : 0);
    for (i = c; i <= e; i++) {
        t = b + (i == c ? (x & 7) << 1 : i == e ? 16 + (((x + w - 1) & 7) << 1) : 32);
        put(i, row, t); put(i, (row + 1) & 31, t + 1);
    }
}
static void swing(uint8_t y) {           /* sprites 0-15 */
    uint8_t i = 0, x = 0;
    while (i < 16) {
        if (x < st_w) {
            uint8_t last = x + 8 >= st_w, px = last ? st_w - 8 : x, t = last ? 2 : x ? 4 : 0;
            set_sprite_tile(i, t); set_sprite_tile(i + 1, t + 1);
            move_sprite(i, st_x + px + 8, y + 16); move_sprite(i + 1, st_x + px + 8, y + 24);
            x += 8;
        } else { move_sprite(i, 0, 0); move_sprite(i + 1, 0, 0); }
        i += 2;
    }
}
void g_stack(void) BANKED {
    uint8_t n = 0, y, top, d, i, run = 0, acc = 0, v, ox;
    set_bkg_data(T_GAME, 68, stack_t); set_bkg_data(T_GAME + 68, stack_bg_n, stack_bg_t); set_bkg_tiles(0, 0, 20, 16, stack_bg_m);
    set_sprite_data(0, 6, stack_s); for (i = 0; i < 18; i++) set_sprite_prop(i, 0);
    WY_REG = 128; SHOW_WIN; win = 1; fill(0, 0, 20, 1, T_FRAME + 1); at(1, 1, "0"); win = 0;
    st_bx = 48; st_bw = 64; sy = 0; lives = 1; top = 88;            /* top: where the next block will rest, on the screen */
    screen_on();
    while (!quit) {
        st_w = st_bw; st_dir = n & 1; st_x = st_dir ? 152 - st_w : 8; y = top - 24;
        v = 20 + (n < 30 ? n : 30);                       /* sixteenths of a pixel */
        for (;;) {
            joy(); if (quit) return;
            acc += v; i = acc >> 4; acc &= 15;
            while (i--) { if (st_dir) { if (--st_x <= 4) st_dir = 0; } else if (++st_x >= 156 - st_w) st_dir = 1; }
            swing(y);
            if (kn & J_A) break;
        }
        while (y < top) { y += 4; swing(y); joy(); }
        n++;
        if (st_x + st_w < st_bx + 8 || st_x + 8 > st_bx + st_bw) break;         /* (almost) nothing under it */
        d = st_x > st_bx ? st_x - st_bx : st_bx - st_x; ox = 0;
        if (d <= 1) { st_x = st_bx; sfx(S_OK); if (++run >= 3 && st_bw < 60) { st_bw += 4; if (st_x > 8) st_x -= 2; } st_w = st_bw; }
        else {
            run = 0; sfx(S_DROP); st_w -= d;
            if (st_x < st_bx) { ox = st_x; st_x = st_bx; } else ox = st_x + st_w;
        }
        if (st_w < 9) break;
        i = (top >> 3) + (sy >> 3);
        /* the row it stands in and the two above are sky again (the map goes round) */
        i &= 31; block(i, st_x, st_w, n & 1);
        st_bx = st_x; st_bw = st_w; hide(0, 16); score = n;
        win = 1; line(1, ""); at(1, 1, "succ"); num(6, 1, n - 1, 0); at(7 + numlen(n - 1), 1, "="); num(9 + numlen(n - 1), 1, n, 0); if (!d || d == 1) at(14, 1, "exact"); win = 0;
        if (ox) {             /* what stuck out falls */
            for (i = top; i < 136; i += 4) { set_sprite_tile(16, 0); set_sprite_tile(17, 1); move_sprite(16, ox + 8, i + 16); move_sprite(17, ox + 8, i + 24); joy(); }
            hide(16, 2);
        }
        if (top > 72) top -= 16;
        else for (i = 0; i < 16; i++) { 
            if (!i) { uint8_t r = ((sy >> 3) - 2) & 31; fill(0, r, 20, 2, ' '); if (!(n & 3)) put((n * 7) % 18, r, '*'); }
            sy--; SCY_REG = sy; joy();
        }
    }
    if (quit) return;
    /* it falls */
    sfx(S_FALL);
    while (y < 132) { y += 3; swing(y); joy(); if (quit) return; }
    hide(0, 16); wait(40);
}
