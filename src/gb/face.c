#pragma bank 31
/* A portrait beside a text on a text screen, and the text that appears letter by letter. (Bank 8, where the people are, is full.) */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "npc.h"
#include "modemem.h"
extern uint8_t vw_odd[];
void vw_forget(void) BANKED;
void gfx_inverse(uint8_t first, uint8_t n) BANKED;
#define FACE_INV 144             /* inverse logic symbols, which no title has; restored afterwards */
/* The portrait's 16 tiles are where the screen leaves room. Proportional text in one shade: behind its 120 tiles, and some of the inverse font; in two
   shades: behind its 240 tiles; six rows of it and the grey font: letters that are never grey; else the first ones */
static uint8_t alt;
uint8_t face_on;
static uint8_t slot(uint8_t i) {
    static const uint8_t never[8] = {128, 133, 138, 155, 156, 157, 158, 159};
    if (!alt) return i;
    if (alt == 2) return 240 + i;
    if (i < 8) return 120 + i;
    return alt == 1 ? FACE_INV - 8 + i : never[i - 8];
}
void face_show(uint8_t who, uint8_t row) BANKED {
    uint8_t i, t[16];
    HIDE_SPRITES;
    for (i = 0; i < 40; i++) move_sprite(i, 0, 0);
    alt = vw_want == 3 && !vw_n ? 0 : vw_want;
    if (alt == 2) for (i = 0; i < 16; i++) vw_odd[i] = 0xFF;          /* its tiles are those of the odd inverse letters */
    for (i = 0; i < 16; i++) {
        far_copy(t, npc_face[who] + i * 16, 16, NPC_BANK); set_sprite_data(slot(i), 1, t);
        set_sprite_tile(i, slot(i)); set_sprite_prop(i, 0); move_sprite(i, 12 + (i & 3) * 8, 16 + (row + (i >> 2)) * 8);
    }
    face_on = 1;
    if (alt == 2) mark_set(MARK_FACE, S_PALETTE);
    OBP0_REG = 0xE4; SHOW_SPRITES;
}
void face_hide(void) BANKED {
    HIDE_SPRITES;
    for (uint8_t i = 0; i < 16; i++) move_sprite(i, 0, 0);
    face_on = 0;
    if (alt == 1) gfx_inverse(FACE_INV, 8);
    else if (!alt) vw_forget();           /* its tiles were in the same place */
}
#define PAGE (MM.p.vlines[0] + 440)        /* behind the pager's text */
static uint8_t held;
static uint8_t pressed(void) {      /* newly pressed buttons */
    uint8_t k = key_down(), n = k & ~held;
    held = k; return n;
}
uint8_t type_page(uint8_t who, uint8_t first) BANKED {
    uint8_t x, y, c, t = 0, fast = 0, *p = PAGE, end = vw_n && vw_want ? vw_a : 17;        /* (small text below is there at once) */
    if (SKIP) { flush(); if (first) face_show(who, 2); return 0; }
    memcpy(p, scr[2], (end - 2) * 20);
    memset(scr[2], ' ', (end - 2) * 20);
    flush();
    if (first) face_show(who, 2);
    held = 0xFF;
    for (y = 2; y < end && !fast; y++) for (x = 0; x < 20; x++) {
        c = p[(uint16_t)(y - 2) * 20 + x];
        if (c == ' ') continue;
        set_bkg_tile_xy(x, y, c);
        if (!(t++ & 1)) { talk_pitch = npc_pitch(who) + ((c & 7) << 3); sfx(SFX_TALK); }
        wait_vbl_done();
        fast = pressed() & (J_A | J_B | J_START | J_SELECT | J_DOWN);
        if (fast) break;
    }
    memcpy(scr[2], p, (end - 2) * 20);
    flush();
    return fast;
}
