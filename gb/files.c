#pragma bank 15
/* The file select screen: a banner, the three files on the left, the chosen file's card with the hero on the right,
   and COPY / ERASE buttons below. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "modemem.h"

void name_entry(char *name) BANKED;
void text_mode_b(void) BANKED;

#define C_DITHER 31          /* the checkered border glyph */
#define PX 10                /* the card: columns 10-19, rows 4-13 */
#define PY 4
#define BY 15                /* the button row */

static uint8_t total_done(const Save *s) { uint8_t c = 0; for (uint8_t i = 0; i < NLEVELS; i++) c += s->done[i] ? 1 : 0; return c; }
static uint16_t wallet(const Save *s) {
    uint16_t t = 0;
    for (uint8_t i = 0; i < NLEVELS; i++) t += s->coins[i];
    return t > s->spent ? t - s->spent : 0;
}
static uint8_t worlds_done(const Save *s) {
    uint8_t wc = 0;
    for (uint8_t w = 0; w < NWORLDS; w++) {
        uint8_t c = 0;
        for (uint8_t i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) c += s->done[i] ? 1 : 0;
        if (c == worlds[w].count) wc++;
    }
    return wc;
}
static void dither(uint8_t x0, uint8_t x1, uint8_t y) { for (uint8_t x = x0; x <= x1; x++) scr[y][x] = C_DITHER; }
/* the banner: a title board between checkered ends */
static void banner(const char *t) {
    uint8_t l = strlen(t), x = 3 + (14 - l) / 2;
    dither(0, 19, 0); dither(0, 19, 1); dither(0, 19, 2);
    for (uint8_t i = 3; i < 17; i++) scr[1][i] = ' ' | INV;
    put(x, 1, t, INV);
}
static void hero_sprite(uint8_t on, uint8_t frame) {
    for (uint8_t k = 0; k < 4; k++) {
        set_sprite_tile(k, frame * 4 + k); set_sprite_prop(k, 0);
        move_sprite(k, on ? (PX + 1) * 8 + 8 + (k & 1) * 8 : 0, on ? (PY + 1) * 8 + 16 + (k >> 1) * 8 : 0);
    }
}
static void num_at(uint8_t x, uint8_t y, uint16_t n, const char *tail) {
    put_num(x, y, n, 0);
    x += n >= 1000 ? 4 : n >= 100 ? 3 : n >= 10 ? 2 : 1;
    put(x, y, tail, 0);
}

/* mode: 0 choosing, 1 copy from, 2 copy to, 3 erase which */
static void draw(uint8_t cur, uint8_t mode, uint8_t src, uint8_t *valid) {
    Save *t = (Save *)MM.p.scratch;
    static const char *const titles[] = {"PICK A FILE", "COPY FROM?", "COPY TO?", "ERASE WHICH?"};
    cls();
    banner(titles[mode]);
    /* the card */
    dither(PX, 19, PY); dither(PX, 19, PY + 9);
    for (uint8_t y = PY + 1; y < PY + 9; y++) { scr[y][PX] = C_DITHER; scr[y][19] = C_DITHER; }
    for (uint8_t s = 0; s < 3; s++) {
        uint8_t y = PY + 1 + s * 3;
        valid[s] = slot_read(s, t);
        if (s == cur && cur < 3) putc_at(0, y, C_RTRI);
        putc_at(2, y, ('1' + s) | INV);
        if (mode == 2 && s == src) put(4, y, "from", 0);
        if (valid[s]) put(1, y + 1, t->name, 0);
    }
    {   /* the card shows the file under the cursor (or the last one, while on the buttons) */
        static uint8_t shown;
        uint8_t s = cur < 3 ? cur : shown;
        shown = s;
        slot_read(s, t);
        put(PX + 4, PY + 1, "FILE", 0); putc_at(PX + 6, PY + 2, ('1' + s) | INV);
        if (valid[s]) {
            put(PX + 1, PY + 4, t->name, 0);
            putc_at(PX + 1, PY + 6, C_CHECK); num_at(PX + 3, PY + 6, total_done(t), "/" NLEVELS_STR);
            putc_at(PX + 1, PY + 7, C_COIN); num_at(PX + 3, PY + 7, wallet(t), "");
            putc_at(PX + 1, PY + 8, C_STAR); num_at(PX + 3, PY + 8, worlds_done(t), "/11");
        } else { put(PX + 1, PY + 4, "NEW GAME", 0); put(PX + 1, PY + 6, "Press A", 0); put(PX + 1, PY + 7, "to begin", 0); }
    }
    /* the buttons */
    if (mode == 0) {
        put(1, BY, " COPY ", INV); put(11, BY, " ERASE ", INV);
        if (cur == 3) putc_at(0, BY, C_RTRI);
        if (cur == 4) putc_at(10, BY, C_RTRI);
    }
    bar(17);
    put(1, 17, mode ? "A:choose  B:cancel" : cur >= 3 ? "A:ok" : valid[cur] ? "A:play" : "A:new game", INV);
    flush();
}

