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
uint8_t npc_left;
static const uint8_t *figure(uint8_t w) {
    uint8_t k = w;
    if (npc_left == 1 && w != NPC_ROAD) k = w - NPC_SB + 16;
    else if (npc_left == 2) k = w == NPC_SB ? 20 : 18;
    else if (npc_left == 3) k = w == NPC_SB ? 21 : 19;
    return npc_fig[k];
}
void npc_load(uint8_t w) BANKED { load(NPC_SLOT, 8, figure(w)); }
void npc_frame(uint8_t w, uint8_t f) BANKED { load(NPC_SLOT, 4, figure(w) + (f ? 64 : 0)); }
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
        if (p + l <= buf + 60) memcpy(buf + 60 - l - (cheat_on && p + l < buf + 60), r, l);       /* (the mark of cheat mode has the corner) */
    }
    set_win_tiles(0, 0, 20, 3, buf);
}
/* the panel over the map: up from the bottom lines (1) or back down (0) */
static void win_y(uint8_t y) { anim(); CRITICAL { WY_REG = y; LYC_REG = y - 1; } }
void win_slide(uint8_t up) BANKED {
    uint8_t y, i;
    /* the edges of black discs (world.c) would show through the panel: they wait below the screen */
    if (up) for (i = 12; i < 28; i++) if (shadow_OAM[i].y > WIN_TOP + 8) shadow_OAM[i].y += 100;
    if (up) { for (y = 118; y > WIN_TOP && !SKIP; y -= 4) win_y(y); win_y(WIN_TOP); }
    else { for (y = WIN_TOP; y < 120 && !SKIP; y += 4) win_y(y); hud_draw(); win_y(120); }      /* (the bottom lines again before it is there: its first lines would stand in their place) */
    if (!up) for (i = 12; i < 28; i++) if (shadow_OAM[i].y > 180) shadow_OAM[i].y -= 100;
}

void help_rises(void) BANKED {
    uint8_t y, i, b[20];
    if (SKIP) return;
    memset(b, MT_BORDER, 20);
    fill_win_rect(0, 1, 20, 17, ' '); set_win_tiles(0, 0, 20, 1, b);
    sfx(SFX_PAGE);
    for (y = 116; y > 2 && !SKIP; y -= 6) { for (i = 0; i < 40; i++) if (shadow_OAM[i].y > y + 8) shadow_OAM[i].y = 0; win_y(y); }
}

static void bob(uint8_t f) { for (uint8_t k = 0; k < 4; k++) set_sprite_tile(4 + k, !f ? NPC_SLOT + k : talk_tight ? talk_slot[16 + k] : NPC_SLOT + 4 + k); }
static uint8_t chatn;
static uint8_t held;
static uint8_t pressed(void) {      /* newly pressed buttons */
    uint8_t k = key_down(), n = k & ~held;
    held = k; return n;
}
/* One house panel, up to 15 characters per line. The dog cycles through his
   barks. Claude's activity is random but never repeats immediately. */
