// Natural Number Game - Game Boy Edition
// A tiny proof assistant with rfl, rw and induction, after Lean's Natural Number Game.
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include <stdint.h>
#include "data.h"

extern const uint8_t font1bpp[1024];

// ------------------------------------------------------------ tokens
#define ZERO 1
#define SUCC 2
#define ADD  3
#define MUL  4
#define POW  5
#define EQ   6
#define ISVAR(t) ((t) >= 'a' && (t) <= 'z')

#define ML 48
#define MAXG 3
#define MAXH 2

// glyphs
#define G_TURN  "\x01"
#define C_TURN  1
#define C_LARR  2
#define C_RTRI  3
#define C_CHECK 4
#define C_LOCK  5
#define C_HLINE 6
#define C_LTRI  7
#define C_UP    8
#define C_DOWN  9
#define INV 0x80

typedef struct { char name[4]; uint8_t e[ML]; } Hyp;
typedef struct { uint8_t g[ML]; uint8_t nh; Hyp h[MAXH]; } Goal;
typedef struct { uint8_t ng; Goal goals[MAXG]; } State;

State st;
uint8_t cur_level;

// ------------------------------------------------------------ SRAM
#define SRAM ((uint8_t *)0xA000)
#define UNDO_N 16
#define UNDO_BASE ((State *)0xA040)
uint8_t done[NLEVELS];
uint8_t undo_top, undo_cnt;

void save_game(void) {
    ENABLE_RAM;
    SRAM[0] = 'N'; SRAM[1] = 'N'; SRAM[2] = 'G'; SRAM[3] = '1';
    memcpy(SRAM + 4, done, NLEVELS);
    DISABLE_RAM;
}
void load_game(void) {
    ENABLE_RAM;
    if (SRAM[0] == 'N' && SRAM[1] == 'N' && SRAM[2] == 'G' && SRAM[3] == '1') {
        memcpy(done, SRAM + 4, NLEVELS);
    } else {
        memset(done, 0, NLEVELS);
    }
    DISABLE_RAM;
    for (uint8_t i = 0; i < NLEVELS; i++) if (done[i] != 1) done[i] = 0;
}
void push_undo(void) {
    ENABLE_RAM;
    memcpy(&UNDO_BASE[undo_top], &st, sizeof(State));
    DISABLE_RAM;
    undo_top = (undo_top + 1) & (UNDO_N - 1);
    if (undo_cnt < UNDO_N) undo_cnt++;
}
uint8_t pop_undo(void) {
    if (!undo_cnt) return 0;
    undo_top = (undo_top + UNDO_N - 1) & (UNDO_N - 1);
    undo_cnt--;
    ENABLE_RAM;
    memcpy(&st, &UNDO_BASE[undo_top], sizeof(State));
    DISABLE_RAM;
    return 1;
}

// ------------------------------------------------------------ sound
void snd_init(void) { NR52_REG = 0x80; NR50_REG = 0x77; NR51_REG = 0xFF; }
void tone(uint16_t f, uint8_t len, uint8_t env) {
    NR21_REG = 0x80 | (len & 0x3F);
    NR22_REG = env;
    NR23_REG = (uint8_t)(f & 0xFF);
    NR24_REG = 0xC0 | (uint8_t)((f >> 8) & 0x07);
}
void sfx_move(void) { tone(1950, 60, 0x61); }
void sfx_ok(void)   { tone(1840, 50, 0xA2); }
void sfx_err(void)  { tone(1300, 40, 0xA3); }
void sfx_jingle(void) {
    static const uint16_t notes[] = {1798, 1849, 1881, 1923, 1881, 1923};
    static const uint8_t lens[] = {8, 8, 8, 16, 8, 30};
    for (uint8_t i = 0; i < 6; i++) {
        tone(notes[i], 0, 0xF3);
        for (uint8_t j = 0; j < lens[i]; j++) wait_vbl_done();
    }
}

// ------------------------------------------------------------ screen
uint8_t scr[18][20];

void cls(void) { memset(scr, ' ', sizeof(scr)); }
void flush(void) { set_bkg_tiles(0, 0, 20, 18, &scr[0][0]); }
void put(uint8_t x, uint8_t y, const char *s, uint8_t inv) {
    while (*s && x < 20) { scr[y][x++] = (uint8_t)(*s++) | inv; }
}
void putc_at(uint8_t x, uint8_t y, uint8_t c) { if (x < 20 && y < 18) scr[y][x] = c; }
void bar(uint8_t y) { for (uint8_t x = 0; x < 20; x++) scr[y][x] = ' ' | INV; }
void hline(uint8_t y) { for (uint8_t x = 0; x < 20; x++) scr[y][x] = C_HLINE; }
void put_num(uint8_t x, uint8_t y, uint8_t n, uint8_t inv) {
    char b[4]; uint8_t i = 0;
    if (n >= 100) b[i++] = '0' + n / 100;
    if (n >= 10) b[i++] = '0' + (n / 10) % 10;
    b[i++] = '0' + n % 10; b[i] = 0;
    put(x, y, b, inv);
}
void header(const char *a, const char *b) {
    bar(0);
    put(1, 0, a, INV);
    if (b) put(2 + strlen(a), 0, b, INV);
}

