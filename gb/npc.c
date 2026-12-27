#pragma bank 8
/* The person who lives in each world, talking in a panel with a portrait. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "mapgfx.h"
#include "npc.h"
#include "save.h"
#include "modemem.h"

/* n tiles of the people's pictures (bank 15) */
static void load(uint8_t slot, uint8_t n, const uint8_t *src) {
    uint8_t b[32];
    for (; n; n -= 2, slot += 2, src += 32) { far_copy(b, src, 32, NPC_BANK); set_sprite_data(slot, 2, b); }
}
void npc_load(uint8_t w) BANKED { load(NPC_SLOT, 8, npc_fig[w]); }
void npc_frame(uint8_t w, uint8_t f) BANKED { load(NPC_SLOT, 4, npc_fig[w] + (f ? 64 : 0)); }
uint8_t talk_tight;
void npc_name(char *b, uint8_t w) BANKED { strcpy(b, npcs[w].name); }

uint16_t npc_pitch(uint8_t w) BANKED { return npcs[w].pitch; }

/* the maps' two bottom lines, from HUD_TXT (hud() in common.c) */
void hud_draw(void) BANKED {
    uint8_t buf[60], *p, i, l;
    char t[48];
    strcpy(t, HUD_TXT(0));
    fit_title(t, 20);
    memset(buf, MT_BORDER, 20); memset(buf + 20, ' ', 40);
    put_keys(buf + 20, buf + 40, t, 0);
    strcpy(t, HUD_TXT(1));
    for (i = 0; t[i] && t[i] != '\t'; i++) ;
    l = t[i]; t[i] = 0;
    p = put_keys(buf + 40, buf + 60, t, 0);
    if (l) {
        uint8_t r[20];
        l = put_keys(r, r + 20, t + i + 1, 0) - r;
        if (p + l <= buf + 60) memcpy(buf + 60 - l, r, l);
    }
    set_win_tiles(0, 0, 20, 3, buf);
}
/* the panel over the map: up from the bottom lines (1) or back down (0) */
static void win_y(uint8_t y) { wait_vbl_done(); CRITICAL { WY_REG = y; LYC_REG = y - 1; } }
void win_slide(uint8_t up) BANKED {
    uint8_t y, i;
    /* the edges of black discs (world.c) would show through the panel: they wait below the screen */
    if (up) for (i = 12; i < 28; i++) if (shadow_OAM[i].y > WIN_TOP + 8) shadow_OAM[i].y += 100;
    if (SKIP) win_y(up ? WIN_TOP : 120);
    else if (up) { for (y = 118; y > WIN_TOP; y -= 4) win_y(y); win_y(WIN_TOP); }
    else { for (y = WIN_TOP; y < 120; y += 4) win_y(y); win_y(120); }
    if (!up) for (i = 12; i < 28; i++) if (shadow_OAM[i].y > 180) shadow_OAM[i].y -= 100;
}

