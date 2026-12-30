#pragma bank 3
/* Overworld: title, save files, world map, level maps, coins. */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "mapgfx.h"
#include "npc.h"

#include "draft.h"
uint8_t play_level(uint8_t lvl) BANKED;
void gfx_draft(void) BANKED;       /* gfxload.c */
void house_rooms(void) BANKED;          /* rooms.c */
void medal_award(uint8_t w) BANKED;
#include "menu.h"
void sb_enter(void) NONBANKED;
extern uint8_t proof_steps;
uint16_t text_len(uint16_t id);

/* ------------------------------------------------------------ save files */
#include "save.h"
#define SRAM ((uint8_t *)0xA000)

static uint8_t world_count_s(const Save *s, uint8_t w) {
    uint8_t c = 0;
    for (uint8_t i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) c += s->done[i] ? 1 : 0;
    return c;
}
/* complete: every level done; Fermat's Last Theorem does not count (only the claude tactic proves it) */
static uint16_t wdone;           /* bit w: world w is complete; refresh_done() brings it up to date */
static void refresh_done(void) {
    uint8_t w, i, n;
    uint16_t bit = 1;
    const uint8_t *d = sv.done;
    wdone = 0;
    for (w = 0, i = 0; w < NWORLDS; w++, bit <<= 1) {
        wdone |= bit;
        for (n = worlds[w].count; n; n--, i++, d++) if (!*d && i != FLT_LEVEL) wdone &= ~bit;
    }
}
/* wdone, by which places open, leaves Fermat's Last Theorem out; for its medal and check mark Power World needs it too */
#define W_POWER 3
#define world_done(w) ((uint8_t)((wdone >> (w)) & 1) && ((w) != W_POWER || sv.done[FLT_LEVEL]))
static uint8_t missing_tactic(uint8_t w);
/* a world opens by itself once the worlds it builds on are complete (and its tactics are known) */
static uint8_t world_unlocked(uint8_t w) {
    if (w == 0) return 1;
    if (worlds[w].prereq & ~wdone) return 0;
    return missing_tactic(w) == 255;
}
static uint8_t level_unlocked(uint8_t i) {
    uint8_t w = levels[i].world;
    return i == worlds[w].first || sv.done[i - 1] || sv.done[i];
}
static uint8_t total_done(const Save *s) { uint8_t c = 0; for (uint8_t i = 0; i < NLEVELS; i++) c += s->done[i] ? 1 : 0; return c; }

/* ------------------------------------------------------------ graphics helpers */
static void fade_out(void) {
    static const uint8_t p[] = {0x90, 0x40, 0x00};
    for (uint8_t i = SKIP ? 2 : 0; i < 3; i++) { BGP_REG = p[i]; OBP0_REG = p[i]; for (uint8_t j = 0; j < 3; j++) wait_vbl_done(); }
}
static void fade_in(void) {
    static const uint8_t p[] = {0x40, 0x90, 0xE4};
    for (uint8_t i = SKIP ? 2 : 0; i < 3; i++) { for (uint8_t j = 0; j < 3; j++) wait_vbl_done(); BGP_REG = p[i]; OBP0_REG = i == 2 ? 0xE0 : p[i]; }
}
/* white from the next frame on. The picture must be gone before split_set or new tiles change what its cells mean */
static void blank(void) { wait_vbl_done(); BGP_REG = 0; OBP0_REG = 0; }
static void rims_off(void);
static void text_mode(void) {
    if (BGP_REG) blank();
    split_set(0);
    HIDE_SPRITES; rims_off(); HIDE_WIN; SCX_REG = 0; SCY_REG = 0;
    lcd_off();
    gfx_font(0); gfx_font(1);            /* the maps overwrite both halves of the font, the title and medals the inverse one */
    vw_forget();
    cls(); flush(); lcd_on();
    BGP_REG = 0xE4;
}

/* ------------------------------------------------------------ scrolling maps */
#define MH 15
#define MAXW 96
#define MAXN 20
typedef struct { uint8_t a, b, n, da, db; uint8_t px[5], py[5]; } Edge;
static uint8_t mw, mh = MH, map_theme;
static uint8_t stage;           /* the world map: how much of the island is uncovered (see find_stage) */
static uint8_t vmode;           /* 1: the world map, one screen wide, scrolling vertically */
static uint8_t mstride = MAXW;  /* row length of the map buffer */
static uint8_t nn, nx[MAXN], ny[MAXN], nk[MAXN];    /* nk: 0 path point or under the clouds, 1 circle, 2 done, 3 a dot, 4 locked */
static uint8_t ne; static Edge ed[MAXN]; static uint8_t evis[MAXN];
static uint8_t ncell[MAXN];                         /* what the map picture has under each node */
extern MapGfx mg;               /* common.c */
uint8_t mg_line(uint8_t l, uint8_t up, uint8_t from, uint8_t max);
void mg_full(uint8_t lo, uint8_t hi);
#include "modemem.h"
#define MB(y,x) MM.raw[(uint16_t)(y)*mstride+(x)]   /* the world map uses more than the scratch area */
static uint16_t cam, camy;
static uint8_t fast;             /* the hero runs, four pixels a frame */
static uint8_t col_lo, col_hi;   /* drawn columns (horizontal maps) or rows (the world map) */

static uint8_t add_node(uint8_t x, uint8_t y, uint8_t k) { nx[nn] = x; ny[nn] = y; nk[nn] = k; return nn++; }
static uint32_t nperf;      /* nodes of perfect levels / worlds: a black disc. It is wider than its cell; sprites draw the edge (rims_show) */
#define RIMS 12             /* sprites 12-27: four for each of at most four discs (win_slide in npc.c and the menu hide them) */
static uint8_t rim_n, rim_i[13];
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
/* the tile in the middle of a node's disc */
static uint8_t node_tile(uint8_t i) {
    switch (nk[i]) {
        case 1: return MT_OPEN;
        case 2: return (nperf >> i) & 1 ? MT_PERFECT : MT_DONE;
        case 3: return MT_CLOSED;
        case 4: return MT_LOCK;
    }
    return ncell[i];
}
/* the map buffer: the finished picture from ROM, and the state of every node */
static void compute_map(void) {
    far_copy(&mg, &mapgfx[map_theme], sizeof(mg), MAPTAB_BANK);
    far_copy(MM.raw, mg.cells, (uint16_t)mh * mstride, mg.cbank);
    rim_n = 0;
    for (uint8_t i = 0; i < nn; i++) {
        uint8_t *p = &MB(ny[i], nx[i]); ncell[i] = *p; *p = node_tile(i);
        if (*p == MT_PERFECT && rim_n < sizeof(rim_i)) rim_i[rim_n++] = i;
    }
}

static void draw_col(uint8_t x) {
    uint8_t col[MH], *p = &MB(0, x);
    for (uint8_t y = 0; y < MH; y++, p += MAXW) col[y] = *p;
    set_bkg_tiles(x & 31, 0, 1, MH, col);
}
static void draw_row(uint8_t y) { set_bkg_tiles(0, y & 31, mw, 1, &MB(y, 0)); }
static void draw_line(uint8_t k) { if (vmode) draw_row(k); else draw_col(k); }
static void set_cell(uint8_t x, uint8_t y, uint8_t t) {
    uint8_t k = vmode ? y : x;
    MB(y,x) = t;
    if (k >= col_lo && k < col_hi) set_bkg_tile_xy(x & 31, y & 31, t);
}
/* Tiles: at most as many as fit in video memory are loaded, those of the lines tl_lo..tl_hi (rows of the island,
   columns of a world): the ones on screen and one more in the direction of travel, fetched a few tiles per frame */