// word-wrapped text. '|' = paragraph break. Returns pointer to unprinted rest.
const char *wrap_text(const char *s, uint8_t y, uint8_t ymax) {
    uint8_t x = 0;
    while (*s) {
        if (*s == '|') { s++; if (x || y) { y += 2; x = 0; } if (y > ymax) return s; continue; }
        if (*s == ' ') { s++; continue; }
        uint8_t wl = 0;
        while (s[wl] && s[wl] != ' ' && s[wl] != '|') wl++;
        if (x > 0) {
            if (x + 1 + wl > 20) { y++; x = 0; } else x++;
        }
        if (y > ymax) return s;
        for (uint8_t i = 0; i < wl; i++) {
            if (x >= 20) { y++; x = 0; if (y > ymax) return s + i; }
            scr[y][x++] = (uint8_t)s[i];
        }
        s += wl;
    }
    return s;
}

// ------------------------------------------------------------ input
uint8_t prevk, rep;
uint8_t getkey(void) {
    wait_vbl_done();
    uint8_t k = joypad();
    uint8_t p = k & ~prevk;
    uint8_t dirs = k & (J_UP | J_DOWN | J_LEFT | J_RIGHT);
    if (dirs) {
        if (p & dirs) rep = 18;
        else if (--rep == 0) { rep = 5; p |= dirs; }
    }
    prevk = k;
    return p;
}
void wait_release(void) { while (joypad()) wait_vbl_done(); prevk = 0; }

// ------------------------------------------------------------ term engine
uint8_t arity(uint8_t t) {
    if (t == SUCC) return 1;
    if (t >= ADD && t <= EQ) return 2;
    return 0;
}
uint8_t tlen(const uint8_t *b) {
    uint8_t i = 0; int8_t need = 1;
    while (need) { need += (int8_t)arity(b[i++]) - 1; }
    return i;
}

const uint8_t *bindp[26];
uint32_t boundmask;
uint8_t meta;

uint8_t match(const uint8_t *p, const uint8_t *t) {
    uint8_t tok = *p;
    if (meta && ISVAR(tok)) {
        uint8_t v = tok - 'a';
        uint32_t m = 1UL << v;
        if (boundmask & m) {
            uint8_t l = tlen(bindp[v]);
            if (tlen(t) != l) return 0;
            return memcmp(bindp[v], t, l) == 0;
        }
        boundmask |= m; bindp[v] = t;
        return 1;
    }
    if (tok != *t) return 0;
    uint8_t a = arity(tok);
    p++; t++;
    if (a >= 1) {
        if (!match(p, t)) return 0;
        if (a == 2) return match(p + tlen(p), t + tlen(t));
    }
    return 1;
}

uint8_t tmp[ML + 2];
#define ERR_NONE 0
#define ERR_UNBOUND 1
#define ERR_LONG 2

// rewrite g at pos using lhs->rhs (bindings from a fresh match). result into g.
uint8_t do_rewrite(uint8_t *g, uint8_t pos, const uint8_t *lhs, const uint8_t *rhs) {
    boundmask = 0;
    match(lhs, g + pos);
    uint8_t n = 0, i;
    uint8_t glen = tlen(g);
    uint8_t sl = tlen(g + pos);
    for (i = 0; i < pos; i++) tmp[n++] = g[i];
    uint8_t rl = tlen(rhs);
    for (i = 0; i < rl; i++) {
        uint8_t t = rhs[i];
        if (meta && ISVAR(t)) {
            uint8_t v = t - 'a';
            if (!(boundmask & (1UL << v))) return ERR_UNBOUND;
            uint8_t bl = tlen(bindp[v]);
            if (n + bl > ML) return ERR_LONG;
            memcpy(tmp + n, bindp[v], bl); n += bl;
        } else {
            if (n >= ML) return ERR_LONG;
            tmp[n++] = t;
        }
    }
    if (n + (glen - pos - sl) > ML) return ERR_LONG;
    for (i = pos + sl; i < glen; i++) tmp[n++] = g[i];
    memcpy(g, tmp, n);
    if (n < ML) g[n] = 0;
    return ERR_NONE;
}

