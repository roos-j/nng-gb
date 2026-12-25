#pragma bank 8
/* graphics loaders: they live in bank 8 with the font and hero data they copy (bank 0 is full) */
#include <gb/gb.h>
#include "common.h"
extern const uint8_t font1bpp[], font1bpp_small[];
#define FONT (opts & OPT_SMALL ? font1bpp_small : font1bpp)
extern const uint8_t border_tiles[];
extern const uint8_t hero_tiles[];
/* 1024 bytes of font to n * 2 bytes of tiles, each row in both bit planes; cpl: 0 or 0xFF. The display must be off */
static void expand(uint8_t *vram, const uint8_t *src, uint8_t flip) __naked {
    vram; src; flip;
__asm
    ldhl sp, #2
    ld a, (hl)
    ld h, d
    ld l, e
    ld d, b
    ld e, c
    ld b, a
    ld c, #128
1$:
    .rept 8
    ld a, (de)
    inc de
    xor a, b
    ld (hl+), a
    ld (hl+), a
    .endm
    dec c
    jr NZ, 1$
    pop hl
    inc sp
    jp (hl)
__endasm;
}
void gfx_font(uint8_t inv) BANKED {
    expand((uint8_t *)(inv ? 0x8800 : 0x9000), FONT, inv ? 0xFF : 0);
    {   /* the window border tiles go in slots no text uses (common.h B_*) */
        static const uint8_t slot[8] = {B_TL, B_T, B_TR, B_L, B_R, B_BL, B_B, B_BR};
        for (uint8_t k = 0; k < 4; k++) set_bkg_data(slot[inv * 4 + k], 1, border_tiles + (uint16_t)(inv * 4 + k) * 16);
    }
    if (!inv) {   /* the badge of a perfect level is dark grey: the glyph in the second bit plane only */
        uint8_t t[16];
        for (uint8_t k = 0; k < 8; k++) { t[k * 2] = 0; t[k * 2 + 1] = font1bpp[C_CHECK2 * 8 + k]; }
        set_bkg_data(C_CHECK2, 1, t);
    }
}
/* some tiles of the inverse font again, while the display is on */
void gfx_inverse(uint8_t first, uint8_t n) BANKED {
    uint8_t t[16], k;
    for (; n; n--, first++) {
        const uint8_t *p = FONT + (uint16_t)(first & 0x7F) * 8;
        for (k = 0; k < 16; k += 2) t[k] = t[k + 1] = ~*p++;
        set_bkg_data(first, 1, t);
    }
}
void border_tile(uint8_t k, uint8_t *t) BANKED { for (uint8_t i = 0; i < 16; i++) t[i] = border_tiles[(uint16_t)k * 16 + i]; }
void gfx_hero(uint8_t n) BANKED {
    set_sprite_data(0, n, hero_tiles);
}
/* the "let's go" pose replaces the front-facing frame (tiles 0-3); its tiles follow the 24 walking ones */
void hero_pose(uint8_t on) BANKED {
    set_sprite_data(0, 4, hero_tiles + (on ? 24 * 16 : 0));
}
#include "mapgfx.h"
void gfx_states(void) BANKED { set_sprite_data(MT_BORDER, N_STATE, state_tiles); }
