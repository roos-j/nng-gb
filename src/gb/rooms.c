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
#include "menu.h"
#include "npc.h"

extern const uint8_t *const room_px[4], room_nt[4], *const room_cells[4];       /* roomdata.c */
extern const char *const room_code[4];
extern const uint8_t medal_x[11], medal_y[11];
extern const uint8_t medal_small[12][144], medal_big[11][576];                  /* medals.c */
#define MEDAL_BANK 16
#define TMP MM.p.scratch         /* medal tiles pass through here on their way to the screen */
void house_list(uint8_t tab) BANKED;        /* house.c */
void text_mode_b(void) BANKED;

/* every level done */
static uint8_t has_medal(uint8_t w) {
    for (uint8_t i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) if (!sv.done[i]) return 0;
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
/* the grey badge of a perfect level: a sprite, for proportional text is black only */
#define BADGE 120                /* the first tile behind the text's bitmap */
static void badges_off(void) { HIDE_SPRITES; for (uint8_t i = 0; i < 12; i++) move_sprite(i, 0, 0); }
#define SROWS 11                 /* the proportional text has twelve rows, one is the heading: longer worlds scroll */
static void stats_draw(uint8_t w, uint8_t top) {
    uint8_t b[48], i, k, n, f = worlds[w].first, c = worlds[w].count, nd = 0, shop = 0;
    badges_off();
    cls(); header(worlds[w].name);
    put(0, 0, "\x07", INV); putc_at(19, 0, C_RTRI | INV);
    vw_big = 1; vw_begin(2, 12);
    memcpy(b, "Level", 5); vw_add(17, b, 5);
    memcpy(b, "score", 5); right(121, b, 5);
    memcpy(b, "steps", 5); right(159, b, 5);
    vw_row(0);
    for (i = 0; i < c; i++) {
        const Level *lv = &levels[f + i];
        uint8_t d = sv.done[f + i], best = lv_get(LV_BEST, f + i), y = i - top;
        if (d) { nd++; if (best & BEST_SHOP) shop = 1; }
        if (i < top || y >= SROWS) continue;
        right(14, b, num2(b, i + 1));
        for (n = 0; n < 47 && lv->title[n]; n++) b[n] = lv->title[n];
        while (n && vw_width(b, n) > 65) n--;                  /* 17 .. 82 */
        vw_add(17, b, n);
        b[0] = '0' + lv->diff; b[1] = C_STAR; right(96, b, 2);
        if (d) {
            if (d == PERFECT) { set_sprite_tile(y, BADGE); set_sprite_prop(y, 0); move_sprite(y, 112 + 8, (y + 3) * 8 + 16); }
            else right(121, b, num2(b, d));
            n = best ? num2(b, best & 0x7F) : 1;
            if (!best) b[0] = '-';
            if (best & BEST_SHOP) b[n++] = '\'';
            b[n++] = '/';
        } else n = 0;
        n += num2(b + n, lv->par);
        right(159, b, n);
        vw_row(y + 1);
    }
    vw_end();
    /* a summary line, and what the marks mean */
    b[0] = C_CHECK; k = 1 + num2(b + 1, nd); b[k++] = '/'; k += num2(b + k, c);
    b[k++] = ' '; k += num2(b + k, avg_score(&sv, w)); b[k++] = '%'; b[k] = 0;
    put(1, 14, (char *)b, 0);
    put(1, 15, has_medal(w) ? "Medal won" : "No medal", 0);
    if (shop) put(1, 16, "': with automation", 0);
    keys(17, "\x07\x03:world  B:back");
    if (top) putc_at(18 - cheat_on, 17, C_UP | INV);
    if (top + SROWS < c) putc_at(19 - cheat_on, 17, C_DOWN | INV);
    flush();
    OBP0_REG = 0xE4; SHOW_SPRITES;
}
void world_stats(uint8_t w) BANKED {
    static const uint8_t badge[16] = {0x7E, 0x7E, 0xFD, 0xFD, 0xF9, 0xF9, 0xBB, 0xBB, 0x93, 0x93, 0xC7, 0xC7, 0xEF, 0xEF, 0x7E, 0x7E};
    uint8_t k, top = 0;
    text_mode_b();
    set_sprite_data(BADGE, 1, badge);
    stats_draw(w, 0); wait_release();
    while (1) {
        k = getkey();
        if (k & (J_LEFT | J_RIGHT)) {
            do w = k & J_RIGHT ? (w + 1 < NWORLDS ? w + 1 : 0) : (w ? w - 1 : NWORLDS - 1); while (!((sv.revealed >> w) & 1));
            sfx(SFX_PAGE); stats_draw(w, top = 0);
        }
        if ((k & J_UP) && top) { sfx(SFX_MOVE); stats_draw(w, --top); }
        if ((k & J_DOWN) && top + SROWS < worlds[w].count) { sfx(SFX_MOVE); stats_draw(w, ++top); }
        if (k & (J_A | J_B | J_START)) { sfx(SFX_BACK); badges_off(); return; }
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
    x = strlen(b);
    if (x > 16) { b[x - 6] = 0; put((26 - x) / 2, 10, b, 0); put(7, 11, "medal", 0); }      /* two lines inside the frame */
    else put((20 - x) / 2, 11, b, 0);
    for (i = 0; i < NWORLDS; i++) n += has_medal(i);
    x = num2((uint8_t *)b, n); strcpy(b + x, " of 11 medals");
    x = strlen(b); put((20 - x) / 2, 13, b, 0);
    keys(17, "A:ok");
    flush();
    jingle(JG_MEDAL);
    wait_release();
    while (!(getkey() & (J_A | J_B | J_START))) ;
    sfx(SFX_OK);
}

/* ------------------------------------------------------------ walking through the rooms */
static uint8_t room, rx, ry, dir, step, flipx;        /* rx, ry: top left of the hero; dir as on the maps: 0 down 1 up 2 side */
static uint8_t dog_in;        /* he moves in, basket and all, once Addition World is complete */
#define PIC (room || dog_in ? room : 3)
static uint8_t claude_in;     /* and Claude, once Fermat's Last Theorem is proved and the credits have rolled: his data centre is on the other side */
static uint8_t at(uint8_t x, uint8_t y) {
    if (!room && claude_in && y >= 56 && y < 80 && x >= 8 && x < 48) return '#';
    return room_code[PIC][(uint16_t)(y >> 3) * 20 + (x >> 3)];
}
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
    if (dir == 1) for (i = 0; i < 2; i++) { c = at(rx + 8, ry + 9 - i * 5); if (c >= 'a') return room == 2 && !((sv.revealed >> (c - 'a')) & 1) ? 0 : c; }
    /* the book on the library's table: from any side */
    c = !dir ? at(rx + 8, ry + 18) : dir == 2 ? at(flipx ? rx : rx + 15, ry + 13) : 0;
    return c == 'c' ? c : 0;
}
/* ---- Little Fermat, the dog: strolls about the hall, never diagonally either, and follows whoever pets him */
extern const uint8_t dog_tiles[];
#define DOG 'D'
#define DOG_SLOT 222          /* 8 frames (down, up, side, sitting), then a heart */
/* running sideways, for the world map: one of two pictures */
void dog_frame(uint8_t slot, uint8_t f) BANKED { set_sprite_data(slot, 4, dog_tiles + f * 64); }
static uint8_t gx, gy, gdir, gflip, gclock, gleft, gfollow, gheart, msg, pets;     /* gleft: steps, or how long he sits */
static void dog_home(void) { gx = 96; gy = 60; gdir = 3; gflip = 0; gleft = 90; gfollow = 0; gheart = 0; }
static uint8_t far(uint8_t a, uint8_t b) { return a > b ? a - b : b - a; }
static uint8_t on_dog(uint8_t x, uint8_t y) { return !room && dog_in && far(x, gx) < 12 && far(y, gy) < 9; }
/* ---- Claude: hovers beside his little data centre, strolls down the room and back */
extern const uint8_t claude_px[], claude_cells[15], claude_n;
#define C_SLOT 190            /* gen_rooms.py */
#define C_FIG 205
#define C_X 48
#define C_TOP 60
#define C_LOW 86
static uint8_t cy, cclock, cwait, cdown;
static uint8_t on_claude(uint8_t x, uint8_t y) { return !room && claude_in && far(x, C_X) < 13 && far(y, cy) < 9; }
static uint8_t claude_near(void) { return far(rx, C_X) < 22 && far(ry, cy) < 18; }
static uint8_t dog_near(void) { return far(rx, gx) < 22 && far(ry, gy) < 18; }
static void dog_show(void) {
    uint8_t k, t = DOG_SLOT + gdir * 8 + ((gclock >> (gdir == 3 && !gheart ? 4 : 3)) & 1) * 4;
    for (k = 0; k < 4; k++) {
        set_sprite_tile(4 + k, t + (gflip ? k ^ 1 : k)); set_sprite_prop(4 + k, gflip ? S_FLIPX : 0);
        move_sprite(4 + k, gx + 8 + (k & 1) * 8, gy + 16 + (k >> 1) * 8);
    }
    set_sprite_tile(8, DOG_SLOT + 32);
    if (gheart) move_sprite(8, gx + 12 + ((gheart >> 3) & 1), gy + gheart / 3); else move_sprite(8, 0, 0);
}
static void claude_step(void) {
    uint8_t k, t;
    cclock++;
    if (cwait) cwait--;
    else if (!(cclock & 1)) {                      /* where somebody stands he waits */
        uint8_t y = cdown ? cy + 1 : cy - 1;
        if (!(far(C_X, rx) < 14 && far(y, ry) < 12) && !(far(C_X, gx) < 15 && far(y, gy) < 16)) {
            cy = y;
            if (y == C_LOW || y == C_TOP) { cdown = y == C_TOP; cwait = 120 + (DIV_REG >> 1); }
        }
    }
    t = C_FIG + ((cclock >> 4) & 1) * 4;
    for (k = 0; k < 4; k++) { set_sprite_tile(9 + k, t + k); set_sprite_prop(9 + k, 0); move_sprite(9 + k, C_X + 8 + (k & 1) * 8, cy + 16 + (k >> 1) * 8); }
}
static void dog_step(void) {
    gclock++;
    if (gheart) gheart--;
    if (gdir == 3) {                               /* sitting: what next? */
        if (gleft) gleft--;
        else {
            uint8_t r = DIV_REG ^ gclock, dx = far(rx, gx), dy = far(ry, gy);
            gflip = 0; gleft = 16 + (r >> 3);
            if (gfollow && (dx > 28 || dy > 24)) {
                gfollow--;
                if (dx > dy) { gdir = 2; gflip = rx < gx; gleft = dx - 20; } else { gdir = ry < gy; gleft = dy - 18; }
            } else if (r & 1) gleft += 60;
            else { gdir = (r >> 1) & 3; if (gdir == 3) { gdir = 2; gflip = 1; } }
        }
    } else if (gclock & 1) {
        uint8_t x = gx, y = gy;
        if (gdir == 2) { if (gflip) x--; else x++; } else if (gdir) y--; else y++;
        if (!gleft || x < 24 || x > 100 || y < 52 || y > 80 || blocked(x, y) || (far(x, rx) < 14 && far(y, ry) < 12) || (claude_in && far(x, C_X) < 15 && far(y, cy) < 16)) {
            gdir = 3; gflip = 0; gleft = gfollow ? 10 : 80;       /* (he keeps clear of the doors) */
        } else { gx = x; gy = y; gleft--; }
    }
    dog_show();
}
static void dog_pet(void) {
    /* he barks what he knows of Fermat's little theorem */
    static const char *const says[][2] = {
        {"Woof^p = woof", "(mod p)"},
        {"Woof = woof.", ""},
        {"Arf^(p-1) = 1", "if p does not | arf."},
        {"Bark + 0 = bark.", ""},
        {"2^5 - 2 = 30 = 5 * 6", "Woof!"},
        {"p | bark^p - bark", ""},
        {"Arf -> arf!", ""},
        {"3^10 = 1 (mod 11)", "Yip!"},
        {"Grrr... p prime...", "Grrr..."},
        {"Woof <-> woof.", ""},
        {"Ruff^13 = ruff", "(mod 13)"},
        {"2^7 - 2 = 7 * 18", "Arf!"}};
    static uint8_t n;
    if (msg > 130) return;                         /* one bark at a time */
    gdir = 3; gflip = 0; gleft = 150; gheart = 45; gfollow = 6;
    sfx(SFX_BARK);
    msg = 180;
    if (++pets == 5 && !(sv.flags & FL_DOG)) {      /* five times during one visit: he digs up his coins, once */
        sv.flags |= FL_DOG; slot_write();
        hud("Little Fermat brings", "you 20 coins. Woof!"); sfx(SFX_COIN);
        return;
    }
    hud(says[n][0], says[n][1]);
    if (++n == sizeof(says) / sizeof(says[0])) n = 0;
}
/* what he is doing: one word, by chance, but not the same twice in a row */
static void claude_talk(void) {
    static const char *const doing[] = {"Clauding", "Combobulating", "Discombobulating", "Recombobulating", "Pondering", "Cogitating", "Percolating", "Noodling", "Ruminating", "Schlepping", "Moseying", "Vibing", "Marinating", "Simmering", "Spelunking", "Finagling", "Reticulating", "Puttering", "Musing", "Mulling", "Conjuring", "Herding", "Honking", "Hustling", "Incubating", "Manifesting", "Shimmying", "Smooshing", "Transmuting", "Unfurling", "Wibbling", "Whirring", "Wizarding", "Booping", "Brewing", "Churning", "Tinkering", "Galloping", "Forging", "Deciphering"};
    static uint8_t last;
    char b[21]; uint8_t n;
    if (msg > 130) return;
    cwait = 150;
    sfx(SFX_BLING);
    msg = 180;
    n = (uint8_t)(DIV_REG + cclock) % (sizeof(doing) / sizeof(doing[0]) - 1);
    if (n >= last) n++;                               /* (last: 0 at first, so Clauding comes later) */
    last = n;
    strcpy(b, doing[n]); strcat(b, "...");
    hud(b, "");
}
static uint8_t shown;
static void room_hud(uint8_t c) {
    static const char *const names[] = {"Your house", "The library", "The trophy room"};
    char a[32], b[40]; uint8_t i, n = 0;
    shown = c;
    strcpy(a, names[room]); strcpy(b, room ? "\tB:hall" : "\tB:outside");
    if (c == DOG) { strcpy(a, "Little Fermat"); strcpy(b, "\tA:pet B:outside"); }
    if (c == NPC_CLAUDE) { strcpy(a, "Claude"); strcpy(b, "\tA:talk B:outside"); }
    if (room == 1 && c) { strcpy(a, c == 'a' ? "Tactics" : c == 'b' ? "Theorems" : "Definitions"); strcpy(b, "\tA:open B:hall"); }
    if (room == 2) {
        if (c) {
            medal_name(a, c - 'a');
            strcpy(b, has_medal(c - 'a') ? "\tA:levels B:hall" : "Not yet\tA:levels B:hall");
        } else {
            for (i = 0; i < NWORLDS; i++) n += has_medal(i);
            i = num2((uint8_t *)b, n); strcpy(b + i, "/11 medals\tB:hall");
        }
    }
    hud(a, b);
}
static void enter(void) {
    uint8_t i, y, *p = &scr[0][0];                    /* the text screen buffer holds the room's cells for a moment */
    wait_vbl_done(); BGP_REG = 0; OBP0_REG = 0;
    split_set(0);
    lcd_off();
    map_scx = 0; map_scy = 0; SCX_REG = 0; SCY_REG = 0;
    gfx_hero(24); gfx_states();                 /* the line above the text is one of the map tiles */
    mark_set(255, 0);
    {
        const uint8_t *px = room_px[PIC]; uint8_t s = 24;
        for (i = 0; i < room_nt[PIC]; i++, px += 16) { if (s == MT_BORDER) s++; set_sprite_data(s++, 1, px); }
        memcpy(p, room_cells[PIC], 300);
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
    if (!room && claude_in) {
        set_sprite_data(C_SLOT, claude_n, claude_px);
        for (i = 0; i < 15; i++) p[(uint16_t)(7 + i / 5) * 20 + 1 + i % 5] = claude_cells[i];
        far_copy(TMP, npc_fig[NPC_CLAUDE], 128, NPC_BANK); set_sprite_data(C_FIG, 8, TMP);
    }
    set_bkg_tiles(0, 0, 20, 15, p);
    for (i = 4; i < 28; i++) { move_sprite(i, 0, 0); set_sprite_prop(i, 0); }      /* (the maps use so many) */
    if (!room && dog_in) { set_sprite_data(DOG_SLOT, 33, dog_tiles); dog_show(); }
    if (!room && claude_in) claude_step();
    msg = 0;
    move_win(7, 120);
    room_hud(0);
    show();
    SHOW_WIN; SHOW_SPRITES;
    split_set(1);
    lcd_on();
    BGP_REG = 0x90; OBP0_REG = 0x90;
    for (i = 0; i < 3; i++) wait_vbl_done();
    BGP_REG = 0xE4; OBP0_REG = 0xE0;
}
static void go(uint8_t r, uint8_t x, uint8_t y, uint8_t d) { pets = 0; room = r; rx = x; ry = y; dir = d; step = 0; flipx = 0; enter(); music(M_HOUSE); sfx(SFX_CLOSE); }

void house_rooms(void) BANKED {
    uint8_t k, d, c, i, alt = 0, was = 0, way = 0;
    dog_in = has_medal(1); claude_in = dog_in && (sv.flags & FL_FINALE);
    cy = C_TOP; cdown = 1; cwait = 200;
    dog_home();
    go(0, 72, 92, 1);
    while (1) {
        k = getkey(); d = lastkey_raw & (J_UP | J_DOWN | J_LEFT | J_RIGHT);
        /* never diagonally: of two directions the one pressed last counts */
        i = d & ~was; was = d;
        if (i) way = i & (uint8_t)-i; else if (!(way & d)) way = d & (uint8_t)-d;
        d = way;
        if (d) {
            /* three pixels in two frames */
            alt ^= 1;
            for (i = 0; i <= alt; i++) {
                uint8_t x = rx, y = ry;
                if (d & J_LEFT) x--; else if (d & J_RIGHT) x++; else if (d & J_UP) y--; else y++;
                if (!blocked(x, y) && !(on_dog(x, y) && !on_dog(rx, ry)) && !(on_claude(x, y) && !on_claude(rx, ry))) { rx = x; ry = y; }
            }
            if (d & (J_LEFT | J_RIGHT)) { dir = 2; flipx = (d & J_LEFT) != 0; }
            if (d & (J_UP | J_DOWN)) { dir = d & J_UP ? 1 : 0; flipx = 0; }
            step++;
            if (!(step & 15)) sfx(SFX_STEP);
            show();
            c = at(rx + 8, ry + 13);
            if (c == 'L') { sfx(SFX_OPEN); go(1, 72, 92, 1); continue; }
            if (c == 'T') { sfx(SFX_OPEN); go(2, 72, 92, 1); continue; }
            if (c == 'X' || ry > 98) k = J_B;              /* out of the door in the front wall */
        } else if (step) { step = 0; show(); }
        c = facing();
        if (!room && dog_in) { dog_step(); if (dog_near()) c = DOG; }
        if (!room && claude_in) { claude_step(); if (c != DOG && claude_near()) c = NPC_CLAUDE; }
        if (msg) { if (!--msg || (c != DOG && c != NPC_CLAUDE && msg < 100)) { msg = 0; room_hud(c); } }
        else if (c != shown) room_hud(c);
        if (k & J_B) {
            if (!room) { sfx(SFX_OPEN); wait_vbl_done(); BGP_REG = 0; OBP0_REG = 0; split_set(0); for (i = 4; i < 14; i++) move_sprite(i, 0, 0); return; }
            sfx(SFX_OPEN); go(0, room == 1 ? 32 : 112, 26, 0); continue;
        }
        if (k & J_START) { if (map_menu(M_HOUSE)) { enter(); wait_release(); } way = was = 0; }
        if ((k & J_A) && c == DOG) dog_pet();
        else if ((k & J_A) && c == NPC_CLAUDE) claude_talk();
        else if ((k & J_A) && c) {
            sfx(SFX_OK);
            if (room == 1) { text_mode_b(); house_list(c - 'a'); } else world_stats(c - 'a');
            enter(); wait_release();
        }
    }
}
