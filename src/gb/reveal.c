#pragma bank 9
/* Uncovering a place on the world map: the clouds draw back (steps worked out by gfx_maps.py), the place's disc lights
   up in a burst of sparkles, and a panel rises from the bottom of the screen to present it. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "mapgfx.h"
#include "save.h"

static const uint16_t stage_mask9[NSTAGE] = STAGE_MASKS;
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
static uint8_t left;                      /* steps still to go */
static void part(uint8_t pics) {         /* so many pictures */
    uint8_t n, k, slot, lo, hi, end, tile[16], run[32];
    uint8_t t0 = (uint8_t)sys_time;
    for (; left && pics; left--) {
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
            if (!SKIP) sfx(SFX_WIND);
            while (!SKIP && (uint8_t)((uint8_t)sys_time - t0) < STEP_FRAMES) anim();
            t0 = (uint8_t)sys_time;
            pics--;
        }
    }
}
static void begin(void) { left = mv.steps; rd_p = mv.code; rd_bank = mv.bank; rd_i = 32; }
void clouds_part(void) BANKED { begin(); part(255); }
/* a new game: clouds as far as one can see (from white, before the map fades in), and then they draw back from the hero's house. The move for it is the last one */
void all_clouds(void) BANKED {
    uint8_t i;
    for (i = 0; i < 40; i++) move_sprite(i, 0, 0);
    mv = moves[NMOVE - 1]; begin(); part(1);
}
void clouds_leave(void) BANKED { pause_for(50); part(255); }
/* what a world needs that is still closed */
void locked_reason(uint8_t t) BANKED {
    char a[48], b[40];
    if (t == 255) return;
    strcpy(a, "Needs "); strcat(a, tactic_names[t]);
    strcpy(b, "from "); strcat(b, worlds[levels[tactic_intro_level(t)].world].mname);
    hud(a, b); sfx(SFX_ERR);
}

/* ------------------------------------------------------------ the panel */
static const char *const ptitle[] = {"NOW OPEN", "NEW WORLD", "NOW OPEN", "UPDATED", "New tactics"};
/* eight sparkles (sprites from s on) fly out from (x, y) on the screen */
static void sparkles(uint8_t s, uint8_t x, uint8_t y, uint8_t t) {
    static const int8_t dx[8] = {0, 3, 4, 3, 0, -3, -4, -3}, dy[8] = {-4, -3, 0, 3, 4, 3, 0, -3};
    for (uint8_t k = 0; k < 8; k++, s++) {
        if (t > 24 || ((t & 3) == 3 && t > 14) || s < 28 && y + (dy[k] * (int8_t)t) / 3 > WIN_TOP) { move_sprite(s, 0, 0); continue; }
        set_sprite_tile(s, MT_SPARK); set_sprite_prop(s, 0);
        move_sprite(s, (uint8_t)(x + 4 + (dx[k] * (int8_t)t) / 3), (uint8_t)(y + 12 + (dy[k] * (int8_t)t) / 3));
    }
}
/* before the house in the second file: DOWN DOWN LEFT LEFT DOWN LEFT DOWN LEFT, and cheat mode begins (common.h), with sparkles around the hero. k: 0 elsewhere */
void cheat_key(uint8_t k) BANKED {
    static uint8_t last, n;                  /* the last eight, a bit for each: 1 is DOWN */
    if (!(k & (J_DOWN | J_LEFT))) { n = 0; return; }
    last = last << 1 | (k == J_DOWN); if (n < 8) n++;
    if (n < 8 || last != 0xCA || cur_slot != 1) return;
    n = 0; cheat_on = 1; sv.flags |= FL_CHEAT; slot_write(); mark_set(MARK_MAP, 0);
    for (k = 0; k < 2 && !SKIP; k++) {
        sfx(k ? SFX_BLING : SFX_MAGIC);
        for (n = 0; n < 28; n++) { if (SKIP) n = 27; sparkles(28, shadow_OAM[0].x, shadow_OAM[0].y - 8, n); anim(); }
    }
    if (!k) sfx(SFX_MAGIC);
    n = 0;
}
static void centre(uint8_t *row, const char *s) {
    uint8_t n = strlen(s), x = n < 20 ? (uint8_t)(20 - n) >> 1 : 0;
    while (*s && x < 20) row[x++] = *s++;
}
#define MANY (OWN_SB + 1)
#define TACTICS (OWN_SB + 2)
/* o: a world, 0 the shop, OWN_SB the sandbox, MANY: many places at once (an old file), TACTICS: more of them in the shop; (sx, sy): the disc on the screen */
void place_panel(uint8_t o, uint8_t sx, uint8_t sy) BANKED {
    uint8_t buf[PANEL_ROWS * 20], i;
    char t[48];
    music_stop();
    memset(buf, ' ', sizeof(buf)); memset(buf, MT_BORDER, 20);
    centre(buf + 40, ptitle[!o ? 0 : o < OWN_SB ? 1 : o - OWN_SB + 2]);
    if (o == MANY) strcpy(t, "New places are open");
    else if (o == TACTICS) strcpy(t, "available");
    else if (!o) strcpy(t, "Tactic shop");
    else if (o == OWN_SB) strcpy(t, "The Lean sandbox");
    else { strcpy(t, worlds[o].name); if (strlen(t) > 20) { strcpy(t, worlds[o].mname); strcat(t, " World"); } }
    centre(buf + 80, t);
    if (!o) strcpy(t, "Tactics for coins");
    else if (o == OWN_SB) strcpy(t, "Prove what you like");
    else if (o == MANY) strcpy(t, "on the map.");
    else if (o == TACTICS) strcpy(t, "for purchase");
    else t[0] = 0;
    centre(buf + (o == MANY ? 100 : 120), t);
    sfx(SFX_MAGIC);
    if (o != MANY && !SKIP) for (i = 0; i < 28; i++) { if (SKIP) i = 27; sparkles(4, sx, sy, i); anim(); }      /* once */
    set_win_tiles(0, 0, 20, PANEL_ROWS, buf);
    if (shadow_OAM[2].y > WIN_TOP + 8) for (i = 0; i < 4; i++) move_sprite(i, 0, 0);     /* the hero would stand on the text */
    jingle(o == OWN_SB ? JG_MEDAL : o && o != TACTICS ? JG_WORLD : JG_UNLOCK);
    win_slide(1);
    /* stays until a button is pressed (not at once: one may still be down), or for five seconds */
    {
        uint8_t held = 1;
        for (uint16_t j = 0; j < 300; j++) {
            wait_vbl_done();
            if (!key_down()) held = 0; else if (!held && (SKIP || j > 40)) break;
        }
    }
    win_slide(0);
    wait_release();
}
