/* The people of the worlds (npc.c, bank 8; data from gen_npcs.py) */
#ifndef NPC_H
#define NPC_H
#include <stdint.h>
#include "data.h"
#include <gb/gb.h>
typedef struct { const char *name; uint16_t pitch; const uint8_t *say[5]; } Npc;   /* TALK_* */
extern const Npc npcs[17];                /* 0-10: one for each world; then those on the map */
extern const uint8_t npc_fig[22][128], npc_face[17][256];
#define NPC_BANK 15        /* the pictures */
#define NPC_ROAD 11
#define NPC_SB 12
#define NPC_GREGOR 13      /* on the road to Advanced Multiplication World */
#define NPC_CLAUDE 14      /* these two come to the hero once (visitor() in world.c) */
#define NPC_DOG 15
#define NPC_ALFONS 16      /* the shopkeeper: only a face */
#define NPC_SLOT 232        /* the figure's two frames; the maps with people (gfx_maps.py) leave 232-255 free */
#define FACE_SLOT 240
#define NPC_X 20            /* where the person stands inside a world, in pixels: right above the first stop */
#define NPC_Y 47
#define ROAD_X 100          /* and on the avenue */
#define ROAD_Y 536
#define SB_X 144            /* on the road stub before the clouds that hide the sandbox */
#define SB_Y 488
#define GR_X 140            /* in the way, before the clouds; and beside the open road */
#define GR_Y 152
#define SB_STEPS 29         /* from the crossing up to Herr K. */
#define GR_STEPS 25         /* from Inequality World's disc up to him */
#define GR_X2 140           /* right above the place where one stops */
#define GR_Y2 137
#define SAY_MAX 180
extern uint8_t npc_left;    /* 1: Herr K. and Gregor look to the left, at who stands before them on the road; who walks looks where he goes: also 2: up, 3: to the right */
void npc_load(uint8_t w) BANKED;
void npc_frame(uint8_t w, uint8_t f) BANKED;    /* only one of the two pictures, in the first four of the slots */
/* Up on the island the slots from 236 on are taken: there a portrait (16 tiles) and the figure's second picture are put into slots that the lines above the
   panel do not use (talk_free() in world.c). The panel stays up afterwards, until the map's own tiles are back */
extern uint8_t talk_tight;
#define talk_slot (MM.raw + 3536)          /* 20 of them, before HUD_TXT (modemem.h) */
void npc_name(char *b, uint8_t w) BANKED;
uint16_t npc_pitch(uint8_t w) BANKED;
#define TALK_HINT 5         /* about the world: 0-2 in turn */
#define TALK_GREET 3        /* Sensei before the last level */
#define TALK_DONE 4         /* once the world is complete */
/* the man before the sandbox (his offer names SB_PRICE: gen_npcs.py). He and Gregor begin with a saying (saying()) */
#define TALK_LOCKED 0
#define TALK_OFFER 1
#define TALK_THANKS 3
/* Gregor: TALK_HINT when the road is open; why it is not */
#define TALK_STARS 3
#define TALK_MILL 4
#define TALK_ROAD 6         /* once, on the way up to Divisibility World */
extern const uint8_t gregor_road[];
uint8_t saying(uint8_t *to, uint8_t who) BANKED;       /* sayings.c: 0 Herr K., 1 Gregor */
void help_rises(void) BANKED;    /* npc.c: a white page comes up from below, over the map */
uint8_t npc_talk(uint8_t w, uint8_t kind) BANKED;
/* a portrait made of sprites beside the text from this row on, on a text screen that is already there (the proportional text
   is drawn anew afterwards) */
void face_show(uint8_t who, uint8_t row) BANKED;
void face_hide(void) BANKED;
/* a page of text beside the portrait (rows 2-16 of scr) appears letter by letter, first: with the portrait. A button shows the
   rest at once; returns that button */
uint8_t type_page(uint8_t who, uint8_t first) BANKED;
/* somebody speaks on a text screen, from the given row down to 15 (cleared first): '|' is the next page. price: "A:buy B:no" at the
   end (0: a plain talk); returns 1 for A, which only answers with a sound while there are not enough coins. The text is in RAM (or in bank 8) */
uint8_t person_say(uint8_t who, uint8_t row, const char *text, uint16_t price) BANKED;
/* how the person of a world offers a hint (npclines.c) */
void npc_offer(char *dst, uint8_t who, uint8_t price) BANKED;
/* Alfons at the bottom of the shop's screen: line KS_*, or the text ram. price as in person_say */
enum { KS_FIRST, KS_AGAIN, KS_ALL, KS_OWNED, KS_SOLD };       /* KS_SOLD, KS_TEASE + tactic */
#define KS_TEASE (KS_SOLD + NSHOP + 2)     /* (with the two simp packs) */
#define KS_SECRET (KS_TEASE + NSHOP + 2)
#define KS_DEAL (KS_SECRET + 1)            /* claude at a discount (all_perfect in shop.c): for all that is left; KS_GIFT: nothing is left */
#define KS_GIFT (KS_SECRET + 2)
#define FREE 0xFFFF                        /* as a price: yes or no, and it costs nothing */
uint8_t keeper_say(uint8_t line, const char *ram, uint16_t price) BANKED;
#endif
