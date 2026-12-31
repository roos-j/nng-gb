/* Domino Induction: set up the missing dominoes so that all of them fall, from the first to the last */
#include "common.h"
extern const uint8_t dom_t[], dom_g[], dom_s[];
#define NS 16
enum { D_NONE, D_SMALL, D_TALL, D_SMALL_L, D_TALL_L, D_GOAL, D_GOAL_L, D_ROCK, D_FLAT, D_FLAT2, D_FLAT3, D_SMALL_M, D_TALL_M };
uint8_t dm_row[NS], dm_sol[NS], dm_own[NS], dm_small, dm_tall, dm_cur;
#define FLOOR 8
static void show(uint8_t i, uint8_t p) { p = T_GAME + p * 3; put(3 + i, FLOOR, p); put(3 + i, FLOOR + 1, p + 1); put(3 + i, FLOOR + 2, p + 2); }
static void piece(uint8_t i) { uint8_t p = dm_row[i]; show(i, dm_own[i] ? p + 10 : p); }
static void stock(void) { fill(1, 4, 18, 1, ' '); at(1, 4, "Ⓐ small"); num(9, 4, dm_small, 0); at(11, 4, "Ⓑ tall"); num(18, 4, dm_tall, 0); }
static void make(void) {
    uint8_t i, p, s, gone, hard = score < 8 ? score : 8;
    do {
        for (i = 0; i < NS; i++) dm_row[i] = dm_sol[i] = dm_own[i] = 0;
        dm_small = dm_tall = gone = 0;
        for (p = 0; p < NS - 1; p += s) {
            s = rnd(10); s = s < 2 ? 1 : s < 7 - (hard >> 2) ? 2 : 3;
            if (p + s > NS - 1) s = NS - 1 - p;
            dm_sol[p] = s == 3 ? D_TALL : D_SMALL;
        }
        for (i = 0; i < NS - 1; i++) {
            if (!dm_sol[i]) { if (rnd(12) < hard + 1) dm_row[i] = D_ROCK; }
            else if (rnd(10) < 4 + (hard >> 1)) { gone++; if (dm_sol[i] == D_TALL) dm_tall++; else dm_small++; }
            else dm_row[i] = dm_sol[i];
        }
    } while (gone < 2 + (hard >> 2) || dm_small > 9 || dm_tall > 9);
    dm_row[NS - 1] = D_GOAL;
}
static void finger(void) { set_sprite_tile(8, 8); move_sprite(8, 24 + dm_cur * 8 + 8, 112 + 16); }
static uint8_t push(void) {            /* 1: all have fallen */
    uint8_t i, p, r, j, x;
    hide(8, 1);
    for (x = 0; x < 8; x++) { spr16(0, 0, x, 72); joy(); joy(); }
    if (!dm_row[0] || dm_row[0] == D_ROCK) {
        line(15, "No base case:"); line(16, "nothing happens."); sfx(S_BAD); return 0;
    }
    for (i = 0;;) {
        p = dm_row[i]; sfx(S_DROP);
        show(i, p == D_GOAL ? D_GOAL_L : p + 2); wait(7); if (quit) return 0;
        if (p == D_GOAL) return 1;
        r = p == D_TALL ? 3 : 2;
        for (j = i + 1; j <= i + r && j < NS && (!dm_row[j] || dm_row[j] == D_ROCK); j++);
        if (j > i + r) {                  /* it reaches nobody and lies flat */
            wait(4); show(i, D_FLAT); if (r == 3 && dm_row[i + 1] != D_ROCK) show(i + 1, D_FLAT2);
            if (dm_row[i + r - 1] != D_ROCK) show(i + r - 1, D_FLAT3);
            sfx(S_FALL); for (; j < NS && (!dm_row[j] || dm_row[j] == D_ROCK); j++);
            line(15, "The step from"); num(15, 15, i, 0); line(16, "to"); num(4, 16, j, 0); at(5 + numlen(j), 16, "is missing.");
            return 0;
        }
        i = j;
    }
}
static void draw(void) {
    uint8_t i;
    for (i = 0; i < NS; i++) piece(i);
    stock(); line(15, ""); line(16, ""); line(17, "Ⓣ push   ← → move"); spr16(0, 0, 0, 72); finger();
}
void g_domino(void) BANKED {
    uint8_t i, t;
    set_bkg_data(T_GAME, 39, dom_t); set_bkg_data(T_GAME + 39, 1, dom_g); set_sprite_data(0, 9, dom_s);
    fill(0, 11, 20, 1, T_GAME + 39); for (i = 0; i < NS; i++) { put(3 + i, 12, i > 9 ? '1' : '0' + i); if (i > 9) put(3 + i, 13, '0' + i - 10); }
    hud(0); at(1, 2, "Row"); num(5, 2, 1, 0); set_sprite_prop(8, 0);
    make(); dm_cur = 0; draw(); screen_on();
    while (lives && !quit) {
        joy(); if (quit) return;
        i = dm_cur;
        if ((kn & J_LEFT) && i) i--;
        if ((kn & J_RIGHT) && i < NS - 1) i++;
        if (i != dm_cur) { dm_cur = i; sfx(S_MOVE); finger(); }
        if (kn & (J_A | J_B)) {
            t = kn & J_A ? D_SMALL : D_TALL;
            if (dm_own[i]) {
                if (dm_row[i] == D_SMALL) dm_small++; else dm_tall++;
                dm_own[i] = 0; if (dm_row[i] == t) t = 0;
                dm_row[i] = 0; 
            } else if (dm_row[i]) { t = 0; sfx(S_BAD); }
            if (t == D_SMALL && dm_small) { dm_small--; dm_row[i] = t; dm_own[i] = 1; sfx(S_DROP); }
            if (t == D_TALL && dm_tall) { dm_tall--; dm_row[i] = t; dm_own[i] = 1; sfx(S_DROP); }
            piece(i); stock();
        }
        if (kn & J_START) {
            line(17, "");
            if (push()) {
                score++; hud(0); sfx(S_WIN); line(15, "All of them fall!"); line(17, "Ⓐ on"); wait(15); wait_key(); if (quit) return;
                num(5, 2, score + 1, 0); make(); dm_cur = 0; draw();
            } else {
                if (quit) return;
                if (lives) lives--; hud(0); line(17, "Ⓐ on"); wait(15); wait_key(); if (quit) return;
                if (lives) draw();
            }
        }
    }
}
