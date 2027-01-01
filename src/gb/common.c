/* Shared screen, input and sound code (bank 0, non-banked). */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"

uint8_t scr[18][20];
uint8_t opts;                     /* the settings, OPT_* (kept in cartridge RAM: menu.c) */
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
static void row_of(uint8_t y, uint8_t c) { memset(scr[y], c, 20); }
void bar(uint8_t y) { row_of(y, ' ' | INV); }
/* a footer line: what the buttons do */
void keys(uint8_t y, const char *s) { bar(y); put(1, y, s, INV); }
void hline(uint8_t y) { row_of(y, C_HLINE); }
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
/* One button at a time, the arrows first; what was pressed together with it comes with the next call. (LEFT and A at once in the library opened
   the old list's line in the new list.) */
uint8_t getkey(void) {
    uint8_t k, p, dirs;
    wait_vbl_done();
    CRITICAL { k = joy_now; p = joy_new; p &= -p; joy_new ^= p; }
    if (opts & OPT_HURRY) opts &= ~OPT_HURRY;          /* (written only then: the tests set opts from outside) */
    dirs = k & (J_UP | J_DOWN | J_LEFT | J_RIGHT);
    if (dirs) { if (p & dirs) rep = 18; else if (--rep == 0) { rep = 5; if (!p) p = dirs & -dirs; } }
    lastkey_raw = k;
    return p;
}
uint8_t key_down(void) { return joy_now; }
void calm(void) { joy_new = 0; if (opts & OPT_HURRY) opts &= ~OPT_HURRY; }
void wait_release(void) { while (joy_now) wait_vbl_done(); calm(); }

/* ------------------------------------------------------------ sound: player.c, in MUSIC_BANK */
void snd_tick(void); void p_music(uint8_t id); void p_jingle(uint8_t id); void p_sfx(uint8_t id); void p_init(void); uint8_t p_busy(void);
uint16_t talk_pitch;
volatile uint8_t snd_lock;             /* the player is at work */
extern volatile uint8_t split_on; static void vbl_split(void);
static void snd_isr(void) {
    {
        uint8_t k = joypad();
        joy_new |= k & ~joy_now; joy_now = k;
    }
    if (split_on == 3) vbl_split();      /* a level begins, and its music: the tick takes so long that the picture's first lines would be over */
    /* SWITCH_ROM writes _current_bank before the MBC, so restoring it here is always right */
    if (snd_lock) return;
    snd_lock = 1;
    enable_interrupts();          /* a busy tick lasts longer than the blank: the raster interrupt must not wait for it */
    uint8_t save = _current_bank;
    SWITCH_ROM(MUSIC_BANK);
    snd_tick();
    SWITCH_ROM(save);
    snd_lock = 0;
}
static void in_bank(void (*f)(uint8_t), uint8_t id) {
    uint8_t save = _current_bank;
    snd_lock = 1;                 /* keeps the tick out, but not the raster interrupt */
    SWITCH_ROM(MUSIC_BANK); f(id); SWITCH_ROM(save);
    snd_lock = 0;
}
void music(uint8_t id) { in_bank(p_music, id); }         /* goes on if it is playing already */
void jingle(uint8_t id) { in_bank(p_jingle, id); }       /* once; then the song that was playing, or that music() has asked for since */
void sfx(uint8_t id) { in_bank(p_sfx, id); }
/* waiting for an animation, unless the player has switched them off or presses A */
uint8_t hurry(void) { if (joy_new & J_A) { CRITICAL { joy_new &= ~J_A; } opts |= OPT_HURRY; } return SKIP; }
void anim(void) { wait_vbl_done(); hurry(); }
void pause_for(uint8_t n) { while (n-- && !SKIP) anim(); }
uint8_t jingle_busy(void) {
    uint8_t save = _current_bank, r;
    SWITCH_ROM(MUSIC_BANK); r = p_busy(); SWITCH_ROM(save);
    return r;
}
void snd_init(void) {
    in_bank((void (*)(uint8_t))p_init, 0);
    CRITICAL { TMA_REG = 256 - 69; TAC_REG = 0; add_VBL(snd_isr); add_TIM(snd_isr); }
}
/* the screen off for a big change; meanwhile the timer (4096 Hz / 69) keeps the music going in place of the screen refresh */
/* (a long tick of the music would last through the whole blank, which DISPLAY_OFF waits for: it is left out once) */
void lcd_off(void) { snd_lock = 1; DISPLAY_OFF; snd_lock = 0; TIMA_REG = 256 - 69; TAC_REG = 4; IF_REG &= ~TIM_IFLAG; IE_REG |= TIM_IFLAG; }
void lcd_on(void) { IE_REG &= ~TIM_IFLAG; TAC_REG = 0; DISPLAY_ON; }

/* ------------------------------------------------------------ graphics loaders (data lives in bank 8) */
extern const uint8_t font1bpp[];
extern const uint8_t border_tiles[];
extern const uint8_t hero_tiles[];
#define GFXB 8
/* ------------------------------------------------------------ map mode: raster split + landmark pools */
#include "mapgfx.h"
volatile uint8_t split_on;
/* What the interrupts share with the program: an address is written in two halves, so it is only ever changed in CRITICAL (an interrupt between them would take
   its table from anywhere, and LCDC from there: the display off, for good). Who changes the kind of table also drops a raster interrupt that is still waiting: it
   would go on in the old one. gb_race.py sets interrupts to exactly these places. */
/* Raster effects, one at a time (split_on, vw_next). On maps (1) the bottom three rows (the window) use the font tiles instead of the map
   tiles. The title screen (2) has strips that scroll on their own.
   3 is the same with BGP in the place of SCX: how a level's first screen comes in (rows.c). In text mode, rows vw_a .. vw_a+vw_n-1 can show the proportional text drawn by
   view.c, whose bitmap is at 0x8000, and any row can be inverted (vw_tab). */
