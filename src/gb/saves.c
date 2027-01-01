#pragma bank 9
/* The save files in the cartridge RAM: bank SAVES_BANK, from 0xB000 on, R_SIZE bytes for each of the three. Format NGBH (since build 110), meant to last: every level, world,
   theorem, tactic and item of the shop has its own number for good (saveids.h). What a file has under a number that this build does not know stays as it is.
     0  magic "NGBH"; written last when a file is made
     4  the sum of all bytes from 6 on, brought up to date with every byte that changes
     6  name, 8    14 spent    16 last world, last level    18 flags (FL_*, R_SMALL, R_SANDBOX)    20 settings, 128 + OPT_*    21 (free)    22 shop, 32 bits
    26  worlds, 32: W_* of each    58 theorems put away, 256 bits    90 tactics put away, 64 bits
    98  scores, 255    353 coins    608 best steps    863 bought hints, 8 bits for each level    1118 end
   Zero always means: nothing yet (settings: the file is from before build 112, when they were the same for all files; it gets those that are in force). So what is new in the game is new in an old file, too.
   If the sum is wrong, the game was switched off between two bytes, or something has damaged the file: then what cannot be is put right, and the rest counts.
   Builds 101 to 109 had format NGBG in bank 0 (convert). That file stays where it is until the slot is erased. */
#include <gb/gb.h>
#include <string.h>
#include "data.h"
#include "save.h"
#include "draft.h"
#include "common.h"
#include "saveids.h"
#define VERSION 'H'
#define R_SIZE 1360
#define R_SUM 4
#define R_DATA 6
#define R_NAME 6
#define R_SPENT 14
#define R_WORLD 16
#define R_LEVEL 17
#define R_FLAGS 18
#define R_OPTS 20
#define R_SHOP 22
#define R_WORLDS 26
#define R_LEMMAS 58
#define R_TACTICS 90
#define R_DONE 98
#define R_COINS 353
#define R_BEST 608
#define R_HINTS 863
#define R_END 1118
#define R_SMALL 0x40            /* in the second byte of the flags */
#define R_SANDBOX 0x80
#define W_OPEN 1
#define W_MET 2
#define W_TOLD 4
#define W_LEFT 8                /* it has been left complete */
#define W_AWAY 16
Save sv;
uint8_t cur_slot;
static uint8_t *rec;            /* the file that is at work */
static void on(uint8_t s) { ENABLE_RAM; SWITCH_RAM(SAVES_BANK); rec = (uint8_t *)0xB000 + (uint16_t)s * R_SIZE; }
static void wr(uint16_t at, uint8_t v) {
    uint8_t *p = rec + at, old = *p;
    if (v == old) return;
    *p = v; *(uint16_t *)(rec + R_SUM) += (uint16_t)v - old;
}
static void wr_bit(uint16_t at, uint8_t k, uint8_t v) {
    uint8_t m = 1 << (k & 7), b;
    at += k >> 3; b = rec[at];
    wr(at, v ? b | m : b & ~m);
}
static uint8_t rd_bit(uint16_t at, uint8_t k) { return (rec[at + (k >> 3)] >> (k & 7)) & 1; }
static uint8_t is_file(const uint8_t *p) { return p[0] == 'N' && p[1] == 'G' && p[2] == 'B' ? p[3] : 0; }

uint16_t wallet_of(const Save *s) BANKED {
    int16_t c = s->earned + (s->flags & FL_DOG ? DOG_COINS : 0) + START_COINS - s->spent;
    return c > 0 ? c : 0;
}

/* ------------------------------------------------------------ NGBG: the first part at 0xA010 + 256 * file, the second at 0xA480 + 128 * file, both in bank 0. Things were numbered as
   they lay in build 109, and that is how the permanent numbers began, so nothing has to be looked up but the hints, which were counted through */
