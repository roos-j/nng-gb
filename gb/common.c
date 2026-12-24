/* Shared screen, input and sound code (bank 0, non-banked). */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"

uint8_t scr[18][20];
#include "modemem.h"
extern uint8_t vw_want;
void cls(void) { memset(scr, ' ', sizeof(scr)); vw_want = 0; }
/* copy text, drawing the buttons as icons: "A:" "B:" as a round button, "SEL:" "SELECT:" "START:" as a pill */
uint8_t *put_keys(uint8_t *d, uint8_t *end, const char *s, uint8_t inv) {
    while (*s && d < end) {
        uint8_t c = *s++;
        if (*s == ':') { if (c == 'A') { c = K_A; s++; } else if (c == 'B') { c = K_B; s++; } }
        else if (c == 'S' && (s[2] == ':' || s[4] == ':' || s[5] == ':') && (*s == 'E' || *s == 'T')) {
            *d++ = K_S | inv; c = *s == 'E' ? K_E : K_T;
            while (*s++ != ':') ;
            if (d == end) break;
        }
        *d++ = c | inv;
    }
    return d;
}
void put(uint8_t x, uint8_t y, const char *s, uint8_t inv) { put_keys(&scr[y][x], &scr[y][20], s, inv); }
void putc_at(uint8_t x, uint8_t y, uint8_t c) { if (x < 20 && y < 18) scr[y][x] = c; }
void bar(uint8_t y) { memset(scr[y], ' ' | INV, 20); }
/* a footer line: what the buttons do */
void keys(uint8_t y, const char *s) { bar(y); put(1, y, s, INV); }
void hline(uint8_t y) { for (uint8_t x = 0; x < 20; x++) scr[y][x] = C_HLINE; }
void put_num(uint8_t x, uint8_t y, uint16_t n, uint8_t inv) {
    char b[6]; uint8_t i = 5; b[5] = 0;
    do { b[--i] = '0' + n % 10; n /= 10; } while (n && i);
    put(x, y, b + i, inv);
}
void fit_title(char *s, uint8_t w) BANKED;
/* the title is abbreviated to fit (house.c: fit_title) */
void header(const char *a) {
    char buf[48]; uint8_t i;
    for (i = 0; i < 47 && a[i]; i++) buf[i] = a[i];
    buf[i] = 0;
    fit_title(buf, 19);
    bar(0); put(1, 0, buf, INV);
}

/* The buttons are read on every screen refresh (snd_isr), and presses are kept until getkey asks for them: a quick tap
   while a screen is being drawn is not lost. */
static volatile uint8_t joy_now, joy_new;
static uint8_t rep;
uint8_t lastkey_raw;
uint8_t getkey(void) {
    uint8_t k, p, dirs;
    wait_vbl_done();
    CRITICAL { k = joy_now; p = joy_new; joy_new = 0; }
    dirs = k & (J_UP | J_DOWN | J_LEFT | J_RIGHT);
    if (dirs) { if (p & dirs) rep = 18; else if (--rep == 0) { rep = 5; p |= dirs; } }
    lastkey_raw = k;
    return p;
}
uint8_t key_down(void) { return joy_now; }
void wait_release(void) { while (joy_now) wait_vbl_done(); joy_new = 0; }

/* ------------------------------------------------------------ sound */
static const uint16_t sq[48] = {1046,1102,1155,1205,1253,1297,1339,1379,1417,1452,1486,1517,1547,1575,1602,1627,1650,1673,1694,1714,1732,1750,1767,1783,1797,1812,1825,1837,1849,1860,1871,1881,1890,1899,1907,1915,1923,1930,1936,1943,1949,1954,1959,1964,1969,1974,1978,1982};
static const uint16_t wv[48] = {1547,1575,1602,1627,1650,1673,1694,1714,1732,1750,1767,1783,1797,1812,1825,1837,1849,1860,1871,1881,1890,1899,1907,1915,1923,1930,1936,1943,1949,1954,1959,1964,1969,1974,1978,1982,1985,1989,1992,1995,1998,2001,2004,2006,2009,2011,2013,2015};

/* voice 0: square ch2 (melody); voice 1: wave ch3 (bass); voice 2: square ch1 (sfx melodies) */
static const uint8_t *vp[3];
static const uint8_t *vloop[3];
static uint8_t vcnt[3];
static uint8_t venv[3];
static uint8_t jbusy;
uint8_t duty0 = 0x80;     /* NR21 duty of the playing theme (not static: the tests read it) */