volatile uint8_t vw_on;
uint8_t vw_want, vw_a = 1, vw_n = 12;      /* the region of the screen being made; vw_want: 1 one shade, 2 two */
uint8_t vw_tab[2][VR_LEN];
uint8_t *volatile vw_next; uint8_t *volatile vw_cur;
uint8_t *volatile title_tab;
static uint8_t *tp;                 /* the next change on this picture */
volatile uint8_t map_wx = 7;        /* where the window begins above the bottom lines: the menu over the map (menu.c) */
volatile uint8_t map_scx, map_scy;  /* the maps' scroll position, taken over between two pictures (never in the middle of one) */
#define HBL while (STAT_REG & 3)
const uint8_t vr_bgp[6] = {0xE4, 0x1B, 0, 0xCC, 0xF0, 0xF8};
static void lcd_isr(void) {
    if (split_on == 1) { HBL; LCDC_REG &= ~0x10; WX_REG = 7; return; }
    if (split_on) {
        uint8_t y = tp[1], x = tp[2], l = tp[3];
        HBL; SCY_REG = y; LCDC_REG = l;
        if (split_on == 3) BGP_REG = x; else SCX_REG = x;
        tp += 4;
    } else {
        uint8_t c, l;
        if (!vw_cur) return;                /* (a table that has only just been made begins with the next picture) */
        c = tp[1]; l = LCDC_REG & ~0x10;
        if (c >= VR_PLANE0) l |= 0x10;
        c = vr_bgp[c];
        HBL; LCDC_REG = l; BGP_REG = c;
        tp += 2;
    }
    LYC_REG = tp[0];
}
/* the bar of the results screen: a pixel in every frame, whatever else is going on. bar_tab: for each column 16 bytes of its tiles (modemem.h) */
uint8_t bar_at, bar_end;
static void bar_vbl(void) {
    uint8_t k, m, *p;
    if (bar_at >= bar_end) return;
    m = 0x80 >> (bar_at & 7); p = bar_tab[bar_at >> 3];
    bar_at++;
    for (k = 16; k; k--) *p++ |= m;
}
uint8_t cheat_on, mark_y, mark_tile, mark_prop;
static void vbl_split(void) {
    bar_vbl();
    if (mark_y) { OAM_item_t *o = &shadow_OAM[39]; o->y = mark_y; o->x = mark_y + 8; o->tile = mark_tile; o->prop = mark_prop; }
    if (split_on == 1) { LCDC_REG |= 0x10; SCX_REG = map_scx; SCY_REG = map_scy; WX_REG = map_wx; }
    else if (split_on) { tp = title_tab; SCY_REG = tp[1]; if (split_on == 3) BGP_REG = tp[2]; else SCX_REG = tp[2]; LCDC_REG = tp[3]; tp += 4; LYC_REG = tp[0]; }
    else if (vw_next) {
        vw_cur = tp = vw_next;
        LCDC_REG &= ~0x10; BGP_REG = vr_bgp[tp[1]];
        tp += 2; LYC_REG = tp[0];
    } else vw_cur = 0;
}
static void vbl_late(void) { if (split_on != 3) vbl_split(); }
void split_init(void) {
    CRITICAL {
        LYC_REG = 119; STAT_REG = 0x40;
        add_LCD(lcd_isr); add_VBL(vbl_late);
    }
    set_interrupts(VBL_IFLAG | LCD_IFLAG);
}
void split_set(uint8_t on) {
    CRITICAL { vw_on = 0; vw_next = vw_cur = 0; vw_want = 0; split_on = on; LYC_REG = on == 2 ? 255 : 119; IF_REG &= ~LCD_IFLAG; map_wx = 7; }      /* (2: its table counts from the next picture on) */
    if (!on) LCDC_REG &= ~0x18;
}
/* the whole text screen (view.c) */
void flush_b(void) BANKED;
void flush(void) { flush_b(); }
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
/* the same for the small font: one column of seven bytes, or two */
static void vw_or6(uint8_t *dst, const uint8_t *src) NAKED {
    dst; src;
__asm
    ld h, d
    ld l, e
    .rept 7
    ld a, (bc)
    inc bc
    or a, (hl)
    ld (hl+), a
    .endm
    ret
__endasm;
}
extern const uint8_t vwf6[];
void vw_glyphs6(const uint8_t *c, const uint8_t *x, uint8_t n, uint8_t *line) NONBANKED {
    uint8_t save = _current_bank;
    SWITCH_ROM(VW6_BANK);
    while (n--) {
        uint8_t xx = *x++, s = xx & 7;
        uint16_t k = (uint16_t)(*c++ & 0x7F) * 7;
        line += xx & 0xF8;
        if (s < 4) vw_or6(line, vwf6 + (uint16_t)s * 896 + k);
        else {
            const uint8_t *g = vwf6 + 3584 + (uint16_t)(s - 4) * 1792 + k + k;
            vw_or6(line, g); vw_or6(line + 8, g + 7);
        }
        line -= xx & 0xF8;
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
uint8_t narrator = 255, wrap_in;      /* wrap_in: lines above this row leave room for the portrait */
uint8_t show_text_b(uint16_t id, const char *title, const char *footer) BANKED;
uint8_t show_text_id(uint16_t id, const char *title, const char *footer) {
    static char t[48], f[21];
    strncpy(t, title, 47); t[47] = 0;
    strncpy(f, footer, 20); f[20] = 0;
    return show_text_b(id, t, f);
}