static uint8_t tl_lo, tl_hi, tl_next, tl_done;       /* tl_next: the line being fetched, tl_done: how many of its tiles */
#define TL_CHUNK 7
static void fetch(uint8_t l, uint8_t up, uint8_t max) {
    uint8_t left;
    if (l != tl_next) { tl_next = l; tl_done = 0; }
    if (up) { if (l + (vmode ? 16 : 21) < tl_hi) tl_hi = l + (vmode ? 16 : 21); }       /* the lines given up for it */
    else if (l >= (vmode ? 16 : 21) && l - (vmode ? 16 : 21) > tl_lo) tl_lo = l - (vmode ? 16 : 21);
    left = mg_line(l, up, tl_done, max);
    tl_done += max;
    if (!left) { if (up) tl_lo = l; else tl_hi = l; tl_next = 255; }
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
        if (!stage) cam = 24;                  /* a new game: home and the villa side by side */
    } else {
        uint16_t maxc = (uint16_t)mw * 8 - 160;
        camy = 0; cam = px > 80 ? px - 80 : 0;
        if (cam > maxc) cam = maxc;
    }
}
static void cam_regs(void) { CRITICAL { map_scx = (uint8_t)cam; map_scy = (uint8_t)camy; } }
static void cam_to(uint16_t px, uint16_t py) {
    uint8_t lo, hi, lim = vmode ? mh : mw;
    uint16_t was = vmode ? camy : cam, now;
    cam_set(px, py);
    now = vmode ? camy : cam;
    lo = vmode ? camy >> 3 : cam >> 3; hi = lo + (vmode ? 16 : 21);
    if (hi > lim) hi = lim;
    while (tl_hi < hi - 1) fetch(tl_hi + 1, 0, 255);
    while (tl_lo > lo) fetch(tl_lo - 1, 1, 255);
    /* (not before the line it replaces has left the screen for good) */
    if (now > was) { if (tl_hi == hi - 1 && hi < lim && (now & 7) >= (fast ? 4 : 2)) fetch(hi, 0, TL_CHUNK); }
    else if (now < was) { if (tl_lo == lo && lo) fetch(lo - 1, 1, TL_CHUNK); }
    while (col_hi < hi) { draw_line(col_hi); col_hi++; }
    while (col_lo > lo) { col_lo--; draw_line(col_lo); }
    if (col_hi - col_lo > 31) { if (col_lo < lo) col_lo = lo; else col_hi = col_lo + 31; }
    cam_regs();
}
static void cam_reset(uint16_t px, uint16_t py) {
    uint8_t lim = vmode ? mh : mw;
    cam_set(px, py);
    col_lo = vmode ? camy >> 3 : cam >> 3; col_hi = col_lo + (vmode ? 16 : 21); if (col_hi > lim) col_hi = lim;
    tl_lo = col_lo; tl_hi = col_hi - 1; tl_next = 255;
    mg_full(tl_lo, tl_hi);
    for (uint8_t k = col_lo; k < col_hi; k++) draw_line(k);
    cam_regs();
}

/* ------------------------------------------------------------ hero sprite */
static uint16_t hx, hy; static uint8_t hdir, hanim, hflip;
/* the person of the world, sprites 4-7: they come and go with the start of the map. On the world map, the man who
   blocks the avenue before the Tutorial is complete */