extern const uint8_t s_coin[], s_bling[], s_reveal[], s_magic[], s_goal[];    /* jingles.c (MUSIC_BANK) */
#define END 0xFF
static void trigger(uint8_t v, uint8_t n) {
    if (v == 0) {
        if (!n) { NR22_REG = 0; NR24_REG = 0x80; return; }
        NR21_REG = duty0; NR22_REG = venv[0];
        NR23_REG = (uint8_t)sq[n - 1]; NR24_REG = 0x80 | (uint8_t)(sq[n - 1] >> 8);
    } else if (v == 1) {
        if (!n) { NR30_REG = 0; return; }
        NR30_REG = 0x80; NR32_REG = 0x40;
        NR33_REG = (uint8_t)wv[n - 1]; NR34_REG = 0x80 | (uint8_t)(wv[n - 1] >> 8);
    } else {
        if (!n) { NR12_REG = 0; NR14_REG = 0x80; return; }
        NR10_REG = 0; NR11_REG = 0x80; NR12_REG = venv[2];
        NR13_REG = (uint8_t)sq[n - 1]; NR14_REG = 0x80 | (uint8_t)(sq[n - 1] >> 8);
    }
}
static void start_voice(uint8_t v, const uint8_t *p, uint8_t loop, uint8_t env) {
    vp[v] = p; vloop[v] = loop ? p : 0; venv[v] = env; vcnt[v] = 1;
}
static void snd_isr(void) {
    {
        uint8_t k = joypad();
        joy_new |= k & ~joy_now; joy_now = k;
    }
    /* the themes are in MUSIC_BANK; jingles and effects are in bank 0, readable either way.
       SWITCH_ROM writes _current_bank before the MBC, so restoring it here is always right */
    uint8_t save = _current_bank;
    SWITCH_ROM(MUSIC_BANK);
    for (uint8_t v = 0; v < 3; v++) {
        if (!vp[v]) continue;
        if (--vcnt[v]) continue;
        if (*vp[v] == END) {
            if (vloop[v]) vp[v] = vloop[v];
            else { vp[v] = 0; trigger(v, 0); if (v < 2) jbusy &= ~(1 << v); continue; }
        }
        trigger(v, vp[v][0]);
        vcnt[v] = vp[v][1];
        vp[v] += 2;
    }
    SWITCH_ROM(save);
}

void snd_init(void) {
    static const uint8_t wave[16] = {0x01,0x23,0x45,0x67,0x89,0xAB,0xCD,0xEF,0xFE,0xDC,0xBA,0x98,0x76,0x54,0x32,0x10};
    NR52_REG = 0x80; NR50_REG = 0x77; NR51_REG = 0xFF;
    NR30_REG = 0;
    for (uint8_t i = 0; i < 16; i++) ((volatile uint8_t *)0xFF30)[i] = wave[i];
    CRITICAL { add_VBL(snd_isr); }
}

uint8_t jingle_busy(void) { return jbusy; }

extern const Song songs[], themes[];
extern const uint8_t *const jingles[][2];
/* themes loop, jingles play once; the tables are in MUSIC_BANK */
static void start_song(const uint8_t *m, const uint8_t *b, uint8_t loop, uint8_t env, uint8_t duty) {
    start_voice(0, m, loop, env); start_voice(1, b, loop, 0);
    duty0 = duty; jbusy = loop ? 0 : 3;
}
void music(uint8_t id) {
    uint8_t save = _current_bank;
    CRITICAL {
        SWITCH_ROM(MUSIC_BANK);
        const Song *g = id < 2 ? &themes[id] : &songs[id == M_BOSS ? SONG_BOSS : id - M_LVL];
        start_song(g->m, g->b, 1, g->env, g->duty);
        SWITCH_ROM(save);
    }
}
void music_stop(void) {
    CRITICAL { vp[0] = 0; vp[1] = 0; trigger(0, 0); trigger(1, 0); jbusy = 0; }
}
void jingle(uint8_t id) {
    uint8_t save = _current_bank;
    CRITICAL {
        SWITCH_ROM(MUSIC_BANK);
        start_song(jingles[id][0], jingles[id][1], 0, 0xF2, 0x80);
        SWITCH_ROM(save);
    }
}

