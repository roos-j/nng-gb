#pragma bank 9
/* Files of older builds become NGBF when they are read (levels and hints: oldsave.h). The cartridge RAM is on, bank 0.
   NGB2: 79 levels;  NGB3: 98 levels (the Temple of Primes had two levels where NGB4 has one
   strong-induction level: 96 (exists_prime_factor) became 95, 97 became 96);  NGB4 to NGB7: 97 levels
   NGB6: without shop2;  NGB4, NGB5: also without the second part (bought hints, best steps)
   Up to NGB7 "constructor" was for sale: the first bit of the shop. It is taught in a level now
   Up to NGB8 done was 1, or 2 for a perfect proof, a perfect level earned 22 coins more, and everything cost about twice as much
   NGB9: without the library's marks (slot_read in shop.c)
   NGB8 to NGBB: 102 levels. Advanced Multiplication World ended with 9 mul_left_cancel, 10 mul_le_left_cancel, 11 mul_right_eq_self; in NGBB with
   9 mul_right_eq_self, 10 mul_left_cancel, 11 mul_le_left_cancel. That one is gone. Up to NGBA level 7 of Algorithm World had two hints
   NGBC (build 63): worlds that had been complete before did not retire their theorems, and seven tactics retired, too
   NGBD (to build 71): without specialize, simp_all and clear; push_neg was for sale where repeat rw is now, for 50 coins
   NGBE (to build 82): without intros */
