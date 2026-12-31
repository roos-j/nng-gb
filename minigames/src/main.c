#include "common.h"
uint8_t k, kn, quit, win, lives, clock, game; uint16_t score;
static uint8_t old;

void joy(void) NONBANKED {
    uint8_t i, b, o;
    vsync(); clock++;
    old = k; k = joypad(); kn = k & ~old;
    if ((kn & J_SELECT) && !quit) {
        b = BGP_REG; o = OBP0_REG; BGP_REG = 0xF9;
        for (i = 0; i < 5; i++) { set_sprite_tile(35 + i, 120 + i); set_sprite_prop(35 + i, 0); move_sprite(35 + i, 68 + i * 8, 72); }
        waitpadup();
        do { vsync(); i = joypad(); } while (!(i & (J_SELECT | J_START | J_A | J_B)));
        if (i & J_B) quit = 1;
        waitpadup(); k = kn = 0;
        for (i = 35; i < 40; i++) move_sprite(i, 0, 0);
        BGP_REG = b; OBP0_REG = o;
    }
}
void wait(uint8_t n) NONBANKED { while (n-- && !quit) joy(); }
void wait_key(void) NONBANKED { do joy(); while (!quit && !(kn & (J_A | J_B | J_START))); }
void put(uint8_t x, uint8_t y, uint8_t t) NONBANKED { if (win) set_win_tile_xy(x, y, t); else set_bkg_tile_xy(x, y, t); }
void at(uint8_t x, uint8_t y, const char *s) NONBANKED { while (*s) put(x++, y, *s++); }
void line(uint8_t y, const char *s) NONBANKED { uint8_t x = 1; while (*s) put(x++, y, *s++); while (x < 19) put(x++, y, ' '); }
uint8_t numlen(uint16_t n) NONBANKED { uint8_t l = 1; while (n > 9) { n /= 10; l++; } return l; }
void num(uint8_t x, uint8_t y, uint16_t n, uint8_t w) NONBANKED {
    if (!w) w = numlen(n);
    while (w--) { put(x + w, y, '0' + n % 10); n /= 10; if (!n) break; }
    while (w && w != 255) put(x + --w, y, ' ');
}
void fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t t) NONBANKED { for (uint8_t j = 0; j < h; j++) for (uint8_t i = 0; i < w; i++) put(x + i, y + j, t); }
void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h) NONBANKED {
    uint8_t i, x2 = x + w - 1, y2 = y + h - 1;
    for (i = x + 1; i < x2; i++) { put(i, y, T_FRAME + 1); put(i, y2, T_FRAME + 6); }
    for (i = y + 1; i < y2; i++) { put(x, i, T_FRAME + 3); put(x2, i, T_FRAME + 4); }
    put(x, y, T_FRAME); put(x2, y, T_FRAME + 2); put(x, y2, T_FRAME + 5); put(x2, y2, T_FRAME + 7);
    if (w > 2 && h > 2) fill(x + 1, y + 1, w - 2, h - 2, ' ');
}
void hide(uint8_t s, uint8_t n) NONBANKED { while (n--) move_sprite(s++, 0, 0); }
void screen_off(void) NONBANKED {
    BGP_REG = 0xF9; vsync(); vsync(); vsync(); BGP_REG = 0xFF; vsync(); vsync();
    HIDE_WIN; HIDE_SPRITES; hide(0, 40); vsync(); DISPLAY_OFF;
    SCX_REG = SCY_REG = 0; win = 0; WX_REG = 7; WY_REG = 144;
    init_bkg(' '); init_win(' ');
}
void screen_on(void) NONBANKED { DISPLAY_ON; SHOW_BKG; SHOW_SPRITES; OBP0_REG = 0xD0; BGP_REG = 0xF9; vsync(); vsync(); vsync(); BGP_REG = 0xE4; k = 0xFF; }
void hud(uint8_t y) NONBANKED {
    at(0, y, "Score "); num(6, y, score, 0);
    for (uint8_t i = 0; i < 3; i++) put(17 + i, y, i < lives ? T_HEART : T_NOHEART);
}
void miss(void) NONBANKED { if (lives) lives--; sfx(S_BAD); }
uint8_t rnd(uint8_t n) NONBANKED { return (uint8_t)(rand() ^ DIV_REG) % n; }

void sfx(uint8_t s) NONBANKED {
    switch (s) {
    case S_MOVE: NR10_REG = 0; NR11_REG = 0x80; NR12_REG = 0x41; NR13_REG = 0x00; NR14_REG = 0x86; break;
    case S_OK:   NR10_REG = 0x26; NR11_REG = 0x80; NR12_REG = 0x82; NR13_REG = 0x00; NR14_REG = 0x86; break;
    case S_BAD:  NR10_REG = 0x2D; NR11_REG = 0x40; NR12_REG = 0x93; NR13_REG = 0x00; NR14_REG = 0x84; break;
    case S_WIN:  NR10_REG = 0x17; NR11_REG = 0x80; NR12_REG = 0xA4; NR13_REG = 0x40; NR14_REG = 0x85; break;
    case S_LOSE: NR10_REG = 0x7E; NR11_REG = 0x40; NR12_REG = 0xA5; NR13_REG = 0x00; NR14_REG = 0x85; break;
    case S_TICK: NR41_REG = 0x3A; NR42_REG = 0x41; NR43_REG = 0x24; NR44_REG = 0xC0; break;
    case S_DROP: NR41_REG = 0x20; NR42_REG = 0x92; NR43_REG = 0x62; NR44_REG = 0x80; break;
    case S_FALL: NR41_REG = 0x00; NR42_REG = 0x74; NR43_REG = 0x56; NR44_REG = 0x80; break;
    }
}
void face(uint8_t who, uint8_t x, uint8_t y) NONBANKED {
    uint8_t b = CURRENT_BANK, i;
    SWITCH_ROM(1); set_bkg_data(T_GAME, 16, faces + (uint16_t)who * 256); SWITCH_ROM(b);
    for (i = 0; i < 16; i++) put(x + (i & 3), y + (i >> 2), T_GAME + i);
}
void figure(uint8_t who, uint8_t tile) NONBANKED {
    uint8_t b = CURRENT_BANK;
    SWITCH_ROM(1); set_sprite_data(tile, 8, figures + (uint16_t)who * 128); SWITCH_ROM(b);
}
void spr16(uint8_t s, uint8_t tile, uint8_t x, uint8_t y) NONBANKED {
    for (uint8_t i = 0; i < 4; i++) { set_sprite_tile(s + i, tile + i); set_sprite_prop(s + i, 0); move_sprite(s + i, x + 8 + (i & 1) * 8, y + 16 + (i >> 1) * 8); }
}
void main(void) {
    NR52_REG = 0x80; NR51_REG = 0xFF; NR50_REG = 0x55;
    DISPLAY_OFF; SPRITES_8x8;
    set_1bpp_colors(3, 0); set_bkg_1bpp_data(0, 128, font);
    set_bkg_data(128, 16, common_t);
    scores_load();
    for (;;) {
        quit = 0; menu();
        initrand(((uint16_t)clock << 8) | DIV_REG);
        while (intro(game)) {
            score = 0; lives = 3; quit = 0;
            screen_off(); set_sprite_data(120, 5, pause_t);
            switch (game) {
            case 0: g_rush(); break;
            case 1: g_tauto(); break;
            case 2: g_sieve(); break;
            case 3: g_euclid(); break;
            case 4: g_nim(); break;
            case 5: g_stack(); break;
            case 6: g_fetch(); break;
            default: g_domino();
            }
            if (quit) break;
            result(game);
        }
    }
}
