#pragma bank 3
/* Overworld: title, save files, world map, level maps, coins. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "world_gfx.h"

uint8_t play_level(uint8_t lvl) BANKED;
void house_screen(void) BANKED;
void sb_enter(void) NONBANKED;
void show_text_id(uint16_t id, const char *title, const char *footer) BANKED;
extern uint8_t proof_steps;
uint16_t text_len(uint16_t id);

/* ------------------------------------------------------------ save files */
#define SRAM ((uint8_t *)0xA000)
typedef struct {
    char magic[4]; char name[9];
    uint8_t done[NLEVELS]; uint8_t coins[NLEVELS];
    uint16_t revealed; uint8_t last_world, last_level;
    uint16_t unlocked; uint16_t spent;
} Save;
static Save sv;
static uint8_t cur_slot;
static uint8_t *slot_addr(uint8_t s) { return SRAM + 16 + (uint16_t)s * 256; }
static uint8_t slot_read(uint8_t s, Save *out) {
    ENABLE_RAM; SWITCH_RAM(0);
    memcpy(out, slot_addr(s), sizeof(Save));
    DISABLE_RAM;
    return out->magic[0] == 'N' && out->magic[1] == 'G' && out->magic[2] == 'B' && out->magic[3] == '2';
}
static void slot_write(void) {
    ENABLE_RAM; SWITCH_RAM(0);
    memcpy(slot_addr(cur_slot), &sv, sizeof(Save));
    DISABLE_RAM;
}
static void slot_erase(uint8_t s) {
    ENABLE_RAM; SWITCH_RAM(0);
    memset(slot_addr(s), 0, sizeof(Save));
    DISABLE_RAM;
}

static uint8_t world_count_s(const Save *s, uint8_t w) {
    uint8_t c = 0;
    for (uint8_t i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) c += s->done[i] ? 1 : 0;
    return c;
}
static uint8_t world_done(uint8_t w) { return world_count_s(&sv, w) == worlds[w].count; }
/* coin prices: Tutorial is free; deeper worlds of NNG's world graph cost more */
static const uint16_t price[NWORLDS] = {0, 30, 80, 150, 60, 150, 200, 250, 120};
static uint8_t world_unlocked(uint8_t w) { return w == 0 || ((sv.unlocked >> w) & 1); }
static uint8_t level_unlocked(uint8_t i) {
    uint8_t w = levels[i].world;
    return i == worlds[w].first || sv.done[i - 1] || sv.done[i];
}
static uint8_t total_done(const Save *s) { uint8_t c = 0; for (uint8_t i = 0; i < NLEVELS; i++) c += s->done[i] ? 1 : 0; return c; }
static uint16_t total_coins(const Save *s) { uint16_t c = 0; for (uint8_t i = 0; i < NLEVELS; i++) c += s->coins[i]; return c; }
static uint16_t wallet(const Save *s) { uint16_t t = total_coins(s); return t > s->spent ? t - s->spent : 0; }

/* ------------------------------------------------------------ graphics helpers */
static void load_font_normal(void) { gfx_font(0); }
static void load_font_inv(void) { gfx_font(1); }
static void fade_out(void) {
    static const uint8_t p[] = {0x90, 0x40, 0x00};
    for (uint8_t i = 0; i < 3; i++) { BGP_REG = p[i]; OBP0_REG = p[i]; for (uint8_t j = 0; j < 4; j++) wait_vbl_done(); }
}
static void fade_in(void) {
    static const uint8_t p[] = {0x40, 0x90, 0xE4};
    for (uint8_t i = 0; i < 3; i++) { for (uint8_t j = 0; j < 4; j++) wait_vbl_done(); BGP_REG = p[i]; OBP0_REG = i == 2 ? 0xE0 : p[i]; }
}
static void text_mode(void) {
    split_set(0);
    HIDE_SPRITES; HIDE_WIN; SCX_REG = 0; SCY_REG = 0;
    DISPLAY_OFF; load_font_inv(); cls(); flush(); DISPLAY_ON;
    BGP_REG = 0xE4;
}

/* ------------------------------------------------------------ scrolling maps */
#define MH 15
#define MAXW 80
#define MAXN 22
#define MAXL 12
typedef struct { uint8_t a, b, n, da, db; uint8_t px[4], py[4]; } Edge;
static uint8_t mw, map_theme;
static uint8_t nn, nx[MAXN], ny[MAXN], nk[MAXN];    /* nk: 0 path point, 1 circle, 2 done, 3 hidden, 4 locked */
static uint8_t ne; static Edge ed[MAXN]; static uint8_t evis[MAXN];
static uint8_t nlm, lmx[MAXL], lmy[MAXL], lmid[MAXL], lmpool[MAXL];
static uint8_t pool_owner[NPOOL];
extern uint8_t scratch[];
#define MB(y,x) scratch[(uint16_t)(y)*MAXW+(x)]
static uint16_t cam;
static uint8_t col_lo, col_hi;

