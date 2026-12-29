#pragma bank 42
/* The credits, after Fermat's Last Theorem: the credits roll, in Computer Modern, up a night sky while the hero, Little Fermat and Claude walk home past everybody they have met; then the title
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
#define SLOW 8                     /* pictures for each line that the sky moves */

uint8_t fin_scy, fin_stage, fin_over;                       /* (not static: the tests read them) */
#define scy fin_scy
#define stage fin_stage
#define over fin_over
static uint16_t t, walk;           /* pictures shown; pixels gone */
/* scy: the line of the sky at the top of the screen; over: the title stands */
/* in the memory of the screens, not in variables of its own: those would be taken from the stack of the levels */
#define LINE (MM.p.scratch + 384)             /* the pixels of a line of text: two rows of 20 tiles */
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
    uint8_t y = t < 3840 ? 128 - (uint8_t)(t >> 5) : 8, k;       /* it rises */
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
/* The text. A line of it (16 pixels high) is made below the screen, a little in every picture: a letter, or two tiles brought to the screen. Its tiles go round in the FIN_NT that nothing else
   uses; gen_finale.py has made sure that those in sight are not taken */
typedef struct {
    uint16_t at, end;              /* in fin_text: the letter that is next, behind the last one; the name: in sv.name */
    uint8_t name, bold, x;
    uint8_t cell, stop;            /* the tiles from the first to the last column that has something */
    uint8_t slot, row;             /* the next free tile; the row in the map */
    uint8_t busy;                  /* 1 letters, 2 tiles, 0 it is there */
    uint8_t cells[40];
} Maker;
#define MK (*(Maker *)(MM.p.scratch + 256))
/* column c of its bits, two words from the top line on */
static uint8_t g_adv, g_x, g_n;
static uint16_t g_at;
static void letter(uint8_t c) {
    uint8_t e[5];
    far_copy(e, fin_gidx + (uint16_t)(MK.bold ? 95 + c - 32 : c - 32) * 5, 5, FIN_FONT_BANK);
    g_adv = e[0]; g_x = e[1]; g_n = e[2]; g_at = e[3] | (uint16_t)e[4] << 8;
}
static uint8_t char_at(uint16_t i) { uint8_t c; if (MK.name) return sv.name[i]; far_copy(&c, fin_text + i, 1, FIN_BANK); return c; }
/* 0: the text is at its end */
static uint8_t line_begin(uint8_t row) {
    uint8_t c; uint16_t i, w = 0;
    MK.at = MK.end; MK.name = MK.bold = 0;
    c = char_at(MK.at);
    if (!c) return 0;
    if (c == '*') { MK.bold = 1; MK.at++; }
    for (i = MK.at; (c = char_at(i)) != '\n'; i++) if (c != '@') { letter(c); w += g_adv; }
    MK.end = i + 1; MK.row = row;
    if (i == MK.at) return 1;
    if (char_at(MK.at) == '@') {
        MK.name = 1; MK.at = 0;
        for (w = 0, i = 0; (c = sv.name[i]); i++) { if (c < 32 || c > 126) return 1; letter(c); w += g_adv; }
        if (w > 158) return 1;
    }
    memset(LINE, 0, 640); memset(MK.cells, NOTHING, 40);
    MK.x = (160 - (uint8_t)w) >> 1;
    MK.cell = MK.x >> 3; MK.stop = (uint8_t)(MK.x + (uint8_t)w + 8) >> 3;       /* (nor does it always end where the next one begins) */
    if (MK.cell && !(MK.x & 7)) MK.cell--;                /* (a letter can begin a little further left) */
    MK.busy = 1;
    return 1;
}
static void line_more(void) {
    uint8_t c, i, x, y, b, col[64], *p;
    uint16_t m;
    if (MK.busy == 1) {
        c = char_at(MK.at);
        if (!c || c == '\n') { MK.busy = 2; return; }
        MK.at++; letter(c);
        if (g_n) far_copy(col, fin_gdat + g_at, g_n << 2, FIN_FONT_BANK);
        for (i = 0; i < g_n; i++) {
            x = MK.x + g_x + i; b = 0x80 >> (x & 7);
            for (c = 0; c < 2; c++) {
                p = LINE + ((uint16_t)(x >> 3) << 4) + c;
                m = col[(i << 2) + c * 2] | (uint16_t)col[(i << 2) + c * 2 + 1] << 8;
                for (y = 0; m; y++, m >>= 1, p += 2) { if (y == 8) p += 304; if (m & 1) *p |= b; }
            }
        }
        MK.x += g_adv;
        return;
    }
    for (c = 0; c < 2; c++) {
        i = MK.slot < 128 ? MK.slot : MK.slot + FIN_LAND;
        if (++MK.slot == FIN_NT) MK.slot = 0;
        MK.cells[MK.cell + c * 20] = i;
        set_bkg_data(i, 1, LINE + (uint16_t)(MK.cell + c * 20) * 16);
    }
    if (++MK.cell == MK.stop) {
        sky_row(MK.row, MK.cells); sky_row(MK.row + 1, MK.cells + 20);
        MK.busy = 0;
    }
}
/* what comes up in the next two rows: 0 the text; then nothing for a while, until the letters are out of sight; then the title in their tiles */
#define ST_LOGO 9
#define ST_END (ST_LOGO + 1)
static void next_line(uint8_t row) {
    uint8_t i, c[20];
    memset(c, NOTHING, 20); sky_row(row, c); sky_row(row + 1, c);
    if (!stage) { if (line_begin(row)) return; }
    if (++stage != ST_END) return;
    tiles(256, FIN_LOGO, fin_logo);
    for (i = 0; i < 9; i++) { far_copy(c, fin_logo_c + (uint16_t)i * 20, 20, FIN_BANK); sky_row(row + i, c); }
    memset(c, NOTHING, 20); for (; i < 16; i++) sky_row(row + i, c);        /* (the map goes round: the last lines of the text) */
}
void credits(void) BANKED {
    uint8_t i, k, cells[32], left = 0, pace, third = 0;
    sv.met |= MET_FINALE; slot_write();
    split_set(0);
    lcd_off();
    memset(shadow_OAM, 0, 160);
    HIDE_WIN; SPRITES_8x8;
    gfx_hero(24);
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
    MK.end = 0; MK.slot = MK.busy = 0; pace = 0;
    t = walk = 0; scy = stage = over = 0; have[0] = have[1] = 255; fage = 255;
    next_line(SKY >> 3); while (MK.busy) line_more();
    next_line((SKY >> 3) + 2);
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
            if (++third == 3) { third = 0; walk++; }
            if (k & J_START && t > 60 && !stage) {     /* on to the title */
                memset(cells, NOTHING, 20); for (i = 0; i < 32; i++) sky_row(i, cells);
                stage = ST_LOGO; MK.busy = 0;
            }
            if (MK.busy) line_more();
            if (++pace >= (k & J_A && t > 60 ? 1 : SLOW) && !(MK.busy && (scy & 15) == 15)) {
                pace = 0; scy++;
                if (stage == ST_END && !--left) {
                    over = 1; for (i = O_STAR; i < 40; i++) shadow_OAM[i].y = 0;
                    dog_frame(T_DOG, 6); dog_frame(T_DOG + 4, 7); hero_pose(1); sfx(SFX_REVEAL); wait_release();
                    OBP1_REG = 0x90;
                } else if (!(scy & 15) && stage < ST_END) {
                    next_line((scy >> 3) + (SKY >> 3) + 2);        /* two rows ahead */
                    if (stage == ST_END) left = SKY + 16 - LOGO_Y;       /* so many lines until the title is in its place */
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
