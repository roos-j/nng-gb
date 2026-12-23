#pragma bank 8
/* The person who lives in each world: beside the start of the road, talking in a panel with a portrait. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "mapgfx.h"
#include "npc.h"

void npc_load(uint8_t w) BANKED { set_sprite_data(NPC_SLOT, 8, npc_fig[w]); }
void npc_name(char *b, uint8_t w) BANKED { strcpy(b, npcs[w].name); }

#define PH 8                /* rows of the panel */
#define TOP (144 - PH * 8)
static void win_y(uint8_t y) { wait_vbl_done(); CRITICAL { WY_REG = y; LYC_REG = y - 1; } }
static void bob(uint8_t f) { for (uint8_t k = 0; k < 4; k++) set_sprite_tile(4 + k, NPC_SLOT + (f ? 4 : 0) + k); }
static uint8_t chatn, held;
static uint8_t pressed(void) {      /* newly pressed buttons */
    uint8_t k = key_down(), n = k & ~held;
    held = k; return n;
}
void npc_talk(uint8_t w, uint8_t kind) BANKED {
    uint8_t buf[PH * 20], x, y, i, t = 0, skip = 0;
    const uint8_t *p;
    if (kind == TALK_CHAT) { if (chatn > 2) chatn = 0; kind += chatn++; }
    p = npcs[w].say[kind];
    set_sprite_data(FACE_SLOT, 16, npc_face[w]);
    memset(buf, ' ', sizeof(buf)); memset(buf, MT_BORDER, 20);
    for (y = 0; y < 4; y++) for (x = 0; x < 4; x++) buf[(uint16_t)(y + 2) * 20 + x] = FACE_SLOT + y * 4 + x;
    buf[4] = ' ';                                  /* the name stands in the border */
    for (i = 0; npcs[w].name[i]; i++) buf[5 + i] = npcs[w].name[i];
    buf[5 + i] = ' ';
    set_win_tiles(0, 0, 20, PH, buf);
    sfx(SFX_PAGE);
    for (y = 118; y > TOP; y -= 4) win_y(y);
    win_y(TOP);
    held = 0xFF;
    while (1) {
        /* a page, letter by letter; a button shows the rest of it at once */
        uint8_t fast = 0;
        for (y = 2; y < 7; y++) fill_win_rect(5, y, 15, 1, ' ');
        fill_win_rect(5, 7, 15, 1, ' ');
        for (x = 5, y = 2; *p && *p != 255; p++) {
            if (*p == 254) { x = 5; y++; continue; }
            set_win_tile_xy(x++, y, *p);
            if (fast) continue;
            if (*p != ' ' && !(t & 1)) { talk_pitch = npcs[w].pitch + ((*p & 7) << 3); sfx(SFX_TALK); }
            for (i = *p == '.' || *p == '!' || *p == '?' ? 8 : 2; i; i--) {
                wait_vbl_done();
                { uint8_t k = pressed(); if (k & J_B) skip = 1; if (k & (J_A | J_B)) fast = 1; }
                if (fast) break;
            }
            bob((++t >> 2) & 1);
        }
        bob(0);
        if (skip) break;
        {
            uint8_t row[15];
            memset(row, ' ', 15);
            put_keys(row + (*p ? 9 : 11), row + 15, *p ? "A:next" : "A:ok", 0);
            set_win_tiles(5, 7, 15, 1, row);
        }
        do { wait_vbl_done(); t++; bob((t >> 5) & 1); i = pressed(); } while (!(i & (J_A | J_B)));
        sfx(SFX_MOVE);
        if ((i & J_B) || !*p) break;
        p++;
    }
    for (y = TOP; y < 120; y += 4) win_y(y);
    win_y(120);
    wait_release();
}