uint8_t is_rfl(const uint8_t *g) {
    uint8_t l1 = tlen(g + 1);
    uint8_t l2 = tlen(g + 1 + l1);
    return l1 == l2 && memcmp(g + 1, g + 1 + l1, l1) == 0;
}

// substitute var v by rep (len rl) in e, result in e. returns 0 if too long
uint8_t subst(uint8_t *e, uint8_t v, const uint8_t *rep, uint8_t rl) {
    uint8_t n = 0, l = tlen(e);
    for (uint8_t i = 0; i < l; i++) {
        if (e[i] == v) {
            if (n + rl > ML) return 0;
            memcpy(tmp + n, rep, rl); n += rl;
        } else {
            if (n >= ML) return 0;
            tmp[n++] = e[i];
        }
    }
    memcpy(e, tmp, n);
    if (n < ML) e[n] = 0;
    return 1;
}

void close_goal(void) {
    for (uint8_t i = 1; i < st.ng; i++) memcpy(&st.goals[i - 1], &st.goals[i], sizeof(Goal));
    st.ng--;
}

// ------------------------------------------------------------ printing exprs
uint8_t pb[110];
uint8_t pbl;
const uint8_t *pbase;
uint8_t hlpos;

void pch(uint8_t c) { if (pbl < sizeof(pb)) pb[pbl++] = c; }
const uint8_t *pr(const uint8_t *e, uint8_t ctx, uint8_t right) {
    uint8_t t = *e, start = pbl, par = 0, prec = 0, sym = 0;
    const uint8_t *r;
    if (t == ZERO) { pch('0'); r = e + 1; }
    else if (t > 0x80) {
        uint8_t n = t - 0x80;
        if (n >= 100) pch('0' + n / 100);
        if (n >= 10) pch('0' + (n / 10) % 10);
        pch('0' + n % 10); r = e + 1;
    }
    else if (ISVAR(t)) { pch(t); r = e + 1; }
    else if (t == SUCC) { pch('S'); pch('('); r = pr(e + 1, 0, 0); pch(')'); }
    else if (t == EQ) { r = pr(e + 1, 0, 0); pch(' '); pch('='); pch(' '); r = pr(r, 0, 0); }
    else {
        if (t == ADD) { prec = 1; sym = '+'; }
        else if (t == MUL) { prec = 2; sym = '*'; }
        else { prec = 3; sym = '^'; }
        if (t == POW) par = (ctx > 3) || (ctx == 3 && !right);
        else par = (ctx > prec) || (ctx == prec && right);
        if (par) pch('(');
        r = pr(e + 1, prec, 0);
        pch(sym);
        r = pr(r, prec, 1);
        if (par) pch(')');
    }
    if ((uint8_t)(e - pbase) == hlpos) {
        for (uint8_t i = start; i < pbl; i++) pb[i] |= INV;
    }
    return r;
}
void render_expr(const uint8_t *e, uint8_t hl) {
    pbl = 0; pbase = e; hlpos = hl;
    pr(e, 0, 0);
}
// draw prefix + expr wrapped; returns next row
uint8_t draw_expr(uint8_t y, const char *prefix, const uint8_t *e, uint8_t hl, uint8_t ymax) {
    uint8_t x = 0;
    while (*prefix) scr[y][x++] = (uint8_t)*prefix++;
    render_expr(e, hl);
    for (uint8_t i = 0; i < pbl; i++) {
        if (x >= 20) {
            y++; x = 2;
            if (y > ymax) return y;
            if ((pb[i] & 0x7F) == ' ' && !(pb[i] & INV)) continue;
        }
        scr[y][x++] = pb[i];
    }
    return y + 1;
}

// ------------------------------------------------------------ rules for rw
#define MAXRULES (MAXH + NLEMMAS)
const char *rname[MAXRULES];
const uint8_t *rstmt[MAXRULES];
uint8_t rmeta[MAXRULES];
uint8_t nrules;

void build_rules(void) {
    Goal *g = &st.goals[0];
    nrules = 0;
    for (uint8_t i = 0; i < g->nh; i++) {
        rname[nrules] = g->h[i].name; rstmt[nrules] = g->h[i].e; rmeta[nrules] = 0; nrules++;
    }
    for (uint8_t i = 0; i < NLEMMAS; i++) {
        if (lemmas[i].avail <= cur_level) {
            rname[nrules] = lemmas[i].name; rstmt[nrules] = lemmas[i].stmt; rmeta[nrules] = 1; nrules++;
        }
    }
}

#define MAXOCC 24
uint8_t occ[MAXOCC];
uint8_t nocc;
const uint8_t *r_lhs, *r_rhs;

