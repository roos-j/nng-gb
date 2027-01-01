#pragma bank 30
/* The credits, after Fermat's Last Theorem: the credits roll, in Computer Modern, up a night sky while the hero, Little Fermat and Claude walk home past everybody they have met; then the title
   of the game comes up, with fireworks. Two strips that scroll on their own (title_tab, common.c): the sky from the second tile map, the land from the first.
   gen_finale.py makes the pictures. A held down: faster; DOWN: much faster. START: on to the title. It ends with the title screen. */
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
#define LAND_L 0xD3                 /* its tiles stand behind the sprites' */
#define T_DOG 24                   /* sprite tiles; the hero has 0-23 */
#define T_CLAUDE 32
#define T_GUEST 40                 /* two people of four tiles each, made anew for every picture */
#define T_SPR 56                   /* stars (3), the moon (4), sparks (2) */
#define O_GUEST 12                 /* sprites: hero, dog, Claude; guests; moon; stars or sparks */
#define O_MOON 20
#define O_STAR 24
#define NSTAR 14
#define NGUEST 14
#define GAP FIN_GAP                /* pixels between two people beside the way */
#define LOGO_Y 20
#define GUEST_Y 137                /* their feet are on the ground, a little behind the three (140); it begins at line 134 */
#define BEAT 5                     /* everything moves together, in every fifth picture: the way by two pixels, the text by one. step is 2, and 0 while a line of the text is not ready yet */
#define QUICK 3                    /* with A held */
#define FAST 3                     /* with DOWN held, and after START: beats as with A, and so many lines of the sky in each */
static uint8_t step;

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
/* the people beside the way: number g stands at pixel g * GAP; two of them can be in sight. The three walk in front of them, but a Game Boy shows the sprite that is further left in front,
   whatever its number: so the shapes of the three are cut out of the people behind them. OUT: what the two will look like in the next picture; show_guests brings it to the screen */
