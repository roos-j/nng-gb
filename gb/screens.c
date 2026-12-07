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
    music(M_WORLD);
    wait_release();
    uint8_t t = 0;
    while (1) {
        uint8_t k = getkey();
        if (k & (J_START | J_A)) { music_stop(); jingle(JG_START); break; }
        t++;
        if (t == 30) { put(4, 15, "           ", 0); set_bkg_tiles(0, 15, 20, 1, &scr[15][0]); }
        if (t == 60) { put(4, 15, "PRESS START", 0); set_bkg_tiles(0, 15, 20, 1, &scr[15][0]); t = 0; }
    }
    for (uint8_t j = 0; j < 40; j++) wait_vbl_done();
}

void door_message(void) BANKED {
    static const char *const lines[] = {
        "This door is shut.", "", "Beyond it lie", "Advanced Mult.,", "Divisibility and", "the Temple of", "Primes.", "",
        "It opens when", "Inequality World", "and Multiplication", "World are done."};
    music_stop(); text_mode_b();
    cls(); header("A locked door");
    frame(0, 1, 19, 16);
    for (uint8_t i = 0; i < 12; i++) put(1, 3 + i, lines[i], 0);
    bar(17); put(1, 17, "A: back", INV);
    flush(); wait_release();
    while (!(getkey() & (J_A | J_B | J_START))) {}
    wait_release();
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
    bar(17); put(1, 17, "A:enter  B:back", INV);
    flush(); sfx(SFX_ERR);
    wait_release();
    while (1) {
        k = getkey();
        if (k & J_A) { sfx(SFX_ENTER); return 1; }
        if (k & J_B) { sfx(SFX_BACK); return 0; }
    }
}