static uint8_t confirm(const char *title, const char *l1, const char *l2, uint8_t s) {
    hero_sprite(0, 0);
    cls(); banner(title);
    put(1, 4, "FILE ", 0); putc_at(6, 4, ('1' + s) | INV);
    put(1, 6, l1, 0); put(1, 7, l2, 0);
    bar(17); put(1, 17, "SELECT:yes  B:no", INV);
    flush(); wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & J_SELECT) return 1;
        if (k & (J_A | J_B)) { sfx(SFX_BACK); return 0; }
    }
}

uint8_t file_select_b(void) BANKED {
    Save *t = (Save *)MM.p.scratch;
    uint8_t cur = 0, mode = 0, src = 0, dirty = 1, tick = 0, frame = 0, valid[3];
    text_mode_b();
    SHOW_SPRITES;
    wait_release();
    while (1) {
        if (dirty) { draw(cur, mode, src, valid); dirty = 0; }
        if (++tick == 24) { tick = 0; frame ^= 1; }       /* the hero marks time */
        hero_sprite(1, frame);
        uint8_t k = getkey(), max = mode ? 2 : 4;
        if (k & J_UP) { cur = cur >= 3 ? 2 : cur ? cur - 1 : max == 4 ? 3 : 2; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur >= 3 ? 0 : cur < 2 ? cur + 1 : max == 4 ? 3 : 0; sfx(SFX_MOVE); dirty = 1; }
        if ((k & (J_LEFT | J_RIGHT)) && cur >= 3) { cur ^= 7; sfx(SFX_MOVE); dirty = 1; }     /* 3 <-> 4 */
        if (k & J_B) { if (mode) { mode = 0; cur = src < 3 ? src : 0; sfx(SFX_BACK); dirty = 1; } }
        if ((k & J_SELECT) && mode == 0 && cur < 3) { k = J_A; mode = 3; }                    /* the old shortcut */
        if (!(k & (J_A | J_START))) continue;
        dirty = 1;
        if (mode == 0 && cur == 3) { mode = 1; cur = 0; sfx(SFX_OK); continue; }
        if (mode == 0 && cur == 4) { mode = 3; cur = 0; sfx(SFX_OK); continue; }
        if (mode == 1) {
            if (!valid[cur]) { sfx(SFX_ERR); continue; }
            src = cur; mode = 2; cur = cur == 0 ? 1 : 0; sfx(SFX_OK); continue;
        }
        if (mode == 2) {
            if (cur == src) { sfx(SFX_ERR); continue; }
            if (!valid[cur] || confirm("COPY OVER?", "The file there", "is replaced.", cur)) {
                slot_read(src, t); slot_write_to(cur, t); sfx(SFX_REVEAL);
            }
            mode = 0; text_mode_b(); SHOW_SPRITES; wait_release(); continue;
        }
        if (mode == 3) {
            if (!valid[cur]) { sfx(SFX_ERR); continue; }
            if (confirm("ERASE FILE?", "All progress in", "this file is lost.", cur)) { slot_erase(cur); sfx(SFX_UNDO); }
            mode = 0; text_mode_b(); SHOW_SPRITES; wait_release(); continue;
        }
        /* play */
        sfx(SFX_OK);
        hero_sprite(0, 0); HIDE_SPRITES;
        cur_slot = cur;
        if (valid[cur]) { slot_read(cur, &sv); return cur; }
        memset(&sv, 0, sizeof(sv));
        name_entry(sv.name);
        sv.magic[0] = 'N'; sv.magic[1] = 'G'; sv.magic[2] = 'B'; sv.magic[3] = '5';
        sv.revealed = 1; sv.last_world = 255;
        slot_write();
        return cur;
    }
}
