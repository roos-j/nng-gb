/* The save files. What the game works with is Save, in the work RAM: the scores of all levels and the marks. The coins, the best steps and the bought hints of a level stay
   in the cartridge RAM and are read and written there, one level at a time (lv_get, lv_put).
   In the cartridge RAM everything has its place by a number that never changes (save_ids.json, saveids.h): levels, worlds, theorems, tactics and what the shop sells may
   move, come and go, and the files stay as they are. saves.c reads and writes them, and describes the format. */
#ifndef SAVE_H
#define SAVE_H
#include <stdint.h>
#include <gb/gb.h>
#include "data.h"
typedef struct {
    char name[9];
    uint8_t done[NLEVELS];   /* the best score: 1 to 100, 0: not proved yet */
    /* bit w: world w */
    uint16_t revealed;       /* it is to be seen on the map; bit OWN_SB: the sandbox */
    uint16_t met;            /* its person has explained it, at the first talk */
    uint16_t told;           /* its person has said what he or she says once, when it is complete */
    uint16_t fresh;          /* it has not been left complete yet: then theorems retire (retire() in house.c) */
    uint8_t last_world, last_level;
    uint16_t flags;          /* FL_* */
    uint16_t spent;          /* (may be below zero) */
    uint16_t earned;         /* the coins of all levels, added up when the file is read */
    uint16_t shop;           /* bit k: the shop's k-th item is bought: tactic NCORE_TAC + k, then the simp packs */
    uint8_t away[(NLEMMAS + NTACTICS + NWORLDS) / 8 + 1];        /* the library: what is not equipped (AWAY_*) */
} Save;
#define OWN_SB NWORLDS
typedef char worlds_fit[NWORLDS < 16 ? 1 : -1];          /* (more: wider marks here; the files have room for 32) */
#define FL_DOG 0x01              /* the dog has given his coins */
#define FL_SB 0x02               /* the way to the sandbox is paid for */
#define FL_ALFONS 0x04           /* the shopkeeper has introduced himself */
#define FL_FINALE 0x08           /* Claude has thanked the hero for Fermat's Last Theorem, the credits have rolled, and he lives in the house now */
#define FL_CHEAT 0x10            /* cheat mode (cheat_on in common.h) */
#define FL_GREGOR 0x20           /* Gregor has run after the hero (gregor_runs in world.c) */
/* bits of away: a theorem i is i; then the tactics, then the worlds, whose theorems can be put away all together */
#define AWAY_TAC(t) (NLEMMAS + (t))
#define AWAY_WORLD(w) (NLEMMAS + NTACTICS + (w))
#define AWAY_SMALL (NLEMMAS + NTACTICS + NWORLDS)       /* not the library's: the small font */
void flip_away(uint8_t k) BANKED;
uint16_t retire(void) BANKED;                  /* on the world map: what no later world needs is put away, once. Which worlds have just been completed */
#define ALL_FRESH ((1U << NWORLDS) - 1)
uint8_t is_away(uint8_t k) BANKED;             /* house.c */
uint8_t lemma_away(uint8_t i) BANKED;          /* it or its world is; never in its own world. 255: anything at all */
#define BEST_SHOP 0x80
#define HINT_PRICE 5            /* the first one bought in a level; every further one costs twice as much (hints.c) */
#define DOG_COINS 20
#define SB_PRICE 200
#define PERFECT 100              /* the score of a proof within par and with full style. It earns 10 coins per star of the level, any other its share */
#define BONUS 5                  /* coins for every step under par, with full style only */
#define NITEMS (NSHOP + 2)       /* what the shop sells: the tactics, then the two simp packs */
typedef char items_fit[NITEMS <= 16 ? 1 : -1];           /* (more: a wider shop_owned; the files have room for 32) */
#define DRAFT_BANK 1            /* of the cartridge RAM (draft.c) */
void cheat_key(uint8_t k) BANKED;
void cheat_win(uint8_t lvl) BANKED;
void cheat_world(uint8_t w) BANKED;        /* all of it; Fermat's Last Theorem only when nothing else is left (the credits follow) */
#define START_COINS 0           /* everyone begins with these */
uint16_t wallet_of(const Save *s) BANKED;
uint8_t avg_score(const Save *s, uint8_t w) BANKED;      /* results.c: of a world, or of all levels (w = NWORLDS); a level that is not proved counts 0 */
uint8_t level_result(uint8_t lvl, uint8_t steps, uint8_t old, uint8_t quiet) BANKED;     /* score, coins, best steps, the save, and the screen that shows them */
extern Save sv;
extern uint8_t cur_slot;
#define SAVES_BANK 9            /* of the cartridge RAM, its upper half: the lower one is the sandbox's (SB_MAX_NODE), and undo leaves all of it out (undo_goal) */
#define SLOT_EMPTY 0
#define SLOT_OK 1
#define SLOT_OLD 2              /* from before build 101 */
#define SLOT_NEW 3              /* from a later version of the game */
uint8_t slot_read(uint8_t s, Save *out) BANKED;          /* SLOT_* */
void slot_write(void) BANKED;
void slot_erase(uint8_t s) BANKED;                       /* nothing of it is left */
uint8_t slot_opts(void) BANKED;                          /* the settings of the current file (OPT_FILE) */
void slot_set_opts(void) BANKED;
void opts_gone(uint8_t s) BANKED;                        /* menu.c: file s is erased. If it was played last, the settings are as they are at first */
void opts_new(void) BANKED;                              /* the settings of a new game */
/* of a level of the current file: the coins it has earned, the fewest steps so far (0: not recorded; + BEST_SHOP: only with a shop tactic), the bought hints (bit k: its k-th) */
enum { LV_COINS, LV_BEST, LV_HINTS };
uint8_t lv_get(uint8_t what, uint8_t lvl) BANKED;
void lv_put(uint8_t what, uint8_t lvl, uint8_t v) BANKED;
uint8_t lv_won(uint8_t lvl, uint8_t coins, uint8_t best) BANKED;      /* keeps what is better than before; returns the coins it had */
uint8_t shop_screen(void) BANKED;    /* the shop building on the world map */
#endif