static uint8_t guard;            /* on the world map: NPC_ROAD, NPC_SB (the man before the sandbox) or 0 */
static uint8_t guard_x, guard_in; static uint16_t guard_y;      /* where he is; his tiles are loaded */
static void npc_show(void) {
    static uint8_t clock;
    uint8_t k, f = ++clock & 32 && !(vmode && guard >= NPC_GREGOR) ? 4 : 0, x = 0, y = 0;
    if (!vmode) { if (cam < NPC_X + 16) { x = NPC_X + 8 - (uint8_t)cam; y = NPC_Y + 16; } }
    else if (camy + 104 >= guard_y && camy < guard_y) {
        x = guard_x + 8 - (uint8_t)cam; y = (uint8_t)(guard_y - camy) + 16;
        /* further up the island other tiles use his slots (GUARD_FROM in gfx_maps.py) */
        if (!guard_in) { if (guard >= NPC_GREGOR) npc_frame(guard, 0); else npc_load(guard); guard_in = 1; }
    } else guard_in = 0;
    for (k = 0; k < 4; k++) {
        set_sprite_tile(4 + k, NPC_SLOT + f + k);
        if (!y) move_sprite(4 + k, 0, 0); else move_sprite(4 + k, x + (k & 1) * 8, y + (k >> 1) * 8);
    }
}
static uint8_t hero_in;          /* the hero is inside a building: not shown */
static void rims_off(void) { for (uint8_t k = RIMS; k < RIMS + 16; k++) shadow_OAM[k].y = 0; }
/* the edges of the black discs in sight, but not where the hero stands (he would be behind them) and not at the lower border */
static void rims_show(void) {
    static uint8_t used;             /* sprites in use */
    uint8_t s = RIMS, i, k, x, y, cx = cam >> 3, cy = camy >> 3, fx = 12 - ((uint8_t)cam & 7), fy = 4 - ((uint8_t)camy & 7);
    uint8_t gx = (uint8_t)(hx - cam) + 8 - 13, gy = (uint8_t)(hy - camy) - 16;      /* the hero, and how far he reaches */
    uint8_t gx2 = guard_x - (uint8_t)cam + 3, gy2 = (uint8_t)(guard_y - camy) - 4;
    OAM_item_t *o = &shadow_OAM[RIMS];
    for (k = 0; k < rim_n && s < RIMS + 16; k++) {
        i = rim_i[k];
        x = nx[i] + 1 - cx; if (x > 21) continue;              /* (eight bits only: this runs with every step of the hero) */
        y = ny[i] + 1 - cy; if (y > 15) continue;
        x = (uint8_t)(x << 3) - 8 + fx;                        /* its middle, 8 more */
        y = (uint8_t)(y << 3) - 8 + fy; if (y > 113) continue;
        if (!hero_in && (uint8_t)(x - gx) < 27 && (uint8_t)(y - gy) < 24) continue;
        if (guard && (uint8_t)(x - gx2) < 27 && (uint8_t)(y - gy2) < 24) continue;     /* (nor somebody who walks past) */
        o->x = x - 8; o->y = y + 8; o->tile = MT_RIM; o->prop = 0; o++;
        o->x = x; o->y = y + 8; o->tile = MT_RIM; o->prop = S_FLIPX; o++;
        o->x = x - 8; o->y = y + 16; o->tile = MT_RIM; o->prop = S_FLIPY; o++;
        o->x = x; o->y = y + 16; o->tile = MT_RIM; o->prop = S_FLIPX | S_FLIPY; o++;
        s += 4;
    }
    for (k = s; k < used; k++, o++) o->y = 0;
    used = s;
}
static void hero_show(void) {
    if (!vmode || guard) npc_show();
    rims_show();
    uint8_t base_t = (hdir * 2 + hanim) * 4;
    uint8_t sx = (uint8_t)(hx - cam), sy = (uint8_t)(hy - camy) + 4;
    if (hero_in || hx < cam || hx - cam > 168 || hy < camy || hy - camy > 116) { for (uint8_t k = 0; k < 4; k++) move_sprite(k, 0, 0); return; }
    for (uint8_t k = 0; k < 4; k++) {
        uint8_t kk = hflip ? (k ^ 1) : k;
        set_sprite_tile(k, base_t + kk);
        set_sprite_prop(k, hflip ? S_FLIPX : 0);
        move_sprite(k, sx + (k & 1) * 8, sy + (k >> 1) * 8);
    }
}
/* n steps of one pixel in direction d (a pad button) */
static void stroll(uint8_t d, uint8_t n) {
    hdir = d & (J_LEFT | J_RIGHT) ? 2 : d & J_UP ? 1 : 0; hflip = d == J_LEFT;
    while (n--) {
        if (d == J_RIGHT) hx++; else if (d == J_LEFT) hx--; else if (d == J_DOWN) hy++; else hy--;
        if (SKIP) { if (n & 7) continue; cam_to(hx, hy); if (!n) hero_show(); continue; }
        if (!(n & 7)) hanim ^= 1;
        if (!(n & 15)) sfx(SFX_STEP);
        cam_to(hx, hy); hero_show(); wait_vbl_done();
    }
}
static void stand(void) { hdir = 0; hanim = 0; hflip = 0; hero_show(); }
static void hero_at(uint8_t i) { hx = nx[i] * 8 + 4; hy = ny[i] * 8 + 4; hdir = 0; hanim = 0; hflip = 0; }
/* walking: the direction pressed once more makes him run (fast: until he arrives); B held, a little */
static void walk_edge(const Edge *e, uint8_t forward) {
    uint8_t s, n = e->n, steps = 0, up = 0, k;
    for (s = 0; s + 1 < n; s++) {
        uint8_t i1 = forward ? s + 1 : n - 2 - s;
        uint16_t x1 = e->px[i1] * 8 + 4, y1 = e->py[i1] * 8 + 4;
        while (hx != x1 || hy != y1) {
            if (hx < x1) { hx++; hdir = 2; hflip = 0; } else if (hx > x1) { hx--; hdir = 2; hflip = 1; }
            else if (hy < y1) { hy++; hdir = 0; } else { hy--; hdir = 1; }
            steps++;
            if (SKIP) { if (!(steps & 7)) cam_to(hx, hy); continue; }
            if ((steps & 7) == 0) hanim ^= 1;
            if ((steps & (fast ? 31 : 15)) == 0) sfx(SFX_STEP);
            if (steps & (fast ? 3 : 1)) {
                if (fast) continue;
                k = key_down();
                if (k & J_B) continue;
                if (!(k & (J_UP | J_DOWN | J_LEFT | J_RIGHT))) up = 1; else if (up) fast = 1;
            }
            cam_to(hx, hy); hero_show();
            wait_vbl_done();
        }
    }
    cam_to(hx, hy);
    hdir = 0; hanim = 0; hero_show();
}
static uint8_t blocked;    /* try_move met a road that is not open yet */
/* a road that is not open yet: the hero goes a few steps and is back */
static void bump(uint8_t d, uint8_t n) {
    if (SKIP) { sfx(SFX_ERR); return; }
    stroll(d, n);
    stroll(d & (J_LEFT | J_RIGHT) ? d ^ (J_LEFT | J_RIGHT) : d ^ (J_UP | J_DOWN), n);
    stand();
}
static uint8_t try_move(uint8_t cur, uint8_t d) {
    blocked = 0;
    for (uint8_t i = 0; i < ne; i++) {
        const Edge *e = &ed[i];
        if (!evis[i]) {
            if ((e->a == cur && e->da == d) || (e->b == cur && e->db == d)) blocked = 1;
            continue;
        }
        if ((e->a == cur && e->da == d) || (e->b == cur && e->db == d)) {
            uint8_t fwd = e->a == cur && e->da == d;
            walk_edge(e, fwd);
            return fwd ? e->b : e->a;
        }
    }
    return cur;
}
#define NORTH (camy < 240 && ((sv.revealed >> 6) & 1))          /* where he is in sight: he and the man in the south take turns with the tiles */
static void set_guard(void);
/* glide the camera so that it centres (tx, ty) */
static void pan_to(uint16_t tx, uint16_t ty) {
    uint16_t cx = cam + 80, cy = camy + 60;
    cam_set(tx, ty); tx = cam + 80; ty = camy + 60;      /* the clamped target */
    cam_set(cx, cy);
    while (cx != tx || cy != ty) {
        if (cx < tx) cx += (tx - cx > 4) ? 4 : tx - cx; else if (cx > tx) cx -= (cx - tx > 4) ? 4 : cx - tx;
        if (cy < ty) cy += (ty - cy > 4) ? 4 : ty - cy; else if (cy > ty) cy -= (cy - ty > 4) ? 4 : cy - ty;
        cam_to(cx, cy); if (vmode && (guard == NPC_GREGOR) != NORTH) set_guard();       /* the one who is in sight has the tiles */
        if (SKIP) continue;
        hero_show(); wait_vbl_done();
    }
    hero_show();
}
static void show_node(uint8_t n, uint8_t kind) {
    nk[n] = kind; set_cell(nx[n], ny[n], node_tile(n));
    sfx(SFX_MAGIC);
    pause_for(16);
}

/* ------------------------------------------------------------ HUD on the window layer */
static void num_str(char *b, uint16_t v) {
    char t[6]; uint8_t k = 5; t[5] = 0;
    do { t[--k] = '0' + v % 10; v /= 10; } while (v);
    strcpy(b, t + k);
}

static uint8_t can_open(uint8_t o);
static uint8_t gnode;          /* the stop beside Gregor */
static void set_guard(void) {
    npc_left = 0;
    guard = NORTH ? NPC_GREGOR : !stage ? (can_open(1) ? 0 : NPC_ROAD) : sv.met & MET_SB ? 0 : NPC_SB;
    guard_in = 0;
    if (guard == NPC_GREGOR) {
        if ((sv.revealed >> 7) & 1) { guard_x = GR_X2; guard_y = GR_Y2; } else { guard_x = GR_X; guard_y = GR_Y; }
    } else if (guard == NPC_ROAD) { guard_x = ROAD_X; guard_y = ROAD_Y; } else { guard_x = SB_X; guard_y = SB_Y; }
}
/* leaves the picture blank if it was; the text at the bottom comes afterwards */
static void map_enter(uint16_t px, uint16_t py) {
    uint8_t pal = BGP_REG;
    if (pal) blank();
    split_set(0);
    lcd_off();
    gfx_hero(24);               /* proportional text overwrites the hero */
    gfx_states();
    if (!vmode) gfx_draft();
    compute_map();
    cam_reset(px, py);
    for (uint8_t k = 4; k < 12; k++) { move_sprite(k, 0, 0); set_sprite_prop(k, 0); }
    guard = 0;
    if (!vmode) npc_load(map_theme); else set_guard();
    move_win(7, 120);
    SHOW_WIN; SHOW_SPRITES;
    hero_show();
    split_set(1);
    lcd_on();
    if (pal) { BGP_REG = pal; OBP0_REG = 0xE0; }
}

/* ------------------------------------------------------------ menus (text mode) */

