#pragma bank 8
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "smalltext.h"
#include "smallfont.h"

void sm_clear(void) BANKED { memset(ST_BUF, 0, ST_ROWS * 160); }
/* the next character of s with the buttons as icons (as put_keys does); *n: how many characters of s it takes */
static uint8_t half;                /* the second half of a pill to come */
static uint8_t next(const char *s, uint8_t *n) {
    uint8_t c = *s;
    *n = 1;
    if (half) { c = half; half = 0; *n = 0; return c; }
    if (s[1] == ':') { if (c == 'A') { *n = 2; return K_A; } if (c == 'B') { *n = 2; return K_B; } }
    if (c == 'S' && s[1] == 'E' && s[2] == 'L' && s[3] == ':') { half = K_E; *n = 4; return K_S; }
    if (c == 'S' && s[1] == 'T' && s[5] == ':') { half = K_T; *n = 6; return K_S; }
    return c;
}
uint8_t sm_width(const char *s) BANKED {
    uint8_t w = 0, n;
    half = 0;
    while (*s || half) { w += sfont[next(s, &n)][0]; s += n; }
    return w;
}
static void glyph(uint8_t x, uint8_t y, const uint8_t *g) {
    uint8_t *p = ST_BUF + (uint16_t)y * 20 + (x >> 3), sh = x & 7, r;
    for (r = 8; r; r--, p += 20) {
        uint8_t b = *++g;
        if (!b) continue;
        p[0] |= b >> sh;
        if (sh && x < 152) p[1] |= b << (8 - sh);
    }
}
uint8_t sm_text(uint8_t x, uint8_t y, const char *s) BANKED {
    uint8_t n, c;
    half = 0;
    while (*s || half) {
        if (*s == '\t' && !half) { x = 158 - sm_width(++s); half = 0; continue; }
        c = next(s, &n); s += n;
        if (x < 156) glyph(x, y, sfont[c]);
        x += sfont[c][0];
    }
    return x;
}
void sm_centre(uint8_t y, const char *s, uint8_t big) BANKED {
    uint8_t w = sm_width(s), x, r, b, k;
    if (!big) { sm_text(w < 160 ? (160 - w) >> 1 : 0, y, s); return; }
    x = 80 - w;
    for (; *s; s++) {
        const uint8_t *g = sfont[(uint8_t)*s];
        for (r = 0; r < 8; r++) {
            for (b = g[r + 1], k = 0; b; b <<= 1, k += 2) if (b & 0x80) {
                uint8_t xx = x + k, m = 0x80 >> (xx & 7);
                uint8_t *p = ST_BUF + (uint16_t)(y + r * 2) * 20 + (xx >> 3);
                p[0] |= m; p[20] |= m; m >>= 1;
                if (!m) { m = 0x80; p++; }
                p[0] |= m; p[20] |= m;
            }
        }
        x += *g * 2;
    }
}
static void tile(uint8_t c, uint8_t r) {
    uint8_t t[16], *q = t, i;
    const uint8_t *p = ST_BUF + (uint16_t)r * 160 + c;
    for (i = 8; i; i--, p += 20) { *q++ = *p; *q++ = *p; }
    if (!r) { t[1] = 0xFF; t[4] = 0xFF; }               /* the fine double rule: dark grey, then light grey */
    set_data((uint8_t *)0x9000 + ((uint16_t)(r * 20 + c) << 4), t, 16);
}
void sm_show(uint8_t row, uint8_t rows) BANKED { for (; rows; rows--, row++) for (uint8_t c = 0; c < 20; c++) tile(c, row); }
void sm_cells(uint8_t x0, uint8_t x1, uint8_t y) BANKED {
    if (x1 > 159) x1 = 159;
    for (uint8_t c = x0 >> 3; c <= x1 >> 3; c++) { tile(c, y >> 3); if (y & 7) tile(c, (y >> 3) + 1); }
}
void sm_init(void) BANKED {
    uint8_t r[20], x, y, t = 0;
    for (y = 0; y < ST_ROWS; y++) { for (x = 0; x < 20; x++) r[x] = t++; set_win_tiles(0, y, 20, 1, r); }
    memset((uint8_t *)0x9000, 0, 1920);
}
void hud_draw(void) BANKED {
    sm_clear();
    sm_text(2, 4, HUD_TXT(0)); sm_text(2, 14, HUD_TXT(1));
    sm_show(0, 3);
}
static void win_y(uint8_t y) { wait_vbl_done(); CRITICAL { WY_REG = y; LYC_REG = y - 1; } }
void win_slide(uint8_t up) BANKED {
    uint8_t y;
    if (up) { for (y = 118; y > WIN_TOP; y -= 3) win_y(y); win_y(WIN_TOP); }
    else { for (y = WIN_TOP; y < 120; y += 4) win_y(y); win_y(120); }
}