#define OUT (MM.p.scratch + 64)
#define SHAPES ((uint16_t *)(MM.p.scratch + 1024))      /* hero, dog, Claude: two figures each, 16 lines */
static uint8_t ready;
static void shapes(uint8_t hero) {
    static const uint8_t first[3] = {0, T_DOG, T_CLAUDE};
    uint8_t i, y, *p; uint16_t *q = SHAPES;
    for (i = 0; i < 6; i++) {
        get_sprite_data((i < 2 ? hero : first[i >> 1]) + (i & 1) * 4, 4, OUT);
        for (y = 0; y < 16; y++) { p = OUT + (y & 7) * 2 + (y & 8 ? 32 : 0); *q++ = (uint16_t)(p[0] | p[1]) << 8 | (p[16] | p[17]); }
    }
    ready = 0;
}
static void show_guests(void) { uint8_t i; for (i = 0; i < 2; i++) if (ready & (1 << i)) set_sprite_data(T_GUEST + i * 4, 4, OUT + i * 64); }
/* n lines of a shape, moved k pixels to the right (or, with 0x80, to the left), out of the two tiles p and p + 16 */
static void cut(uint8_t *p, const uint16_t *q, uint8_t n, uint8_t k) __naked {
    p; q; n; k;                                         /* de, bc, the stack: 2 and 3 above the return address */
    __asm
1$: push de
    ldhl sp, #5
    ld e, (hl)
    ld a, (bc)
    inc bc
    ld l, a
    ld a, (bc)
    inc bc
    ld h, a
    or a, l
    jr Z, 8$
    ld a, e
    and a, #7
    bit 7, e
    jr NZ, 4$
    bit 3, e
    jr Z, 2$
    ld l, h
    ld h, #0
2$: or a, a
    jr Z, 6$
3$: srl h
    rr l
    dec a
    jr NZ, 3$
    jr 6$
4$: bit 3, e
    jr Z, 5$
    ld h, l
    ld l, #0
5$: or a, a
    jr Z, 6$
7$: add hl, hl
    dec a
    jr NZ, 7$
6$: pop de
    push de
    ld a, h
    cpl
    ld h, a
    ld a, (de)
    and a, h
    ld (de), a
    inc de
    ld a, (de)
    and a, h
    ld (de), a
    ld a, e
    add a, #15
    ld e, a
    jr NC, 9$
    inc d
9$: ld a, l
    cpl
    ld l, a
    ld a, (de)
    and a, l
    ld (de), a
    inc de
    ld a, (de)
    and a, l
    ld (de), a
8$: pop de
    inc de
    inc de
    ldhl sp, #2
    dec (hl)
    jr NZ, 1$
    pop hl
    pop de
    jp (hl)
    __endasm;
}
/* a picture ahead: who they will be, where, and what they look like (gx 0: nobody) */
#define NEXT (MM.p.scratch + 1216)
static void next_guests(void) {
    uint8_t i, g, s; uint16_t w = walk + step;
    int16_t x;
    ready = 0;
    g = w < 192 ? 0 : (uint8_t)((w - 192) / GAP) + 1;     /* the first one that is not gone */
    for (i = 0; i < 2; i++, g++) {
        s = g & 1; NEXT[s] = 0;
        x = (int16_t)((uint16_t)g * GAP) + 176 - (int16_t)w;       /* (x as sprites count) */
        if (g >= FIN_PEOPLE || x <= 0 || x >= 168) continue;
        NEXT[s] = (uint8_t)x; ready |= 1 << s;
        far_copy(OUT + s * 64, npc_fig[g % NGUEST] + ((t >> 4) + s & 1) * 64, 64, NPC_BANK);
    }
}
static void guests(void) {                              /* after party() */
    uint8_t s, j, y, e, k, gx, *o;
    int8_t dx, dy;
    uint16_t *q;
    for (s = 0; s < 2; s++) {
        gx = NEXT[s]; o = OUT + s * 64;
        if (!gx) { body(O_GUEST + s * 4, 0, 200, 0, 0); continue; }
        if (gx < 122 && gx > 38) for (j = 0; j < 3; j++) {
            OAM_item_t *w = &shadow_OAM[j * 4];
            if (w->x >= gx + 16 || w->x + 16 <= gx) continue;
            dx = (int8_t)(w->x - gx); dy = (int8_t)(w->y - GUEST_Y);
            q = SHAPES + (j * 2 + (w->tile >> 2 & 1)) * 16;
            if (dy < 0) { q -= dy; y = 0; e = 16 + dy; } else { y = dy; e = 16; }
            k = dx < 0 ? 0x80 - dx : dx;
            if (y < 8) { if (e > 8) { cut(o + y * 2, q, 8 - y, k); cut(o + 32, q + (8 - y), e - 8, k); } else cut(o + y * 2, q, e - y, k); }
            else cut(o + 16 + y * 2, q, e - y, k);
        }
        body(O_GUEST + s * 4, T_GUEST + s * 4, gx, GUEST_Y, 0);
    }
}
static void party(void) {
    uint8_t stop = over, b = (uint8_t)(stop ? t >> 3 : walk >> 1), a = stop ? b : b >> 1;       /* a foot every four pixels of the way: nobody slides */
    body(0, stop ? ((a >> 2 & 1) ? 4 : 0) : 16 + (a & 1) * 4, 80, 140, 0);
    body(4, T_DOG + (a >> (stop ? 1 : 0) & 1) * 4, 54, 140, 0);
    body(8, T_CLAUDE + (a >> (stop ? 1 : 0) & 1) * 4, 106, 138 - ((b & 7) < 4 ? b & 3 : 3 - (b & 3)), 0);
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
/* a tile of the sky's. (Not set_bkg_data: that goes by where the picture is just being drawn, and the land has its tiles elsewhere) */
static void sky_tile(uint8_t i, const uint8_t *p) { set_data((uint8_t *)(i & 128 ? 0x8000 : 0x9000) + (uint16_t)i * 16, p, 16); }
/* n bytes of the pictures, to the screen's tiles from slot on: 0-255 for the sprites, 256 and on for the background's own half */
static void tiles(uint16_t slot, uint8_t n, const uint8_t *src) {
    for (; n; n--, slot++, src += 16) {
        far_copy(MM.p.scratch + 64, src, 16, FIN_BANK);
        if (slot & 256) sky_tile((uint8_t)slot, MM.p.scratch + 64); else set_sprite_data((uint8_t)slot, 1, MM.p.scratch + 64);
    }
}
#define NOTHING FIN_NIGHT          /* a black cell that stays when the letters go */
/* The text. A line of it (16 pixels high) is made below the screen, a little in every picture: a letter, or two tiles brought to the screen. Its tiles go round in the 255 that the sky
   can have; gen_finale.py has made sure that those in sight are not taken */
typedef struct {
    uint16_t at, end;              /* in fin_text: the letter that is next, behind the last one; the name: in sv.name */
    uint8_t name, bold, x;
    uint8_t cell, stop;            /* the tiles from the first to the last column that has something */
    uint8_t slot, row;             /* the next free tile; the row in the map */
    uint8_t done;                  /* columns of the letter that are drawn: at most nine at a time */
    uint8_t busy;                  /* 1 letters, 2 tiles, 0 it is there */
    uint8_t cells[40];
} Maker;
#define MK (*(Maker *)(MM.p.scratch + 256))
/* column c of its bits, two words from the top line on */
static uint8_t g_adv, g_x, g_n;
static uint16_t g_at;
static void letter(uint8_t c) {
    uint8_t e[5];
    far_copy(e, fin_gidx + ((MK.bold ? FIN_CODES : 0) + (uint16_t)(c - 32)) * 5, 5, FIN_FONT_BANK);
    g_adv = e[0]; g_x = e[1]; g_n = e[2]; g_at = e[3] | (uint16_t)e[4] << 8;
}
static uint8_t char_at(uint16_t i) { uint8_t c; if (MK.name) return sv.name[i]; far_copy(&c, fin_text + i, 1, FIN_TEXT_BANK); return c; }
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
    MK.busy = 1; MK.done = 0;
    return 1;
}
/* one column of a letter: the light one's lines 0-7, 8-15, the dark one's; b: which pixel of the eight */
static void plot(uint8_t *p, const uint8_t *k, uint8_t b) __naked {
    p; k; b;                                            /* de, bc, the stack */
    __asm
    ldhl sp, #2
    ld a, (hl)
    ld h, d
    ld l, e
    ld e, a
    call 5$
    ld a, l
    add a, #0x40
    ld l, a
    ld a, h
    adc a, #0x01
    ld h, a
    call 5$
    ld a, l
    add a, #0xC1
    ld l, a
    ld a, h
    adc a, #0xFE
    ld h, a
    call 5$
    ld a, l
    add a, #0x40
    ld l, a
    ld a, h
    adc a, #0x01
    ld h, a
    call 5$
    pop hl
    inc sp
    jp (hl)
5$: ld a, (bc)
    inc bc
    or a, a
    ret Z
    ld d, a
    push hl
6$: srl d
    jr NC, 7$
    ld a, (hl)
    or a, e
    ld (hl), a
7$: inc hl
    inc hl
    ld a, d
    or a, a
    jr NZ, 6$
    pop hl
    ret
    __endasm;
}
static void line_more(void) {
    static const uint8_t bit[8] = {0x80, 0x40, 0x20, 0x10, 8, 4, 2, 1};
    uint8_t c, i, x, b, col[64], *p, *k;
    if (MK.busy == 1) {
        c = char_at(MK.at);
        if (!c || c == '\n') { MK.busy = 2; return; }
        letter(c);
        if (g_n) far_copy(col, fin_gdat + g_at, g_n << 2, FIN_FONT_BANK);
        for (i = MK.done; i < g_n; i++) {
            if (i == MK.done + 9) { MK.done = i; return; }
            x = MK.x + g_x + i; b = bit[x & 7]; k = col + (i << 2);
            p = LINE + ((uint16_t)(x >> 3) << 4);
            plot(p, k, b);
        }
        MK.at++; MK.done = 0;
        MK.x += g_adv;
        return;
    }
    for (c = 0; c < 2; c++) {
        i = MK.slot;
        if (++MK.slot == FIN_NT) MK.slot = 0;
        MK.cells[MK.cell + c * 20] = i;
        sky_tile(i, LINE + (uint16_t)(MK.cell + c * 20) * 16);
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
    tiles(256, FIN_LOGO, fin_logo); ready = 0;              /* (in the place of the people's pictures) */
    for (i = 0; i < 9; i++) { far_copy(c, fin_logo_c + (uint16_t)i * 20, 20, FIN_BANK); sky_row(row + i, c); }
    memset(c, NOTHING, 20); for (; i < 16; i++) sky_row(row + i, c);        /* (the map goes round: the last lines of the text) */
}
void credits(void) BANKED {
    uint8_t i, k, cells[32], left = 0, half = 0, beat = 0, len = BEAT, due = 0, quick = 0, fast = 0;
    sv.flags |= FL_FINALE; slot_write();
    split_set(0);
    lcd_off();
    memset(shadow_OAM, 0, 160);
    HIDE_WIN; SPRITES_8x8;
    gfx_hero(24);
    dog_frame(T_DOG, 4); dog_frame(T_DOG + 4, 5);
    far_copy(MM.p.scratch + 64, npc_fig[NPC_CLAUDE], 128, NPC_BANK); set_sprite_data(T_CLAUDE, 8, MM.p.scratch + 64);
    far_copy(circle, fin_circle, 24, FIN_BANK);
    tiles(T_SPR, FIN_SPR, fin_spr);
    tiles(FIN_LAND0, FIN_LAND, fin_land);
    memset(cells, 0, 16); sky_tile(NOTHING, cells);
    shapes(16);
    memset(cells, NOTHING, 32);
    for (i = 0; i < 32; i++) sky_row(i, cells);
    for (i = 0; i < 4; i++) {
        if (i < 2) far_copy(cells, fin_hills + ((uint16_t)i << 5), 32, FIN_BANK);
        else { far_copy(cells, fin_way + (uint8_t)(i - 2) * 8, 8, FIN_BANK); memcpy(cells + 8, cells, 8); memcpy(cells + 16, cells, 16); }
        set_tiles(0, 14 + i, 32, 1, (uint8_t *)0x9800, cells);
    }
    mark_y = 0;
    BGP_REG = 0xFF; OBP0_REG = 0xFF; OBP1_REG = 0xFF;
    MK.end = 0; MK.slot = MK.busy = 0; step = 2;
    t = walk = 0; scy = stage = over = 0; fage = 255;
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
        if (!beat) show_guests();
        t++;
        if (++beat == len) { beat = 0; k = t > 60 ? key_down() : 0; fast = quick || (k & J_DOWN); len = fast || (k & J_A) ? QUICK : BEAT; }                     /* the people and the way in the first picture of a beat, the letters in the others */
        if (t == 8) { BGP_REG = 0x6F; OBP0_REG = 0xF9; OBP1_REG = 0xF9; } else if (t == 16) { BGP_REG = 0x1B; OBP0_REG = 0xE0; OBP1_REG = 0xE0; }
        if (!over) {
            k = key_down();
            if (k & J_START && t > 60 && !stage) {     /* on to the title */
                memset(cells, NOTHING, 20); for (i = 0; i < 32; i++) sky_row(i, cells);
                stage = ST_LOGO; MK.busy = 0; quick = 1;
            }
            if (MK.busy && beat) line_more();
            if (beat == 2) {
                step = fast ? FAST : 1; i = 15 - (scy & 15);
                if (MK.busy && step > i) step = i;                 /* not beyond a line that is not ready */
                step <<= 1;
            }
            if (!beat) { walk += step; half += step; }
            while (half > 1) {
                half -= 2; scy++;
                if (stage == ST_END && !--left) {
                    over = 1; step = 0; for (i = O_STAR; i < 40; i++) shadow_OAM[i].y = 0;
                    dog_frame(T_DOG, 6); dog_frame(T_DOG + 4, 7); hero_pose(1); shapes(0); sfx(SFX_REVEAL); wait_release();
                    OBP1_REG = 0x90; half = 0;
                } else if (!(scy & 15) && stage < ST_END) {
                    due = (scy >> 3) + (SKY >> 3) + 2;     /* two rows ahead */
                }
            }
            if (due && beat == len - 1) {     /* (it takes long: when there is nothing else to do) */
                next_line(due); due = 0;
                if (stage == ST_END) left = SKY + 16 - LOGO_Y - (scy & 15);       /* so many lines until the title is in its place */
            }
            if (!over) stars();
        } else {
            fireworks();
            if (k & (J_A | J_START)) break;
        }
        moon(); if (!beat) { party(); guests(); } else if (beat == 2) next_guests();
        strips();
        while (MK.busy && (LY_REG > 143 || LY_REG < 95)) line_more();        /* (time is left) */
    }
    sfx(SFX_OK);
    BGP_REG = 0x6F; pause_for(6); BGP_REG = 0xFF; OBP0_REG = 0xFF; OBP1_REG = 0xFF; pause_for(20);
    music_stop();
    split_set(0);
    HIDE_SPRITES;
    reset();
}
