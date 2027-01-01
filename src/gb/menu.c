#pragma bank 51
/* The menu over the world map, the worlds and the house (START), the settings, and the overview of a file. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "mapgfx.h"
#include "modemem.h"
#include "menu.h"
void house_list(uint8_t tab) BANKED;            /* house.c */
void border_tile(uint8_t k, uint8_t *t) BANKED; /* gfxload.c */
void hud_draw(void) BANKED;                     /* npc.c */
void text_mode_b(void) BANKED;                  /* world.c */

/* ------------------------------------------------------------ the menu
   The window layer covers the right of the screen, down to the bottom lines, which are the window, too: at line 120 it jumps back to the
   left (map_wx, common.c). Above that line it can only show tiles of the map's half of the tile memory. The part of the map that stays
   in sight is 9 x 16 cells at most, so it leaves at least 64 of the 208 tiles of a map alone: they are saved, hold the menu
   (proportional letters), and are put back. The map does not move; the menu may cover the hero. */
#define MX 64                    /* its left edge in pixels */
#define MW 12
#define MROWS 15
#define TW 9                     /* the longest text, in tiles */
#define NT (10 + MENU_N * TW)    /* white, the cursor, eight pieces of border, the texts */
#define KEEP (MM.raw + 32 * ISLAND_H)            /* behind the map's cells */
#define LINE (&scr[0][0])        /* (free while a map is on) */
#define WHITE slot[0]
#define CURSOR slot[1]
static uint8_t slot[NT];
static void put_tile(uint8_t k, const uint8_t *g) {      /* one bit per pixel */
    uint8_t t[16], i;
    for (i = 0; i < 16; i += 2) t[i] = t[i + 1] = *g++;
    set_sprite_data(slot[k], 1, t);
}
static void find_slots(void) {
    uint8_t used[32], cells[MX / 8 + 1], x, y, c, n = 0;
    memset(used, 0, 32);
    used[0] = used[1] = used[2] = 0xFF; used[29] = used[30] = used[31] = 0xFF; used[27] = 0xC0; used[28] = 0xFF;   /* the hero; people; the dog */
    used[MT_BORDER >> 3] |= 1 << (MT_BORDER & 7);    /* the line above the text */
    if (mark_y) used[MARK_MAP >> 3] |= 1 << (MARK_MAP & 7);
    for (y = 0; y < 16; y++) {                       /* from the screen itself: every map keeps its cells in its own way */
        for (x = 0; x < MX / 8 + 1; x++) {
            get_bkg_tiles(((map_scx >> 3) + x) & 31, ((map_scy >> 3) + y) & 31, 1, 1, &c);
            used[c >> 3] |= 1 << (c & 7);
        }
    }
    for (c = 24; n < NT && c; c++) if (!((used[c >> 3] >> (c & 7)) & 1)) slot[n++] = c;
}
static const char *label(uint8_t i) {
    static const char *const it[MENU_N] = {"Resume", "Library", "About", 0, "Settings", "Save    quit"};
    return it[i] ? it[i] : sv.name;
}
static void text_tiles(uint8_t i) {
    uint8_t w, k;
    char s[14];                 /* (banked code cannot read this bank's texts) */
    strcpy(s, label(i));
    memset(LINE, 0, (TW + 1) * 8);
    vw_text((const uint8_t *)s, strlen(s), LINE);
    if (i == MENU_QUIT) {           /* the font has no &: it is a button there */
        static const uint8_t amp[7] = {0x30, 0x48, 0x50, 0x20, 0x54, 0x48, 0x34};
        w = vw_width((const uint8_t *)s, 5);
        for (k = 0; k < 7; k++) {
            uint16_t v = (uint16_t)amp[k] << (8 - (w & 7));
            uint8_t *p = LINE + (w & 0xF8) + k + (opts & OPT_SMALL ? 1 : 0);
            p[0] |= v >> 8; p[8] |= (uint8_t)v;
        }
    }
    for (k = 0; k < TW; k++) put_tile(10 + i * TW + k, LINE + k * 8);
}
static void cursor(uint8_t cur, uint8_t on) { set_win_tile_xy(1, 2 + cur * 2, on ? CURSOR : WHITE); }
static uint8_t choose(void) {
    uint8_t i, y, cur = 0, k, b[20], blank[MW], ox[28];
    find_slots();
    for (i = 0; i < NT; i++) get_sprite_data(slot[i], 1, KEEP + (uint16_t)i * 16);
    /* first a white window; its upper rows are still the bottom lines on the screen, so they come last, between two pictures */
    memset(blank, WHITE, MW);
    for (y = 0; y < 3; y++) { get_win_tiles(0, y, 20, 1, b); set_win_tiles(0, MROWS + y, 20, 1, b); }
    for (y = 3; y < MROWS; y++) set_win_tiles(0, y, MW, 1, blank);
    for (i = 0; i < 28; i++) { ox[i] = shadow_OAM[i].x; if (ox[i] > MX) shadow_OAM[i].x = 0; }
    memset(LINE, 0, 8);
    snd_lock = 1;
    wait_vbl_done();
    map_wx = MX + 7; WX_REG = MX + 7; WY_REG = 0;
    put_tile(0, LINE);
    for (y = 0; y < 3; y++) set_win_tiles(0, y, MW, 1, blank);
    snd_lock = 0;
    sfx(SFX_PAGE);
    for (i = 0; i < 8; i++) { border_tile(i, b); set_sprite_data(slot[2 + i], 1, b); }
    memset(LINE, 0, 16); b[0] = C_RTRI; b[1] = 0; vw_glyphs(b, b + 1, 1, LINE); put_tile(1, LINE);
    for (i = 0; i < MENU_N; i++) text_tiles(i);
    for (y = 0; y < MROWS; y++) {
        uint8_t e = !y ? 0 : y == MROWS - 1 ? 5 : 255;
        memset(blank, e == 255 ? WHITE : slot[3 + e], MW);
        blank[0] = slot[e == 255 ? 5 : 2 + e]; blank[MW - 1] = slot[e == 255 ? 6 : 4 + e];
        if (!(y & 1) && e == 255) for (i = 0; i < TW; i++) blank[2 + i] = slot[10 + (y / 2 - 1) * TW + i];
        set_win_tiles(0, y, MW, 1, blank);
    }
    cursor(0, 1);
    wait_release();
    while (1) {
        k = getkey();
        if (k & (J_UP | J_DOWN)) {
            cursor(cur, 0);
            if (k & J_UP) cur = cur ? cur - 1 : MENU_N - 1; else cur = cur + 1 < MENU_N ? cur + 1 : 0;
            cursor(cur, 1); sfx(SFX_MOVE);
        }
        if (k & J_B) { cur = MENU_RESUME; sfx(SFX_BACK); break; }
        if (k & (J_A | J_START)) { sfx(cur == MENU_RESUME ? SFX_BACK : SFX_OK); break; }
    }
    if (cur != MENU_RESUME) return cur;
    memset(blank, WHITE, MW);
    for (y = 0; y < MROWS; y++) set_win_tiles(0, y, MW, 1, blank);
    for (i = 1; i < NT; i++) set_sprite_data(slot[i], 1, KEEP + (uint16_t)i * 16);
    snd_lock = 1;
    wait_vbl_done();
    map_wx = 7; WX_REG = 7; WY_REG = 120;
    set_sprite_data(WHITE, 1, KEEP);
    snd_lock = 0;
    for (i = 0; i < 28; i++) shadow_OAM[i].x = ox[i];
    hud_draw();
    return MENU_RESUME;
}