/* warn when the level's usual proof needs theorems the player has not proved (and cannot re-prove there) */
uint8_t warn_missing_b(uint8_t li) BANKED;   /* house.c */
static uint8_t warn_missing(uint8_t li) { done_flags = sv.done; return warn_missing_b(li); }

/* ------------------------------------------------------------ level map */
static uint8_t lm_world;
/* road shape inside each world (row of each level) */
extern const uint8_t lvl_y[NWORLDS][13];   /* worldtab.c */
#define open_kind(li) (draft_has(li) ? 4 : 1)       /* 4: the lock of the island is three dots here (gfx_draft) */
static void lm_build(uint8_t w) {
    uint8_t n = worlds[w].count, f = worlds[w].first, i;
    lm_world = w; map_theme = w;
    vmode = 0; mstride = MAXW; mh = MH;
    nn = 0; ne = 0;
    mw = 14 + 6 * n;
    add_node(3, 9, 0);                       /* the first stop, inside the door */
    nperf = 0;
    for (i = 0; i < n; i++) {
        uint8_t li = f + i;
        if (add_node(10 + 6 * i, lvl_y[w][i], sv.done[li] ? 2 : level_unlocked(li) ? open_kind(li) : 3) && sv.done[li] == PERFECT) nperf |= 1UL << (i + 1);
    }
    add_edge4(0, 1, 8, 9, 8, ny[1], 1);
    for (i = 0; i + 1 < n; i++) {
        uint8_t xa = nx[1 + i];
        add_edge4(1 + i, 2 + i, xa + 3, ny[1 + i], xa + 3, ny[2 + i], sv.done[f + i]);
    }
}
void lm_hud_b(uint8_t w, uint8_t k) BANKED;     /* shop.c (bank 3 is full) */
#define lm_hud(k) lm_hud_b(lm_world, k)

/* entering a level: the hero throws up both arms, and the screen goes black in a circle while the music climbs up to that of the level */
void sweep(uint8_t boss) BANKED;         /* sweep.c */
static void lets_go(uint8_t boss) {            /* 2: Fermat's Last Theorem, which is Claude's: his music, and one hand of the clock */
    jingle(boss == 2 ? JG_ENTER_CLAUDE : boss ? JG_ENTER_BOSS : JG_ENTER);
    if (SKIP) { fade_out(); return; }
    hero_pose(1); hdir = 0; hanim = 0; hflip = 0; hero_show();
    pause_for(16);
    sweep(boss == 1);
}
/* the second file is for trying things out: A B A B wins the level (see cheat() in screens.c). Here, on its circle: 0 only A, 1 all four, 2 less */
static uint8_t abab(void) {
    for (uint8_t n = 0, t; n < 3; n++) {
        for (t = 24; t && !(getkey() & (n == 1 ? J_A : J_B)); t--) ;
        if (!t) return n ? 2 : 0;
    }
    return 1;
}
/* the full explanation of a world, told by its person */
void world_help(uint8_t w, uint8_t k) BANKED;      /* npc.c: about the world, then about its k-th level (0: none) */
#define DOOR_WAY 36          /* from the door to the first stop, in pixels */
static void level_map(uint8_t w) {
    uint8_t cur, f = worlds[w].first, n = worlds[w].count, win = 0;       /* win: the cheat file, UP or DOWN on a level's circle */
    lm_build(w);
    cur = 0;                 /* one always comes in by the door */
    hero_at(0);
    hy += DOOR_WAY;
    map_enter(hx, hy); lm_hud(cur);
    music(M_LVL + w); sfx(SFX_CLOSE);
    fade_in();
    stroll(J_UP, DOOR_WAY);
    if (!(sv.met & MET_WORLD(w)) && !world_done(w)) {        /* the first time: what this world is about */
        hdir = 1; hero_show();
        sv.met |= MET_WORLD(w); slot_write();
        help_rises(); text_mode(); world_help(w, 0);
        map_enter(hx, hy); hdir = 1; hero_show(); lm_hud(0);
    }
    else hero_show();
    wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & (J_UP | J_DOWN | J_LEFT | J_RIGHT)) {
            uint8_t d = (k & (J_RIGHT | J_DOWN)) ? J_RIGHT : J_LEFT, n2;
            if (cur && (k & (J_UP | J_DOWN)) && cur_slot == CHEAT_SLOT) { win = 1; k = J_A; goto level; }
            if (!cur) {
                if (k & J_DOWN) { stroll(J_DOWN, DOOR_WAY); sfx(SFX_OPEN); fade_out(); return; }     /* out of the door */
                if (k & J_UP) { hdir = 1; hero_show(); wait_release(); continue; }
                hdir = 0;
            }
            n2 = try_move(cur, d);
            if (n2 != cur) {
                cur = n2;
                /* running, with the button still down: on past the next levels */
                while (fast && (key_down() & k) && (n2 = try_move(cur, d)) != cur) cur = n2;
                fast = 0;
                lm_hud(cur);
            } else if (blocked) bump(d, 20); else { sfx(SFX_ERR); hero_show(); }
            wait_release();
        }
        if (k & J_B) { sfx(SFX_OPEN); fade_out(); return; }
        if (k & J_SELECT) {
            sfx(SFX_MOVE); text_mode(); world_help(w, cur);
            map_enter(hx, hy); lm_hud(cur); wait_release();
        }
        if (k & J_START) {
            if (map_menu(M_LVL + w)) { map_enter(hx, hy); lm_hud(cur); wait_release(); }
        }
        if ((k & J_A) && cur == 0) {
            hdir = 1; hero_show();
            uint8_t j = f;
            while (j < FLT_LEVEL && sv.done[j]) j++;
            npc_talk(w, world_done(w) ? TALK_DONE : w == W_POWER && j == FLT_LEVEL ? TALK_GREET : TALK_HINT);         /* only Fermat's Last Theorem is left: another hint */
            lm_hud(0);
        }
        if (!cur || cam < 60) npc_show();
        level:
        if ((k & J_A) && cur > 0) {
            uint8_t li = f + cur - 1;
            uint8_t was_done = sv.done[li], wdone_before = world_done(w), ok, quick = 0;
            if (cur_slot == CHEAT_SLOT) { quick = win ? 1 : abab(); win = 0; if (quick == 2) continue; }
            if (quick) { cheat_win(li); sv.last_world = w; sv.last_level = cur - 1; ok = 1; }
            else {
                lets_go(li == FLT_LEVEL ? 2 : boss_level(li));
                hero_pose(0);
                if (!warn_missing(li)) {
                    map_enter(hx, hy); lm_hud(cur); fade_in(); wait_release();
                    continue;
                }
                sv.last_world = w; sv.last_level = cur - 1; slot_write();
                text_mode();
                music(li == FLT_LEVEL ? M_CLAUDE : boss_level(li) ? M_BOSS : M_BATTLE);
                done_flags = sv.done;
                ok = play_level(li);
                if (!ok) music(M_LVL + w);        /* else after the results */
            }
            if (ok) {
                if (!sv.done[li]) sv.done[li] = 1;
                refresh_done();
                uint8_t wclear = !wdone_before && world_done(w);
                if (quick) sfx(SFX_COIN);
                level_result(li, proof_steps, was_done, quick);     /* the score, and saves */
                if (wclear) { medal_award(w); fade_out(); return; }       /* on to the world map */
                if (!quick) { fade_out(); lcd_off(); gfx_font(0); }       /* (the results are drawn into the font's tiles) */
                nk[cur] = 2;
                if (sv.done[li] == PERFECT) nperf |= 1UL << cur;
                map_enter(hx, hy); lm_hud(cur);
                if (!quick) fade_in();
                if (!was_done && cur < n) {
                    /* the next level's circle appears and the hero walks there */
                    pause_for(20);
                    show_node(cur + 1, 1);
                    evis[cur] = 1;
                    walk_edge(&ed[cur], 1);
                    cur++;
                    sv.last_level = cur - 1; slot_write();
                    lm_hud(cur);
                }
            } else {
                if (!sv.done[li]) nk[cur] = open_kind(li);
                fade_out(); map_enter(hx, hy); lm_hud(cur); fade_in();
            }
            wait_release();
        }
    }
}

