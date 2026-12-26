#pragma bank 9
/* Files of older builds become NGBA when they are read (levels and hints: oldsave.h). The cartridge RAM is on, bank 0.
   NGB2: 79 levels;  NGB3: 98 levels (the Temple of Primes had two levels where NGB4 has one
   strong-induction level: 96 (exists_prime_factor) became 95, 97 became 96);  NGB4 to NGB7: 97 levels
   NGB6: without shop2;  NGB4, NGB5: also without the second part (bought hints, best steps)
   Up to NGB7 "constructor" was for sale: the first bit of the shop. It is taught in a level now
   Up to NGB8 done was 1, or 2 for a perfect proof, a perfect level earned 22 coins more, and everything cost about twice as much
   NGB9: without the library's marks (slot_read in shop.c) */
#include <gb/gb.h>
#include <string.h>
#include "data.h"
#include "save.h"
#include "prices.h"
#include "oldsave.h"
#define SRAM ((uint8_t *)0xA000)
#define OLD_EXT (OLD_HB + OLD_LEVELS)
/* 79 to 98 levels: where things are in a file of 102 */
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
void convert(uint8_t s, Save *out) BANKED {
    const uint8_t *r = SRAM + 16 + (uint16_t)s * 256;
    if (r[3] == '8') { memcpy(out, r, SAVE_MAIN); memcpy(out->best, SRAM + 0x310 + (uint16_t)s * EXT_STRIDE, SAVE_EXT); }
    else relocate(s, r, r[3] - '0', out);
    revalue(out);
}