static uint8_t add_node(uint8_t x, uint8_t y, uint8_t k) { nx[nn] = x; ny[nn] = y; nk[nn] = k; return nn++; }
static uint8_t add_edge(uint8_t a, uint8_t b, uint8_t da, uint8_t db, uint8_t vis) {
    Edge *e = &ed[ne];
    e->a = a; e->b = b; e->da = da; e->db = db; e->n = 2;
    e->px[0] = nx[a]; e->py[0] = ny[a]; e->px[1] = nx[b]; e->py[1] = ny[b];
    evis[ne] = vis; return ne++;
}
static uint8_t add_edge4(uint8_t a, uint8_t b, uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t vis) {
    Edge *e = &ed[ne];
    e->a = a; e->b = b; e->da = J_RIGHT; e->db = J_LEFT; e->n = 4;
    e->px[0] = nx[a]; e->py[0] = ny[a]; e->px[1] = x1; e->py[1] = y1;
    e->px[2] = x2; e->py[2] = y2; e->px[3] = nx[b]; e->py[3] = ny[b];
    evis[ne] = vis; return ne++;
}
static void add_lm(uint8_t x, uint8_t y, uint8_t id) { lmx[nlm] = x; lmy[nlm] = y; lmid[nlm] = id; lmpool[nlm] = 255; nlm++; }

static uint8_t hash(uint8_t x, uint8_t y) {
    uint16_t h = (uint16_t)x * 73 + (uint16_t)y * 151 + map_theme * 29;
    h ^= h << 5; h ^= h >> 3; h *= 0x09E3u;
    return (uint8_t)(h ^ (h >> 8));
}

static uint8_t cell_mask(uint8_t x, uint8_t y) {
    uint8_t m = 0;
    for (uint8_t i = 0; i < ne; i++) {
        if (!evis[i]) continue;
        const Edge *e = &ed[i];
        for (uint8_t s = 0; s + 1 < e->n; s++) {
            uint8_t x0 = e->px[s], y0 = e->py[s], x1 = e->px[s + 1], y1 = e->py[s + 1], lo, hi;
            if (y0 == y1) {
                if (y != y0) continue;
                lo = x0 < x1 ? x0 : x1; hi = x0 < x1 ? x1 : x0;
                if (x < lo || x > hi) continue;
                if (x > lo) m |= 8;
                if (x < hi) m |= 2;
            } else {
                if (x != x0) continue;
                lo = y0 < y1 ? y0 : y1; hi = y0 < y1 ? y1 : y0;
                if (y < lo || y > hi) continue;
                if (y > lo) m |= 1;
                if (y < hi) m |= 4;
            }
        }
    }
    return m;
}
static int8_t node_at(uint8_t x, uint8_t y) {
    for (uint8_t i = 0; i < nn; i++) if (nx[i] == x && ny[i] == y) return i;
    return -1;
}
/* per theme: chance of prop1, prop2, ground2 (out of 255) */
static const uint8_t deco[10][3] = {
    {10, 8, 16}, {14, 6, 70}, {10, 14, 110}, {8, 14, 70}, {10, 0, 70},
    {10, 8, 50}, {10, 10, 128}, {6, 10, 120}, {12, 12, 50}, {14, 6, 64}};
static uint8_t base_tile(uint8_t x, uint8_t y) {
    const uint8_t *d = deco[map_theme];
    if (map_theme == 4 && (y == 7 || y == 8 || ((y == 6 || y == 9) && (hash(x, 50) & 1)))) return MT_BAND;   /* river */
    if (map_theme == 6) return (((x >> 2) + y) & 1) ? MT_GRASS2 : MT_GRASS;                 /* terraces */
    uint8_t h = hash(x + 100, y + 7);
    if (map_theme == 4 && (y == 6 || y == 9 || y == 10 || y == 5) && h < 40) return MT_ROCK;  /* lily pads by the river */
    if (h < d[0]) return MT_FLOWER;
    if (h < d[0] + d[1]) return MT_ROCK;
    return (h < d[0] + d[1] + d[2]) ? MT_GRASS2 : MT_GRASS;
}
static uint8_t cell_tile(uint8_t x, uint8_t y) {
    uint8_t m = cell_mask(x, y);
    int8_t n = node_at(x, y);
    if (n >= 0) {
        if (nk[n] == 1) return nopen_t[m];
        if (nk[n] == 2) return ndone_t[m];
        if (nk[n] == 4) return nlock_t[m];
    }
    return m ? path_t[m] : base_tile(x, y);
}
/* landmark cells are stored as 0 and resolved through the tile pools */
static uint8_t lm_tile(uint8_t x, uint8_t y) {
    for (uint8_t i = 0; i < nlm; i++) {
        if (x < lmx[i] || x >= lmx[i] + LMW || y < lmy[i] || y >= lmy[i] + LMH) continue;
        if (lmpool[i] == 255) return MT_GRASS;
        return pool_slot(lmpool[i] * POOL + lm_cells[lmid[i]][(y - lmy[i]) * LMW + (x - lmx[i])]);
    }
    return MT_GRASS;
}

static void compute_map(void) {
    uint8_t x, y, i;
    for (y = 0; y < MH; y++) for (x = 0; x < mw; x++) MB(y,x) = base_tile(x, y);
    for (i = 0; i < nlm; i++)
        for (y = 0; y < LMH; y++) for (x = 0; x < LMW; x++) MB(lmy[i] + y, lmx[i] + x) = 0;
    for (i = 0; i < ne; i++) {
        if (!evis[i]) continue;
        const Edge *e = &ed[i];
        for (uint8_t s = 0; s + 1 < e->n; s++) {
            uint8_t x0 = e->px[s], y0 = e->py[s], x1 = e->px[s + 1], y1 = e->py[s + 1];
            x = x0; y = y0;
            while (1) {
                MB(y,x) = cell_tile(x, y);
                if (x == x1 && y == y1) break;
                if (x < x1) x++; else if (x > x1) x--;
                if (y < y1) y++; else if (y > y1) y--;
            }
        }
    }
    for (i = 0; i < nn; i++) if (nk[i] == 1 || nk[i] == 2 || nk[i] == 4) MB(ny[i], nx[i]) = cell_tile(nx[i], ny[i]);
}