/* ------------------------------------------------------------ world map */

static uint8_t wnode[NWORLDS];
static uint8_t node_world(uint8_t node) {
    for (uint8_t w = 0; w < NWORLDS; w++) if (wnode[w] == node) return w;
    return 255;
}
static uint8_t world_kind(uint8_t w) {
    if (!((sv.revealed >> w) & 1)) return 0;
    if (!world_unlocked(w)) return 4;
    return world_done(w) ? 2 : 1;
}
static uint8_t sbnode, shopnode;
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
/* The island lies under a sea of clouds. A world is uncovered once all the worlds it builds on are complete, the shop
   together with Addition after the Tutorial, and the sandbox once every world is complete and the man before it is paid. sv.revealed bit w: world w
   (bit 11: the sandbox) has been uncovered. The sets that can occur are the stages of art/island.py: each has a map. */
#define OWN_SB 11
#define ALL_DONE (!(~wdone & ((1U << NWORLDS) - 1)))
static uint8_t can_open(uint8_t o) {
    if (o == OWN_SB) return ALL_DONE && (sv.met & MET_SB);
    return !(worlds[o].prereq & ~wdone);
}
/* the stage for sv.revealed; files of earlier builds may have more or other places open than this one allows */
static const uint16_t stage_mask[NSTAGE] = STAGE_MASKS;
static void find_stage(void) {
    uint16_t m = 1;
    uint8_t o;
    if (((sv.revealed >> OWN_SB) & 1) && ALL_DONE) sv.met |= MET_SB;     /* open in an earlier build: it stays open */
    for (o = 1; o <= OWN_SB; o++) if (((sv.revealed >> o) & 1) && can_open(o)) m |= 1U << o;
    for (stage = NSTAGE - 1; stage && (stage_mask[stage] & ~m); stage--) ;
    sv.revealed = stage_mask[stage];
}
static void wm_hud(uint8_t node);
static void E(uint8_t i, uint8_t o) { evis[i] = (uint8_t)((sv.revealed >> o) & 1); }
/* The island: 32 x 77 tiles, from home at the bottom up to the temple. The pictures (gfx_maps.py, art/island.py)
   already have the roads and buildings; here are the places and which way one can walk. Every node is in front of its
   building's door.
       Prime─────Div────────┐            y 7
                            │
     ┌AdvAdd────≤─────.─────AdvMul       y 20 (Gregor)
     └────────┐                          y 26
        Alg───┴───Imp───────┐            y 33 (Algorithm World is optional)
                            │            (a bridge)
          Pow───────Mul─────┤            y 46
              Add───────────┘            y 54
        Shop───┼──────Sandbox            y 62
        Home───┴───Tut (Villa Maria)     y 71   */
static void wm_build(void) {
    uint8_t c1, c2, j1, j2, w, i;
    refresh_done();
    find_stage();
    vmode = 1; mstride = 32; mw = 32; mh = ISLAND_H;
    map_theme = ISLAND + stage; nn = 0; ne = 0;
    add_node(7, 71, 3);                        /* home */
    c1 = add_node(13, 71, 0);                  /* the two crossings of the avenue */
    c2 = add_node(13, 62, 0);
    wnode[0] = add_node(19, 71, 0);            /* Tutorial */
    shopnode = add_node(7, 62, (sv.revealed >> 1) & 1 ? 3 : 0);
    sbnode = add_node(22, 62, (sv.revealed >> OWN_SB) & 1 ? 3 : 0);
    wnode[1] = add_node(13, 54, 0);            /* Addition */
    E(add_edge(0, c1, J_RIGHT, J_LEFT, 0), 0);
    E(add_edge(c1, wnode[0], J_RIGHT, J_LEFT, 0), 0);
    E(add_edge(c1, c2, J_UP, J_DOWN, 0), 1);
    E(add_edge(c2, shopnode, J_LEFT, J_RIGHT, 0), 1);
    E(add_edge(c2, sbnode, J_RIGHT, J_LEFT, 0), OWN_SB);
    E(add_edge(c2, wnode[1], J_UP, J_DOWN, 0), 1);
    j1 = add_node(28, 46, 0);
    E(add_path(wnode[1], j1, 1, 28, 54, 0, 0, J_RIGHT, J_DOWN, 0), 2);
    wnode[2] = add_node(22, 46, 0);            /* Multiplication */
    E(add_edge(j1, wnode[2], J_LEFT, J_RIGHT, 0), 2);
    wnode[3] = add_node(12, 46, 0);            /* Power */
    E(add_edge(wnode[2], wnode[3], J_LEFT, J_RIGHT, 0), 3);
    j2 = add_node(28, 33, 0);
    E(add_edge(j1, j2, J_UP, J_DOWN, 0), 4);
    wnode[4] = add_node(22, 33, 0);            /* Implication */
    E(add_edge(j2, wnode[4], J_LEFT, J_RIGHT, 0), 4);
    wnode[8] = add_node(12, 33, 0);            /* Algorithm */
    j2 = add_node(17, 33, 0);                  /* where the road goes on to the north */
    E(add_edge(wnode[4], j2, J_LEFT, J_RIGHT, 0), 8);
    E(add_edge(j2, wnode[8], J_LEFT, J_RIGHT, 0), 8);
    wnode[5] = add_node(5, 20, 0);             /* Advanced Addition */
    i = add_path(j2, wnode[5], 2, 17, 26, 3, 26, J_UP, J_LEFT, 0);
    ed[i].px[3] = 3; ed[i].py[3] = 20; ed[i].px[4] = 5; ed[i].py[4] = 20; ed[i].n = 5;       /* (three corners) */
    E(i, 5);
    wnode[6] = add_node(13, 20, 0);            /* <= */
    E(add_edge(wnode[5], wnode[6], J_RIGHT, J_LEFT, 0), 6);
    wnode[7] = add_node(24, 20, 0);            /* Advanced Multiplication */
    gnode = add_node(18, 20, 0);
    E(add_edge(wnode[6], gnode, J_RIGHT, J_LEFT, 0), 7);
    E(add_edge(gnode, wnode[7], J_RIGHT, J_LEFT, 0), 7);
    wnode[9] = add_node(20, 7, 0);             /* Divisibility */
    E(add_path(wnode[7], wnode[9], 2, 28, 20, 28, 7, J_RIGHT, J_RIGHT, 0), 9);
    wnode[10] = add_node(10, 7, 0);            /* Prime */
    E(add_edge(wnode[9], wnode[10], J_LEFT, J_RIGHT, 0), 10);
    nperf = 0;
    for (w = 0; w < NWORLDS; w++) {
        nk[wnode[w]] = world_kind(w);
        for (i = worlds[w].first; i < worlds[w].first + worlds[w].count && sv.done[i] == PERFECT; i++) ;
        if (i == worlds[w].first + worlds[w].count) nperf |= 1UL << wnode[w];
    }
}
/* uncover everything that has become open since the last visit, one place after the other: the camera goes there, the
   clouds draw back along the road, and a panel presents the place (reveal.c) */
