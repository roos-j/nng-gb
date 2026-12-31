/* Euclid's Tiles: cut the largest square off a rectangle until nothing is left */
#include "common.h"
extern const uint8_t euclid_t[];
uint8_t eu_w, eu_h; static uint8_t ex, ey;
#define T_TABLE T_GAME
#define T_DOUGH (T_GAME + 1)
#define T_PIECE (T_GAME + 3)
#define T_KNIFE (T_GAME + 13)
#define T_OVER (T_GAME + 23)
static uint8_t gcd(uint8_t a, uint8_t b) { uint8_t t; while (b) { t = a % b; a = b; b = t; } return a; }
static uint8_t squares(uint8_t a, uint8_t b) { uint8_t n = 0, t; while (b) { n += a / b; t = a % b; a = b; b = t; } return n; }
static void square(uint8_t n, uint8_t t) {
    uint8_t i, j;
    if (n == 1) { put(ex, ey, t + 9); return; }
    for (j = 0; j < n; j++) for (i = 0; i < n; i++) put(ex + i, ey + j, t + (j == 0 ? 0 : j == n - 1 ? 6 : 3) + (i == 0 ? 0 : i == n - 1 ? 2 : 1));
}
static void dough(uint8_t n) {
    uint8_t i, j;
    for (j = 0; j < n; j++) for (i = 0; i < n; i++) put(ex + i, ey + j, i < eu_w && j < eu_h ? T_DOUGH + ((i + ex + j + ey) & 1) : T_TABLE);
}
static void sizes(void) {
    fill(0, 16, 20, 2, ' '); num(1, 16, eu_w, 0); at(2 + numlen(eu_w), 16, "×"); num(4 + numlen(eu_w), 16, eu_h, 0); at(10, 16, "Hold Ⓐ");
}
void g_euclid(void) BANKED {
    uint8_t w, h, n, m, t, x, speed, bad;
    set_bkg_data(T_GAME, 24, euclid_t); hud(0); fill(0, 1, 20, 15, T_TABLE); screen_on();
    while (lives && !quit) {
        do { w = 4 + rnd(score < 8 ? 9 : 15); h = 3 + rnd(score < 8 ? 7 : 11); n = squares(w, h); } while (w <= h || n < 2 || n > (score < 8 ? 4 : 9));
        eu_w = w; eu_h = h;
        fill(0, 1, 20, 15, T_TABLE);
        ex = (20 - w) / 2; ey = 1 + (15 - h) / 2;
        for (n = 0; n < h; n++) for (m = 0; m < w; m++) put(ex + m, ey + n, T_DOUGH + ((ex + m + ey + n) & 1));
        sizes();
        while (eu_w && eu_h && lives && !quit) {
            speed = score < 60 ? 14 - score / 6 : 4;
            m = eu_w < eu_h ? eu_w : eu_h; n = 0;
            do joy(); while (!(kn & J_A) && !quit);
            t = speed; n = 1; square(1, T_KNIFE); sfx(S_TICK); bad = 0;
            while (!quit) {
                joy();
                if (!(k & J_A)) break;
                if (!--t) {
                    if (n == m) { bad = 1; break; }
                    n++; t = speed; square(n, T_KNIFE); sfx(S_TICK);
                }
            }
            if (quit) return;
            if (n == m && !bad) {
                square(n, T_PIECE); sfx(S_DROP); score++; hud(0);
                if (eu_w > eu_h) { ex += n; eu_w -= n; } else { ey += n; eu_h -= n; }
                if (eu_w && eu_h) sizes();
            } else {
                miss(); hud(0);
                if (bad) for (x = 0; x < n; x++) put(ex + (eu_w < eu_h ? eu_w - 1 : x), ey + (eu_w < eu_h ? x : eu_h - 1), T_OVER);
                fill(0, 16, 20, 2, ' '); at(1, 16, bad ? "Too large!" : "A larger one fits!");
                wait(70); dough(n); sizes();
            }
        }
        if (quit || !lives) break;
        fill(0, 16, 20, 2, ' '); at(1, 16, "gcd("); num(5, 16, w, 0); x = 5 + numlen(w); put(x, 16, ','); num(x + 1, 16, h, 0); x += 1 + numlen(h);
        at(x, 16, ") ="); num(x + 4, 16, gcd(w, h), 0); at(1, 17, "Ⓐ on");
        sfx(S_WIN); wait(15); wait_key();
    }
}
