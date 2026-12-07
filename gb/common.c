/* Shared screen, input and sound code (bank 0, non-banked). */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"

uint8_t scr[18][20];
#include "modemem.h"
void cls(void) { memset(scr, ' ', sizeof(scr)); }
void flush(void) { set_bkg_tiles(0, 0, 20, 18, &scr[0][0]); }
void put(uint8_t x, uint8_t y, const char *s, uint8_t inv) { while (*s && x < 20) scr[y][x++] = (uint8_t)(*s++) | inv; }
void putc_at(uint8_t x, uint8_t y, uint8_t c) { if (x < 20 && y < 18) scr[y][x] = c; }
void bar(uint8_t y) { for (uint8_t x = 0; x < 20; x++) scr[y][x] = ' ' | INV; }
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

static uint8_t prevk, rep;
uint8_t lastkey_raw;
uint8_t getkey(void) {
    wait_vbl_done();
    uint8_t k = joypad(), p = k & ~prevk, dirs = k & (J_UP | J_DOWN | J_LEFT | J_RIGHT);
    if (dirs) { if (p & dirs) rep = 18; else if (--rep == 0) { rep = 5; p |= dirs; } }
    prevk = k; lastkey_raw = k;
    return p;
}
void wait_release(void) { while (joypad()) wait_vbl_done(); prevk = 0; }

/* ------------------------------------------------------------ sound */
static const uint16_t sq[48] = {1046,1102,1155,1205,1253,1297,1339,1379,1417,1452,1486,1517,1547,1575,1602,1627,1650,1673,1694,1714,1732,1750,1767,1783,1797,1812,1825,1837,1849,1860,1871,1881,1890,1899,1907,1915,1923,1930,1936,1943,1949,1954,1959,1964,1969,1974,1978,1982};
static const uint16_t wv[48] = {1547,1575,1602,1627,1650,1673,1694,1714,1732,1750,1767,1783,1797,1812,1825,1837,1849,1860,1871,1881,1890,1899,1907,1915,1923,1930,1936,1943,1949,1954,1959,1964,1969,1974,1978,1982,1985,1989,1992,1995,1998,2001,2004,2006,2009,2011,2013,2015};

/* note names: index into tables (C3 = 1) */
#define C3 1
#define D3 3
#define E3 5
#define F3 6
#define G3 8
#define A3 10
#define B3 12
#define C4 13
#define D4 15
#define E4 17
#define F4 18
#define G4 20
#define A4 22
#define B4 24
#define C5 25
#define D5 27
#define E5 29
#define F5 30
#define G5 32
#define A5 34
#define B5 36
#define C6 37
#define D6 39
#define E6 41
#define F6 42
#define G6 44
#define R 0
#define END 0xFF

/* voice 0: square ch2 (melody); voice 1: wave ch3 (bass); voice 2: square ch1 (sfx melodies) */
static const uint8_t *vp[3];
static const uint8_t *vloop[3];
static uint8_t vcnt[3];
static uint8_t venv[3];
static uint8_t jbusy;
uint8_t duty0 = 0x80;     /* NR21 duty of the playing theme (not static: the tests read it) */

static const uint8_t j_clear_m[] = {G4,7, C5,7, E5,7, G5,7, C6,14, R,4, G5,6, C6,30, END};
static const uint8_t j_clear_b[] = {C3,14, G3,14, C4,14, R,4, G3,6, C3,30, END};
static const uint8_t j_world_m[] = {C5,6, E5,6, G5,6, C6,12, A5,6, F5,6, A5,6, C6,12, B5,6, G5,6, B5,6, D6,12, C6,10, E6,10, G6,40, END};
static const uint8_t j_world_b[] = {C3,24, F3,24, G3,24, C4,10, G3,10, C3,40, END};
static const uint8_t j_start_m[] = {C5,5, E5,5, G5,5, C6,20, END};
static const uint8_t j_start_b[] = {C3,15, C4,20, END};
static const uint8_t j_perf_m[] = {C6,4, E6,4, G6,4, E6,4, G6,16, END};
static const uint8_t j_perf_b[] = {R,36, END};
/* unlock: a quick click, then a bright rising chime */
static const uint8_t j_unlock_m[] = {G5,3, R,3, D5,4, G5,4, B5,4, D6,4, G6,18, END};
static const uint8_t j_unlock_b[] = {R,6, G4,8, D5,8, G5,22, END};
/* "let's go!": two quick pick-ups and a bright shout */
static const uint8_t j_go_m[] = {G5,4, C6,4, R,3, E6,5, G6,20, END};
static const uint8_t j_go_b[] = {C4,8, R,3, G3,5, C4,20, END};

