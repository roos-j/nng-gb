/* Tauto or not? A statement of logic, and little time. The letters change places every time */
#include "common.h"
extern const char * const tauto_a[]; extern const char * const tauto_b[]; extern const char * const tauto_c[]; extern const uint8_t tauto_vars[], tauto_bad[], tauto_tier[];
uint8_t tauto_true;
static uint8_t perm[3], last[8], n_last;
static const uint8_t perms[6][3] = { { 0, 1, 2 }, { 1, 0, 2 }, { 0, 2, 1 }, { 2, 1, 0 }, { 1, 2, 0 }, { 2, 0, 1 } };
static void show(uint8_t y, const char *s) {
    uint8_t x = 1 + (18 - strlen(s)) / 2; char c;
    fill(1, y, 18, 1, ' ');
    while ((c = *s++)) put(x++, y, c >= 'P' && c <= 'R' ? 'P' + perm[c - 'P'] : c);
}
static void say(const char *a, const char *b, const char *c) {
    at(6, 13, a); at(6, 14, b); at(6, 15, c);
}
static void against(uint8_t q) {
    uint8_t i, y = 13, v, m;
    fill(5, 12, 15, 4, ' '); at(6, 12, "Look:");
    for (v = 0; v < 3; v++) for (i = 0; i < tauto_vars[q]; i++) if (perm[i] == v) {
        m = tauto_bad[q]; if (i) m >>= i;
        put(6, y, 'P' + v); if (m & 1) at(8, y, "is true"); else at(8, y, "is false");
        y++;
    }
}
void g_tauto(void) BANKED {
    uint8_t q, lo, hi, t, i, step, got;
    box(0, 2, 20, 6); face(1, 1, 12); at(1, 10, "Ⓐ true"); at(12, 10, "Ⓑ false"); hud(0); n_last = 0;
    screen_on();
    while (lives && !quit) {
        i = score < 6 ? 0 : score < 16 ? 1 : 2; lo = i ? tauto_tier[i - 1] : 0; hi = tauto_tier[i];
        if (i == 2 && !rnd(3)) lo = tauto_tier[0];
        do { q = lo + rnd(hi - lo); for (i = 0; i < 8 && i < n_last && last[i] != q; i++); } while (i < 8 && i < n_last);
        last[n_last & 7] = q; if (++n_last == 16) n_last = 8;
        tauto_true = tauto_bad[q] == 255;
        memcpy(perm, perms[rnd(6)], 3);
        if (tauto_vars[q] < 3) memcpy(perm, perms[rnd(2)], 3);
        if (tauto_vars[q] == 1) perm[0] = rnd(3);
        fill(1, 3, 18, 4, ' ');
        i = *tauto_c[q] ? 3 : 4; show(i, tauto_a[q]); show(i + 1, tauto_b[q]); show(i + 2, tauto_c[q]);
        fill(1, 8, 18, 1, T_FULL);
        step = score < 22 ? 35 - score / 2 : 24;             /* frames per piece of the bar */
        got = 0;
        for (t = 18; t && !got && !quit; t--) {
            for (i = step; i && !got && !quit; i--) { joy(); if (kn & (J_A | J_B)) got = kn; }
            if (!got) { put(t, 8, T_EMPTY); if (t < 6) sfx(S_TICK); }
        }
        if (quit) return;
        if (got && !(got & J_A) == !tauto_true) {
            score++; sfx(S_OK); hud(0);
            fill(5, 12, 15, 4, ' ');
            at(6, 12, "Herr K.:");
            if (tauto_true) say(rnd(2) ? "Correct." : "Quite so.", "", ""); else against(q);
            wait(tauto_true ? 40 : 90);
        } else {
            miss(); hud(0);
            if (tauto_true) { fill(5, 12, 15, 4, ' '); at(6, 12, "Herr K.:"); say(got ? "It is true." : "Too late.", got ? "There is no" : "It was true.", got ? "way around it." : ""); }
            else { against(q); at(12, 12, got ? "" : "Late."); }
            at(1, 17, "Ⓐ on"); wait_key(); fill(1, 17, 6, 1, ' ');
        }
        fill(5, 12, 15, 4, ' ');
    }
}
