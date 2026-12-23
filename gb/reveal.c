#pragma bank 9
/* Uncovering a place on the world map: the clouds draw back (steps worked out by gfx_maps.py), the place's disc lights
   up in a burst of sparkles, and a panel rises from the bottom of the screen to present it. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "mapgfx.h"

static Move mv;          /* the current one: the table is in this bank, out of world.c's sight */
/* look up the step from a stage to the one with these places open: its first row on screen, or 255 */
uint8_t find_move(uint8_t from, uint16_t mask) BANKED {
    for (uint8_t i = 0; i < NMOVE; i++)
        if (moves[i].from == from && stage_mask9[moves[i].to] == mask) { mv = moves[i]; return mv.row; }
    return 255;
}
/* the steps are read from their bank through a small buffer */
static const uint8_t *rd_p; static uint8_t rd_bank, rd_i; static uint8_t rd_buf[32];
static uint8_t rd(void) {
    if (rd_i == 32) { far_copy(rd_buf, rd_p, 32, rd_bank); rd_p += 32; rd_i = 0; }
    return rd_buf[rd_i++];
}
#define STEP_FRAMES 12
/* A step: 1 at the end of a picture, the tiles to load (slot, number in its pool, with the pool in the upper half), and
   the cells to change (x, y, length, slots) */
void clouds_part(void) BANKED {
    uint8_t s, n, k, slot, lo, hi, end, tile[16], run[32];
    uint8_t t0 = (uint8_t)sys_time;
    rd_p = mv.code; rd_bank = mv.bank; rd_i = 32;
    for (s = mv.steps; s; s--) {
        end = rd();
        for (n = rd(); n; n--) {
            slot = rd(); lo = rd(); hi = rd();
            const Pool *p = &pools[hi >> 4];
            far_copy(tile, p->tiles + (((uint16_t)(hi & 15) << 8 | lo) << 4), 16, p->bank);
            set_sprite_data(slot, 1, tile);
        }
        for (n = rd(); n; n--) {
            lo = rd(); hi = rd(); slot = rd();
            for (k = 0; k < slot; k++) run[k] = rd();
            set_bkg_tiles(lo, hi & 31, slot, 1, run);
        }
        if (end) {
            sfx(SFX_WIND);
            while ((uint8_t)((uint8_t)sys_time - t0) < STEP_FRAMES) wait_vbl_done();
            t0 = (uint8_t)sys_time;
        }
    }
}

/* ------------------------------------------------------------ the panel */
#define PH 8        /* rows */
static const char *const ptitle[] = {"NOW OPEN!", "A NEW WORLD!", "ALL WORLDS COMPLETE!", "WELCOME BACK!"};
static const char *const pline[12] = {
    "Spend your coins!", "Let's add it up!", "Rows upon rows...", "Growing ever faster", "If this, then that.",
    "Cancel and conquer!", "More or less...", "Zero is the key.", "Step by step by step", "A slice for everyone",
    "Nothing divides them", "Prove what you like!"};
static void centre(uint8_t *row, const char *s) {
    uint8_t n = strlen(s), x = n < 20 ? (uint8_t)(20 - n) >> 1 : 0;
    while (*s && x < 20) row[x++] = *s++;
}
static void win_y(uint8_t y) { wait_vbl_done(); CRITICAL { WY_REG = y; LYC_REG = y - 1; } }
/* eight sparkles fly out from (x, y) on the screen */
static void sparkles(uint8_t x, uint8_t y, uint8_t t) {
    static const int8_t dx[8] = {0, 3, 4, 3, 0, -3, -4, -3}, dy[8] = {-4, -3, 0, 3, 4, 3, 0, -3};
    for (uint8_t k = 0; k < 8; k++) {
        if (t > 24 || ((t & 3) == 3 && t > 14) || y + (dy[k] * (int8_t)t) / 3 > 144 - PH * 8) { move_sprite(4 + k, 0, 0); continue; }
        set_sprite_tile(4 + k, MT_SPARK); set_sprite_prop(4 + k, 0);
        move_sprite(4 + k, (uint8_t)(x + 4 + (dx[k] * (int8_t)t) / 3), (uint8_t)(y + 12 + (dy[k] * (int8_t)t) / 3));
    }
}
/* o: a world, 0 the shop, 11 the sandbox, 12: many places at once (an old file); (sx, sy): the disc on the screen */
void place_panel(uint8_t o, uint8_t sx, uint8_t sy) BANKED {
    uint8_t buf[PH * 20], i, y;
    char nm[32];
    music_stop();
    memset(buf, ' ', sizeof(buf)); memset(buf, MT_BORDER, 20);
    centre(buf + 40, ptitle[!o ? 0 : o < 11 ? 1 : o - 9]);
    if (!o) strcpy(nm, "Tactic shop");
    else if (o == 11) strcpy(nm, "The Lean sandbox");
    else if (o == 12) strcpy(nm, "While you were away,");
    else { strcpy(nm, worlds[o].name); if (strlen(nm) > 20) { strcpy(nm, worlds[o].mname); strcat(nm, " World"); } }
    centre(buf + 80, nm);
    centre(buf + 120, o == 12 ? "the clouds parted." : pline[o]);
    sfx(SFX_MAGIC);
    if (o != 12) for (i = 0; i < 28; i++) { sparkles(sx, sy, i); wait_vbl_done(); }
    set_win_tiles(0, 0, 20, PH, buf);
    if (shadow_OAM[2].y > 144 - PH * 8 + 8) for (i = 0; i < 4; i++) move_sprite(i, 0, 0);     /* the hero would stand on the text */
    jingle(o == 11 ? JG_MEDAL : o ? JG_WORLD : JG_UNLOCK);
    for (y = 118; y > 144 - PH * 8; y -= 2) win_y(y);
    win_y(144 - PH * 8);
    /* stays until a button is pressed (not at once: one may still be down), or for five seconds */
    {
        uint8_t held = 1;
        for (uint16_t j = 0; j < 300; j++) {
            if (o != 12) sparkles(sx, sy, j < 128 ? (uint8_t)j & 31 : 31);
            wait_vbl_done();
            if (!key_down()) held = 0; else if (!held && j > 40) break;
        }
        sparkles(sx, sy, 31);
    }
    for (y = 144 - PH * 8; y < 120; y += 4) win_y(y);
    win_y(120);
    wait_release();
}
