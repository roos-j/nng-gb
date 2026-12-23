#pragma bank 8
/* The person who lives in each world, talking in a panel with a portrait. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "mapgfx.h"
#include "npc.h"

void npc_load(uint8_t w) BANKED { set_sprite_data(NPC_SLOT, 8, npc_fig[w]); }
void npc_name(char *b, uint8_t w) BANKED { strcpy(b, npcs[w].name); }

/* the maps' two bottom lines, from HUD_TXT (hud() in common.c) */
void hud_draw(void) BANKED {
    uint8_t buf[60], *p, i, l;
    char t[48];
    strcpy(t, HUD_TXT(0));
    fit_title(t, 20);
    memset(buf, MT_BORDER, 20); memset(buf + 20, ' ', 40);
    put_keys(buf + 20, buf + 40, t, 0);
    strcpy(t, HUD_TXT(1));
    for (i = 0; t[i] && t[i] != '\t'; i++) ;
    l = t[i]; t[i] = 0;
    p = put_keys(buf + 40, buf + 60, t, 0);
    if (l) {
        uint8_t r[20];
        l = put_keys(r, r + 20, t + i + 1, 0) - r;
        if (p + l <= buf + 60) memcpy(buf + 60 - l, r, l);
    }
    set_win_tiles(0, 0, 20, 3, buf);
}
/* the panel over the map: up from the bottom lines (1) or back down (0) */
static void win_y(uint8_t y) { wait_vbl_done(); CRITICAL { WY_REG = y; LYC_REG = y - 1; } }
void win_slide(uint8_t up) BANKED {
    uint8_t y;
    if (up) { for (y = 118; y > WIN_TOP; y -= 4) win_y(y); win_y(WIN_TOP); }
    else { for (y = WIN_TOP; y < 120; y += 4) win_y(y); win_y(120); }
}

static void bob(uint8_t f) { for (uint8_t k = 0; k < 4; k++) set_sprite_tile(4 + k, NPC_SLOT + (f ? 4 : 0) + k); }
static uint8_t chatn, held;
static uint8_t pressed(void) {      /* newly pressed buttons */
    uint8_t k = key_down(), n = k & ~held;
    held = k; return n;
}
/* kind: TALK_HINT or one of the four texts. An offer (a last page that asks) is answered with A (returns 1) or B (0) */
uint8_t npc_talk(uint8_t w, uint8_t kind) BANKED {
    uint8_t buf[PANEL_ROWS * 20], x, y, i, t = 0, skip = 0, ask = w == NPC_SB && kind == TALK_OFFER;
    const uint8_t *p;
    if (kind == TALK_HINT) { if (chatn > 2) chatn = 0; kind = chatn++; }
    if (!npcs[w].say[kind]) kind = 0;
    p = npcs[w].say[kind];
    set_sprite_data(FACE_SLOT, 16, npc_face[w]);
    memset(buf, ' ', sizeof(buf)); memset(buf, MT_BORDER, 20);
    for (y = 0; y < 4; y++) for (x = 0; x < 4; x++) buf[(uint16_t)(y + 2) * 20 + x] = FACE_SLOT + y * 4 + x;
    set_win_tiles(0, 0, 20, PANEL_ROWS, buf);
    sfx(SFX_PAGE);
    win_slide(1);
    held = 0xFF;
    while (1) {
        /* a page, letter by letter; a button shows the rest of it at once */
        uint8_t fast = 0;
        fill_win_rect(5, 2, 15, 6, ' ');
        for (x = 5, y = 2; *p && *p != 255; p++) {
            if (*p == 254) { x = 5; y++; continue; }
            set_win_tile_xy(x++, y, *p);
            if (fast || *p == ' ') continue;
            if (!(t & 1)) { talk_pitch = npcs[w].pitch + ((*p & 7) << 3); sfx(SFX_TALK); }
            for (i = *p == '.' || *p == '?' ? 6 : 1; i && !fast; i--) {
                uint8_t k;
                wait_vbl_done();
                k = pressed(); if (k & J_B) skip = 1; if (k & (J_A | J_B)) fast = 1;
            }
            bob((++t >> 2) & 1);
        }
        bob(0);
        if (skip && !ask) break;
        {
            uint8_t row[15];
            const char *s = *p ? "A:next" : ask ? "A:pay  B:no" : "A:ok";
            memset(row, ' ', 15);
            put_keys(row + (*p ? 10 : ask ? 6 : 12), row + 15, s, 0);
            set_win_tiles(5, 7, 15, 1, row);
        }
        do { wait_vbl_done(); t++; bob((t >> 5) & 1); i = pressed(); } while (!(i & (J_A | J_B)));
        sfx(SFX_MOVE);
        if ((i & J_B) || !*p) break;
        p++;
    }
    win_slide(0);
    wait_release();
    return !(i & J_B) && !*p;
}
