/* Nim against Gregor: he never makes a mistake. You choose who starts, so you can always win */
#include "common.h"
extern const uint8_t nim_t[];
uint8_t nim_n, nim_max; static uint8_t n0;
static void stone(uint8_t i, uint8_t p) {
    uint8_t x = 3 + (i % 7) * 2, y = 2 + (i / 7) * 2, t = T_GAME + 16 + p * 4;
    put(x, y, t); put(x + 1, y, t + 1); put(x, y + 1, t + 2); put(x + 1, y + 1, t + 3);
}
static void say(const char *a, const char *b) { fill(5, 10, 15, 3, ' '); at(6, 10, a); at(6, 11, b); }
static void count(void) { at(1, 14, "Stones"); num(8, 14, nim_n, 2); }
static void take(uint8_t n) {
    uint8_t i;
    for (i = 1; i <= n; i++) stone(nim_n - i, 1);
    wait(35);
    while (n-- && !quit) { stone(--nim_n, 2); sfx(S_DROP); count(); wait(12); }
}
static uint8_t choose(void) {
    uint8_t n = 1, m = 0, i;
    at(1, 16, "Take ←   →   Ⓐ");
    for (;;) {
        if (n != m) {
            for (i = 1; i <= nim_max && i <= nim_n; i++) stone(nim_n - i, i <= n);
            num(8, 16, n, 0); m = n;
        }
        joy(); if (quit) return 0;
        if ((kn & (J_RIGHT | J_UP)) && n < nim_max && n < nim_n) { n++; sfx(S_MOVE); }
        if ((kn & (J_LEFT | J_DOWN)) && n > 1) { n--; sfx(S_MOVE); }
        if (kn & J_A) { fill(1, 16, 18, 1, ' '); return n; }
    }
}
void g_nim(void) BANKED {
    uint8_t i, mine;
    set_bkg_data(T_GAME + 16, 12, nim_t); hud(0);
    for (i = 0; i < 20; i++) { put(i, 1, T_LIGHT); put(i, 8, T_LIGHT); }
    fill(0, 2, 20, 6, T_LIGHT); face(4, 1, 9); at(6, 9, "Gregor:");
    screen_on();
    while (lives && !quit) {
        nim_max = score < 3 ? 3 : 2 + rnd(4);
        nim_n = n0 = score < 3 ? 9 + rnd(9) : 12 + rnd(10);
        for (i = 0; i < 21; i++) { if (i < nim_n) stone(i, 0); else stone(i, 2); }
        count(); at(11, 14, "Take 1-"); put(18, 14, '0' + nim_max);
        say("Who starts?", "");
        line(16, "Ⓐ I do   Ⓑ Gregor");
        do joy(); while (!(kn & (J_A | J_B)) && !quit);
        mine = !!(kn & J_A); line(16, ""); say("", "");
        while (nim_n && !quit) {
            if (mine) { i = choose(); if (quit) return; take(i); }
            else {
                i = nim_n % (nim_max + 1);
                say(i ? "I take" : "Hm. I take", ""); wait(45);
                if (!i) i = 1 + rnd(nim_max);
                if (i > nim_n) i = nim_n;
                put(nim_n % (nim_max + 1) ? 13 : 17, 10, '0' + i); take(i); wait(20);
            }
            mine ^= 1;
        }
        if (quit) return;
        if (!mine) { score++; sfx(S_WIN); say("You have won.", "Hmpf."); }          /* (the turn has already passed on) */
        else { miss(); say("The last one", "is mine."); }
        hud(0); line(16, "Ⓐ on"); wait(15); wait_key(); line(16, "");
    }
}