static void bob(uint8_t f) { for (uint8_t k = 0; k < 4; k++) set_sprite_tile(4 + k, !f ? NPC_SLOT + k : talk_tight ? talk_slot[16 + k] : NPC_SLOT + 4 + k); }
static uint8_t chatn, held;
static uint8_t pressed(void) {      /* newly pressed buttons */
    uint8_t k = key_down(), n = k & ~held;
    held = k; return n;
}
/* kind: TALK_HINT or one of the four texts. An offer (a last page that asks) is answered with A (returns 1) or B (0) */
uint8_t npc_talk(uint8_t w, uint8_t kind) BANKED {
    uint8_t buf[PANEL_ROWS * 20], x, y, i, t = 0, skip = 0, ask = w == NPC_SB && kind == TALK_OFFER, one = w == NPC_SB && kind < 2;
    const uint8_t *p;
    if (kind == TALK_HINT) { if (chatn > 2) chatn = 0; kind = chatn++; }
    if (!npcs[w].say[kind]) kind = 0;
    p = npcs[w].say[kind];
    if (one) {                                             /* one of his lines, but not the same twice in a row */
        static uint8_t last;
        const uint8_t *q;
        for (i = 1, q = p; *q; q++) if (*q == 255) i++;
        y = DIV_REG % i;
        if (y == last) y = y + 1 < i ? y + 1 : 0;
        for (last = y; y; p++) if (*p == 255) y--;
    }
#define MORE (*p && !one)
    if (!talk_tight) load(FACE_SLOT, 16, npc_face[w]);
    memset(buf, ' ', sizeof(buf)); memset(buf, MT_BORDER, 20);
    for (y = 0; y < 4; y++) for (x = 0; x < 4; x++) if (!talk_tight) buf[(uint16_t)(y + 2) * 20 + x] = FACE_SLOT + y * 4 + x;
    if (ask) {                                             /* what one has, below the portrait */
        uint16_t c = wallet_of(&sv), d = 1000; uint8_t *q = buf + 140;
        *q++ = C_COIN;
        for (; d; d /= 10) if (c >= d || d == 1) *q++ = '0' + c / d % 10;
    }
    set_win_tiles(0, 0, 20, PANEL_ROWS, buf);
    sfx(SFX_PAGE);
    win_slide(1);
    if (talk_tight) {
        for (i = 0; i < 20; i++) {
            far_copy(buf, i < 16 ? npc_face[w] + i * 16 : npc_fig[w] + (i - 12) * 16, 16, NPC_BANK);
            set_sprite_data(talk_slot[i], 1, buf);
        }
        for (i = 0; i < 16; i++) set_win_tile_xy(i & 3, 2 + (i >> 2), talk_slot[i]);
    }
    held = 0xFF;
    while (1) {
        /* a page, letter by letter; a button shows the rest of it at once */
        uint8_t fast = SKIP;
        fill_win_rect(5, 2, 15, 6, ' ');
        for (x = 5, y = 2; *p && *p != 255; p++) {
            if (*p == 254) { x = 5; y++; continue; }
            set_win_tile_xy(x++, y, *p);
            if (fast || *p == ' ') continue;
            if (!(t & 1)) { talk_pitch = npcs[w].pitch + ((*p & 7) << 3); sfx(SFX_TALK); }
            for (i = *p == '.' || *p == '?' ? 6 : 1; i && !fast; i--) {
                uint8_t k;
                wait_vbl_done();
                k = pressed(); if (k & J_B) skip = 1; if (k & (J_A | J_B)) fast = 1;
            }
            bob((++t >> 2) & 1);
        }
        bob(0);
        if (skip && !ask) break;
        {
            uint8_t row[15];
            const char *s = MORE ? "A:next" : ask ? "A:pay  B:no" : "A:ok";
            memset(row, ' ', 15);
            put_keys(row + (MORE ? 10 : ask ? 6 : 12), row + 15, s, 0);
            set_win_tiles(5, 7, 15, 1, row);
        }
        while (1) {
            wait_vbl_done(); t++; bob((t >> 5) & 1); i = pressed();
            if ((i & J_A) && !MORE && ask && wallet_of(&sv) < SB_PRICE) { sfx(SFX_ERR); continue; }
            if (i & (J_A | J_B)) break;
        }
        sfx(SFX_MOVE);
        if ((i & J_B) || !MORE) break;
        p++;
    }
    if (talk_tight) fill_win_rect(0, 2, 4, 4, ' '); else win_slide(0);
    wait_release();
    return !(i & J_B) && !MORE;
}

