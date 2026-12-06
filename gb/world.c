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
static uint8_t mw, mh = MH, map_theme;
static uint8_t vmode;           /* 1: the world map, one screen wide, scrolling vertically */
static uint8_t mstride = MAXW;  /* row length of the map buffer */
static uint8_t nn, nx[MAXN], ny[MAXN], nk[MAXN];    /* nk: 0 path point, 1 circle, 2 done, 3 hidden, 4 locked */
static uint8_t ne; static Edge ed[MAXN]; static uint8_t evis[MAXN];
static uint8_t nlm, lmx[MAXL], lmy[MAXL], lmid[MAXL];
static uint8_t lmbase[MAXL], lmnt[MAXL], lmloaded[MAXL];   /* landmark tile slots (fixed per map) */
#include "modemem.h"
#define MB(y,x) MM.raw[(uint16_t)(y)*mstride+(x)]   /* the world map uses more than the scratch area */
static uint16_t cam, camy;
static uint8_t col_lo, col_hi;   /* drawn columns (horizontal maps) or rows (the world map) */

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
    /* every road is drawn from the start; evis only says which ones can be walked yet */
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
        if (nk[n] == 5) return nlockopen_t[m];
        if (nk[n] == 6) return MT_DOOR;
    }
    return m ? path_t[m] : base_tile(x, y);
}
/* landmark cells are stored as 0 and resolved through the tile pools */
static uint8_t lm_tile(uint8_t x, uint8_t y) {
    for (uint8_t i = 0; i < nlm; i++) {
        if (x < lmx[i] || x >= lmx[i] + LMW || y < lmy[i] || y >= lmy[i] + LMH) continue;
        if (!lmloaded[i]) return MT_GRASS;
        return pool_slot(lmbase[i] + lm_cell(lmid[i], (y - lmy[i]) * LMW + (x - lmx[i])));
    }
    return MT_GRASS;
}

