/* The people of the worlds (npc.c, bank 8; data from gen_npcs.py) */
#ifndef NPC_H
#define NPC_H
#include <stdint.h>
#include <gb/gb.h>
typedef struct { const char *name; uint16_t pitch; const uint8_t *say[4]; } Npc;   /* small talk 1-3, then an introduction or 0 */
extern const Npc npcs[12];                /* 11: the man at the road block on the world map */
extern const uint8_t npc_fig[12][128], npc_face[12][256];
#define NPC_ROAD 11
#define NPC_SLOT 232        /* the figure's two frames; the maps with people (gfx_maps.py) leave 232-255 free */
#define FACE_SLOT 240
#define NPC_X 20            /* where the person stands inside a world, in pixels: right above the first stop */
#define NPC_Y 47
#define ROAD_X 100          /* and on the avenue */
#define ROAD_Y 536
void npc_load(uint8_t w) BANKED;
void npc_name(char *b, uint8_t w) BANKED;
#define TALK_HINT 0         /* a different one each time */
#define TALK_GREET 3
void npc_talk(uint8_t w, uint8_t kind) BANKED;
#endif