/* ------------------------------------------------------------ settings: every file has its own (slot_opts; the font size is AWAY_SMALL). Those of the file that was played last
   are also in the first bytes of the cartridge RAM, with its number: they count until a file is chosen, but for the font, which is the normal one */
#define SET ((uint8_t *)0xA000)
void opts_load(void) BANKED {
    ENABLE_RAM; SWITCH_RAM(0);
    opts = SET[0] == 'O' && SET[1] == 'P' && SET[2] == (uint8_t)~SET[3] ? SET[2] & ~OPT_SMALL : 0;
    DISABLE_RAM;
}
static void opts_keep(void) {
    uint8_t o = opts & OPT_FILE;
    ENABLE_RAM; SWITCH_RAM(0);
    SET[0] = 'O'; SET[1] = 'P'; SET[2] = o; SET[3] = ~o; SET[4] = cur_slot;
    DISABLE_RAM;
}
void opts_file(void) BANKED {
    cheat_on = (sv.flags & FL_CHEAT) != 0;
    opts = slot_opts(); opts_keep();
    if (is_away(AWAY_SMALL)) opts |= OPT_SMALL;
}
void opts_new(void) BANKED {
    uint8_t q = opts & OPT_QUIET;
    opts = 0;
    if (q) { music_stop(); music(M_FILES); }
}
void opts_gone(uint8_t s) BANKED {
    uint8_t last;
    ENABLE_RAM; SWITCH_RAM(0); last = SET[4]; DISABLE_RAM;
    if (last != s) return;
    cur_slot = s; opts_new(); opts_keep();
}
static void settings(uint8_t song) {
    static const char *const name[4] = {"Music", "Font size", "Animations", "Syntax"};
    static const char *const val[4][2] = {{"on", "off"}, {"normal", "small"}, {"normal", "skip"}, {"on", "off"}};
    uint8_t cur = 0, dirty = 1, i, k;
    wait_release();
    while (1) {
        if (dirty) {
            cls(); header("Settings");
            frame(0, 2, 19, 13);
            for (i = 0; i < 4; i++) {
                uint8_t y = 4 + i * 2;
                const char *v = val[i][(opts >> i) & 1];
                if (i == cur) putc_at(1, y, C_RTRI);
                put(2, y, name[i], 0);
                if (i == 3) put(3, ++y, "highlight", 0);
                k = strlen(v);
                put(19 - k, y, v, i == cur ? INV : 0);
            }
            keys(17, "\x07\x03:change  B:back");
            flush(); dirty = 0;
        }
        k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : 3; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur < 3 ? cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & (J_LEFT | J_RIGHT | J_A | J_START)) {
            opts ^= 1 << cur;
            if (cur == 1) { flip_away(AWAY_SMALL); slot_write(); text_mode_b(); }            /* the other font */
            else { slot_set_opts(); opts_keep(); }
            if (!cur) { music_stop(); music(song); }
            sfx(SFX_OK); dirty = 1;
        }
        if (k & J_B) { sfx(SFX_BACK); return; }
    }
}

