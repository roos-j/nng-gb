/* Fetch! Throw the stick as near to the pond as you dare */
#include "common.h"
extern const uint8_t fetch_s[], hero_t[], fetch_bg_t[], fetch_bg_m[], fetch_bg_n, fetch_w[];
uint8_t fe_p, fe_pond;         /* power 0-127; the pond begins at this tile column */
#define T_POND 243
#define T_BAR 247
#define GROUND 78
static uint8_t cam;
static const char * const found[6] = { "add_comm", "mul_assoc", "zero_ne_succ", "le_total", "pow_two", "rfl" };
static const uint8_t arc[17] = { 0, 15, 28, 39, 48, 55, 60, 63, 64, 63, 60, 55, 48, 39, 28, 15, 0 };
static void look(uint8_t x) { cam = x < 72 ? 0 : x > 168 ? 96 : x - 72; SCX_REG = cam; }
static void one(uint8_t s, uint8_t t, uint8_t x, uint8_t y) { uint8_t q = x - cam; set_sprite_tile(s, t); if (x < cam || q > 159) move_sprite(s, 0, 0); else move_sprite(s, q + 8, y + 16); }
static void dog(uint8_t t, uint8_t x, uint8_t y, uint8_t left) {
    uint8_t i;
    for (i = 0; i < 4; i++) { one(4 + i, t + (left ? i ^ 1 : i), x + (i & 1) * 8, y + (i >> 1) * 8); set_sprite_prop(4 + i, left ? S_FLIPX : 0); }
}
static void hero(void) { for (uint8_t i = 0; i < 4; i++) one(i, 32 + i, 10 + (i & 1) * 8, GROUND - 8 + (i >> 1) * 8); }
static void bar(void) { uint8_t i, f; for (i = 0; i < 16; i++) { f = fe_p + 1 >= (i + 1) * 8 ? 8 : fe_p + 1 <= i * 8 ? 0 : fe_p + 1 - i * 8; set_win_tile_xy(2 + i, 1, T_BAR + f); } }
static void pond(void) {
    uint8_t x, y;
    for (y = 0; y < 14; y++) set_bkg_tiles(0, y, 32, 1, fetch_bg_m + (uint16_t)y * 32);
    for (y = 10; y < 14; y++) for (x = fe_pond; x < 32; x++) put(x, y, x == fe_pond ? (y == 10 ? T_POND : T_POND + 3) : y == 10 ? T_POND + 1 : (x + y) % 3 ? T_DARK : T_POND + 2);
}
void g_fetch(void) BANKED {
    uint8_t n, i, x, land, water, up, step, wet, gift, pts, h, sub; uint16_t fx; 
    set_bkg_data(T_GAME, fetch_bg_n, fetch_bg_t); set_bkg_data(T_POND, 13, fetch_w);
    set_sprite_data(0, 22, fetch_s); set_sprite_data(32, 4, hero_t);
    WY_REG = 112; SHOW_WIN; lives = 1; fe_pond = 20; pond();
    for (n = 0; n < 5 && !quit; n++) {
        if (n) { BGP_REG = 0xF9; wait(4); BGP_REG = 0xFF; wait(3); }
        fe_pond = 14 + rnd(14); pond(); water = fe_pond * 8;
        win = 1; fill(0, 0, 20, 4, ' '); at(0, 3, "Score"); num(6, 3, score, 0); at(11, 3, "Stick"); num(17, 3, n + 1, 0); at(18, 3, "/5"); at(2, 2, "Ⓐ throw"); win = 0;
        fe_p = 0; bar(); up = 1; look(0); hero(); dog(8, 32, GROUND - 8, 0); hide(8, 6);
        if (n) { wait(3); BGP_REG = 0xE4; } else screen_on();
        /* landing: 40 + p * 3 / 2. The mark stands over the power that would just reach the water */
        x = (uint8_t)(((uint16_t)(water - 40) * 2) / 3);
        set_sprite_tile(12, 21 - 2); move_sprite(12, 16 + x + 8 - 4, 112 + 16);
        step = 1 + (n + 1) / 2;
        do {
            joy();
            if (up) { if (fe_p >= 127 - step) up = 0; else fe_p += step; } else { if (fe_p < step) up = 1; else fe_p -= step; }
            bar(); dog(clock & 32 ? 8 : 12, 32, GROUND - 8, 0);
        } while (!(kn & J_A) && !quit);
        if (quit) return;
        land = 40 + fe_p + (fe_p >> 1); wet = land >= water; sfx(S_OK); win = 1; line(2, ""); win = 0;
        /* it flies: 64 frames */
        fx = 24 << 8;
        for (i = 0; i < 64; i++) {
            fx += (uint16_t)(land - 24) << 2; x = fx >> 8; look(x);
            h = arc[i >> 2] + (((int8_t)(arc[(i >> 2) + 1] - arc[i >> 2]) * (int8_t)(i & 3)) >> 2);
            hero(); one(8, i & 8 ? 17 : 16, x, GROUND - h); dog(i & 8 ? 4 : 0, 32 + (i >> 1), GROUND - 8, 0); joy(); if (quit) return;
        }
        hide(12, 1);
        if (wet) { sfx(S_FALL); one(8, 20, land - 4, GROUND + 2); one(9, 21, land + 4, GROUND + 2); }
        else { sfx(S_DROP); one(8, 16, land, GROUND); }
        gift = !wet && !rnd(5);
        /* the dog runs there */
        x = 64;
        h = wet ? water - 18 : land - 12;
        while (x != h && !quit) {
            sub = x < h ? (h - x < 3 ? h - x : 3) : (x - h < 3 ? x - h : 3);
            if (x < h) x += sub; else x -= sub;
            dog(clock & 4 ? 4 : 0, x, GROUND - 8, 0); joy();
        }
        win = 1; fill(1, 2, 18, 1, ' ');
        if (wet) { at(1, 2, "Splash! 0 points"); pts = 0; }
        else {
            i = (water - land - 1) >> 2;               /* in fourths of a tile's width */
            pts = i >= 14 ? 1 : i > 1 ? 15 - i : i ? 14 : 20;
            at(1, 2, pts == 20 ? "PERFECT! +" : "Points: +"); num(pts == 20 ? 11 : 10, 2, pts, 0);
            sfx(pts > 9 ? S_WIN : S_OK);
        }
        win = 0; score += pts;
        for (i = 0; i < 70 && !quit; i++) { dog(i & 16 ? 8 : 12, x, GROUND - 8, 0); if (wet && i == 30) hide(8, 2); joy(); }
        /* and comes back */
        while (x > 32 && !quit) {
            x = x > 35 ? x - 3 : 32; look(x); hero(); dog(clock & 4 ? 4 : 0, x, GROUND - 8, 1);
            if (!wet) one(8, gift ? 18 : 16, x - 5, GROUND - 4);
            joy();
        }
        if (gift) { win = 1; line(2, ""); at(1, 2, found[rnd(6)]); at(14, 2, "?! +5"); win = 0; score += 5; sfx(S_WIN); wait(60); }
        win = 1; at(0, 3, "Score"); num(6, 3, score, 0); win = 0;
        wait(30);
    }
}
