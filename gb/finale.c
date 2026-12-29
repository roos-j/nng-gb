#pragma bank 42
/* The credits, after Fermat's Last Theorem: the text of "About" rolls up a night sky while the hero, Little Fermat and Claude walk home past everybody they have met; then the title
   of the game comes up, with fireworks. Two strips that scroll on their own (title_tab, common.c): the sky from the second tile map, the land from the first.
   gen_finale.py makes the pictures. A held down: faster. START: on to the title. It ends with the title screen. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <rand.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "npc.h"
#include "mapgfx.h"
#include "modemem.h"
#include "finaledata.h"

uint16_t text_copy(uint16_t id, uint16_t off, char *dst, uint16_t max);
void dog_frame(uint8_t slot, uint8_t f) BANKED;    /* rooms.c */

#define SKY 112                    /* lines of the sky; below: 16 of hills, 16 of the way */
#define SKY_L 0xCB                 /* the second map, sprites 8 x 8, tiles at 0x9000 */
#define LAND_L 0xC3
#define T_DOG 24                   /* sprite tiles; the hero has 0-23 */
#define T_CLAUDE 32
#define T_GUEST 40                 /* two people of eight tiles each */
#define T_SPR 56                   /* stars (3), the moon (4), sparks (2) */
#define O_GUEST 12                 /* sprites: hero, dog, Claude; guests; moon; stars or sparks */
#define O_MOON 20
#define O_STAR 24
#define NSTAR 14
#define NGUEST 14
#define GAP 112                    /* pixels between two people beside the way */
#define LOGO_Y 20
#define WIDE 18                    /* letters in a line */

uint8_t fin_scy, fin_stage, fin_over;                       /* (not static: the tests read them) */
#define scy fin_scy
#define stage fin_stage
#define over fin_over
static uint16_t t, walk;           /* pictures shown; pixels gone */
/* scy: the line of the sky at the top of the screen; over: the title stands */
static uint16_t off;
/* in the memory of the screens, not in variables of its own: those would be taken from the stack of the levels */
#define buf ((char *)MM.p.scratch + 256)

static void strips(void) {
    static uint8_t which;
    uint8_t *p = MM.p.scratch + (which ? 32 : 0), *tab = p;
    which ^= 1;
    *p++ = 0; *p++ = scy; *p++ = 0; *p++ = SKY_L;
    *p++ = SKY - 1; *p++ = 0; *p++ = (uint8_t)(walk >> 2); *p++ = LAND_L;
    *p++ = SKY + 15; *p++ = 0; *p++ = (uint8_t)walk; *p++ = LAND_L;          /* (the maps rows 14 and 16 are lines 112 and 128) */
    *p = 0xFF;
    CRITICAL { title_tab = tab; }
}
/* the next line of the text, in the middle of its row. 0: that was all */
static uint8_t line(uint8_t *out) {
    uint8_t n = 0, i, cut = 0;
    memset(out, ' ', 20);
    if (off == 0xFFFF) return 0;
    text_copy(TEXT_GAME, off, buf, 40);
    for (i = 0; i < 40 && buf[i]; i++) buf[i] &= 0x7F;
    if (!buf[0]) {                                        /* behind the text: the one who has played it */
        off = 0xFFFF;
        return 1;
    }
    if (buf[0] == C_PARA || buf[0] == C_NL) { off++; return 1; }
    for (i = 0; ; i++) {
        uint8_t c = buf[i];
        if (!c || c == ' ' || c == C_NL || c == C_PARA) { cut = i; if (c != ' ') break; }
        if (i == WIDE) break;
    }
    if (!cut) cut = WIDE;
    n = cut;
    memcpy(out + ((20 - n) >> 1), buf, n);
    off += cut;
    if (buf[cut] == ' ' || (buf[cut] == C_NL)) off++;
    return 1;
}
static void thanks(uint8_t *out, uint8_t k) {
    const char *s = k ? sv.name : "Proved by";
    uint8_t n = strlen(s);
    memset(out, ' ', 20);
    memcpy(out + ((20 - n) >> 1), s, n);
}
static void sky_row(uint8_t row, const uint8_t *cells) { set_tiles(0, row & 31, 20, 1, (uint8_t *)0x9C00, (uint8_t *)cells); }