static void ch1(uint8_t sweep, uint8_t env, uint16_t f) {
    CRITICAL { vp[2] = 0; }
    NR10_REG = sweep; NR11_REG = 0x80; NR12_REG = env;
    NR13_REG = (uint8_t)f; NR14_REG = 0x80 | (uint8_t)(f >> 8);
}
static void noise(uint8_t env, uint8_t poly, uint8_t len) {
    NR41_REG = len; NR42_REG = env; NR43_REG = poly; NR44_REG = 0xC0;
}
uint16_t talk_pitch;
void sfx(uint8_t id) {
    switch (id) {
        case SFX_MOVE: ch1(0x00, 0x51, 1950); break;
        case SFX_OK: ch1(0x15, 0xA2, 1750); break;
        case SFX_ERR: ch1(0x00, 0x93, 1180); noise(0x92, 0x6E, 0x20); break;
        case SFX_BACK: ch1(0x1D, 0x62, 1800); break;
        case SFX_STEP: noise(0x41, 0x31, 0x3A); break;
        case SFX_GOAL: CRITICAL { start_voice(2, s_goal, 0, 0xC3); } break;
        case SFX_UNDO: ch1(0x2E, 0x93, 1900); break;
        case SFX_COIN: CRITICAL { start_voice(2, s_coin, 0, 0xB2); } break;
        case SFX_REVEAL: CRITICAL { start_voice(2, s_reveal, 0, 0x82); } break;
        case SFX_ENTER: ch1(0x17, 0xF3, 1400); break;
        case SFX_PAGE: noise(0x31, 0x21, 0x38); break;
        case SFX_TYPE: ch1(0x00, 0x41, 1980); break;
        case SFX_MAGIC: CRITICAL { start_voice(2, s_magic, 0, 0xC2); } break;
        case SFX_TALK: ch1(0x00, 0x41, talk_pitch); break;
        case SFX_BARK: ch1(0x2C, 0xB1, 1450); noise(0x71, 0x52, 0x3A); break;
        case SFX_WIND: noise(0x53, 0x55, 0x30); break;
        case SFX_BLING: CRITICAL { start_voice(2, s_bling, 0, 0xA1); } break;
    }
}

/* ------------------------------------------------------------ graphics loaders (data lives in bank 8) */
extern const uint8_t font1bpp[];
extern const uint8_t border_tiles[];
extern const uint8_t hero_tiles[];
#define GFXB 8
/* ------------------------------------------------------------ map mode: raster split + landmark pools */
#include "mapgfx.h"
volatile uint8_t split_on;
/* Raster effects, one at a time. On maps the bottom three rows (the window) use the font tiles instead of the map
   tiles. In text mode, rows vw_a .. vw_a+vw_n-1 can show the proportional text drawn by view.c: its bitmap is in the
   120 tiles at 0x8000, the first six rows in bit plane 0 and the next six in plane 1, picked with the palette. */
volatile uint8_t vw_on;            /* 0 off, 1 shown, 2 blank (while a screen is being changed) */
uint8_t vw_want, vw_a = 1, vw_n = 12;
static uint8_t vstage;
volatile uint8_t map_scx, map_scy;  /* the maps' scroll position, taken over between two pictures (never in the middle of one) */
#define HBL while (STAT_REG & 3)
static void lcd_isr(void) {
    if (split_on) { HBL; LCDC_REG &= ~0x10; return; }
    if (!vw_on) return;
    HBL;
    if (!vstage) {
        LCDC_REG |= 0x10; BGP_REG = vw_on == 1 ? 0xCC : 0;
        LYC_REG = vw_a * 8 + (vw_n > 6 ? 47 : vw_n * 8 - 1);
        vstage = vw_n > 6 ? 1 : 2;
    } else if (vstage == 1) {
        BGP_REG = vw_on == 1 ? 0xF0 : 0;
        LYC_REG = (vw_a + vw_n) * 8 - 1; vstage = 2;
    } else { LCDC_REG &= ~0x10; BGP_REG = 0xE4; }
}
static void vbl_split(void) {
    if (split_on) { LCDC_REG |= 0x10; SCX_REG = map_scx; SCY_REG = map_scy; }
    else if (vw_on) { LCDC_REG &= ~0x10; BGP_REG = 0xE4; vstage = 0; LYC_REG = vw_a * 8 - 1; }
}
void split_init(void) {
    CRITICAL {
        LYC_REG = 119; STAT_REG = 0x40;
        add_LCD(lcd_isr); add_VBL(vbl_split);
    }
    set_interrupts(VBL_IFLAG | LCD_IFLAG);
}
void split_set(uint8_t on) {
    CRITICAL { vw_on = 0; vw_want = 0; split_on = on; LYC_REG = 119; }
    if (!on) LCDC_REG &= ~0x10;
}
/* the whole text screen. When proportional text appears or goes away its rows stay blank until the new screen is
   complete, so half-changed screens never show */
