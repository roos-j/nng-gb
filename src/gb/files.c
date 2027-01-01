#pragma bank 15
/* The file select screen, window borders */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "modemem.h"
void border_tile(uint8_t k, uint8_t *t) BANKED;      /* gfxload.c */

void name_entry(char *name) BANKED;
void text_mode_b(void) BANKED;

/* ------------------------------------------------------------ windows: the one border style of the game */
void frame(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) BANKED {
    uint8_t i;
    for (i = x0 + 1; i < x1; i++) { scr[y0][i] = B_T; scr[y1][i] = B_B; }
    for (i = y0 + 1; i < y1; i++) { scr[i][x0] = B_L; scr[i][x1] = B_R; }
    scr[y0][x0] = B_TL; scr[y0][x1] = B_TR; scr[y1][x0] = B_BL; scr[y1][x1] = B_BR;
}
void window(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) BANKED {
    for (uint8_t y = y0; y <= y1; y++) for (uint8_t x = x0; x <= x1; x++) scr[y][x] = ' ';
    frame(x0, y0, x1, y1);
}

/* what the screen shows of the three files. They are read once, which takes a moment */
typedef struct { uint8_t valid /* SLOT_* */, done, score; uint16_t coins; char name[9]; } Card;
#define CARD ((Card *)(MM.p.scratch + sizeof(Save)))
static void look(uint8_t s) {
    Save *t = (Save *)MM.p.scratch;
    Card *c = &CARD[s];
    uint8_t i, n = 0;
    c->valid = slot_read(s, t);
    if (c->valid != SLOT_OK) return;
    for (i = 0; i < NLEVELS; i++) if (t->done[i]) n++;
    c->done = n; c->coins = wallet_of(t); c->score = avg_score(t, NWORLDS);
    memcpy(c->name, t->name, 8);
}
/* the title in a small window (the question before a file is erased) */
static void banner(const char *t) {
    uint8_t l = strlen(t);
    frame(3, 0, 16, 2);
    put(3 + (14 - l) / 2, 1, t, 0);
}
void gfx_hero(uint8_t n) BANKED;
/* the hero walks on the spot in the chosen file: left foot, stand, right foot (the left one mirrored), stand */
#define CARDS_Y 38                                      /* the first line of the files on the screen; each has four rows */
static void hero_sprite(uint8_t on, uint8_t file, uint8_t step) {
    uint8_t mirror = step == 3;
    for (uint8_t k = 0; k < 4; k++) {
        set_sprite_tile(k, (step & 1) * 4 + (mirror ? k ^ 1 : k)); set_sprite_prop(k, mirror ? S_FLIPX : 0);
        move_sprite(k, on ? 10 + 8 + (k & 1) * 8 : 0, on ? CARDS_Y + file * 32 + 8 + 16 + (k >> 1) * 8 : 0);
    }
}
static void num_at(uint8_t x, uint8_t y, uint16_t n, const char *tail) {
    put_num(x, y, n, 0);
    x += n >= 1000 ? 4 : n >= 100 ? 3 : n >= 10 ? 2 : 1;
    put(x, y, tail, 0);
}

/* The picker, in the style of the title screen: a bank of clouds with the title (its edge drifts), the three files, a bar. The files are a text screen of
   their own in the second map; the chosen one is black and framed, the others are grey. Strips: title_tab in common.c */