void find_occ(uint8_t ri, uint8_t rev) {
    const uint8_t *s = rstmt[ri];
    const uint8_t *l = s + 1;
    const uint8_t *r = l + tlen(l);
    if (rev) { r_lhs = r; r_rhs = l; } else { r_lhs = l; r_rhs = r; }
    meta = rmeta[ri];
    uint8_t *g = st.goals[0].g;
    uint8_t gl = tlen(g);
    nocc = 0;
    for (uint8_t i = 1; i < gl && nocc < MAXOCC; i++) {
        boundmask = 0;
        if (match(r_lhs, g + i)) occ[nocc++] = i;
    }
}

// ------------------------------------------------------------ proof screen
const char *msg;
uint8_t pmode;
#define M_IDLE 0
#define M_TACTIC 1
#define M_OCC 2
#define M_IND 3
#define M_PAUSE 4

uint8_t tac_cur, pause_cur, occ_cur, ind_cur;
uint8_t rw_cur, rw_top, rw_rev, rw_sel;
char vars[26]; uint8_t nvars;

void draw_proof(uint8_t hl) {
    const Level *lv = &levels[cur_level];
    cls();
    header(lv->key, lv->title);
    if (st.ng > 1) { putc_at(17, 0, '1' | INV); putc_at(18, 0, '/' | INV); putc_at(19, 0, ('0' + st.ng) | INV); }
    Goal *g = &st.goals[0];
    uint8_t y = 2;
    char pre[6];
    for (uint8_t i = 0; i < g->nh && y <= 12; i++) {
        uint8_t k = 0;
        const char *n = g->h[i].name;
        while (*n) pre[k++] = *n++;
        pre[k++] = ':'; pre[k++] = ' '; pre[k] = 0;
        y = draw_expr(y, pre, g->h[i].e, 255, 12);
    }
    if (y <= 12) {
        if (st.ng > 1) { pre[0] = '1'; pre[1] = C_TURN; pre[2] = ' '; pre[3] = 0; }
        else { pre[0] = C_TURN; pre[1] = ' '; pre[2] = 0; }
        y = draw_expr(y, pre, g->g, hl, 12);
    }
    for (uint8_t j = 1; j < st.ng && y <= 11; j++) {
        y++;
        pre[0] = '1' + j; pre[1] = C_TURN; pre[2] = ' '; pre[3] = 0;
        y = draw_expr(y, pre, st.goals[j].g, 255, 12);
    }
    hline(13);
}

void bottom_idle(void) {
    if (msg) put(0, 14, msg, 0);
    put(0, 16, "A:tactic   B:undo", 0);
    put(0, 17, "START:menu", 0);
}

void list4(const char *const *items, uint8_t n, uint8_t cur, uint8_t y) {
    for (uint8_t i = 0; i < n; i++) {
        if (i == cur) { bar(y + i); putc_at(0, y + i, C_RTRI | INV); }
        put(1, y + i, items[i], i == cur ? INV : 0);
    }
}

static const char *const tac_items[] = {"rfl", "rw", "induction", "hint"};
static const char *const pause_items[] = {"Resume", "Restart level", "Show intro", "Level list"};

void start_level_state(void) {
    const Level *lv = &levels[cur_level];
    memset(&st, 0, sizeof(st));
    st.ng = 1;
    memcpy(st.goals[0].g, lv->goal, tlen(lv->goal));
    if (lv->hyp) {
        st.goals[0].nh = 1;
        st.goals[0].h[0].name[0] = 'h';
        memcpy(st.goals[0].h[0].e, lv->hyp, tlen(lv->hyp));
    }
    undo_top = 0; undo_cnt = 0;
    msg = 0; pmode = M_IDLE; tac_cur = 0;
    rw_cur = 0; rw_top = 0; rw_rev = 0;
}

// show text pages; returns when done
const uint8_t *text_goal;
void show_text(const char *title1, const char *title2, const char *text, const char *footer) {
    const char *s = text;
    const uint8_t *goal = text_goal;
    text_goal = 0;
    while (1) {
        cls();
        header(title1, title2);
        const char *rest = wrap_text(s, 2, goal ? 12 : 16);
        if (goal) {
            hline(13);
            put(0, 14, "Prove:", 0);
            draw_expr(15, "", goal, 255, 16);
        }
        bar(17);
        if (*rest) put(1, 17, "A: more", INV);
        else put(1, 17, footer, INV);
        flush();
        wait_release();
        while (1) {
            uint8_t k = getkey();
            if (k & (J_A | J_START)) { sfx_move(); break; }
            if ((k & J_B) && !*rest) { sfx_move(); return; }
        }
        if (!*rest) return;
        s = rest;
    }
}