void clouds_part(void) BANKED; void all_clouds(void) BANKED; void clouds_leave(void) BANKED;
void place_panel(uint8_t o, uint8_t sx, uint8_t sy) BANKED;
uint8_t find_move(uint8_t from, uint16_t mask) BANKED;
static void show_place(uint8_t n, uint8_t o, uint8_t kind) {
    pan_to(nx[n] * 8 + 4, ny[n] * 8 + 4);
    nk[n] = kind; set_cell(nx[n], ny[n], node_tile(n));
    place_panel(o, (uint8_t)(nx[n] * 8 + 4 - cam), (uint8_t)(ny[n] * 8 + 4 - camy));
    wm_hud(255);
}
uint8_t shop_open(void) BANKED;       /* shop.c */
static uint8_t shop_known;            /* so many tactics were for sale when the map was last seen */
/* Gregor makes way: from the middle of the road to his place beside it */
static void gregor_aside(void) {
    uint8_t n;
    npc_left = 0; guard = NPC_GREGOR; guard_in = 0; guard_x = GR_X; guard_y = GR_Y;
    pan_to(GR_X + 8, GR_Y + 8); npc_show();
    pause_for(40);
    for (n = 0; guard_y != GR_Y2 || guard_x != GR_X2; n++) {
        if (guard_y != GR_Y2) guard_y--; else guard_x--;
        if (!(n & 7)) npc_frame(NPC_GREGOR, n & 8);
        npc_show(); pause_for(2);
    }
    npc_frame(NPC_GREGOR, 0);
    pause_for(20);
}
static void wm_reveal_new(uint8_t cur) {
    static const uint8_t order[] = {1, 2, 4, 3, 8, 5, 6, 7, 9, 10, OWN_SB};
    uint8_t i, o, n = 0, t = shop_open(), more = t > shop_known;
    shop_known = t;
    for (i = 0; i < sizeof(order); i++) if (!((sv.revealed >> order[i]) & 1) && can_open(order[i])) n++;
    if (!n && !more) { music(M_MAP); return; }
    if (n > 3) {                               /* a file from an earlier build: all at once */
        for (i = 0; i < sizeof(order); i++) if (can_open(order[i])) sv.revealed |= 1U << order[i];
        fade_out(); wm_build(); map_enter(hx, hy); fade_in();
        place_panel(12, 0, 0);
    } else {
        hud("", "");
        pause_for(30);
        for (i = 0; i < sizeof(order); i++) {
            uint8_t row;
            o = order[i];
            if (((sv.revealed >> o) & 1) || !can_open(o)) continue;
            row = find_move(stage, sv.revealed | (1U << o));
            if (row == 255) continue;
            n = o == OWN_SB ? sbnode : wnode[o];
            if (o == 7) gregor_aside();
            pan_to(nx[n] * 8 + 4, (uint16_t)row * 8 + 60);
            clouds_part();
            sv.revealed |= 1U << o;
            wm_build(); compute_map();
            /* every tile is now where the new map wants it, for these 16 rows */
            tl_lo = row; tl_hi = row + 15; tl_next = 255; col_lo = row; col_hi = row + 16;
            show_place(n, o, o == OWN_SB ? 3 : world_kind(o));
            if (o == 1) show_place(shopnode, 0, 3);
        }
    }
    if (more) show_place(shopnode, 13, 3);      /* new tactics for sale */
    slot_write();
    pan_to(hx, hy); set_guard(); hero_show();
    wm_hud(cur);
    music(M_MAP);
}
/* in front of somebody: who it is, and that one can talk to him */
static void guard_hud(void) { char b[20]; npc_name(b, guard); hud(b, "\tA:talk"); }
/* bottom line: always the wallet and a level count (the world's, or the whole game's) */
static void wm_hud(uint8_t node) {
    char a[48], b[21];
    uint8_t w = node_world(node), c, t, i;
    b[0] = C_COIN; b[1] = ' '; num_str(b + 2, wallet_of(&sv)); strcat(b, "\t");
    if (w != 255) { c = world_count_s(&sv, w); t = worlds[w].count; }
    else { c = total_done(&sv); t = NLEVELS; }
    num_str(b + strlen(b), c); strcat(b, "/"); num_str(b + strlen(b), t);
    if (c) { strcat(b, " "); num_str(b + strlen(b), avg_score(&sv, w)); strcat(b, "%"); }         /* the score so far */
    a[0] = 0;
    if (node == 255) { hud("", ""); return; }
    if (node == gnode) { guard_hud(); return; }
    if (node == 0) { strcpy(a, "Home of "); strcat(a, sv.name); }
    else if (node == sbnode) strcpy(a, "Sandbox");
    else if (node == shopnode) strcpy(a, "Tactic shop");
    else if (w != 255) {
        for (i = 0; i < 47 && worlds[w].name[i]; i++) a[i] = worlds[w].name[i];
        a[i] = 0;
        if (!world_unlocked(w)) {
            fit_title(a, 18);
            i = strlen(a); a[i] = ' '; a[i + 1] = C_LOCK; a[i + 2] = 0;
        }
    }
    hud(a, b);
}
/* the first tactic a world needs that the player has not unlocked yet, or 255 */
static uint8_t missing_tactic(uint8_t w) {
    uint32_t m = world_req_tacs[w];
    done_flags = sv.done;
    for (uint8_t t = 0; m; t++, m >>= 1) if (((uint8_t)m & 1) && !tactic_unlocked(t)) return t;
    return 255;
}
/* a world whose tactics are not all known yet */
void locked_reason(uint8_t t) BANKED;              /* reveal.c */
/* keep a message on screen until a button is pressed */
static void hud_wait(uint8_t cur) {
    wait_release();
    for (uint16_t j = 0; j < 600 && !key_down(); j++) wait_vbl_done();
    wait_release(); wm_hud(cur);
}
#define DOORSTEP 14          /* from a place's disc to the door of its building */
/* the man before the sandbox: not yet, or his offer. Once he is paid he goes to the shop (the hero steps down to let him
   pass) and the clouds part. Returns 1 then. */
