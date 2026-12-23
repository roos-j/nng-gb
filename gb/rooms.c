#pragma bank 52
/* The hero's house: a hall with doors to the library (tactics and theorems) and the trophy room (world medals).
   Also the medal award after a world and the level statistics of a world. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "mapgfx.h"
#include "modemem.h"

extern const uint8_t *const room_px[3], room_nt[3], *const room_cells[3];       /* roomdata.c */
extern const char *const room_code[3];
extern const uint8_t medal_x[11], medal_y[11];
extern const uint8_t medal_small[12][144], medal_big[11][576];                  /* medals.c */
#define MEDAL_BANK 56
#define TMP MM.p.scratch         /* medal tiles pass through here on their way to the screen */
void house_list(uint8_t tab) BANKED;        /* house.c */
void text_mode_b(void) BANKED;

/* every level done; Fermat's Last Theorem is not needed */
static uint8_t has_medal(uint8_t w) {
    for (uint8_t i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) if (!sv.done[i] && i != FLT_LEVEL) return 0;
    return 1;
}
/* ------------------------------------------------------------ level statistics of a world */
static uint8_t num2(uint8_t *b, uint8_t v) {
    uint8_t n = 0;
    if (v >= 100) b[n++] = '0' + v / 100;
    if (v >= 10) b[n++] = '0' + v / 10 % 10;
    b[n++] = '0' + v % 10;
    return n;
}
static void right(uint8_t x, const uint8_t *b, uint8_t n) { vw_add(x - vw_width(b, n), b, n); }
static void stats_draw(uint8_t w) {
    uint8_t b[48], i, k, n, f = worlds[w].first, c = worlds[w].count, nd = 0, np = 0, shop = 0;
    cls(); header(worlds[w].name);
    put(0, 0, "\x07", INV); putc_at(19, 0, C_RTRI | INV);
    vw_begin(2, 12);
    memcpy(b, "Level", 5); vw_add(28, b, 5);
    memcpy(b, "best", 4); right(134, b, 4);
    memcpy(b, "par", 3); right(159, b, 3);
    vw_row(0);
    for (i = 0; i < c; i++) {
        const Level *lv = &levels[f + i];
        uint8_t d = sv.done[f + i], best = sv.best[f + i];
        right(14, b, num2(b, i + 1));
        if (d) { b[0] = d == 2 ? C_CHECK2 : C_CHECK; vw_add(17, b, 1); nd++; if (d == 2) np++; }
        for (n = 0; n < 47 && lv->title[n]; n++) b[n] = lv->title[n];
        while (n && vw_width(b, n) > 88) n--;                  /* 28 .. 116 */
        vw_add(28, b, n);
        if (best) {
            n = num2(b, best & 0x7F);
            if (best & BEST_SHOP) { b[n++] = '\''; shop = 1; }
        } else { b[0] = '-'; n = 1; }
        right(134, b, n);
        right(159, b, num2(b, lv->par));
        vw_row(i + 1);
    }
    vw_end();
    /* a summary line, and what the marks mean */
    b[0] = C_CHECK; k = 1 + num2(b + 1, nd); b[k++] = '/'; k += num2(b + k, c);
    b[k++] = ' '; b[k++] = C_CHECK2; k += num2(b + k, np); b[k] = 0;
    put(1, 14, (char *)b, 0);
    put(11, 14, has_medal(w) ? "Medal won" : "No medal", 0);
    if (shop) put(1, 15, "': with a shop tac.", 0);
    keys(17, "\x07\x03:world  B:back");
    flush();
}
void world_stats(uint8_t w) BANKED {
    uint8_t k;
    text_mode_b();
    stats_draw(w); wait_release();
    while (1) {
        k = getkey();
        if (k & (J_LEFT | J_RIGHT)) {
            w = k & J_RIGHT ? (w + 1 < NWORLDS ? w + 1 : 0) : (w ? w - 1 : NWORLDS - 1);
            sfx(SFX_PAGE); stats_draw(w);
        }
        if (k & (J_A | J_B | J_START)) { sfx(SFX_BACK); return; }
    }
}