static void draw_col(uint8_t x) {
    uint8_t col[MH];
    for (uint8_t y = 0; y < MH; y++) { uint8_t t = MB(y,x); col[y] = t ? t : lm_tile(x, y); }
    set_bkg_tiles(x & 31, 0, 1, MH, col);
}
static void set_cell(uint8_t x, uint8_t y, uint8_t t) {
    MB(y,x) = t;
    if (x >= col_lo && x < col_hi) set_bkg_tile_xy(x & 31, y, t);
}
/* make sure every landmark near columns [lo,hi) has its tiles in a pool */
static void ensure_lms(uint8_t lo, uint8_t hi) {
    uint8_t wlo = lo > 3 ? lo - 3 : 0, whi = hi + 3;
    for (uint8_t i = 0; i < nlm; i++) {
        if (lmx[i] + LMW <= wlo || lmx[i] >= whi || lmpool[i] != 255) continue;
        uint8_t p, best = 255, bestd = 0;
        for (p = 0; p < NPOOL; p++) {
            uint8_t o = pool_owner[p];
            if (o == 255) { best = p; break; }
            uint8_t d = lmx[o] + LMW <= wlo ? wlo - (lmx[o] + LMW) + 1 : lmx[o] >= whi ? lmx[o] - whi + 1 : 0;
            if (d > bestd) { bestd = d; best = p; }
        }
        if (best == 255) continue;
        if (pool_owner[best] != 255) lmpool[pool_owner[best]] = 255;
        gfx_pool(lm_px[lmid[i]], lm_nt[lmid[i]], best);
        pool_owner[best] = i; lmpool[i] = best;
        for (uint8_t x = lmx[i]; x < lmx[i] + LMW; x++) if (x >= col_lo && x < col_hi) draw_col(x);
    }
}
static void cam_to(uint16_t px) {
    uint16_t maxc = (uint16_t)mw * 8 - 160;
    cam = px > 80 ? px - 80 : 0;
    if (cam > maxc) cam = maxc;
    uint8_t lo = cam >> 3, hi = lo + 21;
    if (hi > mw) hi = mw;
    ensure_lms(lo, hi);
    while (col_hi < hi) { draw_col(col_hi); col_hi++; }
    while (col_lo > lo) { col_lo--; draw_col(col_lo); }
    if (col_hi - col_lo > 31) { if (col_lo < lo) col_lo = lo; else col_hi = col_lo + 31; }
    SCX_REG = (uint8_t)cam;
}
static void cam_reset(uint16_t px) {
    uint16_t maxc = (uint16_t)mw * 8 - 160;
    cam = px > 80 ? px - 80 : 0;
    if (cam > maxc) cam = maxc;
    col_lo = cam >> 3; col_hi = col_lo + 21; if (col_hi > mw) col_hi = mw;
    for (uint8_t p = 0; p < NPOOL; p++) pool_owner[p] = 255;
    for (uint8_t i = 0; i < nlm; i++) lmpool[i] = 255;
    ensure_lms(col_lo, col_hi);
    for (uint8_t x = col_lo; x < col_hi; x++) draw_col(x);
    SCX_REG = (uint8_t)cam;
}

/* ------------------------------------------------------------ hero sprite */
static uint16_t hx; static uint8_t hy, hdir, hanim, hflip;
static void hero_show(void) {
    uint8_t base_t = (hdir * 2 + hanim) * 4;
    uint8_t sx = (uint8_t)(hx - cam), sy = hy + 4;
    if (hx < cam || hx - cam > 168) { for (uint8_t k = 0; k < 4; k++) move_sprite(k, 0, 0); return; }
    for (uint8_t k = 0; k < 4; k++) {
        uint8_t kk = hflip ? (k ^ 1) : k;
        set_sprite_tile(k, base_t + kk);
        set_sprite_prop(k, hflip ? S_FLIPX : 0);
        move_sprite(k, sx + (k & 1) * 8, sy + (k >> 1) * 8);
    }
}
static void hero_at(uint8_t i) { hx = nx[i] * 8 + 4; hy = ny[i] * 8 + 4; hdir = 0; hanim = 0; hflip = 0; }
static void walk_edge(const Edge *e, uint8_t forward) {
    uint8_t s, n = e->n, steps = 0;
    for (s = 0; s + 1 < n; s++) {
        uint8_t i1 = forward ? s + 1 : n - 2 - s;
        uint16_t x1 = e->px[i1] * 8 + 4; uint8_t y1 = e->py[i1] * 8 + 4;
        while (hx != x1 || hy != y1) {
            if (hx < x1) { hx++; hdir = 2; hflip = 0; } else if (hx > x1) { hx--; hdir = 2; hflip = 1; }
            else if (hy < y1) { hy++; hdir = 0; } else { hy--; hdir = 1; }
            steps++;
            if ((steps & 7) == 0) hanim ^= 1;
            if ((steps & 15) == 0) sfx(SFX_STEP);
            cam_to(hx); hero_show();
            wait_vbl_done();
        }
    }
    hdir = 0; hanim = 0; hero_show();
}
static uint8_t try_move(uint8_t cur, uint8_t d) {
    for (uint8_t i = 0; i < ne; i++) {
        const Edge *e = &ed[i];
        if (!evis[i]) continue;
        if (e->a == cur && e->da == d) { walk_edge(e, 1); return e->b; }
        if (e->b == cur && e->db == d) { walk_edge(e, 0); return e->a; }
    }
    return cur;
}
static void reveal_edge(uint8_t i) {
    const Edge *e = &ed[i];
    evis[i] = 1;
    for (uint8_t s = 0; s + 1 < e->n; s++) {
        uint8_t x = e->px[s], y = e->py[s], x1 = e->px[s + 1], y1 = e->py[s + 1];
        while (1) {
            cam_to(x * 8 + 4); hero_show();
            set_cell(x, y, cell_tile(x, y));
            if ((x + y) & 1) sfx(SFX_REVEAL);
            for (uint8_t j = 0; j < 3; j++) wait_vbl_done();
            if (x == x1 && y == y1) break;
            if (x < x1) x++; else if (x > x1) x--;
            if (y < y1) y++; else if (y > y1) y--;
        }
    }
}
static void show_node(uint8_t n, uint8_t kind) {
    nk[n] = kind; set_cell(nx[n], ny[n], cell_tile(nx[n], ny[n]));
    sfx(SFX_MAGIC);
    for (uint8_t j = 0; j < 16; j++) wait_vbl_done();
}