#include <gb/gb.h>
#include <string.h>
#include "data.h"
#include "save.h"
#include "prices.h"
#include "oldsave.h"
#define SRAM ((uint8_t *)0xA000)
#define OLD_EXT (OLD_HB + OLD_LEVELS)
/* 79 to 98 levels: where things are in a file now */
static void relocate(uint8_t s, const uint8_t *r, uint8_t v, Save *out) {
    uint8_t n_old = v == 3 ? 98 : v == 2 ? 79 : 97, i, j, k;
    const uint8_t *d = r + 13, *c = d + n_old, *t = c + n_old;
    memcpy(out, r, 13);
    memcpy(&out->revealed, t, 6);                         /* revealed, last_world, last_level, met */
    if (v > 3) {
        uint16_t b = t[8];
        if (v == 7) b |= (uint16_t)t[9] << 8;
        b >>= 1;
        out->shop = b; out->shop2 = b >> 8;
    }
    for (i = 0; i < n_old; i++) {
        j = i;
        if (v == 3) { if (i == 95) continue; if (i > 95) j--; }
        k = old_level[j];
        if (k != 255) { out->done[k] = d[i]; out->coins[k] = c[i]; }
    }
    if (out->done[FLT_LEVEL]) out->done[FLT_LEVEL] = 2;   /* claude's proof was not perfect before */
    if (out->last_world < 11) {
        k = old_level[old_first[out->last_world] + out->last_level];
        i = worlds[out->last_world].first;
        out->last_level = k == 255 || k < i ? 0 : k - i;
    }
    if (v > 5) {
        const uint8_t *e = SRAM + 0x310 + (uint16_t)s * OLD_EXT;
        for (i = 0; i < OLD_HINTS; i++) if ((e[i >> 3] >> (i & 7)) & 1) { k = old_hint[i]; if (k != 255) out->hints[k >> 3] |= 1 << (k & 7); }
        e += OLD_HB;
        for (i = 0; i < OLD_LEVELS; i++) if (old_level[i] != 255) out->best[old_level[i]] = e[i];
        if (out->best[FLT_LEVEL]) out->best[FLT_LEVEL] &= ~BEST_SHOP;
    }
}
/* NGB8 to NGBB: where a level, a hint and a mark of the library are now; 255: gone */
#define N_B 102
#define HINTS_B 183
#define MARKS_B 146               /* 94 theorems, then the rest (AWAY_*) */
#define L_ADV9 71
static uint8_t is_b;              /* it is NGBB */
static uint8_t new_level(uint8_t i) {
    if (i > 73) return i - 1;
    if (i < 71) return i;
    if (is_b) return i == 73 ? 255 : i == 71 ? 72 : 71;
    return i == 72 ? 255 : i == 73 ? 72 : 71;
}
static uint8_t new_hint(uint8_t i) {
    if (is_b) return i < 98 ? i : i < 100 ? i + 4 : i < 104 ? i - 2 : i < 108 ? 255 : i - 4;
    return i < 102 ? i : i < 106 ? 255 : i < 116 ? i - 4 : i < 118 ? 255 : i - 6;
}
static uint8_t new_mark(uint8_t i) {      /* newest first: 26 mul_right_eq_self, 27 mul_left_cancel */
    if (i < 26) return i;
    if (i > 28) return i - 1;
    if (is_b) return i == 26 ? 255 : i == 27 ? 27 : 26;
    return i == 27 ? 255 : i == 26 ? 26 : 27;
}
static void reorder(uint8_t s, Save *out) {
    const uint8_t *r = SRAM + 16 + (uint16_t)s * 256, *t = r + 13 + 2 * N_B, *e = SRAM + 0x310 + (uint16_t)s * EXT_STRIDE;
    uint8_t i, k, back = 0;
    is_b = r[3] == 'B';
    memcpy(out, r, 13);
    memcpy(&out->revealed, t, 10);                        /* up to shop2 */
    for (i = 0; i < N_B; i++) {
        k = new_level(i);
        if (k == 255) { back = r[13 + N_B + i]; continue; }
        out->done[k] = r[13 + i]; out->coins[k] = r[13 + N_B + i]; out->best[k] = e[i];
    }
    if (out->last_world == 7 && out->last_level > 7) {
        k = new_level(out->last_level + 63);
        out->last_level = k == 255 ? 8 : k - 63;
    }
    for (i = 0; i < HINTS_B; i++) if ((t[10 + (i >> 3)] >> (i & 7)) & 1) {
        k = new_hint(i);
        if (k != 255) out->hints[k >> 3] |= 1 << (k & 7); else back += HINT_PRICE;
    }
    if (r[3] == '8') return;                              /* (what is spent is reckoned anew there) */
    /* the coins of the level stay, and its hints are paid back */
    if (out->spent >= back) out->spent -= back;
    else { out->coins[L_ADV9] += back - (uint8_t)out->spent; out->spent = 0; }
    if (r[3] == '9') return;                              /* builds 57 and 58: everything is equipped */
    for (i = 0; i < MARKS_B; i++) {
        k = i >> 3;
        k = k < 4 ? t[33 + k] : e[N_B - 4 + k];
        if (!((k >> (i & 7)) & 1)) continue;
        k = new_mark(i);
        if (k == 255) continue;
        if (k < 32) out->away[k >> 3] |= 1 << (k & 7); else out->away2[(k >> 3) - 4] |= 1 << (k & 7);
    }
}
/* scores from what was earned, new coins from the scores, and new prices for what is bought */
static void revalue(Save *s) {
    uint8_t i, d, b;
    uint16_t c, earned = START_COINS + (s->met & MET_DOG ? DOG_COINS : 0), spent = 0, own = SHOP_BITS(s);
    for (i = 0; i < NLEVELS; i++) {
        d = s->done[i];
        if (!d) { s->coins[i] = 0; continue; }
        c = (uint16_t)s->coins[i] * 10 / old_diff[i];
        if (d == 2) c = PERFECT; else if (c > 99) c = 99; else if (!c) c = 1;
        s->done[i] = c;
        c = c * levels[i].diff / 10;
        if (!c) c = 1;
        b = s->best[i];
        if (d == 2 && b && b < levels[i].par) c += BONUS * (levels[i].par - b);
        s->coins[i] = c > 230 ? 230 : c;
        earned += s->coins[i];
    }
    for (i = 0; i < NITEMS; i++, own >>= 1) if (own & 1) spent += shop_price[i];
    for (i = 0; i < NHINTS; i++) if ((s->hints[i >> 3] >> (i & 7)) & 1) spent += HINT_PRICE;
    if (s->met & MET_SB) spent += SB_PRICE;
    s->spent = spent > earned ? earned : spent;           /* nobody has less than nothing */
}
/* from the tactics of NGBD to those of now: what is bought, and the library's marks */
static uint8_t *mark(Save *s, uint8_t k) { k >>= 3; return k < 4 ? s->away + k : s->away2 + (k - 4); }
/* the marks from k0 to k1 are n places further up now */
static void marks_up(Save *s, uint8_t k0, uint8_t k1, uint8_t n) {
    for (uint8_t k = k1 + 1; k-- > k0;) {
        uint8_t m = 1 << (k & 7), b = *mark(s, k) & m, j = k + n;
        *mark(s, k) &= ~m;
        if (b) *mark(s, j) |= 1 << (j & 7);
    }
}
/* NGBE: intros has come behind the other tactics: 131: the worlds, 142: the small font */
static void intros(Save *s) {
    s->shop2 = (s->shop2 & 0x1F) | (s->shop2 & 0x60) << 1;
    marks_up(s, 131, 142, 1);
}
static void newshop(Save *s) {
    uint16_t own = SHOP_BITS(s);
    if (own & 4) s->spent -= 50;
    own = (own & 0x7FB) | (own >> 11 & 3) << 13;
    s->shop = own; s->shop2 = own >> 8;
    marks_up(s, 128, 139, 3);                             /* 117: the shop's tactics, 128: the worlds, 139: the small font */
    *mark(s, 119) &= ~(1 << (119 & 7));
    marks_up(s, 117, 127, 1);
    intros(s);
}
void convert(uint8_t s, Save *out) BANKED {              /* (out is empty) */
    static const uint8_t back[] = {TAC_NTH, TAC_SIMP_ADD, TAC_TRIVIAL, TAC_CONTRAPOSE, TAC_ASSUMPTION, TAC_CONTRADICTION, TAC_EXFALSO};
    const uint8_t *r = SRAM + 16 + (uint16_t)s * 256;
    if (r[3] >= 'C') {
        memcpy(out, r, SAVE_MAIN); memcpy(out->best, SRAM + 0x310 + (uint16_t)s * EXT_STRIDE, SAVE_EXT);
        if (r[3] == 'E') { intros(out); return; }
        newshop(out);
        if (r[3] == 'D') return;
        for (s = 0; s < sizeof(back); s++) { uint8_t k = AWAY_TAC(back[s]); out->away2[(k >> 3) - 4] &= ~(1 << (k & 7)); }
        out->fresh = ALL_FRESH;
        return;
    }
    if (r[3] > '7') reorder(s, out);
    else relocate(s, r, r[3] - '0', out);
    newshop(out);
    if (r[3] < '9') revalue(out);
    out->fresh = ALL_FRESH;                               /* worlds that are complete retire their theorems now */
}