// rw lemma chooser. returns 1 if a rule chosen (rw_sel set), 0 if cancelled
uint8_t rw_chooser(void) {
    build_rules();
    if (rw_cur >= nrules) { rw_cur = 0; rw_top = 0; }
    uint8_t dirty = 1;
    wait_release();
    while (1) {
        if (dirty) {
            cls();
            bar(0);
            put(1, 0, "rw [", INV);
            uint8_t x = 5;
            if (rw_rev) { putc_at(x++, 0, C_LARR | INV); putc_at(x++, 0, ' ' | INV); }
            put(x, 0, rname[rw_cur], INV);
            x += strlen(rname[rw_cur]);
            if (x < 20) putc_at(x, 0, ']' | INV);
            if (rw_cur < rw_top) rw_top = rw_cur;
            if (rw_cur >= rw_top + 10) rw_top = rw_cur - 9;
            for (uint8_t i = 0; i < 10 && rw_top + i < nrules; i++) {
                uint8_t ri = rw_top + i;
                if (ri == rw_cur) { bar(1 + i); putc_at(0, 1 + i, C_RTRI | INV); }
                put(1, 1 + i, rname[ri], ri == rw_cur ? INV : 0);
            }
            if (rw_top > 0) putc_at(19, 1, C_UP);
            if (rw_top + 10 < nrules) putc_at(19, 10, C_DOWN);
            hline(11);
            // statement in chosen direction
            {
                const uint8_t *s = rstmt[rw_cur];
                draw_expr(12, "", s, 255, 15);
                if (rw_rev) put(0, 15, "(right to left)", 0);
            }
            put(0, 16, "A:ok  B:back", 0);
            put(0, 17, "LEFT/RIGHT: flip ", 0);
            putc_at(17, 17, C_LARR);
            flush();
            dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { rw_cur = rw_cur ? rw_cur - 1 : nrules - 1; sfx_move(); dirty = 1; }
        if (k & J_DOWN) { rw_cur = (rw_cur + 1 < nrules) ? rw_cur + 1 : 0; sfx_move(); dirty = 1; }
        if (k & (J_LEFT | J_RIGHT)) { rw_rev ^= 1; sfx_move(); dirty = 1; }
        if (k & J_B) { sfx_move(); return 0; }
        if (k & J_A) { rw_sel = rw_cur; return 1; }
    }
}

// apply rewrite at occurrence. returns 1 if applied
uint8_t apply_rw(uint8_t pos) {
    push_undo();
    meta = rmeta[rw_sel];
    uint8_t err = do_rewrite(st.goals[0].g, pos, r_lhs, r_rhs);
    if (err) {
        pop_undo();
        sfx_err();
        msg = (err == ERR_UNBOUND) ? "Can't: rhs has a new var" : "Too long!";
        return 0;
    }
    sfx_ok();
    msg = 0;
    return 1;
}

void do_induction(char v) {
    Goal *g = &st.goals[0];
    if (st.ng >= MAXG) { sfx_err(); msg = "Too many goals"; return; }
    if (g->nh >= MAXH) { sfx_err(); msg = "Too many hyps"; return; }
    push_undo();
    // step goal goes to slot 1
    for (uint8_t i = st.ng; i > 1; i--) memcpy(&st.goals[i], &st.goals[i - 1], sizeof(Goal));
    st.ng++;
    Goal *s = &st.goals[1];
    memcpy(s, g, sizeof(Goal));
    // ih = original goal
    Hyp *ih = &s->h[s->nh];
    memset(ih, 0, sizeof(Hyp));
    ih->name[0] = 'i'; ih->name[1] = 'h';
    for (uint8_t i = 0; i < s->nh; i++) if (s->h[i].name[0] == 'i') { ih->name[2] = '2'; }
    memcpy(ih->e, g->g, ML);
    uint8_t zero = ZERO;
    uint8_t sv[2]; sv[0] = SUCC; sv[1] = (uint8_t)v;
    uint8_t ok = 1;
    ok &= subst(g->g, v, &zero, 1);
    for (uint8_t i = 0; i < g->nh; i++) ok &= subst(g->h[i].e, v, &zero, 1);
    ok &= subst(s->g, v, sv, 2);
    for (uint8_t i = 0; i < s->nh; i++) ok &= subst(s->h[i].e, v, sv, 2);
    s->nh++;
    if (!ok) { pop_undo(); sfx_err(); msg = "Too long!"; return; }
    sfx_ok();
    msg = "Base case first";
}

// returns 0 = quit to level list, 1 = level solved
uint8_t play_level(void) {
    uint8_t dirty = 1;
    start_level_state();
    wait_release();
    while (1) {
        if (st.ng == 0) return 1;
        if (dirty) {
            draw_proof(pmode == M_OCC ? occ[occ_cur] : 255);
            if (pmode == M_IDLE) bottom_idle();
            else if (pmode == M_TACTIC) list4(tac_items, 4, tac_cur, 14);
            else if (pmode == M_PAUSE) list4(pause_items, 4, pause_cur, 14);
            else if (pmode == M_OCC) {
                put(0, 14, "rw [", 0);
                uint8_t x = 4;
                if (rw_rev) { putc_at(x++, 14, C_LARR); putc_at(x++, 14, ' '); }
                put(x, 14, rname[rw_sel], 0);
                x += strlen(rname[rw_sel]);
                if (x < 20) putc_at(x, 14, ']');
                put(0, 15, "where? ", 0);
                put_num(7, 15, occ_cur + 1, 0);
                put(7 + (occ_cur + 1 >= 10 ? 2 : 1), 15, "/", 0);
                put_num(8 + (occ_cur + 1 >= 10 ? 2 : 1), 15, nocc, 0);
                putc_at(0, 16, C_LTRI); putc_at(1, 16, C_RTRI);
                put(3, 16, "move  A:rewrite", 0);
                put(0, 17, "B:back", 0);
            } else if (pmode == M_IND) {
                put(0, 14, "induction on:", 0);
                for (uint8_t i = 0; i < nvars; i++) {
                    if (i == ind_cur) putc_at(i * 3, 15, C_RTRI);
                    putc_at(i * 3 + 1, 15, vars[i]);
                }
                put(0, 17, "A:ok  B:back", 0);
            }
            flush();
            dirty = 0;
        }
        uint8_t k = getkey();
        if (!k) continue;
        dirty = 1;
        if (pmode == M_IDLE) {
            if (k & J_A) { pmode = M_TACTIC; msg = 0; sfx_move(); }
            else if (k & J_B) {
                if (pop_undo()) { msg = "Undone."; sfx_move(); } else { msg = "Nothing to undo"; sfx_err(); }
            }
            else if (k & J_START) { pmode = M_PAUSE; pause_cur = 0; sfx_move(); }
            else dirty = 0;
        } else if (pmode == M_TACTIC) {
            if (k & J_UP) { tac_cur = (tac_cur + 3) & 3; sfx_move(); }
            else if (k & J_DOWN) { tac_cur = (tac_cur + 1) & 3; sfx_move(); }
            else if (k & J_B) { pmode = M_IDLE; sfx_move(); }
            else if (k & J_A) {
                pmode = M_IDLE;
                if (tac_cur == 0) {
                    if (is_rfl(st.goals[0].g)) { push_undo(); close_goal(); sfx_ok(); msg = "Goal closed by rfl!"; }
                    else { sfx_err(); msg = "rfl: sides differ"; }
                } else if (tac_cur == 1) {
                    if (rw_chooser()) {
                        find_occ(rw_sel, rw_rev);
                        if (nocc == 0) { sfx_err(); msg = "rw: no match found"; }
                        else if (nocc == 1) { apply_rw(occ[0]); }
                        else { pmode = M_OCC; occ_cur = 0; sfx_move(); }
                    }
                    wait_release();
                } else if (tac_cur == 2) {
                    nvars = 0;
                    uint8_t *g = st.goals[0].g, gl = tlen(g);
                    for (char c = 'a'; c <= 'z'; c++) {
                        for (uint8_t i = 0; i < gl; i++) if (g[i] == (uint8_t)c) { vars[nvars++] = c; break; }
                    }
                    if (!nvars) { sfx_err(); msg = "No variables!"; }
                    else { pmode = M_IND; ind_cur = 0; sfx_move(); }
                } else {
                    show_text("Hint", 0, levels[cur_level].hint, "A: back");
                    wait_release();
                }
            }
        } else if (pmode == M_OCC) {
            if (k & (J_LEFT | J_UP)) { occ_cur = occ_cur ? occ_cur - 1 : nocc - 1; sfx_move(); }
            else if (k & (J_RIGHT | J_DOWN)) { occ_cur = (occ_cur + 1 < nocc) ? occ_cur + 1 : 0; sfx_move(); }
            else if (k & J_B) { pmode = M_IDLE; sfx_move(); }
            else if (k & J_A) { pmode = M_IDLE; apply_rw(occ[occ_cur]); }
        } else if (pmode == M_IND) {
            if (k & J_LEFT) { ind_cur = ind_cur ? ind_cur - 1 : nvars - 1; sfx_move(); }
            else if (k & J_RIGHT) { ind_cur = (ind_cur + 1 < nvars) ? ind_cur + 1 : 0; sfx_move(); }
            else if (k & J_B) { pmode = M_IDLE; sfx_move(); }
            else if (k & J_A) { pmode = M_IDLE; do_induction(vars[ind_cur]); }
        } else if (pmode == M_PAUSE) {
            if (k & J_UP) { pause_cur = (pause_cur + 3) & 3; sfx_move(); }
            else if (k & J_DOWN) { pause_cur = (pause_cur + 1) & 3; sfx_move(); }
            else if (k & (J_B | J_START)) { pmode = M_IDLE; sfx_move(); }
            else if (k & J_A) {
                sfx_move();
                if (pause_cur == 0) pmode = M_IDLE;
                else if (pause_cur == 1) { start_level_state(); msg = "Restarted."; }
                else if (pause_cur == 2) {
                    text_goal = levels[cur_level].goal;
                    show_text(levels[cur_level].key, levels[cur_level].title, levels[cur_level].intro, "A: back");
                    pmode = M_IDLE; wait_release();
                }
                else return 0;
            }
        }
    }
}

// ------------------------------------------------------------ menus
uint8_t world_done(uint8_t w) {
    for (uint8_t i = world_start[w]; i < world_start[w + 1]; i++) if (!done[i]) return 0;
    return 1;
}
uint8_t world_count(uint8_t w) {
    uint8_t c = 0;
    for (uint8_t i = world_start[w]; i < world_start[w + 1]; i++) c += done[i];
    return c;
}
uint8_t world_unlocked(uint8_t w) { return w == 0 || world_done(w - 1); }
uint8_t level_unlocked(uint8_t i, uint8_t w) { return i == world_start[w] || done[i - 1]; }

// returns 1 to continue to next level, 0 to level list
uint8_t win_screen(void) {
    const Level *lv = &levels[cur_level];
    uint8_t first = !done[cur_level];
    done[cur_level] = 1;
    save_game();
    cls();
    // big QED
    static const char *const big[5] = {
        " ###  ####  ###  ",
        "#   # #     #  # ",
        "#   # ###   #  # ",
        "#  #  #     #  # ",
        " ## # ####  ###  "};
    for (uint8_t y = 0; y < 5; y++)
        for (uint8_t x = 0; x < 17; x++)
            if (big[y][x] == '#') scr[2 + y][2 + x] = ' ' | INV;
    put(2, 9, "Level complete!", 0);
    if (lv->thm[0]) {
        put(2, 11, first ? "New lemma:" : "Lemma:", 0);
        put(2, 12, lv->thm, 0);
    }
    if (cur_level + 1 == NLEVELS) {
        put(1, 14, "You beat the game!", 0);
    }
    bar(17);
    put(1, 17, "A:next  B:levels", INV);
    flush();
    sfx_jingle();
    wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & (J_A | J_START)) { sfx_move(); return 1; }
        if (k & J_B) { sfx_move(); return 0; }
    }
}