/* ------------------------------------------------------------ HUD on the window layer */
static void hud(const char *a, const char *b) {
    uint8_t buf[60];
    for (uint8_t c = 0; c < 20; c++) { buf[c] = MT_BORDER; buf[20 + c] = ' '; buf[40 + c] = ' '; }
    for (uint8_t c = 0; a[c] && c < 20; c++) buf[20 + c] = (uint8_t)a[c];
    for (uint8_t c = 0; b[c] && c < 20; c++) buf[40 + c] = (uint8_t)b[c];
    set_win_tiles(0, 0, 20, 3, buf);
}
static void num_str(char *b, uint16_t v) {
    char t[6]; uint8_t k = 5; t[5] = 0;
    do { t[--k] = '0' + v % 10; v /= 10; } while (v);
    strcpy(b, t + k);
}

static void map_enter(uint16_t px) {
    split_set(0);
    DISPLAY_OFF;
    LCDC_REG &= ~0x10;          /* signed tile numbering while loading the font */
    load_font_normal();
    gfx_base(map_theme);
    compute_map();
    cam_reset(px);
    SCY_REG = 0;
    move_win(7, 120);
    SHOW_WIN; SHOW_SPRITES;
    hero_show();
    split_set(1);
    DISPLAY_ON;
}

/* ------------------------------------------------------------ menus (text mode) */
static uint8_t menu(const char *title, const char *const *items, uint8_t n) {
    uint8_t cur = 0, dirty = 1;
    text_mode();
    wait_release();
    while (1) {
        if (dirty) {
            cls(); header(title);
            for (uint8_t i = 0; i < n; i++) {
                uint8_t y = 3 + i * 2;
                if (i == cur) { bar(y); putc_at(0, y, C_RTRI | INV); }
                put(2, y, items[i], i == cur ? INV : 0);
            }
            put(0, 17, "A:ok  B:back", 0);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : n - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur + 1 < n ? cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & (J_B | J_START)) { sfx(SFX_BACK); return 255; }
        if (k & J_A) { sfx(SFX_OK); return cur; }
    }
}

/* ------------------------------------------------------------ coin screen */
static void coin_screen(uint8_t lvl, uint8_t steps, uint8_t first, uint8_t world_clear) {
    const Level *lv = &levels[lvl];
    uint8_t maxc = 10 * lv->diff, coins, perfect = steps <= lv->par;
    coins = perfect ? maxc : (uint8_t)(((uint16_t)maxc * lv->par + steps / 2) / steps);
    if (!coins) coins = 1;
    uint8_t old = sv.coins[lvl];
    if (coins > old) sv.coins[lvl] = coins;
    text_mode();
    jingle(JG_CLEAR);
    cls(); bar(0); put(3, 0, "LEVEL CLEAR!", INV);
    put(0, 2, lv->title, 0);
    put(1, 4, "Steps", 0); put_num(14, 4, steps, 0);
    put(1, 5, "Par", 0); put_num(14, 5, lv->par, 0);
    put(1, 6, "Difficulty", 0);
    for (uint8_t i = 0; i < lv->diff; i++) putc_at(14 + i, 6, C_STAR);
    put(1, 8, "Coins", 0); putc_at(12, 8, '+'); putc_at(19, 8, C_COIN);
    if (lv->thm[0] && first) { put(1, 13, "New theorem:", 0); put(1, 14, lv->thm, 0); }
    flush();
    while (jingle_busy()) wait_vbl_done();
    for (uint8_t c = 0; c <= coins; c++) {
        put_num(14, 8, c, 0);
        set_bkg_tiles(0, 8, 20, 1, &scr[8][0]);
        if (c) sfx(SFX_COIN);
        for (uint8_t j = 0; j < 4; j++) wait_vbl_done();
    }
    if (perfect) { put(5, 10, "PERFECT!", INV); flush(); jingle(JG_PERFECT); }
    put(1, 11, coins > old && old ? "New best!" : "", 0);
    put(1, 12, "Total", 0); put_num(14, 12, total_coins(&sv), 0); putc_at(19, 12, C_COIN);
    if (world_clear) { bar(15); put(4, 15, "WORLD CLEAR!", INV); }
    bar(17); put(1, 17, "A:map  SEL:read", INV);
    flush();
    if (world_clear) { while (jingle_busy()) wait_vbl_done(); jingle(JG_WORLD); }
    wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & (J_A | J_START | J_B)) { sfx(SFX_OK); break; }
        if ((k & J_SELECT) && text_len(lv->concl)) {
            show_text_id(lv->concl, lv->title, "A: back");
            text_mode(); flush(); wait_release();
            /* redraw */
            cls(); bar(0); put(3, 0, "LEVEL CLEAR!", INV); put(0, 2, lv->title, 0);
            put(1, 4, "Steps", 0); put_num(14, 4, steps, 0); put(1, 5, "Par", 0); put_num(14, 5, lv->par, 0);
            put(1, 8, "Coins", 0); put_num(14, 8, coins, 0); putc_at(19, 8, C_COIN);
            put(1, 12, "Total", 0); put_num(14, 12, total_coins(&sv), 0); putc_at(19, 12, C_COIN);
            bar(17); put(1, 17, "A:map  SEL:read", INV); flush();
        }
    }
}

