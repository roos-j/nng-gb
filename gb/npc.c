#pragma bank 8
/* The person who lives in each world, talking in a panel with a portrait. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "mapgfx.h"
#include "npc.h"
#include "smalltext.h"
#include "smallfont.h"

void npc_load(uint8_t w) BANKED { set_sprite_data(NPC_SLOT, 8, npc_fig[w]); }
void npc_name(char *b, uint8_t w) BANKED { strcpy(b, npcs[w].name); }

static void bob(uint8_t f) { for (uint8_t k = 0; k < 4; k++) set_sprite_tile(4 + k, NPC_SLOT + (f ? 4 : 0) + k); }
static uint8_t chatn, held;
static uint8_t pressed(void) {      /* newly pressed buttons */
    uint8_t k = key_down(), n = k & ~held;
    held = k; return n;
}
#define TX 40                       /* the text: from here, three lines (gen_npcs.py wraps it) */
void npc_talk(uint8_t w, uint8_t kind) BANKED {
    uint8_t x, y, i, t = 0, skip = 0;
    const uint8_t *p;
    char one[2];
    one[1] = 0;
    if (!kind) { if (chatn > 2) chatn = 0; kind = chatn++; }
    if (!npcs[w].say[kind]) kind = 0;
    p = npcs[w].say[kind];
    set_sprite_data(FACE_SLOT, 16, npc_face[w]);
    sm_clear(); sm_show(0, ST_ROWS);
    for (y = 0; y < 4; y++) for (x = 0; x < 4; x++) set_win_tile_xy(x, y + 1, FACE_SLOT + y * 4 + x);
    sfx(SFX_PAGE);
    win_slide(1);
    held = 0xFF;
    while (1) {
        /* a page, letter by letter; a button shows the rest of it at once */
        uint8_t fast = 0;
        for (x = TX, y = 7; *p && *p != 255; p++) {
            uint8_t x0 = x;
            if (*p == 254) { x = TX; y += 10; continue; }
            one[0] = *p; x = sm_text(x, y, one);
            if (*p == ' ') continue;
            sm_cells(x0, x, y);
            if (fast) continue;
            if (!(t & 1)) { talk_pitch = npcs[w].pitch + ((*p & 7) << 3); sfx(SFX_TALK); }
            for (i = *p == '.' || *p == '?' ? 6 : 1; i && !fast; i--) {
                uint8_t k;
                wait_vbl_done();
                k = pressed(); if (k & J_B) skip = 1; if (k & (J_A | J_B)) fast = 1;
            }
            bob((++t >> 2) & 1);
        }
        bob(0);
        if (skip) break;
        strcpy(HUD_TXT(0), *p ? "\tA:next" : "\tA:ok");
        sm_text(0, 38, HUD_TXT(0)); sm_show(4, 2);
        do { wait_vbl_done(); t++; bob((t >> 5) & 1); i = pressed(); } while (!(i & (J_A | J_B)));
        sfx(SFX_MOVE);
        if ((i & J_B) || !*p) break;
        p++;
        sm_clear(); sm_show(0, ST_ROWS);
    }
    sm_clear();
    win_slide(0);
    for (y = 1; y < 5; y++) for (x = 0; x < 4; x++) set_win_tile_xy(x, y, y * 20 + x);
    wait_release();
}
