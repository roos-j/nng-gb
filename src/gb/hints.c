#pragma bank 55
/* Hints: which ones fit the position, buying them (5 coins, 10 for the second one in the same level and so on; kept for good) and showing them. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "engine.h"
#include "data.h"
#include "save.h"
#include "modemem.h"
#include "npc.h"

uint16_t blob_copy(uint16_t id, uint8_t *dst, uint16_t max);
void hint_get(uint16_t i, Hint *out) BANKED;
extern uint8_t cur_level;
#define ABUF (MM.p.abuf)
static uint8_t hint_match[8], nhm;      /* those that fit: the how manieth of the level */
static uint16_t hint_first;              /* the number of the level's first one */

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
    nhm = 0; hint_first = 0;
    for (const Level *l = levels; l != lv; l++) hint_first += l->nhint;
    if (!st.ng) return;
    for (uint8_t pass = 0; pass < 2; pass++)
        for (uint8_t i = 0; i < lv->nhint && nhm < 8; i++) {
            hint_get(hint_first + i, &h);
            if (h.hidden == pass && anchor_matches(h.anchor)) hint_match[nhm++] = i;
        }
}
static uint8_t owned(uint8_t i) { uint8_t b = lv_get(LV_HINTS, cur_level); while (i--) b >>= 1; return b & 1; }       /* (lv_get(...) >> i is compiled wrongly: SDCC loses the value) */
/* "Hint 1 of 2" */
static void hint_title(char *b, uint8_t k, uint8_t hidden) {
    uint8_t n;
    strcpy(b, hidden ? "More help" : "Hint"); n = strlen(b);
    if (nhm > 1) { b[n++] = ' '; b[n++] = '1' + k; b[n++] = '/'; b[n++] = '0' + nhm; }
    b[n] = 0;
}
/* the person of the world offers the hint; 1 once it is paid */
static uint8_t buy(uint8_t i, const char *title) {
    char b[120];
    uint8_t w = levels[cur_level].world, price = HINT_PRICE, had = lv_get(LV_HINTS, cur_level);
    if (had) price = 2 * HINT_PRICE;   /* every further one in a level */
    cls(); header(title);
    putc_at(15, 0, C_COIN | INV); put_num(16, 0, wallet_of(&sv), INV);
    npc_offer(b, w, price);
    if (!person_say(w, 2, b, w ? price : FREE)) return 0;            /* (in the Tutorial they are free) */
    if (w) sv.spent += price;
    had |= 1 << i; lv_put(LV_HINTS, cur_level, had);
    slot_write();
    sfx(w ? SFX_COIN : SFX_MOVE);
    return 1;
}
/* is there one for this position? Else the help does not offer any */
uint8_t hints_here(void) BANKED { compute_hints(); return nhm != 0; }
/* (after hints_here) */
void show_hints(void) BANKED {
    char title[22];
    Hint h;
    uint8_t k, i, w = levels[cur_level].world, sold, n;
    uint16_t c, d;
    for (k = 0; k < nhm; k++) {
        i = hint_match[k];
        hint_get(hint_first + i, &h);
        hint_title(title, k, h.hidden);
        sold = !owned(i);
        if (sold && !buy(i, title)) return;
        for (n = strlen(title); n < 14; ) title[n++] = ' ';              /* the coins stay in sight, where they were */
        title[n++] = C_COIN;
        for (c = wallet_of(&sv), d = 1000; d; c %= d, d /= 10) if (c >= d || d == 1 || title[n - 1] != C_COIN) title[n++] = '0' + c / d;
        title[n] = 0;
        narrate(w);
        show_text_id(h.text, title, k + 1 < nhm ? "A:next" : "A:ok");
        wait_release();
    }
}