/* ------------------------------------------------------------ level map */
static uint8_t lm_world;
/* road shape inside each world (row of each level) */
static const uint8_t lvl_y[NWORLDS][11] = {
    {5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5},           /* Tutorial: an even school walk */
    {7, 4, 7, 10, 7, 4, 7, 10, 7, 4, 7},         /* Addition: waves */
    {4, 7, 10, 4, 7, 10, 4, 7, 10, 4, 7},        /* Multiplication: rows of the array */
    {11, 9, 7, 5, 11, 9, 7, 5, 3, 11, 9},        /* Power: climbing again and again */
    {4, 11, 4, 11, 4, 11, 4, 11, 4, 11, 4},      /* Implication: back and forth over the river */
    {6, 9, 6, 9, 6, 9, 6, 9, 6, 9, 6},           /* Advanced Addition: along the walls */
    {11, 10, 9, 8, 7, 6, 5, 4, 3, 3, 2},         /* <= : each step a little higher */
    {5, 9, 5, 9, 5, 9, 5, 9, 5, 9, 5},           /* Advanced Multiplication */
    {4, 4, 10, 10, 4, 4, 10, 10, 4, 4, 10}};     /* Algorithm: a square wave signal */
static void lm_build(uint8_t w) {
    uint8_t n = worlds[w].count, f = worlds[w].first, i;
    lm_world = w; map_theme = w;
    nn = 0; ne = 0; nlm = 0;
    mw = 14 + 6 * n;
    add_node(3, 7, 0);
    add_lm(0, 0, w);
    for (i = 0; i < n; i++) {
        uint8_t li = f + i;
        add_node(10 + 6 * i, lvl_y[w][i], sv.done[li] ? 2 : level_unlocked(li) ? 1 : 3);
    }
    add_edge4(0, 1, 8, 7, 8, ny[1], 1);
    for (i = 0; i + 1 < n; i++) {
        uint8_t xa = nx[1 + i];
        add_edge4(1 + i, 2 + i, xa + 3, ny[1 + i], xa + 3, ny[2 + i], sv.done[f + i]);
    }
    {   /* boss castle to the right of the last level */
        uint8_t yl = ny[n], yc = yl >= 2 ? yl - 2 : 0;
        if (yc > 10) yc = 10;
        add_lm(nx[n] + 2, yc, LM_CASTLE);
    }
}
static void lm_hud(uint8_t k) {
    char a[21], b[21];
    if (k == 0) { hud(worlds[lm_world].name, "B:world map SEL:info"); return; }
    uint8_t li = worlds[lm_world].first + k - 1, n = 0;
    const char *t = levels[li].title;
    if (k >= 10) a[n++] = '0' + k / 10;
    a[n++] = '0' + k % 10; a[n++] = ' ';
    while (*t && n < 20) a[n++] = *t++;
    a[n] = 0;
    n = 0;
    if (sv.done[li]) {
        b[n++] = C_CHECK; b[n++] = ' ';
        uint8_t c = sv.coins[li];
        if (c >= 10) b[n++] = '0' + c / 10;
        b[n++] = '0' + c % 10; b[n++] = C_COIN; b[n++] = ' ';
    }
    strcpy(b + n, "A:play B:map");
    hud(a, b);
}