static const uint8_t m_map_m[] = {
    E5,8, G5,8, A5,8, G5,8, E5,8, C5,8, D5,16,
    F5,8, A5,8, G5,8, F5,8, E5,8, D5,8, C5,16,
    E5,8, G5,8, C6,8, B5,8, A5,8, G5,8, E5,16,
    F5,8, D5,8, G5,8, B4,8, C5,24, R,8, END};
static const uint8_t m_map_b[] = {
    C3,16, G3,16, C3,16, G3,16, F3,16, C4,16, G3,16, G3,16,
    C3,16, G3,16, A3,16, E3,16, F3,16, G3,16, C3,24, R,8, END};
static const uint8_t m_world_m[] = {
    G4,6, C5,6, E5,6, G5,12, E5,6, F5,12, D5,12, R,6,
    A4,6, D5,6, F5,6, A5,12, G5,6, E5,12, C5,12, R,6, END};
static const uint8_t m_world_b[] = {
    C3,12, C4,12, G3,12, C4,12, A3,12, E3,12,
    F3,12, C4,12, D3,12, G3,12, C3,12, R,12, END};

static const uint8_t s_coin[] = {B5,4, E6,12, END};
static const uint8_t s_bling[] = {E6,2, 48,4, END};   /* B6 */
static const uint8_t s_reveal[] = {C6,3, E6,3, G6,3, END};
static const uint8_t s_magic[] = {C6,3, G5,3, E6,3, C6,3, G6,3, E6,3, G6,12, END};
static const uint8_t s_goal[] = {G5,4, C6,8, END};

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

extern const Song songs[];
void music(uint8_t id) {
    uint8_t save = _current_bank;
    CRITICAL {
        duty0 = 0x80;
        if (id == M_MAP) { start_voice(0, m_map_m, 1, 0x63); start_voice(1, m_map_b, 1, 0); }
        else if (id == M_WORLD) { start_voice(0, m_world_m, 1, 0x63); start_voice(1, m_world_b, 1, 0); }
        else {
            SWITCH_ROM(MUSIC_BANK);
            const Song *g = &songs[id == M_BOSS ? SONG_BOSS : id - M_LVL];
            start_voice(0, g->m, 1, g->env); start_voice(1, g->b, 1, 0); duty0 = g->duty;
            SWITCH_ROM(save);
        }
        jbusy = 0;
    }
}
void music_stop(void) {
    CRITICAL { vp[0] = 0; vp[1] = 0; trigger(0, 0); trigger(1, 0); jbusy = 0; }
}
void jingle(uint8_t id) {
    CRITICAL {
        const uint8_t *m, *b;
        switch (id) {
            case JG_CLEAR: m = j_clear_m; b = j_clear_b; break;
            case JG_WORLD: m = j_world_m; b = j_world_b; break;
            case JG_START: m = j_start_m; b = j_start_b; break;
            case JG_UNLOCK: m = j_unlock_m; b = j_unlock_b; break;
            case JG_GO: m = j_go_m; b = j_go_b; break;
            default: m = j_perf_m; b = j_perf_b; break;
        }
        start_voice(0, m, 0, 0xF2); start_voice(1, b, 0, 0);
        duty0 = 0x80; jbusy = 3;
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
        case SFX_BLING: CRITICAL { start_voice(2, s_bling, 0, 0xA1); } break;
    }
}

/* ------------------------------------------------------------ graphics loaders (data lives in bank 8) */
extern const uint8_t font1bpp[];
extern const uint8_t hero_tiles[];
#define GFXB 8
void gfx_font(uint8_t inv) NONBANKED {
    uint8_t buf[16], save = _current_bank;
    SWITCH_ROM(GFXB);
    for (uint8_t i = 0; i < 128; i++) {
        const uint8_t *g = font1bpp + (uint16_t)i * 8;
        for (uint8_t r = 0; r < 8; r++) { uint8_t v = inv ? ~g[r] : g[r]; buf[r * 2] = v; buf[r * 2 + 1] = v; }
        set_bkg_data(inv ? 128 + i : i, 1, buf);
    }
    SWITCH_ROM(save);
}
void gfx_hero(uint8_t n) NONBANKED {
    uint8_t save = _current_bank;
    SWITCH_ROM(GFXB);
    set_sprite_data(0, n, hero_tiles);
    SWITCH_ROM(save);
}
/* the "let's go" pose replaces the front-facing frame (tiles 0-3); its tiles follow the 24 walking ones */
void hero_pose(uint8_t on) NONBANKED {
    uint8_t save = _current_bank;
    SWITCH_ROM(GFXB);
    set_sprite_data(0, 4, hero_tiles + (on ? 24 * 16 : 0));
    SWITCH_ROM(save);
}