/* ------------------------------------------------------------ winning a medal */
#define BIGSLOT 197        /* 36 inverse letters (E to h) this screen does not use */
static void medal_name(char *b, uint8_t w) {
    uint8_t n;
    for (n = 0; worlds[w].mname[n]; n++) b[n] = worlds[w].mname[n];
    b[n] = 0; strcat(b, " medal");
}
void medal_award(uint8_t w) BANKED {
    char b[32];
    uint8_t x, y, i, n = 0;
    text_mode_b();
    far_copy(TMP, medal_big[w], 576, MEDAL_BANK);
    set_bkg_data(BIGSLOT, 36, TMP);
    cls();
    frame(1, 1, 18, 14);
    put(4, 2, "You receive", 0);
    for (y = 0; y < 6; y++) for (x = 0; x < 6; x++) scr[4 + y][7 + x] = BIGSLOT + y * 6 + x;
    medal_name(b, w);
    x = strlen(b); put((20 - x) / 2, 11, b, 0);
    for (i = 0; i < NWORLDS; i++) n += has_medal(i);
    x = num2((uint8_t *)b, n); strcpy(b + x, " of 11");
    put(6, 13, b, 0);
    put(2, 15, "It hangs in your", 0); put(4, 16, "trophy room.", 0);
    keys(17, "A:ok");
    flush();
    jingle(JG_MEDAL);
    wait_release();
    while (!(getkey() & (J_A | J_B | J_START))) ;
    sfx(SFX_OK);
}

/* ------------------------------------------------------------ walking through the rooms */
static uint8_t room, rx, ry, dir, step, flipx;        /* rx, ry: top left of the hero; dir as on the maps: 0 down 1 up 2 side */
static uint8_t at(uint8_t x, uint8_t y) { return room_code[room][(uint16_t)(y >> 3) * 20 + (x >> 3)]; }
static uint8_t blocked(uint8_t x, uint8_t y) {        /* the hero's feet: 10 x 6 pixels */
    return at(x + 3, y + 10) == '#' || at(x + 12, y + 10) == '#' || at(x + 3, y + 15) == '#' || at(x + 12, y + 15) == '#' ||
           at(x + 3, y + 10) >= 'a' || at(x + 12, y + 10) >= 'a' || at(x + 3, y + 15) >= 'a' || at(x + 12, y + 15) >= 'a';
}
static void show(void) {
    uint8_t t = (dir * 2 + ((step >> 3) & 1)) * 4;
    for (uint8_t k = 0; k < 4; k++) {
        set_sprite_tile(k, t + (flipx ? k ^ 1 : k)); set_sprite_prop(k, flipx ? S_FLIPX : 0);
        move_sprite(k, rx + 8 + (k & 1) * 8, ry + 16 + (k >> 1) * 8);
    }
}
/* what the hero is looking at: 'a'.. for something to open, 0 for nothing */
static uint8_t facing(void) {
    uint8_t c = at(rx + 8, ry + 13), i;
    if (dir == 1) for (i = 0; i < 2; i++) { c = at(rx + 8, ry + 9 - i * 5); if (c >= 'a') return c; }
    return 0;
}
static uint8_t shown;
static void room_hud(uint8_t c) {
    static const char *const names[] = {"Your house", "The library", "The trophy room"};
    char a[32], b[21]; uint8_t i, n = 0;
    shown = c;
    strcpy(a, names[room]); strcpy(b, room ? "B:hall" : "B:outside");
    if (room == 1 && c) { strcpy(a, c == 'a' ? "Tactics" : "Theorems"); strcpy(b, "A:open  B:hall"); }
    if (room == 2) {
        if (c) {
            medal_name(a, c - 'a');
            strcpy(b, has_medal(c - 'a') ? "A:levels" : "Not yet  A:levels");
        } else {
            for (i = 0; i < NWORLDS; i++) n += has_medal(i);
            i = num2((uint8_t *)b, n); strcpy(b + i, " of 11 medals");
        }
    }
    hud(a, b);
}
static void enter(void) {
    uint8_t i, y, *p = &scr[0][0];                    /* the text screen buffer holds the room's cells for a moment */
    BGP_REG = 0; OBP0_REG = 0;
    split_set(0);
    DISPLAY_OFF;
    map_scx = 0; map_scy = 0; SCX_REG = 0; SCY_REG = 0;
    gfx_hero(24); gfx_states();                 /* the line above the text is one of the map tiles */
    {
        const uint8_t *px = room_px[room]; uint8_t s = 24;
        for (i = 0; i < room_nt[room]; i++, px += 16) { if (s == MT_BORDER) s++; set_sprite_data(s++, 1, px); }
        memcpy(p, room_cells[room], 300);
        if (room == 2) for (i = 0; i < 12; i++) {     /* the medals, then the empty place */
            uint8_t w;
            if (i < 11) { if (!has_medal(i)) continue; }
            for (y = 0; y < 9; y++) { if (s + y == MT_BORDER) { s += y + 1; y = 255; continue; } }
            far_copy(TMP, medal_small[i], 144, MEDAL_BANK);
            set_sprite_data(s, 9, TMP);
            for (w = 0; w < 11; w++) {
                if (i < 11 ? w != i : has_medal(w)) continue;
                for (y = 0; y < 9; y++) p[(uint16_t)(medal_y[w] + y / 3) * 20 + medal_x[w] + y % 3] = s + y;
            }
            s += 9;
        }
    }
    set_bkg_tiles(0, 0, 20, 15, p);
    move_win(7, 120);
    room_hud(0);
    show();
    SHOW_WIN; SHOW_SPRITES;
    split_set(1);
    DISPLAY_ON;
    BGP_REG = 0x90; OBP0_REG = 0x90;
    for (i = 0; i < 3; i++) wait_vbl_done();
    BGP_REG = 0xE4; OBP0_REG = 0xE0;
}
static void go(uint8_t r, uint8_t x, uint8_t y, uint8_t d) { room = r; rx = x; ry = y; dir = d; step = 0; flipx = 0; enter(); }