static void level_map(uint8_t w) {
    uint8_t cur, f = worlds[w].first, n = worlds[w].count;
    lm_build(w);
    if (sv.last_world == w && sv.last_level < n && level_unlocked(f + sv.last_level)) cur = sv.last_level + 1;
    else { cur = 1; for (uint8_t k = 0; k < n; k++) if (!sv.done[f + k]) { cur = k + 1; break; } }
    hero_at(cur);
    map_enter(hx); lm_hud(cur);
    music(M_WORLD);
    fade_in();
    wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & (J_UP | J_DOWN | J_LEFT | J_RIGHT)) {
            uint8_t d = (k & (J_RIGHT | J_DOWN)) ? J_RIGHT : J_LEFT;
            uint8_t n2 = try_move(cur, d);
            if (n2 != cur) { cur = n2; lm_hud(cur); } else sfx(SFX_ERR);
            wait_release();
        }
        if (k & J_B) { sfx(SFX_BACK); fade_out(); return; }
        if (k & J_SELECT) {
            sfx(SFX_MOVE); music_stop(); text_mode();
            show_text_id(worlds[w].intro, worlds[w].name, "A: back");
            map_enter(hx); lm_hud(cur); music(M_WORLD); wait_release();
        }
        if (k & J_START) {
            static const char *const it[] = {"Continue", "How to play", "World intro", "Save & quit"};
            music_stop();
            uint8_t c = menu("Menu", it, 4);
            if (c == 1) show_text_id(TEXT_HOWTO, "How to play", "A: back");
            if (c == 2) show_text_id(worlds[w].intro, worlds[w].name, "A: back");
            if (c == 3) { slot_write(); HIDE_SPRITES; reset(); }
            map_enter(hx); lm_hud(cur); music(M_WORLD); wait_release();
        }
        if ((k & J_A) && cur == 0) { sfx(SFX_BACK); fade_out(); return; }
        if ((k & J_A) && cur > 0) {
            uint8_t li = f + cur - 1;
            uint8_t was_done = sv.done[li], wdone_before = world_done(w);
            sfx(SFX_ENTER); music_stop();
            fade_out();
            sv.last_world = w; sv.last_level = cur - 1; slot_write();
            text_mode();
            uint8_t ok = play_level(li);
            if (ok) {
                sv.done[li] = 1;
                uint8_t wclear = !wdone_before && world_done(w);
                coin_screen(li, proof_steps, !was_done, wclear);
                slot_write();
                fade_out();
                nk[cur] = 2;
                map_enter(hx); lm_hud(cur); fade_in();
                if (!was_done && cur < n) {
                    for (uint8_t j = 0; j < 20; j++) wait_vbl_done();
                    reveal_edge(cur);
                    show_node(cur + 1, 1);
                    cam_to(hx); hero_show();
                }
                if (wclear) { for (uint8_t j = 0; j < 30; j++) wait_vbl_done(); fade_out(); return; }
                music(M_WORLD);
            } else {
                fade_out(); map_enter(hx); lm_hud(cur); music(M_WORLD); fade_in();
            }
            wait_release();
        }
    }
}

/* ------------------------------------------------------------ world map */
static const uint8_t road_order[8] = {1, 2, 3, 4, 8, 5, 6, 7};   /* worlds along the road after the Tutorial */
static uint8_t wnode[NWORLDS];
static uint8_t node_world(uint8_t node) {
    for (uint8_t w = 0; w < NWORLDS; w++) if (wnode[w] == node) return w;
    return 255;
}
static uint8_t world_kind(uint8_t w, uint8_t open) {
    if (w == 0) return world_done(0) ? 2 : 1;
    if (!open) return 3;
    if (!world_unlocked(w)) return 4;
    return world_done(w) ? 2 : 1;
}
static void wm_build(void) {
    uint8_t k, open = world_done(0) && (sv.revealed & 2);
    map_theme = 9; nn = 0; ne = 0; nlm = 0; mw = 76;
    add_node(3, 7, 0);                         /* home */
    add_lm(0, 2, LM_HOME);
    wnode[0] = add_node(12, 7, world_kind(0, open));   /* the Tutorial sits on the road */
    add_lm(9, 1, 0);
    add_edge(0, wnode[0], J_RIGHT, J_LEFT, 1);
    uint8_t prev = wnode[0];
    for (k = 0; k < 8; k++) {
        uint8_t w = road_order[k], x = 20 + 7 * k, up = !(k & 1);
        uint8_t j = add_node(x, 7, 0);
        add_edge(prev, j, J_RIGHT, J_LEFT, open);
        wnode[w] = add_node(x, up ? 5 : 9, world_kind(w, open));
        add_edge(j, wnode[w], up ? J_UP : J_DOWN, up ? J_DOWN : J_UP, open);
        add_lm(x - 3, up ? 0 : 10, w);
        prev = j;
    }
}
static void wm_hud(uint8_t node) {
    char a[21], b[21];
    uint8_t w = node_world(node);
    if (node == 0) {
        strcpy(a, "Home of "); strcat(a, sv.name);
        b[0] = C_COIN; num_str(b + 1, wallet(&sv)); strcat(b, "  START:menu");
        hud(a, b); return;
    }
    if (w == 255) { b[0] = C_COIN; num_str(b + 1, wallet(&sv)); hud("", b); return; }
    if (!world_unlocked(w)) {
        b[0] = C_LOCK; b[1] = ' '; num_str(b + 2, price[w]); strcat(b, " coins A:buy");
        hud(worlds[w].name, b); return;
    }
    uint8_t n = 0, c = world_count_s(&sv, w), t = worlds[w].count;
    if (c >= 10) b[n++] = '0' + c / 10;
    b[n++] = '0' + c % 10; b[n++] = '/';
    if (t >= 10) b[n++] = '0' + t / 10;
    b[n++] = '0' + t % 10; b[n++] = ' '; b[n] = 0;
    strcat(b, "A:enter SEL:info");
    hud(worlds[w].name, b);
}
/* returns 1 if bought */
static uint8_t buy_world(uint8_t w) {
    char a[21], b[21];
    if (wallet(&sv) < price[w]) {
        strcpy(a, "Need "); num_str(a + 5, price[w]); strcat(a, " coins");
        b[0] = 'Y'; b[1] = 'o'; b[2] = 'u'; b[3] = ' '; b[4] = 'h'; b[5] = 'a'; b[6] = 'v'; b[7] = 'e'; b[8] = ' ';
        b[9] = C_COIN; num_str(b + 10, wallet(&sv));
        hud(a, b); sfx(SFX_ERR); return 0;
    }
    strcpy(a, "Unlock for "); num_str(a + 11, price[w]); { uint8_t l = strlen(a); a[l] = C_COIN; a[l + 1] = '?'; a[l + 2] = 0; }
    hud(a, "A:yes  B:no");
    wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & J_A) break;
        if (k & J_B) { sfx(SFX_BACK); return 0; }
    }
    sv.spent += price[w]; sv.unlocked |= 1 << w; slot_write();
    for (uint8_t i = 0; i < 6; i++) { sfx(SFX_COIN); for (uint8_t j = 0; j < 6; j++) wait_vbl_done(); }
    show_node(wnode[w], 1);
    return 1;
}

