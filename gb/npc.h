/* The people of the worlds (npc.c, bank 8; data from gen_npcs.py) */
#ifndef NPC_H
#define NPC_H
#include <stdint.h>
#include "data.h"
#include <gb/gb.h>
typedef struct { const char *name; uint16_t pitch; const uint8_t *say[5]; } Npc;   /* TALK_* */
extern const Npc npcs[14];                /* 11: the man at the road block on the world map, 12: the one before the sandbox */
extern const uint8_t npc_fig[13][128], npc_face[14][256];
#define NPC_BANK 15        /* the pictures */
#define NPC_ROAD 11
#define NPC_SB 12
#define NPC_ALFONS 13      /* the shopkeeper: only a face */
#define NPC_SLOT 232        /* the figure's two frames; the maps with people (gfx_maps.py) leave 232-255 free */
#define FACE_SLOT 240
#define NPC_X 20            /* where the person stands inside a world, in pixels: right above the first stop */
#define NPC_Y 47
#define ROAD_X 100          /* and on the avenue */
#define ROAD_Y 536
#define SB_X 120            /* on the road stub before the clouds that hide the sandbox */
#define SB_Y 488
void npc_load(uint8_t w) BANKED;
void npc_name(char *b, uint8_t w) BANKED;
uint16_t npc_pitch(uint8_t w) BANKED;
#define TALK_HINT 5         /* about the world: 0-2 in turn */
#define TALK_GREET 3        /* the introduction; Sensei before the last level */
#define TALK_DONE 4         /* once the world is complete */
/* the man before the sandbox (his lines name SB_PRICE: gen_npcs.py) */
#define TALK_LOCKED 0
#define TALK_OFFER 1
#define TALK_THANKS 3
uint8_t npc_talk(uint8_t w, uint8_t kind) BANKED;
/* a portrait made of sprites beside the text from this row on, on a text screen that is already there (the proportional text
   is drawn anew afterwards) */
void face_show(uint8_t who, uint8_t row) BANKED;
void face_hide(void) BANKED;
/* a page of text beside the portrait (rows 2-16 of scr) appears letter by letter, first: with the portrait. A button shows the
   rest at once; returns that button */
uint8_t type_page(uint8_t who, uint8_t first) BANKED;
/* somebody speaks on a text screen, from the given row down (cleared first): '|' is the next page. price: "A:buy B:no" at the
   end (0: a plain talk); returns 1 for A, which only answers with a sound while there are not enough coins. The text is in RAM (or in bank 8) */
uint8_t person_say(uint8_t who, uint8_t row, const char *text, uint16_t price) BANKED;
/* what the person of a world says inside a level (npclines.c) */
enum { NL_BEGIN, NL_DONE = 3, NL_OFFER, NL_SOLD, NL_NONE };
void npc_line(char *dst, uint8_t who, uint8_t line) BANKED;
/* Alfons at the bottom of the shop's screen: line KS_*, or the text ram. price as in person_say */
enum { KS_FIRST, KS_AGAIN, KS_ALL, KS_SOLD };       /* KS_SOLD, KS_TEASE + tactic */
#define KS_TEASE (KS_SOLD + NSHOP + 2)     /* (with the two simp packs) */
#define KS_SECRET (KS_TEASE + NSHOP + 2)
uint8_t keeper_say(uint8_t line, const char *ram, uint16_t price) BANKED;
#endif
