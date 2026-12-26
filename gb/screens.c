#pragma bank 13
/* Text screens moved out of the full banks: title screen, the locked door, missing-theorem warning. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
void text_mode_b(void) BANKED;
extern const uint8_t logo_tiles[];   /* logo.c, this bank */

void title_screen_b(void) BANKED {
    text_mode_b();
    cls();
    /* the logo: 63 tiles over the inverse font (the title screen uses none of it; the file select reloads it).
       Slots 160-222 leave out the border tiles at 128, 138, 159 and 255. */
    set_bkg_data(160, 63, logo_tiles);
    for (uint8_t y = 0; y < 7; y++) for (uint8_t x = 0; x < 9; x++) scr[1 + y][5 + x] = 160 + y * 9 + x;
    frame(2, 9, 17, 13);
    put(3, 10, "NATURAL NUMBER", 0);
    put(8, 12, "GAME", 0);
    put(4, 15, "PRESS START", 0);
    put(0, 17, "after Lean's NNG4", 0);
    {   /* the build number, top right */
        char b[10] = "build ";
        uint8_t n = BUILD_NO, i = 6;
        if (n >= 100) b[i++] = '0' + n / 100;
        if (n >= 10) b[i++] = '0' + n / 10 % 10;
        b[i++] = '0' + n % 10; b[i] = 0;
        put(20 - i, 0, b, 0);
    }
    flush();
    music(M_TITLE);
    wait_release();
    uint8_t t = 0;
    while (1) {
        uint8_t k = getkey();
        if (k & (J_START | J_A)) { music(M_FILES); jingle(JG_START); break; }
        t++;
        if (t == 30) { put(4, 15, "           ", 0); set_bkg_tiles(0, 15, 20, 1, &scr[15][0]); }
        if (t == 60) { put(4, 15, "PRESS START", 0); set_bkg_tiles(0, 15, 20, 1, &scr[15][0]); t = 0; }
    }
    for (uint8_t j = 0; j < 12; j++) wait_vbl_done();
}

uint8_t warn_missing_b(uint8_t li) BANKED {
    uint8_t ms[8], n, i, k;
    n = missing_needed(li, ms);
    if (!n) return 1;
    text_mode_b();
    cls(); header("Warning");
    frame(0, 1, 19, 16);
    put(1, 2, "This level needs", 0);
    put(1, 3, "theorems you have", 0);
    put(1, 4, "not proved yet:", 0);
    for (i = 0; i < n && i < 7; i++) put(2, 6 + i, lemmas[ms[i]].name, 0);
    put(1, 14, "Prove them first", 0);
    put(1, 15, "in earlier worlds.", 0);
    keys(17, "A:enter  B:back");
    flush(); sfx(SFX_ERR);
    wait_release();
    while (1) {
        k = getkey();
        if (k & J_A) { sfx(SFX_OK); return 1; }
        if (k & J_B) { sfx(SFX_BACK); return 0; }
    }
}

/* ------------------------------------------------------------ the second file's cheat (CHEAT_SLOT): A B A B wins a level, perfectly */
#include "save.h"
extern uint32_t last_feat;
extern uint8_t proof_steps;
void cheat_win(uint8_t lvl) BANKED {
    proof_steps = levels[lvl].par;
    LevelStyle ls;
    level_style(lvl, &ls);
    last_feat = ls.rule == R_FIRST ? ~F_SHOP : ~(F_SHOP | F_RULE);
}
/* in a level: the tactic menu has just been opened with A and left with B. The second time within two seconds: won */
uint8_t cheat(uint8_t lvl) BANKED {
    static uint16_t last;
    uint16_t t = sys_time, d = t - last;
    last = t;
    if (cur_slot != CHEAT_SLOT || d > 120) return 0;
    last = t - 1000;
    cheat_win(lvl);
    return 1;
}

extern const uint8_t digit_small[10][7];                   /* digits.c */
/* the tile in the disc of a level: its score, two small digits */
void score_tile(uint8_t slot, uint8_t score) BANKED {
    uint8_t t[16], k, a = score / 10, b = score % 10;
    t[14] = t[15] = 0;
    for (k = 0; k < 7; k++) t[k * 2] = t[k * 2 + 1] = a ? digit_small[a][k] << 5 | digit_small[b][k] << 1 : digit_small[b][k] << 3;
    set_sprite_data(slot, 1, t);
}
