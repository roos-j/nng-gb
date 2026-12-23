/* The people of the worlds (npc.c, bank 8; data from gen_npcs.py) */
#ifndef NPC_H
#define NPC_H
#include <stdint.h>
#include <gb/gb.h>
typedef struct { const char *name; uint16_t pitch; const uint8_t *say[5]; } Npc;   /* the greeting, small talk 1-3, world complete */
extern const Npc npcs[11];
extern const uint8_t npc_fig[11][128], npc_face[11][256];
#define NPC_SLOT 232        /* the figure's two frames; the world maps (gfx_maps.py) leave 232-255 free */
#define FACE_SLOT 240
#define NPC_X 44            /* where the person stands on a world's map, in pixels: beside the start of the road */
#define NPC_Y 64
void npc_load(uint8_t w) BANKED;
void npc_name(char *b, uint8_t w) BANKED;
#define TALK_GREET 0
#define TALK_CHAT 1         /* small talk, a different line each time */
#define TALK_DONE 4
void npc_talk(uint8_t w, uint8_t kind) BANKED;
#endif
