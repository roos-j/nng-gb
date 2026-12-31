/* Prime Sieve: numbers fall, only the primes may be caught */
#include "common.h"
extern const uint8_t sieve_spr[], sieve_ball[], sieve_div[], sieve_bg_t[], sieve_bg_m[], sieve_bg_n;
#define NB 4
uint8_t sv_n[NB], sv_x[NB], sv_px; static uint16_t sv_y[NB];            /* n 0: free */
static const uint8_t false_friends[8] = { 57, 57, 57, 51, 91, 87, 39, 49 };
static void tell(uint8_t n) {
    uint8_t d = sieve_div[n - 2], x;
    fill(0, 17, 20, 1, ' ');
    num(1, 17, n, 0); x = 1 + numlen(n);
    if (!d) at(x + 1, 17, "was a prime!");
    else { at(x + 1, 17, "= "); num(x + 3, 17, d, 0); at(x + 5, 17, "× "); num(x + 7, 17, n / d, 0); }
}
static void spawn(uint8_t i) {
    uint8_t n, top = score < 6 ? 28 : score < 15 ? 58 : 98, want = rnd(20) < 9, j;
    if (!want && score > 3 && !rnd(5)) n = false_friends[rnd(8)];
    else do n = 2 + rnd(top); while ((sieve_div[n - 2] == 0) != want);
    for (j = 0; j < NB; j++) if (sv_n[j] == n) return;
    set_sprite_data(16 + i * 4, 4, sieve_ball + (uint16_t)(n - 2) * 64);
    sv_n[i] = n; sv_x[i] = 26 + rnd(93); sv_y[i] = 8 << 8;
}
void g_sieve(void) BANKED {
    uint8_t i, y, timer = 30, note = 0; uint16_t v;
    set_bkg_data(T_GAME, sieve_bg_n, sieve_bg_t); set_bkg_tiles(0, 1, 20, 16, sieve_bg_m);
    set_sprite_data(0, 11, sieve_spr);
    for (i = 0; i < NB; i++) sv_n[i] = 0;
    sv_px = 68; hud(0); screen_on();
    while (lives && !quit) {
        joy();
        i = k & J_B ? 3 : 2;
        if ((k & J_LEFT) && sv_px > 24) sv_px -= i;
        if ((k & J_RIGHT) && sv_px < 114) sv_px += i;
        for (i = 0; i < 3; i++) { set_sprite_tile(i, i); set_sprite_prop(i, 0); move_sprite(i, sv_px + 8 + i * 8, 104 + 16); }
        spr16(4, clock & 16 && k & (J_LEFT | J_RIGHT) ? 7 : 3, sv_px + 4, 111);
        v = 110 + (score < 60 ? score * 4 : 240);
        if (!--timer) {
            timer = score < 40 ? 100 - score : 60;
            for (i = 0; i < NB && sv_n[i]; i++);
            if (i < NB) spawn(i);
        }
        for (i = 0; i < NB; i++) if (sv_n[i]) {
            sv_y[i] += v; y = sv_y[i] >> 8;
            if (y >= 92 && y < 102 && sv_x[i] + 12 > sv_px && sv_x[i] < sv_px + 20) {          /* in the basket */
                if (sieve_div[sv_n[i] - 2]) { tell(sv_n[i]); miss(); note = 200; } else { score++; sfx(S_OK); }
                hud(0); sv_n[i] = 0; y = 200;
            } else if (y >= 111) {
                if (!sieve_div[sv_n[i] - 2]) { tell(sv_n[i]); miss(); hud(0); note = 200; } else sfx(S_TICK);
                sv_n[i] = 0; y = 200;
            }
            if (sv_n[i]) spr16(8 + i * 4, 16 + i * 4, sv_x[i], y); else hide(8 + i * 4, 4);
        }
        if (note && !--note) fill(0, 17, 20, 1, ' ');
    }
    if (!quit) wait(90);
}