static uint8_t start_sandbox;
static void world_map(void) {
    uint8_t cur;
    wm_build();
    cur = (sv.last_world < NWORLDS && (sv.last_world == 0 || (world_done(0) && (sv.revealed & 2)))) ? wnode[sv.last_world] : 0;
    while (1) {
        wm_build();
        hero_at(cur);
        map_enter(hx); wm_hud(cur);
        fade_in();
        if (world_done(0) && !(sv.revealed & 2)) {
            hud("The Tutorial is done!", "New roads open...");
            for (uint8_t j = 0; j < 40; j++) wait_vbl_done();
            music(M_MAP);
            for (uint8_t i = 1; i < ne; i++) {
                reveal_edge(i);
                uint8_t b2 = ed[i].b, w = node_world(b2);
                if (w != 255 && w != 0) show_node(b2, world_kind(w, 1));
            }
            sv.revealed |= 2; slot_write();
            for (uint8_t j = 0; j < 30; j++) wait_vbl_done();
            cam_to(hx); hero_show();
            wm_hud(cur);
        } else music(M_MAP);
        wait_release();
        uint8_t leave = 0;
        while (!leave) {
            uint8_t k = getkey();
            if (k & (J_UP | J_DOWN | J_LEFT | J_RIGHT)) {
                uint8_t n2 = try_move(cur, k & (J_UP | J_DOWN | J_LEFT | J_RIGHT));
                if (n2 != cur) {
                    cur = n2; wm_hud(cur);
                    if (node_world(cur) != 255) sv.last_world = node_world(cur);
                } else sfx(SFX_ERR);
                wait_release();
            }
            if (k & J_A) {
                uint8_t w = node_world(cur);
                if (w == 255) sfx(SFX_ERR);
                else if (!world_unlocked(w)) { buy_world(w); wait_release(); wm_hud(cur); }
                else { sfx(SFX_ENTER); music_stop(); fade_out(); level_map(w); leave = 1; }
            }
            if ((k & J_SELECT) && node_world(cur) != 255) {
                sfx(SFX_MOVE); music_stop(); text_mode();
                show_text_id(worlds[node_world(cur)].intro, worlds[node_world(cur)].name, "A: back");
                leave = 1;
            }
            if (k & J_START) {
                static const char *const it[] = {"Continue", "How to play", "About the game", "Save & quit"};
                music_stop();
                uint8_t c = menu("Menu", it, 4);
                if (c == 1) show_text_id(TEXT_HOWTO, "How to play", "A: back");
                if (c == 2) show_text_id(TEXT_GAME, "Natural Number Game", "A: back");
                if (c == 3) { slot_write(); HIDE_SPRITES; reset(); }
                leave = 1;
            }
        }
    }
}

/* ------------------------------------------------------------ title, files, name */
static void title_screen(void) {
    static const char *const logo[7] = {
        "###....##", "#.##...##", "#.#.#..##", "#.#..#.##", "#.#...###", "#.#....##", "###....##"};
    text_mode();
    cls();
    for (uint8_t y = 0; y < 7; y++) for (uint8_t x = 0; x < 9; x++) if (logo[y][x] == '#') scr[1 + y][5 + x] = ' ' | INV;
    put(3, 9, "NATURAL NUMBER", 0);
    put(8, 11, "GAME", 0);
    put(2, 13, "Game Boy Edition", 0);
    put(4, 15, "PRESS START", 0);
    put(0, 17, "after Lean's NNG4", 0);
    flush();
    music(M_WORLD);
    wait_release();
    uint8_t t = 0;
    while (1) {
        uint8_t k = getkey();
        if (k & (J_START | J_A)) { music_stop(); jingle(JG_START); break; }
        t++;
        if (t == 30) { put(4, 15, "           ", 0); set_bkg_tiles(0, 15, 20, 1, &scr[15][0]); }
        if (t == 60) { put(4, 15, "PRESS START", 0); set_bkg_tiles(0, 15, 20, 1, &scr[15][0]); t = 0; }
    }
    for (uint8_t j = 0; j < 40; j++) wait_vbl_done();
}