void credits(void) {
    show_text("The End", 0,
        "You proved add_sq from nothing but the axioms of Peano arithmetic.|"
        "Based on the Lean Natural Number Game by Kevin Buzzard and Mohammad "
        "Pedramfar.|Thanks for playing!", "A: done");
}

// level list for world w; plays levels
void level_menu(uint8_t w) {
    uint8_t n = world_start[w + 1] - world_start[w];
    uint8_t cur = 0, dirty = 1;
    // start at first unsolved
    for (uint8_t i = 0; i < n; i++) { if (!done[world_start[w] + i]) { cur = i; break; } }
    wait_release();
    while (1) {
        if (dirty) {
            cls();
            header(world_names[w], strlen(world_names[w]) < 13 ? "World" : 0);
            for (uint8_t i = 0; i < n; i++) {
                uint8_t li = world_start[w] + i;
                if (i == cur) putc_at(0, 2 + i, C_RTRI);
                if (done[li]) putc_at(1, 2 + i, C_CHECK);
                else if (!level_unlocked(li, w)) putc_at(1, 2 + i, C_LOCK);
                put_num(3, 2 + i, i + 1, 0);
                put(5, 2 + i, levels[li].title, 0);
            }
            put(0, 17, "A:play  B:worlds", 0);
            flush();
            dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : n - 1; sfx_move(); dirty = 1; }
        if (k & J_DOWN) { cur = (cur + 1 < n) ? cur + 1 : 0; sfx_move(); dirty = 1; }
        if (k & J_B) { sfx_move(); return; }
        if (k & (J_A | J_START)) {
            uint8_t li = world_start[w] + cur;
            if (!level_unlocked(li, w)) { sfx_err(); continue; }
            sfx_move();
            while (1) {
                cur_level = li;
                text_goal = levels[li].goal;
                show_text(levels[li].key, levels[li].title, levels[li].intro, "A: start");
                if (!play_level()) break;
                uint8_t next = win_screen();
                if (li + 1 == NLEVELS) { credits(); return; }
                if (!next) break;
                if (li + 1 >= world_start[w + 1]) return;   // world done -> world menu
                li++; cur = li - world_start[w];
            }
            dirty = 1;
            wait_release();
        }
    }
}