static uint8_t sandbox_man(uint8_t cur) {
    uint8_t i, ok = 0;
    if (!ALL_DONE) npc_talk(NPC_SB, TALK_LOCKED);
    else if (npc_talk(NPC_SB, TALK_OFFER)) {
        {
            ok = 1;
            sv.spent += SB_PRICE; sv.met |= MET_SB; slot_write();
            wm_hud(cur); sfx(SFX_COIN);
            pause_for(30);
            npc_talk(NPC_SB, TALK_THANKS);
        }
    }
    if (ok) {
        wm_hud(cur);
        stroll(J_LEFT, SB_STEPS); stand();
        stroll(J_DOWN, 24); hdir = 1; hero_show();
        while (guard_x > 52) { guard_x--; if (!(guard_x & 15)) sfx(SFX_STEP); npc_show(); pause_for(1); }
        npc_left = 0; guard_in = 0;
        for (i = DOORSTEP; i; i--) { guard_y--; npc_show(); pause_for(1); }
        sfx(SFX_OPEN); guard = 0;
        for (i = 4; i < 8; i++) move_sprite(i, 0, 0);
        stroll(J_UP, 24); sfx(SFX_CLOSE); stand();
    }
    return ok;
}
/* somebody with a figure of one picture speaks (npc.h: talk_slot) */
static void tight_talk(uint8_t who, uint8_t kind) {
    uint8_t used[32], i, k, r = camy >> 3, x;
    memset(used, 0, 32);
    for (i = 0; i < 11; i++, r++) for (x = 0; x < 32; x++) { k = MB(r, x); used[k >> 3] |= 1 << (k & 7); }
    for (i = 0, k = 255; i < 20 && k > 135; k--) if (!((used[k >> 3] >> (k & 7)) & 1) && (k < NPC_SLOT || k > NPC_SLOT + 3)) talk_slot[i++] = k;
    talk_tight = 1;
    npc_talk(who, kind);
    talk_tight = 0;
    hud("", "");
    mg_full(tl_lo, tl_hi); npc_frame(who, 0);
    win_slide(0);
}
static void gregor(void) { tight_talk(NPC_GREGOR, (sv.revealed >> 7) & 1 ? TALK_HINT : world_done(2) ? TALK_STARS : TALK_MILL); }
/* the last scene: Fermat's Last Theorem is proved, and the hero comes back to the island (finale.c: the credits; it does not return) */
void credits(void) BANKED;
#define FINALE (sv.done[FLT_LEVEL] && !(sv.met & MET_FINALE))
/* Somebody is standing on the road beside the hero when he comes back from a world that is complete now, says something and goes off along the road:
   the dog, who runs down to the hero's house, and Claude */
void dog_frame(uint8_t slot, uint8_t f) BANKED;    /* rooms.c */
/* before the map fades in; he is where the hero will stand (at place n) once he is out of the door */
static void visitor_here(uint8_t who, uint8_t n) {
    guard = who; guard_in = 1;
    if (who == NPC_CLAUDE) music(M_CLAUDE);        /* until he has left (wm_reveal_new) */
    guard_x = nx[n] * 8 - 4; guard_y = ny[n] * 8 - 8;
    if (who == NPC_DOG) guard_y += 17; else guard_x += 18;
    npc_frame(who, 0);
}
static void visitor(uint8_t who, uint8_t kind) {
    uint8_t dog = who == NPC_DOG, n, f = 9;
    pause_for(30);
    tight_talk(who, kind);
    for (n = 0; dog ? guard_y <= camy + 104 : guard_x < cam + 160; n++) {
        if (dog) guard_y++; else guard_x++;
        if (!(n & 15)) sfx(SFX_STEP);
        if (SKIP) continue;
        wait_vbl_done();                    /* (the dog as fast as everybody walks; Claude strolls) */
        if (!dog && n & 1) wait_vbl_done();
        if (f != (n & 8)) { f = n & 8; if (dog) dog_frame(NPC_SLOT, f >> 3); else npc_frame(NPC_CLAUDE, f); }
        npc_show();
    }
    npc_show();
    set_guard();
}
/* The first way up to Divisibility World: Gregor runs after the hero, says something, and goes back to his place. p: so many pixels from there he is */
#define GR_WAY 142
static void gregor_at(uint8_t p) {
    guard_x = p < 15 ? GR_X2 : p < 95 ? GR_X2 - 15 + p : GR_X2 + 80;
    guard_y = p < 15 ? GR_Y2 + p : p < 95 ? GR_Y2 + 15 : GR_Y2 + 110 - p;
    if (!(p & 7)) npc_frame(NPC_GREGOR, p & 8);
}
static uint8_t gregor_runs(void) {
    uint8_t n, p = 0;
    sv.fresh |= FRESH_GREGOR; sv.last_world = 9; slot_write();
    hud("", "");
    for (n = 0; n < 96; n++) {                  /* the hero: along the road and halfway up */
        if (n < 32) { hx++; hdir = 2; hflip = 0; } else { hy--; hdir = 1; }
        if (n >= 96 - GR_WAY / 2) { p += 2; gregor_at(p); }
        if (SKIP) { if (!(n & 7)) cam_to(hx, hy); continue; }
        if (!(n & 7)) hanim ^= 1;
        if (!(n & 15)) sfx(SFX_STEP);
        cam_to(hx, hy); hero_show(); wait_vbl_done();
    }
    cam_to(hx, hy); npc_frame(NPC_GREGOR, 0); stand();
    pause_for(16);
    tight_talk(NPC_GREGOR, TALK_ROAD);
    while (p) { p -= 2; gregor_at(p); if (SKIP) continue; npc_show(); if (!(p & 15)) sfx(SFX_STEP); wait_vbl_done(); }
    npc_frame(NPC_GREGOR, 0); npc_show();
    pause_for(16);
    stroll(J_UP, 40); stroll(J_LEFT, 64); stand();
    return wnode[9];
}
static uint8_t start_sandbox;
/* who blocks a road looks along it, and at the hero while they talk */
static void look_left(uint8_t on) { if (npc_left != on) { npc_left = on; guard_in = 0; npc_show(); } }
/* into a building; coming out again is in world_map */
static void go_in(void) { stroll(J_UP, DOORSTEP); hero_in = 1; hero_show(); sfx(SFX_OPEN); music_stop(); fade_out(); }
static void world_map(void) {
    uint8_t cur, out = 0, near, first;             /* first: a new game. near: standing before the guard; the way back */
    wm_build();
    shop_known = shop_open();
    cur = (sv.last_world < NWORLDS && ((sv.revealed >> sv.last_world) & 1)) ? wnode[sv.last_world] : 0;
    if (start_sandbox && ((sv.revealed >> OWN_SB) & 1)) { cur = sbnode; start_sandbox = 0; }
    first = !(cur | sv.met | sv.done[0]);
    while (1) {
        hero_at(cur); hero_in = 0; near = 0;
        if (out) music_stop();
        if (first) out = 1;                 /* he will come out of his house */
        if (out) hy -= DOORSTEP;
        if (BGP_REG) blank();               /* back from the house or the shop: it fades in */
        {
        uint16_t now = retire();
        uint8_t who = now == 1U << 1 && !(sv.met & MET_DOG) ? NPC_DOG : now == 1U << 10 ? NPC_CLAUDE : 0, last = FINALE && cur == wnode[W_POWER];
        if (last) who = NPC_CLAUDE;
        map_enter(hx, hy); if (who) { visitor_here(who, cur); hero_show(); }
        if (first) { hero_in = 1; all_clouds(); hud("", ""); } else wm_hud(cur);
        fade_in();
        if (first) { clouds_leave(); set_cell(nx[0], ny[0], node_tile(0)); set_cell(nx[wnode[0]], ny[wnode[0]], node_tile(wnode[0])); hero_in = 0; first = 0; wm_hud(cur); }
        if (out) { sfx(SFX_CLOSE); stroll(J_DOWN, DOORSTEP); stand(); out = 0; }
        if (who) visitor(who, last);
        if (last) { fade_out(); credits(); }
        }
        wm_reveal_new(cur);
        wait_release();
        uint8_t leave = 0;
        while (!leave) {
            uint8_t k = getkey();
            if (guard) npc_show();
            if (near) {
                if (k & near) { look_left(0); stroll(near, near == J_DOWN ? 8 : guard == NPC_GREGOR ? GR_STEPS : SB_STEPS); stand(); near = 0; wm_hud(cur); wait_release(); }
                else if (k & J_A) {
                    look_left(guard != NPC_ROAD);
                    if (guard == NPC_ROAD) npc_talk(NPC_ROAD, TALK_HINT);
                    else if (guard == NPC_GREGOR) gregor();
                    else if (sandbox_man(cur)) { near = 0; wm_reveal_new(cur); wait_release(); continue; }
                    guard_hud(); wait_release();
                }
                k &= J_START;
            }
            if ((k & J_UP) && (!cur || cur == shopnode || cur == sbnode || node_world(cur) != 255)) k = J_A;      /* walk in */
            if ((k & J_UP) && cur == gnode) { hdir = 1; hero_show(); k = 0; }       /* only A talks */
            if ((k & J_DOWN) && cur_slot == CHEAT_SLOT && node_world(cur) != 255 && world_unlocked(node_world(cur)) && !world_done(node_world(cur))) { cheat_world(node_world(cur)); wait_release(); break; }
            if (k & (J_UP | J_DOWN | J_LEFT | J_RIGHT)) {
                uint8_t d = k & (J_UP | J_DOWN | J_LEFT | J_RIGHT), n2;
                d &= (uint8_t)-d;
                n2 = d == J_RIGHT && cur == wnode[7] && ((sv.revealed >> 9) & 1) && !world_done(9) && !(sv.fresh & FRESH_GREGOR) ? gregor_runs() : try_move(cur, d);
                fast = 0;
                if (n2 != cur) {
                    cur = n2;
                    if ((guard == NPC_GREGOR) != NORTH) set_guard();
                    wm_hud(cur);
                    if (node_world(cur) != 255) sv.last_world = node_world(cur);
                } else if (blocked && guard == NPC_ROAD && d == J_UP) {
                    stroll(J_UP, 8); near = J_DOWN; guard_hud();
                } else if (blocked && guard == NPC_SB && d == J_RIGHT && nx[cur] == 13 && ny[cur] == 62) {
                    stroll(J_RIGHT, SB_STEPS); near = J_LEFT; guard_hud();
                } else if (blocked && guard == NPC_GREGOR && d == J_RIGHT && cur == wnode[6]) {
                    stroll(J_RIGHT, GR_STEPS); near = J_LEFT; guard_hud();
                } else if (blocked) bump(d, 20);
                else sfx(SFX_ERR);
                wait_release();
            }
            if (k & J_A) {
                uint8_t w = node_world(cur);
                if (cur == 0) {
                    /* step into the house: the library and the trophy room */
                    go_in();
                    done_flags = sv.done;
                    house_rooms();
                    out = 1; leave = 1;
                }
                else if (cur == shopnode) {
                    go_in(); text_mode();
                    music(M_SHOP); sfx(SFX_CLOSE);
                    shop_screen();
                    sfx(SFX_OPEN);
                    out = 1; leave = 1;
                }
                else if (cur == sbnode) {
                    /* the sandbox needs all of the work memory: save, mark the resume point, and come
                       back here through a warm restart when it ends */
                    go_in(); text_mode();
                    slot_write();
                    ENABLE_RAM; SWITCH_RAM(0); SRAM[0x1FFE] = 0x5B; SRAM[0x1FFF] = cur_slot; DISABLE_RAM;
                    music(M_SANDBOX); sfx(SFX_CLOSE);
                    sb_enter();       /* does not return */
                    leave = 1;
                }
                else if (cur == gnode) { hdir = 1; hero_show(); gregor(); wm_hud(cur); wait_release(); }
                else if (w == 255) sfx(SFX_ERR);
                else if (!world_unlocked(w)) {
                    locked_reason(missing_tactic(w));
                    hud_wait(cur);
                }
                else { go_in(); hero_in = 0; level_map(w); out = 1; leave = 1; }
            }
            if ((k & J_SELECT) && node_world(cur) != 255) {
                sfx(SFX_MOVE); text_mode(); world_help(node_world(cur), 0);
                leave = 1;
            }
            if ((k & J_START) && map_menu(M_MAP)) leave = 1;
        }
        wm_build();
    }
}