static void name_entry(char *name) {
    static const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-. ";
    uint8_t n = 0, cur = 0, dirty = 1, nch = sizeof(chars) - 1;
    name[0] = 0;
    text_mode();
    wait_release();
    while (1) {
        if (dirty) {
            cls(); header("Enter your name");
            put(2, 2, "NAME:", 0); put(8, 2, name, 0);
            for (uint8_t i = n; i < 8; i++) putc_at(8 + i, 2, '_');
            for (uint8_t i = 0; i < nch; i++) {
                uint8_t x = 1 + (i % 9) * 2, y = 4 + (i / 9);
                putc_at(x, y, (uint8_t)chars[i] | (i == cur ? INV : 0));
            }
            put(1, 13, "END", cur == nch ? INV : 0);
            put(0, 15, "A:add  B:delete", 0);
            put(0, 16, "START: done", 0);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        uint8_t tot = nch + 1;
        if (k & J_LEFT) { cur = cur ? cur - 1 : tot - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_RIGHT) { cur = cur + 1 < tot ? cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_UP) { cur = cur >= 9 ? cur - 9 : cur; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur + 9 < tot ? cur + 9 : nch; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_A) {
            if (cur == nch) { if (n) { sfx(SFX_OK); return; } sfx(SFX_ERR); }
            else if (n < 8) { name[n++] = chars[cur]; name[n] = 0; sfx(SFX_TYPE); }
            else sfx(SFX_ERR);
            dirty = 1;
        }
        if (k & J_B) { if (n) { name[--n] = 0; sfx(SFX_BACK); } dirty = 1; }
        if (k & J_START) { if (n) { sfx(SFX_OK); return; } sfx(SFX_ERR); }
    }
}

/* premade save "Dev" in file 3: the Tutorial is already finished */
static void make_dev_save(void) {
    static Save tmp;
    if (slot_read(2, &tmp)) return;
    memset(&tmp, 0, sizeof(tmp));
    tmp.magic[0] = 'N'; tmp.magic[1] = 'G'; tmp.magic[2] = 'B'; tmp.magic[3] = '2';
    strcpy(tmp.name, "Dev");
    for (uint8_t i = 0; i < worlds[0].count; i++) { tmp.done[i] = 1; tmp.coins[i] = 10 * levels[i].diff; }
    tmp.revealed = 1; tmp.unlocked = 1; tmp.last_world = 0; tmp.last_level = 7;
    ENABLE_RAM; SWITCH_RAM(0);
    memcpy(slot_addr(2), &tmp, sizeof(Save));
    DISABLE_RAM;
}

static uint8_t file_select(void) {
    static Save tmp;
    uint8_t cur = 0, dirty = 1, valid[3];
    text_mode();
    wait_release();
    while (1) {
        if (dirty) {
            cls(); header("Select a file");
            for (uint8_t s = 0; s < 3; s++) {
                uint8_t y = 2 + s * 5, inv = s == cur ? INV : 0;
                valid[s] = slot_read(s, &tmp);
                bar(y); if (!inv) for (uint8_t x = 0; x < 20; x++) scr[y][x] = C_HLINE;
                put(1, y, "FILE ", inv); putc_at(6, y, ('1' + s) | inv);
                if (valid[s]) {
                    put(8, y, tmp.name, inv);
                    uint8_t td = total_done(&tmp), wc = 0;
                    uint16_t tcn = wallet(&tmp);
                    for (uint8_t w = 0; w < NWORLDS; w++) if (world_count_s(&tmp, w) == worlds[w].count) wc++;
                    putc_at(2, y + 1, C_CHECK); put_num(4, y + 1, td, 0);
                    put(td >= 10 ? 6 : 5, y + 1, "/79 levels", 0);
                    putc_at(2, y + 2, C_COIN); put_num(4, y + 2, tcn, 0);
                    put(tcn >= 1000 ? 9 : tcn >= 100 ? 8 : tcn >= 10 ? 7 : 6, y + 2, "coins", 0);
                    putc_at(2, y + 3, C_STAR); put_num(4, y + 3, wc, 0); put(5, y + 3, "/9 worlds", 0);
                } else put(8, y, "NEW GAME", inv);
            }
            put(0, 17, "A:play  SEL:erase", 0);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : 2; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur < 2 ? cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_SELECT) {
            if (!valid[cur]) { sfx(SFX_ERR); continue; }
            cls(); header("Erase file?");
            put(1, 4, "FILE ", 0); putc_at(6, 4, '1' + cur);
            put(1, 6, "All progress in", 0); put(1, 7, "this file is lost.", 0);
            put(1, 10, "SELECT: erase", 0); put(1, 11, "B: cancel", 0);
            flush(); wait_release();
            while (1) {
                uint8_t k2 = getkey();
                if (k2 & J_SELECT) { slot_erase(cur); sfx(SFX_UNDO); break; }
                if (k2 & (J_A | J_B)) { sfx(SFX_BACK); break; }
            }
            dirty = 1; wait_release();
        }
        if (k & (J_A | J_START)) {
            sfx(SFX_OK);
            cur_slot = cur;
            if (valid[cur]) { slot_read(cur, &sv); return cur; }
            memset(&sv, 0, sizeof(sv));
            name_entry(sv.name);
            sv.magic[0] = 'N'; sv.magic[1] = 'G'; sv.magic[2] = 'B'; sv.magic[3] = '2';
            sv.revealed = 1; sv.last_world = 255;
            slot_write();
            return cur;
        }
    }
}

void ui_main(void) BANKED {
    DISPLAY_OFF;
    BGP_REG = 0xE4; OBP0_REG = 0xE0;
    SPRITES_8x8;
    gfx_hero(N_HERO_TILES);
    split_init();
    load_font_normal(); load_font_inv();
    cls(); flush();
    SHOW_BKG; DISPLAY_ON;
    snd_init();
    make_dev_save();
    title_screen();
    file_select();
    fade_out();
    world_map();
}