static void home_line(char *line, uint8_t w, uint8_t kind) {
    static const char *const barks[] = {
        "Woof^p = woof\376(mod p)", "Woof = woof.", "Arf^(p-1) = 1\376if p does not\376| arf.",
        "Bark + 0 =\376bark.", "2^5 - 2 = 30\376= 5 * 6\376Woof!", "p | bark^p\376- bark",
        "Arf -> arf!", "3^10 = 1\376(mod 11)\376Yip!", "Grrr... p\376prime...\376Grrr...",
        "Woof <-> woof.", "Ruff^13 = ruff\376(mod 13)", "2^7 - 2 = 7\376* 18\376Arf!"
    };
    static const char *const doing[] = {"Clauding", "Combobu-\376lating", "Discombobu-\376lating", "Recombobu-\376lating", "Pondering", "Cogitating", "Percolating", "Noodling", "Ruminating", "Schlepping", "Moseying", "Vibing", "Marinating", "Simmering", "Spelunking", "Finagling", "Reticulating", "Puttering", "Musing", "Mulling", "Conjuring", "Herding", "Honking", "Hustling", "Incubating", "Manifesting", "Shimmying", "Smooshing", "Transmuting", "Unfurling", "Wibbling", "Whirring", "Wizarding", "Booping", "Brewing", "Churning", "Tinkering", "Galloping", "Forging", "Deciphering"};
    static uint8_t bark, last;
    uint8_t n;
    strcpy(line, npcs[w].name); strcat(line, ":\376");
    if (kind == TALK_COINS) strcat(line, "I dug up\376" "20 coins. Woof!");
    else if (w == NPC_DOG) {
        strcat(line, barks[bark]);
        if (++bark == sizeof(barks) / sizeof(barks[0])) bark = 0;
    } else {
        n = DIV_REG % (sizeof(doing) / sizeof(doing[0]) - 1);
        if (n >= last) n++;
        last = n;
        strcat(line, doing[n]);
        strcat(line, "...");
    }
}
/* kind: TALK_HINT or one of the four texts. An offer (a last page that asks) is answered with A (returns 1) or B (0) */
uint8_t npc_talk(uint8_t w, uint8_t kind) BANKED {
    uint8_t buf[PANEL_ROWS * 20], x, y, i, t = 0, skip = 0, ask = w == NPC_SB && kind == TALK_OFFER, line[SAY_MAX];
    const uint8_t *p;
    uint8_t home = kind == TALK_HOME || kind == TALK_COINS, slot = home ? HOME_FACE : FACE_SLOT;
    if (home) {
        home_line((char *)line, w, kind);
        p = line;
    } else if (w == NPC_SB ? kind != TALK_THANKS : w == NPC_GREGOR && kind != TALK_ROAD) {        /* a saying, then what matters now */
        i = saying(line, w == NPC_GREGOR);
        if (kind && kind != TALK_HINT) { line[i] = 255; strcpy((char *)line + i + 1, (const char *)npcs[w].say[kind]); }
        p = line;
    } else {
        if (kind == TALK_HINT) { if (chatn > 2) chatn = 0; kind = chatn++; }
        p = kind == TALK_ROAD ? gregor_road : npcs[w].say[kind];
        if (!p) p = npcs[w].say[0];
    }
#define MORE (*p)
    if (!talk_tight) load(slot, 16, npc_face[w]);
    memset(buf, ' ', sizeof(buf)); memset(buf, MT_BORDER, 20);
    for (y = 0; y < 4; y++) for (x = 0; x < 4; x++) if (!talk_tight) buf[(uint16_t)(y + 2) * 20 + x] = slot + y * 4 + x;
    if (ask) {                                             /* what one has, below the portrait */
        uint16_t c = wallet_of(&sv), d = 1000; uint8_t *q = buf + 140;
        *q++ = C_COIN;
        for (; d; d /= 10) if (c >= d || d == 1) *q++ = '0' + c / d % 10;
    }
    set_win_tiles(0, 0, 20, PANEL_ROWS, buf);
    sfx(!home ? SFX_PAGE : kind == TALK_COINS ? SFX_COIN : w == NPC_DOG ? SFX_BARK : SFX_BLING);
    calm();
    win_slide(1);
    if (talk_tight) {
        for (i = 0; i < 20; i++) {
            far_copy(buf, i < 16 ? npc_face[w] + i * 16 : figure(w) + (i - 12) * 16, 16, NPC_BANK);
            set_sprite_data(talk_slot[i], 1, buf);
        }
        for (i = 0; i < 16; i++) set_win_tile_xy(i & 3, 2 + (i >> 2), talk_slot[i]);
    }
    held = 0xFF;
    while (1) {
        /* a page, letter by letter; a button shows the rest of it at once */
        uint8_t fast = SKIP;
        calm();
        fill_win_rect(5, 2, 15, 6, ' ');
        for (x = 5, y = 2; *p && *p != 255; p++) {
            if (*p == 254) { x = 5; y++; continue; }
            set_win_tile_xy(x++, y, *p);
            if (fast || *p == ' ') continue;
            if (!(t & 1)) { talk_pitch = npcs[w].pitch + ((*p & 7) << 3); sfx(SFX_TALK); }
            for (i = *p == '.' || *p == '?' ? 6 : 1; i && !fast; i--) {
                uint8_t k;
                wait_vbl_done();
                k = pressed(); if (k & J_B) skip = 1; if (k & (J_A | J_START | J_B)) fast = 1;
            }
            t++;
            if (!home) bob((t >> 2) & 1);
        }
        if (!home) bob(0);
        if (skip && !ask) break;
        {
            uint8_t row[15];
            const char *s = MORE ? "A:next" : ask ? "A:pay  B:no" : "A:ok";
            memset(row, ' ', 15);
            put_keys(row + (MORE ? 10 : ask ? 6 : 12), row + 15, s, 0);
            set_win_tiles(5, 7, 15, 1, row);
        }
        while (1) {
            wait_vbl_done(); t++; if (!home) bob((t >> 5) & 1); i = pressed();
            if ((i & (J_A | J_START)) && !MORE && ask && wallet_of(&sv) < SB_PRICE) { sfx(SFX_ERR); continue; }
            if (i & (J_A | J_START | J_B)) break;
        }
        sfx(SFX_MOVE);
        if ((i & J_B) || !MORE) break;
        p++;
    }
    calm();
    win_slide(0);
    wait_release();
    return !(i & J_B) && !MORE;
}