/* ---- Alfons, the shopkeeper. '|': the next page (15 letters, 5 lines) */
static const char *const kline[] = {
    "Welcome. You have surely heard of me.|I sell tactics. The best there are, of course.|What do you want to buy?",
    "Back again? A wise decision.|What do you want to buy?",
    "You own all my tactics now. My talent is not for sale.",
    "You already bought this one.",
    "exfalso.|From False follows everything. Used well, it is elegant.",
    "norm_num.|It calculates almost as fast as I do.",
    "push_neg.|It puts every \x14 in its place. A fine choice.",
    "ring.|I would not multiply out by hand either.",
    "exact?|It finds the theorem you need. I know them all by heart.",
    "apply?|When you have no idea what to do. I cannot imagine it.",
    "claude. Now we are talking.|****************************************************|I had the idea. Claude did the rest.|Next to that, any goal of yours is easy.",
    "assumption.|The answer was there all along. I saw it at once, of course.",
    "contradiction.|If two facts clash, you win. I like to win.",
    "obtain.|It opens everything. Nothing stays hidden now.|From me it never did.",
    "rwa.|It rewrites and is done at once.|I work like that, too.",
    "Now simp knows more about * and \x0d.|Not as much as I do, but more than you.",
    "Now simp knows its way around divisors.|You are welcome.",
    /* what he says about each one while it is not for sale */
    "That one leads into the absurd. Only a few come back. I did.",
    "Numbers are afraid of it. More I will not say.",
    "Nobody says no as well as this one. Except me.",
    "No, it is not jewellery. Ask again when you know why.",
    "It finds what you are looking for.|But what are you looking for?",
    "It is for people without a plan. I never needed it.",
    "Ah. My old partner. We did something big together. Later, perhaps.",
    "Sometimes the answer is in front of you. I always see it.",
    "Not everything can be true at once.|I rarely have that problem.",
    "There is more inside than you think. That is true of me as well.",
    "One letter more, one step less.|You will understand it one day.",
    "simp is a good pupil. I could teach it a little more. Later.",
    "Even a good pupil can learn more. From me, of course.",
    "That? It is not on the shelf yet, and I do not talk about it."
};
void vw_forget(void) BANKED;
#define FACE_INV 144             /* inverse logic symbols, which no title has; restored afterwards */
static uint8_t face_alt;
void gfx_inverse(uint8_t first, uint8_t n) BANKED;
void face_show(uint8_t who, uint8_t row) BANKED {
    uint8_t i;
    HIDE_SPRITES;
    for (i = 0; i < 40; i++) move_sprite(i, 0, 0);
    face_alt = vw_want;                 /* proportional text on the screen: it owns the first 120 tiles */
    if (face_alt) { load(120, 8, npc_face[who]); load(FACE_INV, 8, npc_face[who] + 128); } else load(0, 16, npc_face[who]);
    for (i = 0; i < 16; i++) { set_sprite_tile(i, !face_alt ? i : i < 8 ? 120 + i : FACE_INV - 8 + i); set_sprite_prop(i, 0); move_sprite(i, 12 + (i & 3) * 8, 16 + (row + (i >> 2)) * 8); }
    OBP0_REG = 0xE4; SHOW_SPRITES;
}
void face_hide(void) BANKED {
    HIDE_SPRITES;
    for (uint8_t i = 0; i < 16; i++) move_sprite(i, 0, 0);
    if (face_alt) gfx_inverse(FACE_INV, 8);
    else vw_forget();           /* its tiles were in the same place */
}
#define PAGE (MM.p.vlines[0] + 440)        /* behind the pager's text */
uint8_t type_page(uint8_t who, uint8_t first) BANKED {
    uint8_t x, y, c, t = 0, fast = 0, *p = PAGE, end = vw_want ? vw_a : 17;        /* (small text below is there at once) */
    if (SKIP) { flush(); if (first) face_show(who, 2); return 0; }
    memcpy(p, scr[2], (end - 2) * 20);
    memset(scr[2], ' ', (end - 2) * 20);
    flush();
    if (first) face_show(who, 2);
    held = 0xFF;
    for (y = 2; y < end && !fast; y++) for (x = 0; x < 20; x++) {
        c = p[(uint16_t)(y - 2) * 20 + x];
        if (c == ' ') continue;
        set_bkg_tile_xy(x, y, c);
        if (!(t++ & 1)) { talk_pitch = npcs[who].pitch + ((c & 7) << 3); sfx(SFX_TALK); }
        wait_vbl_done();
        fast = pressed() & (J_A | J_B | J_START | J_SELECT | J_DOWN);
        if (fast) break;
    }
    memcpy(scr[2], p, (end - 2) * 20);
    flush();
    return fast;
}
/* does the next part of a talk still fit on this page? */
static uint8_t room_for(const char *p, uint8_t x, uint8_t y) {
    uint8_t i;
    while (*p && *p != '|') {
        for (i = 0; p[i] && p[i] != ' ' && p[i] != '|'; i++) ;
        if (x > 5 && x + i > 20) { x = 5; y++; }
        x += i; p += i;
        if (*p == ' ') { p++; x++; }
    }
    return y < 16;                                         /* (a free line above the keys) */
}
uint8_t person_say(uint8_t who, uint8_t row, const char *text, uint16_t price) BANKED {
    char name[20];
    const char *p = name, *q = text;                       /* first the name */
    uint8_t i, x, y, k, t = 0;
    strcpy(name, npcs[who].name); strcat(name, ": ");
    memset(scr[row], ' ', (17 - row) * 20);
    bar(17);                                               /* the bar stays while he talks: only the keys on it come and go */
    flush();
    face_show(who, row);
    wait_release();
    while (1) {
        uint8_t fast = SKIP;
        for (y = row; y < 17; y++) memset(scr[y] + 5, ' ', 15);
        bar(17);
        flush();
        for (x = 5, y = row; *p && (*p != '|' || room_for(p + 1, x + 1, y));) {
            if (*p == '|') { p++; x++; }
            for (i = 0; p[i] && p[i] != ' ' && p[i] != '|'; i++) ;             /* a word */
            if (x > 5 && x + i > 20) { x = 5; y++; }
            for (; i; i--) {
                putc_at(x, y, *p); set_bkg_tile_xy(x++, y, *p++);
                if (fast) continue;
                if (!(t++ & 1)) { talk_pitch = npcs[who].pitch + ((p[-1] & 7) << 3); sfx(SFX_TALK); }
                wait_vbl_done();
                if (pressed() & (J_A | J_B)) fast = 1;
            }
            if (*p == ' ') { p++; x++; }
            if (q && !*p) { p = q; q = 0; }
        }
        keys(17, *p ? "A:next" : price ? "A:buy  B:no" : "A:ok"); flush();
        while (1) {
            wait_vbl_done(); k = pressed();
            if ((k & J_A) && !*p && price && wallet_of(&sv) < price) { sfx(SFX_ERR); continue; }
            if (k & (J_A | J_B)) break;
        }
        sfx(SFX_MOVE);
        if (!*p || (k & J_B)) break;
        p++;
    }
    face_hide();
    wait_release();
    return !(k & J_B);
}
uint8_t keeper_say(uint8_t line, const char *ram, uint16_t price) BANKED { return person_say(NPC_ALFONS, 11, ram ? ram : kline[line], price); }