#define G_LEVELS 103
#define G_LEMMAS 95
#define G_TACTICS 39
#define G_WORLDS 11
#define G_DONE 13
#define G_COINS (G_DONE + G_LEVELS)
#define G_REST (G_COINS + G_LEVELS)      /* revealed 2, last world, last level, met 2, spent 2, shop 2, hints 23 */
#define G_BEST 6                         /* in the second part, behind away 4, fresh 2; then the rest of away */
#include "oldsave.h"
static const uint8_t *g_main, *g_ext;                                                        /* (pointers, and no sums with s: SDCC gets those wrong) */
static void g_file(uint8_t s) { g_main = (uint8_t *)0xA010; g_ext = (uint8_t *)0xA480; while (s--) { g_main += 256; g_ext += 128; } }
#define G2 256
static uint8_t from_g(uint16_t at) {
    const uint8_t *p = g_main; uint8_t v;
    if (at >= G2) { p = g_ext; at -= G2; }
    p += at;
    SWITCH_RAM(0); v = *p; SWITCH_RAM(SAVES_BANK); return v;
}
static uint8_t nth(uint8_t b, uint8_t k) { while (k--) b >>= 1; return b & 1; }        /* bit k of b. (f(...) >> k is compiled wrongly: SDCC loses the value) */
static uint8_t g_away(uint8_t k) { uint8_t b = k >> 3; return nth(from_g(b < 4 ? G2 + b : G2 + G_BEST + G_LEVELS - 4 + b), k & 7); }
static uint8_t g_bit(uint16_t at, uint8_t k) { return nth(from_g(at + (k >> 3)), k & 7); }
static void convert(void) {
    uint8_t i, k, b, h = 0, f;
    rec[0] = 0; memset(rec + 1, 0, R_END - 1);
    for (i = 0; i < 8; i++) wr(R_NAME + i, from_g(4 + i));
    for (i = 0; i < G_LEVELS; i++) {
        wr(R_DONE + i, from_g(G_DONE + i)); wr(R_COINS + i, from_g(G_COINS + i)); wr(R_BEST + i, from_g(G2 + G_BEST + i));
        for (k = 0; k < g_hints[i]; k++, h++) if (g_bit(G_REST + 10, h)) wr_bit(R_HINTS + i, k, 1);
    }
    wr(R_SPENT, from_g(G_REST + 6)); wr(R_SPENT + 1, from_g(G_REST + 7));
    wr(R_SHOP, from_g(G_REST + 8)); wr(R_SHOP + 1, from_g(G_REST + 9));
    b = from_g(G_REST + 2); k = from_g(G_REST + 3);
    wr(R_WORLD, b); if (b < G_WORLDS) wr(R_LEVEL, g_first[b] + k);
    for (i = 0; i < G_WORLDS; i++) {
        b = 0;
        if (g_bit(G_REST, i)) b |= W_OPEN;
        if (g_bit(G_REST + 4, i ? i : 11)) b |= W_MET;
        if (i < 8 ? nth(from_g(12), i) : g_bit(G2 + 4, i + 3)) b |= W_TOLD;
        if (!g_bit(G2 + 4, i)) b |= W_LEFT;
        if (g_away(G_LEMMAS + G_TACTICS + i)) b |= W_AWAY;
        wr(R_WORLDS + i, b);
    }
    for (i = 0; i < G_LEMMAS; i++) if (g_away(i)) wr_bit(R_LEMMAS, i, 1);
    for (i = 0; i < G_TACTICS; i++) if (g_away(G_LEMMAS + i)) wr_bit(R_TACTICS, i, 1);
    b = from_g(G_REST + 5); k = from_g(G2 + 5); f = 0;
    if (b & 0x10) f |= FL_DOG;
    if (b & 0x20) f |= FL_SB;
    if (b & 0x40) f |= FL_ALFONS;
    if (b & 0x80) f |= FL_FINALE;
    if (k & 0x40) f |= FL_CHEAT;
    if (k & 0x80) f |= FL_GREGOR;
    wr(R_FLAGS, f);
    wr(R_FLAGS + 1, (g_away(G_LEMMAS + G_TACTICS + G_WORLDS) ? R_SMALL : 0) | (g_bit(G_REST, 11) ? R_SANDBOX : 0));
    rec[1] = 'G'; rec[2] = 'B'; rec[3] = VERSION; rec[0] = 'N';          /* from now on it counts */
}