/* ------------------------------------------------------------ map mode: raster split + landmark pools */
#include "world_gfx.h"
extern const uint8_t base_sets[];
volatile uint8_t split_on;
static void lcd_isr(void) { if (split_on) LCDC_REG &= ~0x10; }
static void vbl_split(void) { if (split_on) LCDC_REG |= 0x10; }
void split_init(void) {
    CRITICAL {
        LYC_REG = 119; STAT_REG = 0x40;
        add_LCD(lcd_isr); add_VBL(vbl_split);
    }
    set_interrupts(VBL_IFLAG | LCD_IFLAG);
}
void split_set(uint8_t on) {
    split_on = on;
    if (!on) LCDC_REG &= ~0x10;
}
void gfx_base(uint8_t theme) NONBANKED {
    uint8_t save = _current_bank;
    SWITCH_ROM(9);
    set_sprite_data(128, N_BASE, base_sets + (uint16_t)theme * N_BASE * 16);
    SWITCH_ROM(save);
}
uint8_t pool_slot(uint8_t logical) {
    uint8_t hi_n = 256 - FREE0;
    return logical < hi_n ? FREE0 + logical : 24 + (logical - hi_n);
}
/* landmark tables are in LM_BANK with the pixels */
uint8_t lm_cell(uint8_t id, uint8_t k) NONBANKED {
    uint8_t save = _current_bank, v;
    SWITCH_ROM(LM_BANK);
    v = lm_cells[id][k];
    SWITCH_ROM(save);
    return v;
}
uint8_t lm_ntiles(uint8_t id) NONBANKED {
    uint8_t save = _current_bank, n;
    SWITCH_ROM(LM_BANK);
    n = lm_nt[id];
    SWITCH_ROM(save);
    return n;
}
/* load a landmark's tiles at logical slots base.. (see pool_slot) */
void lm_load_at(uint8_t id, uint8_t base) NONBANKED {
    uint8_t save = _current_bank, n, i;
    const uint8_t *px;
    SWITCH_ROM(LM_BANK);
    px = lm_px[id]; n = lm_nt[id];
    for (i = 0; i < n; i++) set_sprite_data(pool_slot(base + i), 1, px + (uint16_t)i * 16);
    SWITCH_ROM(save);
}
void gfx_pool(const uint8_t *px, uint8_t n, uint8_t pool) NONBANKED {
    uint8_t save = _current_bank;
    SWITCH_ROM(GFXB);
    /* set_sprite_data always addresses 0x8000-0x8FFF, i.e. the unsigned tile numbering the map uses */
    for (uint8_t i = 0; i < n; i++) set_sprite_data(pool_slot(pool * POOL + i), 1, px + (uint16_t)i * 16);
    SWITCH_ROM(save);
}

/* moved to bank 0 (callers' banks are full) */
/* the map HUD on the window layer (two lines under a border) */
void hud(const char *a0, const char *b) NONBANKED {
    uint8_t buf[60];
    char a[48]; uint8_t i;
    for (i = 0; i < 47 && a0[i]; i++) a[i] = a0[i];
    a[i] = 0;
    fit_title(a, 20);
    for (uint8_t c = 0; c < 20; c++) { buf[c] = MT_BORDER; buf[20 + c] = ' '; buf[40 + c] = ' '; }
    for (uint8_t c = 0; a[c] && c < 20; c++) buf[20 + c] = (uint8_t)a[c];
    for (uint8_t c = 0; b[c] && c < 20; c++) buf[40 + c] = (uint8_t)b[c];
    set_win_tiles(0, 0, 20, 3, buf);
}

/* a text page with a title and a footer. This wrapper is in bank 0, so the caller's bank is still mapped and its
   string literals can be copied to RAM before the pager (main.c) is called in its own bank */
void show_text_b(uint16_t id, const char *title, const char *footer) BANKED;
void show_text_id(uint16_t id, const char *title, const char *footer) {
    static char t[48], f[21];
    strncpy(t, title, 47); t[47] = 0;
    strncpy(f, footer, 20); f[20] = 0;
    show_text_b(id, t, f);
}