void house_rooms(void) BANKED {
    uint8_t k, d, c, i, alt = 0;
    go(0, 72, 92, 1);
    while (1) {
        k = getkey(); d = lastkey_raw & (J_UP | J_DOWN | J_LEFT | J_RIGHT);
        if (d) {
            /* three pixels in two frames */
            alt ^= 1;
            for (i = 0; i <= alt; i++) {
                if (d & J_LEFT) { if (!blocked(rx - 1, ry)) rx--; }
                else if (d & J_RIGHT) { if (!blocked(rx + 1, ry)) rx++; }
                if (d & J_UP) { if (!blocked(rx, ry - 1)) ry--; }
                else if (d & J_DOWN) { if (!blocked(rx, ry + 1)) ry++; }
            }
            if (d & (J_LEFT | J_RIGHT)) { dir = 2; flipx = (d & J_LEFT) != 0; }
            if (d & (J_UP | J_DOWN)) { dir = d & J_UP ? 1 : 0; flipx = 0; }
            step++;
            if (!(step & 15)) sfx(SFX_STEP);
            show();
            c = at(rx + 8, ry + 13);
            if (c == 'L') { sfx(SFX_ENTER); go(1, 72, 92, 1); continue; }
            if (c == 'T') { sfx(SFX_ENTER); go(2, 72, 92, 1); continue; }
            if (c == 'X' && ry > 103) k = J_B;
        } else if (step) { step = 0; show(); }
        c = facing();
        if (c != shown) room_hud(c);
        if (k & J_B) {
            if (!room) { sfx(SFX_BACK); split_set(0); return; }
            sfx(SFX_BACK); go(0, room == 1 ? 32 : 112, 26, 0); continue;
        }
        if ((k & J_A) && c) {
            sfx(SFX_OK);
            if (room == 1) { text_mode_b(); house_list(c - 'a'); } else world_stats(c - 'a');
            enter(); wait_release();
        }
    }
}