static void vw_arm(uint8_t v) { CRITICAL { vw_on = v; vstage = 0; LYC_REG = vw_a * 8 - 1; } }
void flush(void) {
    uint8_t w = vw_want;
    if (w != vw_on) { vw_arm(2); wait_vbl_done(); }
    set_bkg_tiles(0, 0, 20, 18, &scr[0][0]);
    if (w != vw_on) { wait_vbl_done(); vw_arm(w); }
}
/* or a 8 x 8 glyph, shifted already, into two neighbouring 8-byte columns: dst |= src, 16 bytes */
static void vw_or(uint8_t *dst, const uint8_t *src) NAKED {
    dst; src;
__asm
    ld h, d
    ld l, e
    .rept 16
    ld a, (bc)
    inc bc
    or a, (hl)
    ld (hl+), a
    .endm
    ret
__endasm;
}
/* draw n glyphs at the given x positions into the line buffer (8 bytes per column) */
void vw_glyphs(const uint8_t *c, const uint8_t *x, uint8_t n, uint8_t *line) NONBANKED {
    uint8_t save = _current_bank;
    SWITCH_ROM(VW_BANK);
    while (n--) {
        uint8_t xx = *x++;
        vw_or(line + (xx & 0xF8), (const uint8_t *)(0x4000 + ((uint16_t)(xx & 7) << 11) + ((uint16_t)(*c++ & 0x7F) << 4)));
    }
    SWITCH_ROM(save);
}
/* copy from any ROM bank */
void far_copy(void *dst, const void *src, uint16_t n, uint8_t bank) NONBANKED {
    uint8_t save = _current_bank;
    SWITCH_ROM(bank); memcpy(dst, src, n); SWITCH_ROM(save);
}
/* ------------------------------------------------------------ map tiles (see gfx_maps.py): loaded line by line */
MapGfx mg;                /* the current map */
static void mg_tile(const uint8_t *e) {
    uint8_t s = e[0];
    const uint8_t *t = mg.tiles + ((uint16_t)(e[2] | (uint16_t)e[3] << 8) << 4);
    SWITCH_ROM(mg.tbank); set_sprite_data(s, 1, t); SWITCH_ROM(mg.bank);
}
/* load up to max of the tiles that line l brings in when it is reached forward (up = 0) or backward (up = 1), starting
   with number from; returns how many are left */
uint8_t mg_line(uint8_t l, uint8_t up, uint8_t from, uint8_t max) NONBANKED {
    uint8_t save = _current_bank, n;
    const uint16_t *o; const uint8_t *e;
    SWITCH_ROM(mg.bank);
    o = (up ? mg.eo : mg.ao) + l; e = up ? mg.e : mg.a;
    e += (o[0] + from) << 2; n = (uint8_t)(o[1] - o[0]) - from;
    for (; n && max; n--, max--, e += 4) mg_tile(e);
    SWITCH_ROM(save);
    return n;
}
/* load everything that lines lo..hi show */
void mg_full(uint8_t lo, uint8_t hi) NONBANKED {
    uint8_t save = _current_bank, l, n;
    const uint8_t *e;
    SWITCH_ROM(mg.bank);
    e = mg.a;
    for (l = 0; l <= hi; l++) for (n = (uint8_t)(mg.ao[l + 1] - mg.ao[l]); n; n--, e += 4) if (l >= lo || e[1] >= lo) mg_tile(e);
    SWITCH_ROM(save);
}

/* moved to bank 0 (callers' banks are full) */
/* the bottom of the maps: two lines under a fine double rule; a and b may be the caller's literals. A title that is too
   long is abbreviated; '\t': the rest is flush right */
void hud_draw(void) BANKED;          /* npc.c */
void hud(const char *a, const char *b) NONBANKED {
    strncpy(HUD_TXT(0), a, 47); strncpy(HUD_TXT(1), b, 47);
    hud_draw();
}

/* a text page with a title and a footer. This wrapper is in bank 0, so the caller's bank is still mapped and its
   string literals can be copied to RAM before the pager (main.c) is called in its own bank */
uint8_t narrator = 255, narr_line, wrap_in;      /* wrap_in: lines above this row leave room for the portrait */
void show_text_b(uint16_t id, const char *title, const char *footer) BANKED;
void show_text_id(uint16_t id, const char *title, const char *footer) {
    static char t[48], f[21];
    strncpy(t, title, 47); t[47] = 0;
    strncpy(f, footer, 20); f[20] = 0;
    show_text_b(id, t, f);
}
