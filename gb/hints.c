#pragma bank 55
/* Hints: which ones fit the position, buying them (HINT_PRICE coins each, kept for good) and showing them. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "engine.h"
#include "data.h"
#include "save.h"
#include "modemem.h"

uint16_t blob_copy(uint16_t id, uint8_t *dst, uint16_t max);
void hint_get(uint16_t i, Hint *out) BANKED;
extern uint8_t cur_level;
#define ABUF (MM.p.abuf)
static uint8_t hint_match[24], nhm;

static uint8_t anchor_matches(uint16_t aid) {
    Goal *g = &st.g[0];
    uint8_t *p = ABUF, l, nh, used[MAXH];
    blob_copy(aid, ABUF, sizeof(ABUF));
    if (!eq_bytes(p, g->t)) return 0;
    l = tlen(p); p += l; nh = *p++;
    if (nh != g->nh) return 0;
    memset(used, 0, MAXH);
    for (uint8_t i = 0; i < nh; i++) {
        uint8_t ok = 0;
        for (uint8_t j = 0; j < g->nh; j++) if (!used[j] && eq_bytes(p, g->h[j].e)) { used[j] = 1; ok = 1; break; }
        if (!ok) return 0;
        p += tlen(p);
    }
    return 1;
}
/* the hints for this position, the extra help after the plain hints */
static void compute_hints(void) {
    const Level *lv = &levels[cur_level];
    Hint h;
    nhm = 0;
    if (!st.ng) return;
    for (uint8_t pass = 0; pass < 2; pass++)
        for (uint8_t i = 0; i < lv->nhint && nhm < 24; i++) {
            hint_get(lv->hint0 + i, &h);
            if (h.hidden == pass && anchor_matches(h.anchor)) hint_match[nhm++] = lv->hint0 + i;
        }
}
#define OWNED(i) ((sv.hints[(i) >> 3] >> ((i) & 7)) & 1)
/* "Hint 1 of 2" */
static void hint_title(char *b, uint8_t k, uint8_t hidden) {
    uint8_t n;
    strcpy(b, hidden ? "More help" : "Hint"); n = strlen(b);
    if (nhm > 1) { b[n++] = ' '; b[n++] = '1' + k; b[n++] = '/'; b[n++] = '0' + nhm; }
    b[n] = 0;
}
static uint8_t buy(uint8_t i, const char *title) {
    uint16_t w = wallet_of(&sv);
    uint8_t can = w >= HINT_PRICE, k;
    cls(); header(title);
    frame(1, 3, 18, 12);
    put(3, 5, "Buy this hint?", 0);
    put(3, 7, "Price", 0); put_num(15, 7, HINT_PRICE, 0); putc_at(16, 7, C_COIN);
    put(3, 8, "You have", 0); put_num(w > 999 ? 12 : w > 99 ? 13 : w > 9 ? 14 : 15, 8, w, 0); putc_at(16, 8, C_COIN);
    put(3, 10, can ? "You keep it." : "Not enough coins", 0);
    keys(17, can ? "A:buy  B:back" : "B:back");
    if (!can) sfx(SFX_ERR);
    flush(); wait_release();
    while (1) {
        k = getkey();
        if (k & J_B) { sfx(SFX_BACK); return 0; }
        if (!(k & J_A)) continue;
        if (!can) { sfx(SFX_ERR); continue; }
        sv.spent += HINT_PRICE;
        sv.hints[i >> 3] |= 1 << (i & 7);
        slot_write();
        sfx(SFX_COIN);
        return 1;
    }
}
void show_hints(void) BANKED {
    char title[20];
    Hint h;
    uint8_t k, i;
    compute_hints();
    if (!nhm) {
        cls(); header("Hint"); frame(1, 3, 18, 11);
        put(3, 5, "No hint here.", 0); put(3, 7, "Try undoing", 0); put(3, 8, "some steps.", 0);
        keys(17, "B:back"); flush(); wait_release();
        while (!(getkey() & (J_A | J_B)));
        return;
    }
    for (k = 0; k < nhm; k++) {
        i = hint_match[k];
        hint_get(i, &h);
        hint_title(title, k, h.hidden);
        if (!OWNED(i) && !buy(i, title)) return;
        show_text_id(h.text, title, k + 1 < nhm ? "A:next" : "A:ok");
        wait_release();
    }
}