void help_b(uint8_t li) BANKED;                         /* main.c */
void world_help(uint8_t w, uint8_t k) BANKED {
    narrate(w);
    if (show_text_id(worlds[w].intro, worlds[w].name, k ? "A:more  B:back" : "A:back") == 2 && k) { sfx(SFX_PAGE); help_b(worlds[w].first + k - 1); }
}

/* ---- Alfons, the shopkeeper. '|': the next page (15 letters, 5 lines) */
static const char *const kline[] = {
    "Welcome. You have surely heard of me.|I sell tactics. The best there are, of course.|What do you want to buy?",
    "Back again? A wise decision.|What do you want to buy?",
    "You own all my tactics now. My talent is not for sale.",
    "You already bought this one.",
    "exfalso.|From False follows everything. Used well, it is elegant.",
    "norm_num.|It calculates almost as fast as I do.",
    "repeat rw.|A shortcut. Very busy people like me need such things.",
    "ring.|I would not multiply out by hand either.",
    "exact?|It finds the theorem you need. I know them all by heart.",
    "apply?|When you have no idea what to do. I cannot imagine it.",
    "claude. Now we're talking.|Go let it dance and sparkle!",
    "assumption.|The answer was there all along. I saw it at once, of course.",
    "contradiction.|If two facts clash, you win. I like to win.",
    "obtain.|It opens everything. Nothing stays hidden now.|From me it never did.",
    "rwa.|A bit of an upgrade for rw.",
    "simp_all.|It looks at everything at once.|Like me.",
    "clear.|What you do not need can go.",
    "intros.|Everybody comes in at once. I prefer to enter alone.",
    "Now simp knows more about * and \x0d.|Not as much as I do, but more than you.",
    "Now simp knows its way around divisors.|You are welcome.",
    /* what he says about each one while it is not for sale */
    "That one leads into the absurd. Only few come back.",
    "Numbers are afraid of it. More I will not say.",
    "You can do without it. It only takes you longer.",
    "No, it is not jewellery. Ask again later.",
    "It finds what you are looking for.|But what are you looking for?",
    "It is for people without a plan. I never needed it.",
    "Ah. My old partner. We did great things together.",
    "Sometimes the answer is in front of you. I always see it.",
    "Not everything can be true at once.",
    "There is more inside than you think. That is true of me as well.",
    "One letter more, one step less.|You will understand it one day.",
    "simp looks at one thing. This one looks at all of them. Later.",
    "It makes things disappear.|Only what you do not need.",
    "They all wait at the door. Soon you can let them in together.",
    "simp is a good student. I could teach it a little more. Later.",
    "Even a good student can learn more. From me, of course.",
    "That? Let's not talk about it.",
    /* claude, for whoever has all levels at 100% and not enough coins */
    "claude? That is 666 coins.|Since you can't afford it, I'm offering a discount.|All the coins you have. Deal?",
    "claude? That is 666 coins.|Since you can't afford it, I'm offering a discount.|It's free. Tell no one. Deal?"
};
#define PAGE (MM.p.vlines[0] + 440)        /* behind the pager's text */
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
                if (pressed() & (J_A | J_START | J_B)) fast = 1;
            }
            if (*p == ' ') { p++; x++; }
            if (q && !*p) { p = q; q = 0; }
        }
        keys(17, *p ? "A:next" : price == FREE ? "A:yes  B:no" : price ? "A:buy  B:no" : "A:ok"); flush();
        while (1) {
            wait_vbl_done(); k = pressed();
            if ((k & (J_A | J_START)) && !*p && price && price != FREE && wallet_of(&sv) < price) { sfx(SFX_ERR); continue; }
            if (k & (J_A | J_START | J_B)) break;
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