/* ------------------------------------------------------------ title, files, name */
void title_screen_b(void) BANKED;   /* house.c */

void name_entry(char *name) BANKED;
void text_mode_b(void) BANKED { text_mode(); }

static void make_dev_save(void) {
    Save *tmpp = (Save *)MM.p.scratch;   /* the map buffer is idle on the title and file screens */
#define tmp (*tmpp)
    if (slot_read(2, &tmp)) return;      /* never touch a file that is there, whatever its name */
    memset(&tmp, 0, sizeof(tmp));
    tmp.magic[0] = 'N'; tmp.magic[1] = 'G'; tmp.magic[2] = 'B'; tmp.magic[3] = 'F';
    strcpy(tmp.name, "Dev");
    /* everything unlocked: all levels done (so every tactic and theorem is yours), all worlds open */
    for (uint8_t i = 0; i < NLEVELS; i++) { tmp.done[i] = 50; tmp.coins[i] = 5 * levels[i].diff; tmp.best[i] = levels[i].par; }
    tmp.revealed = 0xFFF;  tmp.last_world = 0; tmp.last_level = 7; tmp.shop = 0xFF; tmp.shop2 = (1 << (NITEMS - 8)) - 1;
    slot_write_to(2, &tmp);
}
/* and one to try the game with: from the beginning, but A B A B wins a level */
static void make_cheat_save(void) {
    Save *t = (Save *)MM.p.scratch;
    if (slot_read(CHEAT_SLOT, t)) return;
    memset(t, 0, sizeof(*t));
    t->magic[0] = 'N'; t->magic[1] = 'G'; t->magic[2] = 'B'; t->magic[3] = 'F';
    strcpy(t->name, "Cheat");
    t->revealed = 1; t->last_world = 255; t->fresh = ALL_FRESH;
    slot_write_to(CHEAT_SLOT, t);
}

#undef tmp
uint8_t file_select_b(void) BANKED;   /* files.c */
#undef tmp
void ui_main(void) BANKED {
    DISPLAY_OFF;
    BGP_REG = 0xE4; OBP0_REG = 0xE0;
    SPRITES_8x8;
    gfx_hero(24);                 /* the walking frames; the pose (tiles 24-27 of the data) is loaded by hero_pose */
    split_init();
    gfx_font(0); gfx_font(1);
    cls(); flush();
    SHOW_BKG; DISPLAY_ON;
    opts_load();
    snd_init();
    make_dev_save();
    make_cheat_save();
    {   /* back from the sandbox (warm restart)? */
        uint8_t mark, slot;
        ENABLE_RAM; SWITCH_RAM(0); mark = SRAM[0x1FFE]; slot = SRAM[0x1FFF]; SRAM[0x1FFE] = 0; DISABLE_RAM;
        if (mark == 0x5B && slot < 3 && slot_read(slot, &sv)) {
            cur_slot = slot; start_sandbox = 1;
            opts_file();
            text_mode();
            world_map();
        }
    }
    title_screen_b();
    file_select_b();
    fade_out();
    opts_file(); text_mode();     /* the font is the file's */
    world_map();
}
