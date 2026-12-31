/* Rewrite Rush: goals come down the lane; press the arrow of the one theorem on offer that rw can use */
#include "common.h"
extern const char * const rush_names[]; extern const char * const rush_goal[]; extern const char * const rush_res[];
extern const uint8_t rush_tier_l[], rush_tier_g[], rush_lem[], rush_bg_t[], rush_bg_m[], rush_bg_n; extern const uint16_t rush_first[]; extern const uint32_t rush_app[];
uint8_t rush_right;                     /* the place of the right theorem */
static uint8_t offer[4], goal; static uint16_t hit;
static const uint8_t keys[4] = { J_UP, J_LEFT, J_RIGHT, J_DOWN };
static const char arrow[4] = { 8, 2, 11, 9 };
static void card(const char *s) {
    uint8_t l = strlen(s);
    box(0, 0, 20, 3); at((20 - l) / 2, 1, s);
}
static void deal(void) {
    uint8_t t = score < 8 ? 0 : score < 18 ? 1 : 2, lo, i, j, c;
    lo = t ? rush_tier_g[t - 1] : 0;
    i = goal; do goal = lo + rnd(rush_tier_g[t] - lo); while (goal == i);
    hit = rush_first[goal] + rnd(rush_first[goal + 1] - rush_first[goal]);
    rush_right = rnd(4);
    for (i = 0; i < 4; i++) {
        if (i == rush_right) { offer[i] = rush_lem[hit]; continue; }
        for (;;) {
            c = rnd(rush_tier_l[t ? t : 1]);
            if (rush_app[goal] >> c & 1) continue;
            for (j = 0; j < i && offer[j] != c; j++);
            if (j == i) break;
        }
        offer[i] = c;
    }
    card(rush_goal[goal]);
    win = 1;
    for (i = 0; i < 4; i++) { put(2, 1 + i, arrow[i]); at(4, 1 + i, "              "); at(4, 1 + i, rush_names[offer[i]]); }
    win = 0;
}
void g_rush(void) BANKED {
    uint8_t i, got; uint16_t y, v;
    set_bkg_data(T_GAME, rush_bg_n, rush_bg_t);
    for (i = 0; i < 32; i += 4) set_bkg_tiles(0, i, 20, 4, rush_bg_m);
    win = 1; box(0, 0, 20, 6); hud(6); win = 0; WY_REG = 88; SHOW_WIN;
    goal = 255; SCY_REG = 24; screen_on();
    while (lives && !quit) {
        SCY_REG = 24; deal();
        y = 0; v = 56 + (score < 40 ? score * 5 : 200); got = 255;            /* in 1/256 of a pixel */
        while (y < 88u * 256 && !quit) {
            joy(); y += v; SCY_REG = 24 - (uint8_t)(y >> 8);
            for (i = 0; i < 4; i++) if (kn & keys[i]) got = i;
            if (got != 255) break;
        }
        if (quit) return;
        win = 1;
        if (got == rush_right) {
            score++; hud(6); put(18, 1 + got, 4); win = 0;
            sfx(S_OK); card(rush_res[hit]); wait(score < 10 ? 45 : 30);
            win = 1; put(18, 1 + got, ' ');
        } else {
            miss(); hud(6);
            if (got != 255) put(18, 1 + got, 23);
            put(18, 1 + rush_right, 4); put(2, 1 + rush_right, 3);
            win = 0;
            for (i = 0; i < 16; i++) { SCX_REG = i & 2 ? 2 : 254; joy(); }
            SCX_REG = 0; wait(70); win = 1;
            for (i = 0; i < 4; i++) put(18, 1 + i, ' ');
        }
        win = 0;
        for (i = SCY_REG - 24; i & 0x7F && (uint8_t)(24 - SCY_REG) > 4; ) { SCY_REG += 4; joy(); if (quit) return; }     /* the card goes back up */
    }
}
