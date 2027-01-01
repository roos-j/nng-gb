/* Save files in cartridge RAM bank 0. The I/O lives in shop.c (bank 14). A file is stored in two parts: everything up
   to and including hints at 0xA010 + 256 * slot, and the rest at 0xA480 + 128 * slot (to NGBF: 0xA310 + OLD_STRIDE * slot; convert.c). */
#ifndef SAVE_H
#define SAVE_H
#include <stdint.h>
#include <gb/gb.h>
#include "data.h"
#define SAVE_VERSION 'G'        /* the last letter of magic: NGBG */
typedef struct {
    char magic[4]; char name[8];              /* seven letters */
    uint8_t told;            /* bit w: the person of world w has said what he or she says once, when the world is complete; worlds 8 to 10: FRESH_TOLD */
    uint8_t done[NLEVELS];   /* the best score: 1 to 100, 0: not proved yet */
    uint8_t coins[NLEVELS];
    uint16_t revealed; uint8_t last_world, last_level;
    uint16_t met;            /* bit 0: Prof. Zorn has introduced himself; MET_* (earlier builds: something else, bits 0-10) */
    uint16_t spent;
    uint8_t shop;            /* bought shop tactics (bit k = tactic NCORE_TAC + k) */
    uint8_t shop2;           /* the same for NCORE_TAC + 8 + k; then the simp packs (OWN_PACK1) */
    uint8_t hints[(NHINTS + 7) / 8];      /* bought hints, one bit each */
    uint8_t away[4];         /* the library: what is not equipped (AWAY_*), the first 32 bits; the others are behind best */
    uint16_t fresh;          /* the worlds that have not been left complete yet: then theorems retire (retire() in house.c) */
    uint8_t best[NLEVELS];   /* fewest steps so far, 0: not recorded; + BEST_SHOP: only with a shop tactic */
    uint8_t away2[15];
} Save;
/* bits of away: a theorem i is i; then the tactics, then the worlds, whose theorems can be put away all together */
#define AWAY_TAC(t) (NLEMMAS + (t))
#define AWAY_WORLD(w) (NLEMMAS + NTACTICS + (w))
#define AWAY_SMALL (NLEMMAS + NTACTICS + NWORLDS)       /* not the library's: the small font. No bit is free behind it */
void flip_away(uint8_t k) BANKED;
uint16_t retire(void) BANKED;                  /* on the world map: what no later world needs is put away, once. Which worlds have just been completed */
#define ALL_FRESH 0x7FF
#define FRESH_TOLD 0x0800                      /* bits 11 to 13 of fresh: `told` of the worlds 8 to 10 */
#define FRESH_CHEAT 0x4000                     /* and another: cheat mode (cheat_on in common.h) */
#define FRESH_GREGOR 0x8000                    /* a bit that fresh has left: Gregor has run after the hero (gregor_runs in world.c) */
uint8_t is_away(uint8_t k) BANKED;             /* house.c */
uint8_t lemma_away(uint8_t i) BANKED;          /* it or its world is; never in its own world. 255: anything at all */
#define BEST_SHOP 0x80
#define SAVE_EXT (4 + 2 + NLEVELS + 15)          /* from away on; 128 at most */
#define EXT_AT 0x480            /* not where older files have it, so that writing one file does not touch another that is not converted yet */
#define SAVE_MAIN (sizeof(Save) - SAVE_EXT)      /* 256 at most */
#define HINT_PRICE 5            /* the first one bought in a level; every further one costs twice as much (hints.c) */
#define MET_DOG 0x1000          /* the dog has given his coins */
#define DOG_COINS 20
#define MET_SB 0x2000           /* the way to the sandbox is paid for */
#define SB_PRICE 200
#define PERFECT 100              /* the score of a proof within par and with full style. It earns 10 coins per star of the level, any other its share */
#define BONUS 5                  /* coins for every step under par, with full style only */
#define NITEMS (NSHOP + 2)       /* what the shop sells: the tactics, then the two simp packs */
#define MET_FINALE 0x8000       /* Claude has thanked the hero for Fermat's Last Theorem, the credits have rolled, and he lives in the house now */
#define MET_ALFONS 0x4000       /* the shopkeeper has introduced himself */
/* the first talk with a world's person, who explains the world: bits 1-10, and bit 11 for the Tutorial */
#define MET_WORLD(w) (1U << ((w) ? (w) : 11))
#define DRAFT_BANK 1            /* of the cartridge RAM (draft.c) */
void cheat_key(uint8_t k) BANKED;
void cheat_win(uint8_t lvl) BANKED;
void cheat_world(uint8_t w) BANKED;        /* all of it; Fermat's Last Theorem only when nothing else is left (the credits follow) */
#define START_COINS 0           /* everyone begins with these */
uint16_t wallet_of(const Save *s) BANKED;
uint8_t avg_score(const Save *s, uint8_t w) BANKED;      /* results.c: of a world, or of all levels (w = NWORLDS); a level that is not proved counts 0 */
uint8_t level_result(uint8_t lvl, uint8_t steps, uint8_t old, uint8_t quiet) BANKED;     /* score, coins, best steps, the save, and the screen that shows them */
void convert(uint8_t s, Save *out) BANKED;            /* convert.c: a file of an older build: NGB2 to NGBF */
extern Save sv;
extern uint8_t cur_slot;
#define SHOP_BITS(s) ((s)->shop | (uint16_t)(s)->shop2 << 8)
uint8_t slot_read(uint8_t s, Save *out) BANKED;
void slot_write(void) BANKED;
void slot_erase(uint8_t s) BANKED;
void slot_write_to(uint8_t s, const Save *in) BANKED;
uint8_t shop_screen(void) BANKED;    /* the shop building on the world map */
#endif