/* ------------------------------------------------------------ the file at a glance */
static void row(uint8_t y, const char *name, uint16_t n, uint16_t of) {
    char b[12]; uint8_t i = 11;
    b[11] = 0;
    if (of) { do b[--i] = '0' + of % 10; while (of /= 10); b[--i] = '/'; }
    do b[--i] = '0' + n % 10; while (n /= 10);
    put(2, y, name, 0); put(18 - (11 - i), y, b + i, 0);
}
static void overview(void) {
    uint8_t i, w, n = 0, p = 0, m = 0, t = 0, th = 0, sh = 0, nt = 0, nth = 0;
    cls(); header(sv.name);
    for (w = 0; w < NWORLDS; w++) {
        uint8_t all = 1;
        for (i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) { if (sv.done[i]) n++; else all = 0; if (sv.done[i] == PERFECT) p++; }
        m += all;
    }
    for (i = 0; i < NTACTICS; i++) if (!TACTIC_HIDDEN(i)) {
        if (i < NCORE_TAC) { nt++; if (tactic_unlocked(i)) t++; } else if (tactic_unlocked(i)) sh++;
    }
    for (i = 0; i < NLEMMAS; i++) if (lemmas[i].strict && lemmas[i].intro != 255) { nth++; if (sv.done[lemmas[i].intro]) th++; }
    frame(0, 2, 19, 15);
    row(4, "Levels", n, NLEVELS);
    row(5, "Perfect", p, NLEVELS);
    row(6, "Score", avg_score(&sv, NWORLDS), 100);
    row(7, "Medals", m, NWORLDS);
    row(8, "Coins", wallet_of(&sv), 0);
    row(10, "Tactics", t, nt);
    row(11, "Theorems", th, nth);
    row(12, "From shop", sh, 0);
    put(2, 14, n == NLEVELS ? "All is proved." : sv.done[FLT_LEVEL] ? "Fermat is proved." : "", 0);
    keys(17, "B:back");
    flush(); wait_release();
    while (!(getkey() & (J_A | J_B | J_START))) ;
    sfx(SFX_BACK);
}

/* the menu over the map on the screen, whose song goes on. Returns 0 if the map is as it was; else a screen has taken its place */
uint8_t map_menu(uint8_t song) BANKED {
    uint8_t which = choose();
    if (which == MENU_RESUME) { wait_release(); return 0; }
    text_mode_b();
    done_flags = sv.done;
    if (which == MENU_LIBRARY) house_list(0);
    else if (which == MENU_ABOUT) show_text_id(TEXT_GAME, "About", "A:back");
    else if (which == MENU_FILE) overview();
    else if (which == MENU_SETTINGS) settings(song);
    else { slot_write(); HIDE_SPRITES; reset(); }
    return 1;
}