void world_menu(void) {
    uint8_t cur = 0, dirty = 1;
    for (uint8_t w = 0; w < NWORLDS; w++) if (world_unlocked(w) && !world_done(w)) { cur = w; break; }
    wait_release();
    while (1) {
        if (dirty) {
            cls();
            header("Choose a world", 0);
            for (uint8_t w = 0; w < NWORLDS; w++) {
                uint8_t y = 2 + w * 2;
                if (w == cur) putc_at(0, y, C_RTRI);
                if (world_done(w)) putc_at(1, y, C_CHECK);
                else if (!world_unlocked(w)) putc_at(1, y, C_LOCK);
                put(3, y, world_names[w], 0);
                uint8_t c = world_count(w), t = world_start[w + 1] - world_start[w];
                put_num(4, y + 1, c, 0);
                put(c >= 10 ? 6 : 5, y + 1, "/", 0);
                put_num(c >= 10 ? 7 : 6, y + 1, t, 0);
                put(10, y + 1, "levels", 0);
            }
            if (cur == NWORLDS) putc_at(0, 12, C_RTRI);
            put(3, 12, "Erase progress", 0);
            put(0, 17, "A:enter", 0);
            flush();
            dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : NWORLDS; sfx_move(); dirty = 1; }
        if (k & J_DOWN) { cur = (cur < NWORLDS) ? cur + 1 : 0; sfx_move(); dirty = 1; }
        if (k & J_B) { sfx_move(); return; }
        if (k & (J_A | J_START)) {
            if (cur == NWORLDS) {
                cls();
                header("Erase progress?", 0);
                put(1, 4, "All solved levels", 0);
                put(1, 5, "will be forgotten.", 0);
                put(1, 8, "SELECT: erase", 0);
                put(1, 9, "B: cancel", 0);
                flush();
                wait_release();
                while (1) {
                    uint8_t k2 = getkey();
                    if (k2 & J_SELECT) { memset(done, 0, NLEVELS); save_game(); sfx_ok(); cur = 0; break; }
                    if (k2 & (J_B | J_A)) { sfx_move(); break; }
                }
                dirty = 1; wait_release();
                continue;
            }
            if (!world_unlocked(cur)) { sfx_err(); continue; }
            sfx_move();
            level_menu(cur);
            if (world_done(cur)) {
                for (uint8_t w = 0; w < NWORLDS; w++) if (world_unlocked(w) && !world_done(w)) { cur = w; break; }
            }
            dirty = 1;
            wait_release();
        }
    }
}