/* ------------------------------------------------------------ reading */
static uint16_t coins_of(void) {
    uint16_t c = 0;
    for (uint8_t *p = rec + R_COINS; p != rec + R_BEST; p++) c += *p;
    return c;
}
static void check(void) {
    uint16_t c = 0, i;
    uint8_t *p;
    int16_t left;
    for (p = rec + R_DATA; p != rec + R_END; p++) c += *p;
    if (c == *(uint16_t *)(rec + R_SUM)) return;
    *(uint16_t *)(rec + R_SUM) = c;
    for (i = 0; i < 8; i++) { uint8_t ch = rec[R_NAME + i]; if (!ch) break; if (ch < ' ' || ch > 'z') wr(R_NAME + i, '-'); }
    if (!rec[R_NAME]) wr(R_NAME, '-');
    for (i = 0; i < 255; i++) {
        if (rec[R_DONE + i] > PERFECT) wr(R_DONE + i, 0);
        if (rec[R_COINS + i] > 230) wr(R_COINS + i, 0);
    }
    left = coins_of() + DOG_COINS - (rec[R_SPENT] | (uint16_t)rec[R_SPENT + 1] << 8);
    if (left < 0) { c = coins_of(); wr(R_SPENT, c); wr(R_SPENT + 1, c >> 8); }
    wr(R_WORLDS, rec[R_WORLDS] | W_OPEN);
}
static uint8_t load(uint8_t s, Save *out) {
    uint8_t i, b; uint16_t m;
    on(s);
    memset(out, 0, sizeof(Save));
    b = is_file(rec);
    if (b > VERSION && b <= 'Z') return SLOT_NEW;
    if (b != VERSION) {
        g_file(s); SWITCH_RAM(0); b = is_file(g_main); SWITCH_RAM(SAVES_BANK);
        if ((b >= '2' && b <= '9') || (b >= 'A' && b < 'G')) return SLOT_OLD;
        if (b != 'G') return SLOT_EMPTY;
        convert();
    }
    check();
    if (!rec[R_OPTS]) wr(R_OPTS, 0x80 | (opts & OPT_FILE));
    memcpy(out->name, rec + R_NAME, 8);
    for (i = 0; i < NLEVELS; i++) out->done[i] = rec[R_DONE + level_id[i]];
    for (i = 0, m = 1; i < NWORLDS; i++, m <<= 1) {
        b = rec[R_WORLDS + world_id[i]];
        if (b & W_OPEN) out->revealed |= m;
        if (b & W_MET) out->met |= m;
        if (b & W_TOLD) out->told |= m;
        if (!(b & W_LEFT)) out->fresh |= m;
        if (b & W_AWAY) out->away[AWAY_WORLD(i) >> 3] |= 1 << (AWAY_WORLD(i) & 7);
    }
    for (i = 0; i < NLEMMAS; i++) if (rd_bit(R_LEMMAS, lemma_id[i])) out->away[i >> 3] |= 1 << (i & 7);
    for (i = 0; i < NTACTICS; i++) if (rd_bit(R_TACTICS, tactic_id[i])) out->away[AWAY_TAC(i) >> 3] |= 1 << (AWAY_TAC(i) & 7);
    for (i = 0, m = 1; i < NITEMS; i++, m <<= 1) if (rd_bit(R_SHOP, item_id[i])) out->shop |= m;
    out->flags = rec[R_FLAGS];
    b = rec[R_FLAGS + 1];
    if (b & R_SMALL) out->away[AWAY_SMALL >> 3] |= 1 << (AWAY_SMALL & 7);
    if (b & R_SANDBOX) out->revealed |= 1U << OWN_SB;
    out->spent = *(uint16_t *)(rec + R_SPENT);
    out->earned = coins_of();
    out->last_world = 255;
    for (i = 0; i < NWORLDS; i++) if (world_id[i] == rec[R_WORLD]) out->last_world = i;
    for (i = 0; i < NLEVELS; i++) if (level_id[i] == rec[R_LEVEL] && levels[i].world == out->last_world) out->last_level = i - worlds[levels[i].world].first;
    return SLOT_OK;
}
uint8_t slot_read(uint8_t s, Save *out) BANKED {
    uint8_t r = load(s, out);
    DISABLE_RAM;
    if (r == SLOT_OK && out == &sv) shop_owned = sv.shop;
    return r;
}

