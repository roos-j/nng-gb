#pragma bank 15
/* The file select screen: a banner, the three files on the left, the chosen file's card with the hero on the right. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "modemem.h"

void name_entry(char *name) BANKED;
void text_mode_b(void) BANKED;

#define PX 11                /* the card: columns 11-19, rows 4-13; the names are left of it, in columns 3-10 */
#define PY 4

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

/* what the screen shows of the three files. They are read once: older ones are converted each time, which takes a while */
typedef struct { uint8_t valid, done, score; uint16_t coins; char name[9]; } Card;
#define CARD ((Card *)(MM.p.scratch + sizeof(Save)))
static void look(uint8_t s) {
    Save *t = (Save *)MM.p.scratch;
    Card *c = &CARD[s];
    uint8_t i, n = 0;
    c->valid = slot_read(s, t);
    if (!c->valid) return;
    for (i = 0; i < NLEVELS; i++) if (t->done[i]) n++;
    c->done = n; c->coins = wallet_of(t); c->score = avg_score(t, NWORLDS);
    memcpy(c->name, t->name, 9);
}
/* the screen title in a small window */
static void banner(const char *t) {
    uint8_t l = strlen(t);
    frame(3, 0, 16, 2);
    put(3 + (14 - l) / 2, 1, t, 0);
}
void gfx_hero(uint8_t n) BANKED;
/* the hero walks on the spot in the middle of the card's top: left foot, stand, right foot (the left one mirrored), stand */
static void hero_sprite(uint8_t on, uint8_t step) {
    uint8_t mirror = step == 3;
    for (uint8_t k = 0; k < 4; k++) {
        set_sprite_tile(k, (step & 1) * 4 + (mirror ? k ^ 1 : k)); set_sprite_prop(k, mirror ? S_FLIPX : 0);
        move_sprite(k, on ? PX * 8 + 28 + 8 + (k & 1) * 8 : 0, on ? (PY + 1) * 8 + 2 + 16 + (k >> 1) * 8 : 0);
    }
}
static void num_at(uint8_t x, uint8_t y, uint16_t n, const char *tail) {
    put_num(x, y, n, 0);
    x += n >= 1000 ? 4 : n >= 100 ? 3 : n >= 10 ? 2 : 1;
    put(x, y, tail, 0);
}

static void draw(uint8_t cur) {
    const Card *t = &CARD[cur];
    cls();
    banner("PICK A FILE");
    frame(PX, PY, 19, PY + 9);
    for (uint8_t s = 0; s < 3; s++) {
        uint8_t y = PY + 1 + s * 3;
        if (s == cur) putc_at(0, y, C_RTRI);
        putc_at(1, y, ('1' + s) | INV);
        if (CARD[s].valid) put(3, y, CARD[s].name, 0);
    }
    /* the card shows the file under the cursor */
    if (t->valid) {
        putc_at(PX + 1, PY + 4, C_CHECK); num_at(PX + 2, PY + 4, t->done, "/" NLEVELS_STR);
        putc_at(PX + 1, PY + 6, C_COIN); num_at(PX + 2, PY + 6, t->coins, "");
        putc_at(PX + 1, PY + 8, C_CHECK2); num_at(PX + 2, PY + 8, t->score, "");
    } else { put(PX + 1, PY + 4, "New", 0); put(PX + 1, PY + 5, "game", 0); put(PX + 1, PY + 7, "Press A", 0); }
    bar(17);
    put(1, 17, t->valid ? "A:play  SEL:erase" : "A:new game", INV);
    flush();
}

/* the erase question, in a window over the file screen */
static uint8_t confirm_erase(uint8_t s) {
    hero_sprite(0, 0);
    cls(); banner("PICK A FILE");
    window(2, 5, 17, 11);
    put(4, 6, "Erase file", 0); putc_at(15, 6, '1' + s); putc_at(16, 6, '?');
    put(4, 8, "All progress", 0); put(4, 9, "in this file", 0); put(4, 10, "is lost.", 0);
    keys(17, "SEL:yes  B:no");
    flush(); wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & J_SELECT) return 1;
        if (k & (J_A | J_B)) { sfx(SFX_BACK); return 0; }
    }
}

uint8_t file_select_b(void) BANKED {
    uint8_t cur = 0, dirty = 1, tick = 0, frame_no = 0;
    text_mode_b();
    for (cur = 3; cur--;) look(cur);
    cur = 0;
    gfx_hero(8); OBP0_REG = 0xE0;           /* (proportional text overwrites his tiles, a fade his palette) */
    SHOW_SPRITES;
    wait_release();
    while (1) {
        if (dirty) { draw(cur); dirty = 0; }
        if (++tick == 9) { tick = 0; frame_no = (frame_no + 1) & 3; }
        hero_sprite(1, frame_no);
        uint8_t k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : 2; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur < 2 ? cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_SELECT) {
            if (!CARD[cur].valid) { sfx(SFX_ERR); continue; }
            if (confirm_erase(cur)) { slot_erase(cur); CARD[cur].valid = 0; sfx(SFX_UNDO); }
            dirty = 1; wait_release(); continue;
        }
        if (!(k & (J_A | J_START))) continue;
        sfx(SFX_OK);
        hero_sprite(0, 0); HIDE_SPRITES;
        cur_slot = cur;
        if (CARD[cur].valid) { slot_read(cur, &sv); return cur; }
        memset(&sv, 0, sizeof(sv));
        name_entry(sv.name);
        sv.magic[0] = 'N'; sv.magic[1] = 'G'; sv.magic[2] = 'B'; sv.magic[3] = '9';
        sv.revealed = 1; sv.last_world = 255;
        slot_write();
        return cur;
    }
}