#include "titledata.h"
#define TOP_L 0xD3                                      /* the first map, tiles from 0x8000 on */
#define FILES_L 0xCB                                    /* the second one, the fonts */
#define EDGE 11
static void fonts(void) {                               /* the grey font instead of the inverse one, with the border's tiles (B_*) */
    extern const uint8_t font1bpp[];
    static const uint8_t slot[4] = {B_R, B_BL, B_B, B_BR};
    uint8_t g[64], t[16], i, k, *d = (uint8_t *)0x8800;
    uint16_t c;
    for (c = 0; c < 1024; c += 64) {
        far_copy(g, font1bpp + c, 64, 8);
        for (i = 0; i < 64; i++) { *d++ = 0; *d++ = g[i]; }
    }
    for (k = 0; k < 4; k++) { border_tile(4 + k, t); set_sprite_data(slot[k], 1, t); }
}
static uint8_t drift, which;
/* h pixels of the clouds are to be seen */
static void strips(uint8_t h) {
    uint8_t *p = scr[12] + (which ? 20 : 0), *tab = p;                /* (rows of the text screen that this one does not use) */
    which ^= 1;
    if (h > EDGE) { *p++ = 0; *p++ = 24 - (h - EDGE); *p++ = 0; *p++ = TOP_L; }
    if (h) { *p++ = h > EDGE ? h - EDGE - 1 : 0; *p++ = h > EDGE ? 24 - (h - EDGE) : 24 + EDGE - h; *p++ = drift; *p++ = TOP_L; }
    *p++ = h ? h - 1 : 0; *p++ = 256 - CARDS_Y; *p++ = 0; *p++ = FILES_L;
    *p++ = 134; *p++ = (uint8_t)(24 + 15 - 135); *p++ = 0; *p++ = TOP_L;
    *p = 0xFF;
    CRITICAL { title_tab = tab; }
}
static void draw(uint8_t cur) {
    uint8_t s, i, y;
    for (y = 0; y < 12; y++) memset(scr[y], ' ', 20);
    for (s = 0, y = 0; s < 3; s++, y += 4) {
        const Card *t = &CARD[s];
        if (s == cur) frame(0, y, 19, y + 3); else putc_at(2, y + 1, '1' + s);
        if (t->valid == SLOT_OK) {
            put(4, y + 1, t->name, 0);
            putc_at(4, y + 2, C_CHECK); num_at(5, y + 2, t->done, "/" NLEVELS_STR);
            putc_at(13, y + 2, C_COIN); num_at(14, y + 2, t->coins, "");
            i = t->score; num_at(i > 99 ? 14 : i > 9 ? 15 : 16, y + 1, i, "%");
        } else if (t->valid) {
            i = t->valid == SLOT_NEW;
            put(4, y + 1, i ? "Newer file" : "Too old", 0); put(4, y + 2, i ? "needs an update" : "needs build 109", 0);
        } else put(4, y + 1, "New game", 0);
        if (s != cur) for (i = 0; i < 40; i++) if (scr[y + 1][i] != ' ') scr[y + 1][i] |= 0x80;
    }
    strcpy((char *)scr[16], "PICK A FILE"); strcpy((char *)scr[17], CARD[cur].valid ? "A:play SEL:erase" : "A:new game");       /* (what the pictures say: the tests read it) */
    set_tiles(0, 0, 20, 12, (uint8_t *)0x9C00, &scr[0][0]);
    set_tiles(0, 5, 20, 1, (uint8_t *)0x9800, fp_foot + (CARD[cur].valid ? 0 : 20));
}
static void open_picker(uint8_t cur, uint8_t film) {
    uint8_t h;
    lcd_off();
    cls();
    fonts();
    gfx_hero(8);                                        /* (proportional text overwrites his tiles, a fade his palette) */
    set_sprite_data(FP_FIRST, FP_TILES, fp_tiles);
    fill_bkg_rect(0, 0, 32, 32, ' ');
    { uint8_t b[32]; memset(b, ' ', 32); for (h = 0; h < 32; h++) set_tiles(0, h, 32, 1, (uint8_t *)0x9C00, b); }
    set_tiles(0, 0, 20, 3, (uint8_t *)0x9800, fp_bank);
    set_tiles(0, 3, 16, 2, (uint8_t *)0x9800, fp_edge); set_tiles(16, 3, 16, 2, (uint8_t *)0x9800, fp_edge);
    draw(cur);
    BGP_REG = 0xE4; OBP0_REG = 0xE0;
    strips(film ? 1 : 24 + EDGE);
    split_set(2);
    lcd_on();
    if (film) for (h = 2; h < 24 + EDGE; h += (24 + EDGE - h + 5) / 6) { strips(h); wait_vbl_done(); }
    strips(24 + EDGE);
    SHOW_SPRITES;
}
static void close_picker(void) {
    static const uint8_t p[] = {0x90, 0x40, 0x00};
    hero_sprite(0, 0, 0); HIDE_SPRITES;
    for (uint8_t i = SKIP ? 2 : 0; i < 3; i++) { BGP_REG = p[i]; pause_for(3); }
    wait_vbl_done(); BGP_REG = 0;
    split_set(0);
    text_mode_b();
}

/* the erase question, in a window over the file screen */
static uint8_t confirm_erase(uint8_t s) {
    close_picker();
    cls(); banner("PICK A FILE");
    window(2, 5, 17, 11);
    put(4, 6, "Erase file", 0); putc_at(15, 6, '1' + s); putc_at(16, 6, '?');
    put(4, 8, "All progress", 0); put(4, 9, "in this file", 0); put(4, 10, "is lost.", 0);
    keys(17, "SEL:yes  B:no");
    flush(); wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & J_SELECT) return 1;
        if (k & (J_A | J_START | J_B)) { sfx(SFX_BACK); return 0; }
    }
}

uint8_t file_select_b(void) BANKED {
    uint8_t cur = 0, tick = 0, frame_no = 0;
    text_mode_b();
    for (cur = 3; cur--;) look(cur);
    cur = 0;
    open_picker(0, !SKIP);
    wait_release();
    while (1) {
        if (++tick == 9) { tick = 0; frame_no = (frame_no + 1) & 3; }
        if (!(tick & 3)) drift++;
        strips(24 + EDGE);
        hero_sprite(1, cur, frame_no);
        uint8_t k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : 2; sfx(SFX_MOVE); draw(cur); }
        if (k & J_DOWN) { cur = cur < 2 ? cur + 1 : 0; sfx(SFX_MOVE); draw(cur); }
        if (k & J_SELECT) {
            if (!CARD[cur].valid) { sfx(SFX_ERR); continue; }
            if (confirm_erase(cur)) { slot_erase(cur); opts_gone(cur); CARD[cur].valid = 0; sfx(SFX_UNDO); }
            open_picker(cur, 0); wait_release(); continue;
        }
        if (!(k & (J_A | J_START))) continue;
        if (CARD[cur].valid > SLOT_OK) { sfx(SFX_ERR); continue; }
        sfx(SFX_OK);
        close_picker();
        cur_slot = cur;
        if (CARD[cur].valid) { slot_read(cur, &sv); return cur; }
        slot_erase(cur); memset(&sv, 0, sizeof(sv)); opts_new();        /* a clean slate */
        name_entry(sv.name);
        sv.revealed = 1; sv.last_world = 255; sv.fresh = ALL_FRESH;
        slot_write();
        return cur;
    }
}