static void compute_map(void) {
    uint8_t x, y, i;
    for (y = 0; y < mh; y++) for (x = 0; x < mw; x++) MB(y,x) = base_tile(x, y);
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
static void draw_row(uint8_t y) {
    uint8_t row[32];
    for (uint8_t x = 0; x < mw; x++) { uint8_t t = MB(y,x); row[x] = t ? t : lm_tile(x, y); }
    set_bkg_tiles(0, y & 31, mw, 1, row);
}
static void draw_line(uint8_t k) { if (vmode) draw_row(k); else draw_col(k); }
static void set_cell(uint8_t x, uint8_t y, uint8_t t) {
    MB(y,x) = t;
    if (x >= col_lo && x < col_hi) set_bkg_tile_xy(x & 31, y, t);
}
/* Landmark tiles: every landmark gets fixed tile slots when the map is built, chosen so that two landmarks
   that can be on screen (or about to be) at the same time never share slots. A landmark's tiles are then
   loaded as soon as it comes within a few lines of the screen, well before it is visible. */
static uint8_t lm_lo(uint8_t i) { return vmode ? lmy[i] : lmx[i]; }
#define LM_AHEAD 3
static uint8_t lm_conflict(uint8_t i, uint8_t j) {
    uint8_t sz = vmode ? LMH : LMW, win = (vmode ? 16 : 21) + 2 * LM_AHEAD;
    uint8_t a = lm_lo(i), b = lm_lo(j), gap;
    if (a > b) { uint8_t t = a; a = b; b = t; }
    gap = b >= a + sz ? b - (a + sz) : 0;
    return gap + 2 <= win;
}
static void lm_assign(void) {
    uint8_t i, j, base, moved;
    for (i = 0; i < nlm; i++) {
        lmnt[i] = lm_ntiles(lmid[i]); lmloaded[i] = 0;
        base = 0;
        do {
            moved = 0;
            for (j = 0; j < i; j++)
                if (lm_conflict(i, j) && base < lmbase[j] + lmnt[j] && lmbase[j] < base + lmnt[i]) { base = lmbase[j] + lmnt[j]; moved = 1; }
        } while (moved && base + lmnt[i] <= LM_SLOTS);
        if (base + lmnt[i] > LM_SLOTS) base = 0;      /* (does not happen with the maps of this game) */
        lmbase[i] = base;
    }
}
static void ensure_lms(uint8_t lo, uint8_t hi) {
    uint8_t wlo = lo > LM_AHEAD ? lo - LM_AHEAD : 0, whi = hi + LM_AHEAD, sz = vmode ? LMH : LMW, i, j;
    for (i = 0; i < nlm; i++) {
        if (lm_lo(i) + sz <= wlo || lm_lo(i) >= whi || lmloaded[i]) continue;
        lm_load_at(lmid[i], lmbase[i]);
        for (j = 0; j < nlm; j++)
            if (j != i && lmbase[i] < lmbase[j] + lmnt[j] && lmbase[j] < lmbase[i] + lmnt[i]) lmloaded[j] = 0;
        lmloaded[i] = 1;
        for (uint8_t k = lm_lo(i); k < lm_lo(i) + sz; k++) if (k >= col_lo && k < col_hi) draw_line(k);
    }
}
/* camera: horizontal maps follow px, the world map follows py */
static void cam_set(uint16_t px, uint16_t py) {
    if (vmode) {
        /* the world map is as wide as the background (32 tiles): rows are drawn whole, SCX follows the hero */
        uint16_t maxc = (uint16_t)mh * 8 - 120, maxx = (uint16_t)mw * 8 - 160;
        camy = py > 60 ? py - 60 : 0;
        if (camy > maxc) camy = maxc;
        cam = px > 80 ? px - 80 : 0;
        if (cam > maxx) cam = maxx;
    } else {
        uint16_t maxc = (uint16_t)mw * 8 - 160;
        camy = 0; cam = px > 80 ? px - 80 : 0;
        if (cam > maxc) cam = maxc;
    }
}
static void cam_regs(void) { SCX_REG = (uint8_t)cam; SCY_REG = (uint8_t)camy; }
static void cam_to(uint16_t px, uint16_t py) {
    uint8_t lo, hi, lim = vmode ? mh : mw;
    cam_set(px, py);
    lo = vmode ? camy >> 3 : cam >> 3; hi = lo + (vmode ? 16 : 21);
    if (hi > lim) hi = lim;
    ensure_lms(lo, hi);
    while (col_hi < hi) { draw_line(col_hi); col_hi++; }
    while (col_lo > lo) { col_lo--; draw_line(col_lo); }
    if (col_hi - col_lo > 31) { if (col_lo < lo) col_lo = lo; else col_hi = col_lo + 31; }
    cam_regs();
}
static void cam_reset(uint16_t px, uint16_t py) {
    uint8_t lim = vmode ? mh : mw;
    cam_set(px, py);
    col_lo = vmode ? camy >> 3 : cam >> 3; col_hi = col_lo + (vmode ? 16 : 21); if (col_hi > lim) col_hi = lim;
    lm_assign();
    ensure_lms(col_lo, col_hi);
    for (uint8_t k = col_lo; k < col_hi; k++) draw_line(k);
    cam_regs();
}

/* ------------------------------------------------------------ hero sprite */
static uint16_t hx, hy; static uint8_t hdir, hanim, hflip;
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
            cam_to(hx, hy); hero_show();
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
static void reveal_edge(uint8_t i) { evis[i] = 1; }   /* roads are always drawn: this only opens them */
/* glide the camera so that it centres (tx, ty) */
static void pan_to(uint16_t tx, uint16_t ty) {
    uint16_t cx = cam + 80, cy = camy + 60;
    cam_set(tx, ty); tx = cam + 80; ty = camy + 60;      /* the clamped target */
    cam_set(cx, cy);
    while (cx != tx || cy != ty) {
        if (cx < tx) cx += (tx - cx > 4) ? 4 : tx - cx; else if (cx > tx) cx -= (cx - tx > 4) ? 4 : cx - tx;
        if (cy < ty) cy += (ty - cy > 4) ? 4 : ty - cy; else if (cy > ty) cy -= (cy - ty > 4) ? 4 : cy - ty;
        cam_to(cx, cy); hero_show();
        wait_vbl_done();
    }
}
static void show_node(uint8_t n, uint8_t kind) {
    nk[n] = kind; set_cell(nx[n], ny[n], cell_tile(nx[n], ny[n]));
    sfx(SFX_MAGIC);
    for (uint8_t j = 0; j < 16; j++) wait_vbl_done();
}

/* ------------------------------------------------------------ HUD on the window layer */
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
    cam_reset(px, py);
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
extern uint32_t last_feat;     /* main.c: style features of the winning proof */
static uint8_t popc(uint32_t m) { uint8_t n = 0; while (m) { n += (uint8_t)(m & 1); m >>= 1; } return n; }
void coin_screen_b(uint8_t lvl, uint8_t steps, uint8_t first, uint8_t world_clear, uint8_t coins, uint8_t old,
                   uint16_t total, uint8_t nreq, uint8_t nok, uint32_t miss) BANKED;   /* house.c */
static void coin_screen(uint8_t lvl, uint8_t steps, uint8_t first, uint8_t world_clear) {
    const Level *lv = &levels[lvl];
    LevelStyle ls;
    level_style(lvl, &ls);
    uint32_t miss = ls.style & ~last_feat;
    uint8_t nreq = popc(ls.style), nok = nreq - popc(miss);
    uint8_t maxc = 10 * lv->diff, coins;
    coins = steps <= lv->par ? maxc : (uint8_t)(((uint16_t)maxc * lv->par + steps / 2) / steps);
    /* style: half of the reward depends on using what the level teaches */
    if (nreq) coins = (uint8_t)(((uint16_t)coins * (nreq + nok) + nreq) / (2 * nreq));
    if (!coins) coins = 1;
    uint8_t old = sv.coins[lvl];
    if (coins > old) sv.coins[lvl] = coins;
    coin_screen_b(lvl, steps, first, world_clear, coins, old, total_coins(&sv), nreq, nok, miss);
}

/* ------------------------------------------------------------ level map */
static uint8_t lm_world;
/* road shape inside each world (row of each level) */
extern const uint8_t lvl_y[NWORLDS][11];   /* worldtab.c (bank 0) */          /* Prime: up to the temple */
static void lm_build(uint8_t w) {
    uint8_t n = worlds[w].count, f = worlds[w].first, i;
    lm_world = w; map_theme = w;
    vmode = 0; mstride = MAXW; mh = MH;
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
    map_enter(hx, hy); lm_hud(cur);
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
            map_enter(hx, hy); lm_hud(cur); music(M_WORLD); wait_release();
        }
        if (k & J_START) {
            static const char *const it[] = {"Continue", "How to play", "World intro", "Save & quit"};
            music_stop();
            uint8_t c = menu("Menu", it, 4);
            if (c == 1) show_text_id(TEXT_HOWTO, "How to play", "A: back");
            if (c == 2) show_text_id(worlds[w].intro, worlds[w].name, "A: back");
            if (c == 3) { slot_write(); HIDE_SPRITES; reset(); }
            map_enter(hx, hy); lm_hud(cur); music(M_WORLD); wait_release();
        }
        if ((k & J_A) && cur == 0) { sfx(SFX_BACK); fade_out(); return; }
        if ((k & J_A) && cur > 0) {
            uint8_t li = f + cur - 1;
            uint8_t was_done = sv.done[li], wdone_before = world_done(w);
            sfx(SFX_ENTER); music_stop();
            fade_out();
            if (!warn_missing(li)) {
                map_enter(hx, hy); lm_hud(cur); fade_in(); music(M_WORLD); wait_release();
                continue;
            }
            music_stop();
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
                map_enter(hx, hy); lm_hud(cur); fade_in();
                if (!was_done && cur < n) {
                    /* the next level's circle appears and the hero walks there */
                    for (uint8_t j = 0; j < 20; j++) wait_vbl_done();
                    show_node(cur + 1, 1);
                    cam_to(hx); hero_show();
                }
                if (wclear) { for (uint8_t j = 0; j < 30; j++) wait_vbl_done(); fade_out(); return; }
                music(M_WORLD);
            } else {
                fade_out(); map_enter(hx, hy); lm_hud(cur); music(M_WORLD); fade_in();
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
static uint8_t sbnode;
/* a path through up to two corner points; da/db: directions to leave a and b along it */
static uint8_t add_path(uint8_t a, uint8_t b, uint8_t n, uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2,
                        uint8_t da, uint8_t db, uint8_t vis) {
    Edge *e = &ed[ne];
    e->a = a; e->b = b; e->da = da; e->db = db; e->n = 0;
    e->px[e->n] = nx[a]; e->py[e->n++] = ny[a];
    if (n > 0) { e->px[e->n] = x1; e->py[e->n++] = y1; }
    if (n > 1) { e->px[e->n] = x2; e->py[e->n++] = y2; }
    e->px[e->n] = nx[b]; e->py[e->n++] = ny[b];
    evis[ne] = vis; return ne++;
}
/* What the world map shows. Buildings (landmarks) are always there; the roads to them appear step by
   step: Addition, Multiplication and Power after the Tutorial, every other world once all the worlds it
   builds on are complete, and the sandbox once Addition is complete. sv.revealed bit k records that the
   road of world k (bit 11: the sandbox) has been revealed (animated) already. */
#define OWN_SB 11
#define OWN_ALWAYS 255
static uint8_t eown[MAXN];
/* the door on the road between <= and Advanced Multiplication: it opens once <= and Multiplication are
   complete, and then the road to all three remaining worlds appears at once */
#define W_MUL 2
#define W_LE 6
#define W_ADVMUL 7
static uint8_t door_open(void) { return world_done(W_LE) && world_done(W_MUL); }
static uint8_t map_visible(uint8_t o) {
    if (o == OWN_ALWAYS || o == 0) return 1;
    if (o == OWN_SB) return world_done(1);
    if (o <= 3) return world_done(0);
    if (o == W_ADVMUL || o == 9 || o == 10) return door_open();
    for (uint8_t v = 0; v < NWORLDS; v++) if (((worlds[o].prereq >> v) & 1) && !world_done(v)) return 0;
    return 1;
}
static uint8_t map_shown(uint8_t o) {
    return map_visible(o) && (o == OWN_ALWAYS || o == 0 || ((sv.revealed >> o) & 1));
}
static void wm_hud(uint8_t node);
static uint8_t E(uint8_t i, uint8_t o) { eown[i] = o; evis[i] = map_shown(o); return i; }
static uint8_t doornode;
/* The world map: 32 x 67 tiles (one and a half screens wide), the road snakes upward from home at the
   bottom, with at least 3 tiles of meadow beside it. Road bands are 13 rows apart, so the landmarks of two
   bands that are not neighbours are never on screen together (see lm_assign).
       Prime─────Div────────┐            y 7
                            │
     ┌──AdvAdd────≤───▓──AdvMul┘         y 20   (▓ the door)
     │
     └──Alg───────Imp───────┐            y 33
                            │
          Pow───────Mul─────┤            y 46
                            │
     Home───Tut───────Add───┘            y 59
             │
            Sbox                         y 64                                  */
static void wm_build(void) {
    uint8_t j1, j2, j3, j4, w;
    vmode = 1; mstride = 32; mw = 32; mh = 67;
    map_theme = WM_THEME; nn = 0; ne = 0; nlm = 0;
    add_node(5, 59, 0);                        /* home */
    add_lm(2, 60, LM_HOME);
    wnode[0] = add_node(12, 59, 0);            /* Tutorial */
    add_lm(9, 54, 0);
    E(add_edge(0, wnode[0], J_RIGHT, J_LEFT, 0), OWN_ALWAYS);
    sbnode = add_node(12, 64, map_shown(OWN_SB) ? 1 : 3);      /* the sandbox, below the Tutorial */
    add_lm(14, 62, LM_SANDBOX);
    E(add_edge(wnode[0], sbnode, J_DOWN, J_UP, 0), OWN_SB);
    wnode[1] = add_node(22, 59, 0);            /* Addition */
    add_lm(19, 54, 1);
    E(add_edge(wnode[0], wnode[1], J_RIGHT, J_LEFT, 0), 1);
    j1 = add_node(28, 46, 0);
    E(add_path(wnode[1], j1, 1, 28, 59, 0, 0, J_RIGHT, J_DOWN, 0), 2);
    wnode[2] = add_node(22, 46, 0);            /* Multiplication */
    add_lm(19, 41, 2);
    E(add_edge(j1, wnode[2], J_LEFT, J_RIGHT, 0), 2);
    wnode[3] = add_node(12, 46, 0);            /* Power */
    add_lm(9, 41, 3);
    E(add_edge(wnode[2], wnode[3], J_LEFT, J_RIGHT, 0), 3);
    j2 = add_node(28, 33, 0);
    E(add_edge(j1, j2, J_UP, J_DOWN, 0), 4);
    wnode[4] = add_node(22, 33, 0);            /* Implication */
    add_lm(19, 28, 4);
    E(add_edge(j2, wnode[4], J_LEFT, J_RIGHT, 0), 4);
    wnode[8] = add_node(12, 33, 0);            /* Algorithm */
    add_lm(9, 28, 8);
    E(add_edge(wnode[4], wnode[8], J_LEFT, J_RIGHT, 0), 8);
    j3 = add_node(3, 33, 0);
    E(add_edge(wnode[8], j3, J_LEFT, J_RIGHT, 0), 5);
    wnode[5] = add_node(8, 20, 0);             /* Advanced Addition */
    add_lm(5, 15, 5);
    E(add_path(j3, wnode[5], 1, 3, 20, 0, 0, J_UP, J_LEFT, 0), 5);
    wnode[6] = add_node(16, 20, 0);            /* <= */
    add_lm(13, 15, 6);
    E(add_edge(wnode[5], wnode[6], J_RIGHT, J_LEFT, 0), 6);
    doornode = add_node(20, 20, door_open() && ((sv.revealed >> W_ADVMUL) & 1) ? 0 : 6);
    E(add_edge(wnode[6], doornode, J_RIGHT, J_LEFT, 0), 6);
    wnode[7] = add_node(24, 20, 0);            /* Advanced Multiplication */
    add_lm(21, 15, 7);
    E(add_edge(doornode, wnode[7], J_RIGHT, J_LEFT, 0), W_ADVMUL);
    j4 = add_node(28, 20, 0);
    E(add_edge(wnode[7], j4, J_RIGHT, J_LEFT, 0), W_ADVMUL);
    wnode[9] = add_node(20, 7, 0);             /* Divisibility */
    add_lm(17, 2, 9);
    E(add_path(j4, wnode[9], 1, 28, 7, 0, 0, J_UP, J_RIGHT, 0), W_ADVMUL);
    wnode[10] = add_node(10, 7, 0);            /* Prime */
    add_lm(7, 2, 10);
    E(add_edge(wnode[9], wnode[10], J_LEFT, J_RIGHT, 0), W_ADVMUL);
    for (w = 0; w < NWORLDS; w++) nk[wnode[w]] = world_kind(w, map_shown(w) || (w > W_ADVMUL && map_shown(W_ADVMUL)));
}
/* reveal, with the road animation, everything that became visible since the last visit */
static void wm_reveal_new(uint8_t cur) {
    uint8_t o, i, any = 0;
    for (o = 1; o <= OWN_SB; o++) {
        if (o == 9 || o == 10) continue;               /* revealed together with Advanced Multiplication */
        if (!(o < NWORLDS || o == OWN_SB)) continue;
        if (!map_visible(o) || ((sv.revealed >> o) & 1)) continue;
        if (!any) {
            hud(o <= 3 ? "Tutorial complete!" : o == W_ADVMUL ? "The door opens!" : "New worlds open...",
                o <= 3 || o == W_ADVMUL ? "New worlds open..." : "");
            for (uint8_t j = 0; j < 40; j++) wait_vbl_done();
            music(M_MAP); any = 1;
        }
        if (o == W_ADVMUL) {
            pan_to(nx[doornode] * 8 + 4, ny[doornode] * 8 + 4);
            show_node(doornode, 0);
        }
        for (i = 0; i < ne; i++) if (eown[i] == o && !evis[i]) reveal_edge(i);
        if (o == OWN_SB) { pan_to(nx[sbnode] * 8 + 4, ny[sbnode] * 8 + 4); show_node(sbnode, 1); }
        else { pan_to(nx[wnode[o]] * 8 + 4, ny[wnode[o]] * 8 + 4); show_node(wnode[o], world_kind(o, 1)); }
        sv.revealed |= 1U << o;
        if (o == W_ADVMUL) {
            pan_to(nx[wnode[9]] * 8 + 4, ny[wnode[9]] * 8 + 4); show_node(wnode[9], world_kind(9, 1));
            pan_to(nx[wnode[10]] * 8 + 4, ny[wnode[10]] * 8 + 4); show_node(wnode[10], world_kind(10, 1));
            sv.revealed |= (1U << 9) | (1U << 10);
        }
    }
}
void door_message(void) BANKED;   /* house.c */
/* bottom line: always the wallet and a level count (the world's, or the whole game's) */
static void wm_hud(uint8_t node) {
    char a[48], b[21];
    uint8_t w = node_world(node), c, t, i;
    b[0] = C_COIN; num_str(b + 1, wallet(&sv)); strcat(b, "  Lvls ");
    if (w != 255) { c = world_count_s(&sv, w); t = worlds[w].count; }
    else { c = total_done(&sv); t = NLEVELS; }
    num_str(b + strlen(b), c); strcat(b, "/"); num_str(b + strlen(b), t);
    a[0] = 0;
    if (node == 0) { strcpy(a, "Home of "); strcat(a, sv.name); }
    else if (node == sbnode) strcpy(a, "Sandbox");
    else if (node == doornode && nk[node] == 6) strcpy(a, "A locked door");
    else if (w != 255) {
        for (i = 0; i < 47 && worlds[w].name[i]; i++) a[i] = worlds[w].name[i];
        a[i] = 0;
        if (!world_unlocked(w)) {
            char p[8];
            p[0] = ' '; p[1] = C_LOCK; num_str(p + 2, price[w]); { uint8_t l = strlen(p); p[l] = C_COIN; p[l + 1] = 0; }
            fit_title(a, 20 - strlen(p));
            strcat(a, p);
        }
    }
    hud(a, b);
}
/* the first tactic a world needs that the player has not unlocked yet, or 255 */
static uint8_t missing_tactic(uint8_t w) {
    uint32_t m = world_req_tacs[w];
    done_flags = sv.done;
    for (uint8_t t = 0; t < NTACTICS; t++) if (((m >> t) & 1) && !tactic_unlocked(t)) return t;
    return 255;
}
/* returns 1 if unlocked */
static uint8_t unlock_world(uint8_t w) {
    char a[48], b[21];
    uint8_t t = missing_tactic(w);
    for (uint8_t v = 0; v < NWORLDS; v++)
        if (((worlds[w].prereq >> v) & 1) && !world_done(v)) {
            /* the road is open, but the world builds on one that is not complete yet */
            uint8_t i;
            strcpy(a, "First complete");
            for (i = 0; worlds[v].mname[i] && i < 18; i++) b[i] = worlds[v].mname[i];
            b[i] = 0;
            hud(a, b); sfx(SFX_ERR); return 0;
        }
    if (t != 255) {
        uint8_t ti = tactic_intro_level(t);
        strcpy(a, "Needs "); strcat(a, tactic_names[t]);
        strcpy(b, "From "); strcat(b, worlds[levels[ti].world].mname);
        hud(a, b); sfx(SFX_ERR); return 0;
    }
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
    cur = (sv.last_world < NWORLDS && map_shown(sv.last_world)) ? wnode[sv.last_world] : 0;
    if (start_sandbox) { cur = sbnode; start_sandbox = 0; }
    while (1) {
        wm_build();
        hero_at(cur);
        map_enter(hx, hy); wm_hud(cur);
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