void title_screen(void) {
    static const char *const logo[7] = {
        "###....##",
        "#.##...##",
        "#.#.#..##",
        "#.#..#.##",
        "#.#...###",
        "#.#....##",
        "###....##"};
    cls();
    for (uint8_t y = 0; y < 7; y++)
        for (uint8_t x = 0; x < 9; x++)
            if (logo[y][x] == '#') scr[1 + y][5 + x] = ' ' | INV;
    // double stroke of blackboard N
    put(3, 9, "NATURAL NUMBER", 0);
    put(8, 11, "GAME", 0);
    put(2, 13, "Game Boy Edition", 0);
    put(4, 15, "PRESS START", 0);
    put(0, 17, "after Lean's NNG", 0);
    flush();
    wait_release();
    uint8_t t = 0;
    while (1) {
        uint8_t k = getkey();
        if (k & (J_START | J_A)) { sfx_ok(); return; }
        t++;
        if (t == 30) { put(4, 15, "           ", 0); flush(); }
        if (t == 60) { put(4, 15, "PRESS START", 0); flush(); t = 0; }
    }
}

// ------------------------------------------------------------ init
void load_font(void) {
    uint8_t buf[16];
    for (uint8_t i = 0; i < 128; i++) {
        const uint8_t *g = font1bpp + (uint16_t)i * 8;
        for (uint8_t r = 0; r < 8; r++) { buf[r * 2] = g[r]; buf[r * 2 + 1] = g[r]; }
        set_bkg_data(i, 1, buf);
        for (uint8_t r = 0; r < 16; r++) buf[r] = ~buf[r];
        set_bkg_data(128 + i, 1, buf);
    }
}

void main(void) {
    DISPLAY_OFF;
    BGP_REG = 0xE4;
    load_font();
    cls(); flush();
    SHOW_BKG;
    DISPLAY_ON;
    snd_init();
    load_game();
    while (1) {
        title_screen();
        world_menu();
    }
}