/* ------------------------------------------------------------ writing */
#define AWAY(k) ((sv.away[(k) >> 3] >> ((k) & 7)) & 1)
/* n bits of sv.away from the k-th on, each to where its number says (collected first: this is much faster than wr_bit for each) */
static void put_bits(const uint8_t *id, uint8_t n, uint8_t k, uint8_t *to) {
    static const uint8_t mask[8] = {1, 2, 4, 8, 16, 32, 64, 128};
    const uint8_t *from = sv.away + (k >> 3); uint8_t f = mask[k & 7], t, *p;
    while (n--) {
        t = *id++; p = to + (t >> 3); t = mask[t & 7];
        if (*from & f) *p |= t; else *p &= ~t;
        if (!(f <<= 1)) { f = 1; from++; }
    }
}
void slot_write(void) BANKED {
    uint8_t i, b, made, bits[R_DONE - R_LEMMAS], *d; uint16_t m;
    on(cur_slot);
    made = is_file(rec) == VERSION;
    if (!made) { rec[0] = 0; memset(rec + 1, 0, R_END - 1); wr(R_OPTS, 0x80 | (opts & OPT_FILE)); }
    for (i = 0, b = 1; i < 8; i++) { if (!sv.name[i]) b = 0; wr(R_NAME + i, b ? sv.name[i] : 0); }
    d = rec + R_DONE;
    for (i = 0; i < NLEVELS; i++) { b = level_id[i]; if (d[b] != sv.done[i]) wr(R_DONE + b, sv.done[i]); }
    for (i = 0, m = 1; i < NWORLDS; i++, m <<= 1) {
        b = 0;
        if (sv.revealed & m) b |= W_OPEN;
        if (sv.met & m) b |= W_MET;
        if (sv.told & m) b |= W_TOLD;
        if (!(sv.fresh & m)) b |= W_LEFT;
        if (AWAY(AWAY_WORLD(i))) b |= W_AWAY;
        wr(R_WORLDS + world_id[i], b);
    }
    memcpy(bits, rec + R_LEMMAS, sizeof(bits));
    put_bits(lemma_id, NLEMMAS, 0, bits);
    put_bits(tactic_id, NTACTICS, AWAY_TAC(0), bits + (R_TACTICS - R_LEMMAS));
    d = rec + R_LEMMAS;
    for (i = 0; i < sizeof(bits); i++) if (d[i] != bits[i]) wr(R_LEMMAS + i, bits[i]);
    for (i = 0, m = 1; i < NITEMS; i++, m <<= 1) wr_bit(R_SHOP, item_id[i], (sv.shop & m) != 0);
    wr(R_FLAGS, sv.flags);
    wr(R_FLAGS + 1, (AWAY(AWAY_SMALL) ? R_SMALL : 0) | ((sv.revealed >> OWN_SB) & 1 ? R_SANDBOX : 0));
    wr(R_SPENT, sv.spent); wr(R_SPENT + 1, sv.spent >> 8);
    b = sv.last_world;
    wr(R_WORLD, b < NWORLDS ? world_id[b] : 255);
    wr(R_LEVEL, b < NWORLDS ? level_id[worlds[b].first + sv.last_level] : 255);
    if (!made) { rec[1] = 'G'; rec[2] = 'B'; rec[3] = VERSION; rec[0] = 'N'; }
    DISABLE_RAM;
    shop_owned = sv.shop;
}
void slot_erase(uint8_t s) BANKED {
    on(s); rec[0] = 0; memset(rec + 1, 0, R_SIZE - 1);
    g_file(s); SWITCH_RAM(0); *(uint8_t *)g_main = 0;        /* (or the older file would come back) */
    memset((uint8_t *)g_main + 1, 0, 255); memset((uint8_t *)g_ext, 0, 128);
    DISABLE_RAM;
    draft_drop(s, 255);
}
/* the settings of the current file */
uint8_t slot_opts(void) BANKED { uint8_t v; on(cur_slot); v = rec[R_OPTS] & OPT_FILE; DISABLE_RAM; return v; }
void slot_set_opts(void) BANKED { on(cur_slot); wr(R_OPTS, 0x80 | (opts & OPT_FILE)); DISABLE_RAM; }
static uint16_t place(uint8_t what, uint8_t lvl) { on(cur_slot); return (what == LV_COINS ? R_COINS : what == LV_BEST ? R_BEST : R_HINTS) + level_id[lvl]; }
uint8_t lv_get(uint8_t what, uint8_t lvl) BANKED { uint8_t v = rec[place(what, lvl)]; DISABLE_RAM; return v; }
void lv_put(uint8_t what, uint8_t lvl, uint8_t v) BANKED { wr(place(what, lvl), v); DISABLE_RAM; }
uint8_t lv_won(uint8_t lvl, uint8_t coins, uint8_t best) BANKED {
    uint8_t had = lv_get(LV_COINS, lvl), b = lv_get(LV_BEST, lvl);
    if (coins > had) { lv_put(LV_COINS, lvl, coins); sv.earned += coins - had; }
    if (!b || best < b) lv_put(LV_BEST, lvl, best);           /* (one with automation, BEST_SHOP, only counts while there is none without) */
    return had;
}