static void body(uint8_t o, uint8_t tile, uint8_t x, uint8_t y, uint8_t flip) {
    for (uint8_t k = 0; k < 4; k++, o++) {
        uint8_t px = x + (k & 1) * 8;
        shadow_OAM[o].tile = tile + (flip ? k ^ 1 : k);
        shadow_OAM[o].prop = flip ? S_FLIPX : 0;
        shadow_OAM[o].x = px; shadow_OAM[o].y = px < 168 ? y + (k >> 1) * 8 : 0;
    }
}
/* the people beside the way: number g stands at pixel g * GAP; two of them can be in sight */
static uint8_t have[2] = {255, 255};
static void guests(void) {
    uint8_t i, g;
    g = walk < 192 ? 0 : (uint8_t)((walk - 192) / GAP) + 1;     /* the first one that is not gone */
    for (i = 0; i < 2; i++, g++) {
        uint8_t s = g & 1, o = O_GUEST + s * 4;
        int16_t x = (int16_t)(g * GAP) + 176 - (int16_t)walk;                 /* (x as sprites count) */
        if (g >= NGUEST || x <= 0 || x >= 168) { body(o, 0, 200, 0, 0); continue; }
        if (have[s] != g) {
            have[s] = g;
            far_copy(MM.p.scratch + 64, npc_fig[g], 128, NPC_BANK);
            set_sprite_data(T_GUEST + s * 8, 8, MM.p.scratch + 64);
        }
        body(o, T_GUEST + s * 8 + ((t >> 4) + s & 1) * 4, (uint8_t)x, 132, 0);
    }
}
static void party(void) {
    uint8_t a = (uint8_t)(t >> 3), stop = over;
    body(0, stop ? ((a >> 2 & 1) ? 4 : 0) : 16 + (a & 1) * 4, 80, 140, 0);
    body(4, T_DOG + (a >> (stop ? 1 : 0) & 1) * 4, 54, 140, 0);
    body(8, T_CLAUDE + (a >> 1 & 1) * 4, 106, 138 - ((a & 7) < 4 ? a & 3 : 3 - (a & 3)), 0);
}
static const uint8_t star_xy[NSTAR * 2] = {12,30, 40,58, 28,92, 66,24, 84,74, 104,44, 58,112, 120,100, 152,66, 146,110, 20,122, 92,18, 128,28, 74,46};
static void stars(void) {
    uint8_t k = t & 15, s;
    OAM_item_t *o;
    if (k >= NSTAR) return;                               /* one of them in each picture */
    o = &shadow_OAM[O_STAR + k];
    s = (uint8_t)(t >> 4) + k * 5 & 15;
    o->tile = T_SPR + (s == 0 ? 2 : s < 3 || s > 14 ? 1 : k & 1); o->prop = S_PALETTE | S_PRIORITY;
    o->x = star_xy[k * 2]; o->y = star_xy[k * 2 + 1];
}
static void moon(void) {
    uint8_t y = t < 1920 ? 128 - (uint8_t)(t >> 4) : 8, k;       /* it rises */
    for (k = 0; k < 4; k++) {
        OAM_item_t *o = &shadow_OAM[O_MOON + k];
        o->tile = T_SPR + 3 + k; o->prop = S_PALETTE | S_PRIORITY;
        o->x = 138 + (k & 1) * 8; o->y = y + 14 + (k >> 1) * 8;
    }
}
/* one firework after the other, in place of the stars */
static uint8_t fx, fy, fage = 255;
#define circle ((int8_t *)MM.p.scratch + 320)
static void fireworks(void) {
    uint8_t k;
    if (fage > 47) { fage = 0; fx = 24 + (rand() & 31) + (rand() & 1 ? 100 : 0); fy = 40 + (rand() & 31); sfx(SFX_WIND); }
    for (k = 0; k < 12; k++) {
        OAM_item_t *o = &shadow_OAM[O_STAR + k];
        uint8_t r = fage < 16 ? fage : fage < 32 ? 16 + ((fage - 16) >> 1) : 24;
        o->x = fx + (int8_t)((int16_t)circle[k * 2] * r / 16); o->y = fy + (int8_t)((int16_t)circle[k * 2 + 1] * r / 16) + (fage >> 3);
        o->tile = T_SPR + (fage < 14 ? 7 : fage < 30 ? 8 : 1); o->prop = S_PALETTE;
        if (fage > 40 || (fage > 30 && (fage + k) & 1)) o->y = 0;
    }
    fage++;
}
/* n bytes of the pictures, to the screen's tiles from slot on: 0-255 for the sprites, 256 and on for the background's own half */
static void tiles(uint16_t slot, uint8_t n, const uint8_t *src) {
    for (; n; n--, slot++, src += 16) {
        far_copy(MM.p.scratch + 64, src, 16, FIN_BANK);
        if (slot & 256) set_bkg_data((uint8_t)slot, 1, MM.p.scratch + 64); else set_sprite_data((uint8_t)slot, 1, MM.p.scratch + 64);
    }
}
#define NOTHING FIN_NIGHT          /* a black cell that stays when the letters go */
/* what comes up in the next row: the text, who has proved it, nothing for a while (then the letters are out of sight and the title takes their tiles), the title */
#define ST_LOGO 20
#define ST_END (ST_LOGO + 9)
static void next_row(uint8_t *c) {
    uint8_t i;
    if (stage == 0 && !line(c)) stage = 1;
    if (stage) {
        memset(c, ' ', 20);
        if (stage < 3) thanks(c, stage - 1);
        else if (stage >= ST_LOGO && stage < ST_END) { far_copy(c, fin_logo_c + (uint16_t)(stage - ST_LOGO) * 20, 20, FIN_BANK); stage++; return; }
        if (stage == ST_LOGO - 1) tiles(256, FIN_LOGO, fin_logo);
        if (stage < ST_END + 9) stage++;
    }
    for (i = 0; i < 20; i++) if (c[i] == ' ') c[i] = NOTHING;
}
void credits(void) BANKED {
    uint8_t i, k, cells[32], left = 0;
    sv.met |= MET_FINALE; slot_write();
    split_set(0);
    lcd_off();
    memset(shadow_OAM, 0, 160);
    HIDE_WIN; SPRITES_8x8;
    gfx_font(0); gfx_hero(24);
    dog_frame(T_DOG, 4); dog_frame(T_DOG + 4, 5);
    far_copy(MM.p.scratch + 64, npc_fig[NPC_CLAUDE], 128, NPC_BANK); set_sprite_data(T_CLAUDE, 8, MM.p.scratch + 64);
    far_copy(circle, fin_circle, 24, FIN_BANK);
    tiles(T_SPR, FIN_SPR, fin_spr);
    tiles(128, FIN_LAND, fin_land);                       /* (from 128 on the background shares them) */
    memset(cells, NOTHING, 32);
    for (i = 0; i < 32; i++) sky_row(i, cells);
    for (i = 0; i < 4; i++) {
        if (i < 2) far_copy(cells, fin_hills + ((uint16_t)i << 5), 32, FIN_BANK);
        else { far_copy(cells, fin_way + (i - 2) * 8, 8, FIN_BANK); memcpy(cells + 8, cells, 8); memcpy(cells + 16, cells, 16); }
        set_tiles(0, 14 + i, 32, 1, (uint8_t *)0x9800, cells);
    }
    BGP_REG = 0xFF; OBP0_REG = 0xFF; OBP1_REG = 0xFF;
    t = walk = off = 0; scy = stage = over = 0; have[0] = have[1] = 255; fage = 255;
    strips();
    SHOW_BKG; SHOW_SPRITES;
    split_set(2);
    lcd_on();
    music(M_CREDITS);
    wait_release();
    for (;;) {
        k = getkey();                                     /* (waits for the next picture) */
        t++;
        if (t == 8) { BGP_REG = 0x6F; OBP0_REG = 0xF9; OBP1_REG = 0xF9; } else if (t == 16) { BGP_REG = 0x1B; OBP0_REG = 0xE0; OBP1_REG = 0xE0; }
        if (!over) {
            k = key_down();
            if (!(t & 1)) walk++;
            if (k & J_START && t > 60 && stage < 3) {     /* on to the title */
                memset(cells, NOTHING, 20); for (i = 0; i < 32; i++) sky_row(i, cells);
                off = 0xFFFF; stage = ST_LOGO - 1;
            }
            if (!(t & 3) || (k & J_A && t > 60)) {
                scy++;
                if (stage >= ST_END && !--left) {
                    over = 1; for (i = O_STAR; i < 40; i++) shadow_OAM[i].y = 0;
                    dog_frame(T_DOG, 6); dog_frame(T_DOG + 4, 7); hero_pose(1); sfx(SFX_REVEAL); wait_release();
                    OBP1_REG = 0x90;
                } else if (!(scy & 7)) {
                    k = stage;
                    next_row(cells);
                    sky_row((scy >> 3) + (SKY >> 3), cells);
                    if (stage == ST_END && k < ST_END) left = SKY - 64 - LOGO_Y;      /* the last row of the title is in its place: so many lines more */
                }
            }
            if (!over) stars();
        } else {
            fireworks();
            if (k & (J_A | J_START)) break;
        }
        moon(); guests(); party();
        strips();
    }
    sfx(SFX_OK);
    BGP_REG = 0x6F; pause_for(6); BGP_REG = 0xFF; OBP0_REG = 0xFF; OBP1_REG = 0xFF; pause_for(20);
    music_stop();
    split_set(0);
    HIDE_SPRITES;
    reset();
}
