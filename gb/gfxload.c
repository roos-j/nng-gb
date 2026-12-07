#pragma bank 8
/* graphics loaders: they live in bank 8 with the font and hero data they copy (bank 0 is full) */
#include <gb/gb.h>
#include "common.h"
extern const uint8_t font1bpp[];
extern const uint8_t border_tiles[];
extern const uint8_t hero_tiles[];
void gfx_font(uint8_t inv) BANKED {
    uint8_t buf[16];
    for (uint8_t i = 0; i < 128; i++) {
        const uint8_t *g = font1bpp + (uint16_t)i * 8;
        for (uint8_t r = 0; r < 8; r++) { uint8_t v = inv ? ~g[r] : g[r]; buf[r * 2] = v; buf[r * 2 + 1] = v; }
        set_bkg_data(inv ? 128 + i : i, 1, buf);
    }
    {   /* the window border tiles go in slots no text uses (common.h B_*) */
        static const uint8_t slot[8] = {B_TL, B_T, B_TR, B_L, B_R, B_BL, B_B, B_BR};
        for (uint8_t k = 0; k < 4; k++) set_bkg_data(slot[inv * 4 + k], 1, border_tiles + (uint16_t)(inv * 4 + k) * 16);
    }
}
void gfx_hero(uint8_t n) BANKED {
    set_sprite_data(0, n, hero_tiles);
}
/* the "let's go" pose replaces the front-facing frame (tiles 0-3); its tiles follow the 24 walking ones */
void hero_pose(uint8_t on) BANKED {
    set_sprite_data(0, 4, hero_tiles + (on ? 24 * 16 : 0));
}

