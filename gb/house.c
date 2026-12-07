#pragma bank 9
/* The hero's house: overview of the unlocked tactics and theorems. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"

uint8_t render_to(const uint8_t *e, uint8_t *out, uint8_t max) BANKED;
void text_mode_b(void) BANKED;
#define text_mode text_mode_b
uint16_t text_len(uint16_t id);
extern uint32_t last_feat;

static uint8_t items[NLEMMAS > NTACTICS ? NLEMMAS : NTACTICS];
static uint8_t rbuf[100];

/* only theorems the player proved in a level (the basic axioms that come for free are not listed) */
static uint8_t lemma_unlocked(uint8_t i) {
    return done_flags && lemmas[i].strict && lemmas[i].intro != 255 && done_flags[lemmas[i].intro];
}
static uint8_t collect(uint8_t tab, uint8_t *total) {
    uint8_t n = 0, i, t = 0;
    if (tab == 0) {
        for (i = 0; i < NTACTICS; i++) if (!tactic_hidden[i]) { t++; if (tactic_unlocked(i)) items[n++] = i; }
    } else {
        for (i = NLEMMAS; i-- > 0;) { t++; if (lemma_unlocked(i)) items[n++] = i; }   /* in game order */
    }
    *total = t;
    return n;
}
static void put_count(uint8_t x, uint8_t y, uint8_t a, uint8_t b) {
    char s[8]; uint8_t k = 0;
    if (a >= 10) s[k++] = '0' + a / 10;
    s[k++] = '0' + a % 10; s[k++] = '/';
    if (b >= 10) s[k++] = '0' + b / 10;
    s[k++] = '0' + b % 10; s[k] = 0;
    put(x, y, s, INV);
}
/* "(a b : N) : statement", wrapped from row r0 to r1 */
static void put_statement(uint8_t i, uint8_t r0, uint8_t r1) {
    uint8_t n = 0, k, r = r0, cx = 0, nv = lemmas[i].nvars;
    if (nv) {
        rbuf[n++] = '(';
        for (k = 0; k < nv; k++) { if (k) rbuf[n++] = ' '; rbuf[n++] = 'a' + k; }
        rbuf[n++] = ' '; rbuf[n++] = ':'; rbuf[n++] = ' '; rbuf[n++] = C_NAT; rbuf[n++] = ')';
        rbuf[n++] = ' '; rbuf[n++] = ':'; rbuf[n++] = ' ';
    }
    n += render_to(lemmas[i].stmt, rbuf + n, sizeof(rbuf) - n);
    for (k = 0; k < n && r <= r1; k++) {
        if (cx >= 20) { r++; cx = 1; if (r > r1) break; }
        scr[r][cx++] = rbuf[k];
    }
}
static void lemma_detail(uint8_t i) {
    uint8_t k;
    cls(); header(lemmas[i].name);
    put_statement(i, 2, 15);
    put(0, 17, lemmas[i].doc != 0xFFFF ? "SELECT:doc  B:back" : "B:back", 0);
    flush();
    wait_release();
    while (1) {
        k = getkey();
        if ((k & J_SELECT) && lemmas[i].doc != 0xFFFF) { show_text_id(lemmas[i].doc, lemmas[i].name, "A: back"); return; }
        if (k & (J_B | J_A)) { sfx(SFX_BACK); return; }
    }
}
void house_screen(void) BANKED {
    uint8_t tab = 0, cur = 0, top = 0, n, total, dirty = 1, i, k, rows;
    while (1) {
        n = collect(tab, &total);
        rows = tab == 0 ? 14 : 10;
        if (dirty) {
            cls(); bar(0);
            putc_at(0, 0, C_LTRI | INV);
            put(2, 0, tab == 0 ? "Tactics" : "Theorems", INV);
            put_count(tab == 0 ? 10 : 11, 0, n, total);
            putc_at(19, 0, C_RTRI | INV);
            if (!n) put(1, 3, tab == 0 ? "none yet" : "none proved yet", 0);
            if (cur >= n) cur = n ? n - 1 : 0;
            if (cur < top) top = cur;
            if (cur >= top + rows) top = cur - rows + 1;
            for (i = 0; i < rows && top + i < n; i++) {
                uint8_t it = items[top + i], sel = top + i == cur;
                if (sel) { bar(2 + i); putc_at(0, 2 + i, C_RTRI | INV); }
                put(1, 2 + i, tab == 0 ? tactic_names[it] : lemmas[it].name, sel ? INV : 0);
            }
            if (tab == 1 && n) { hline(12); put_statement(items[cur], 13, 16); }
            put(0, 17, "\x07\x03:tab A:show B:out", 0);
            flush(); dirty = 0;
        }
        k = getkey();
        if (k & J_UP) { if (cur) cur--; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { if (cur + 1 < n) cur++; sfx(SFX_MOVE); dirty = 1; }
        if (k & (J_LEFT | J_RIGHT)) { tab ^= 1; cur = 0; top = 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_B) { sfx(SFX_BACK); return; }
        if ((k & J_A) && n) {
            sfx(SFX_MOVE);
            if (tab == 0) show_text_id(tactic_docs[items[cur]], tactic_names[items[cur]], "A: back");
            else lemma_detail(items[cur]);
            wait_release(); dirty = 1;
        }
    }
}

/* ------------------------------------------------------------ name entry (moved here from world.c for space) */
void name_entry(char *name) BANKED {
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
            frame(0, 3, 18, 14);
            put(1, 16, "A:add  B:delete", 0);
            bar(17); put(1, 17, "START: done", INV);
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

/* ------------------------------------------------------------ abbreviating titles */
static const char * const abbr[][2] = {
    {" World", ""}, {"Advanced", "Adv."}, {"Multiplication", "Mult."}, {"multiplication", "mult."},
    {"Implication", "Impl."}, {"Addition", "Add."}, {"addition", "add."}, {"Algorithm", "Alg."},
    {"algorithm", "alg."}, {"associativity", "assoc."}, {"successor", "succ"}, {"function", "fn"},
    {"injective", "inj."}, {"equality", "eq."}, {"approach", "appr."}, {"backwards", "bkwd."},
    {"Precision", "Prec."}, {"practice", "pract."}, {"Theorem", "Thm"}, {"tactic", "tac."},
    {"rewriting", "rw"}, {"simplest", "simplest"},
};
static void del(char *s, uint8_t at, uint8_t n) { memmove(s + at, s + at + n, strlen(s + at + n) + 1); }
/* abbreviate s (RAM) in place to at most w characters: known words, then drop ": ..." and "(...)"
   tails, then cut with a final '.' */
void fit_title(char *s, uint8_t w) BANKED {
    uint8_t k;
    if (strlen(s) <= w) return;
    for (k = 0; k < sizeof(abbr) / sizeof(abbr[0]); k++) {
        const char *word = abbr[k][0], *rep = abbr[k][1];
        uint8_t lw = strlen(word), lr = strlen(rep), i;
        for (i = 0; s[i]; i++) {
            if (strncmp(s + i, word, lw)) continue;
            del(s, i, lw - lr);
            memcpy(s + i, rep, lr);
        }
        if (strlen(s) <= w) return;
    }
    {   /* "name : explanation" -> "name" */
        uint8_t i;
        for (i = 0; s[i]; i++) if (s[i] == ' ' && s[i + 1] == ':' && s[i + 2] == ' ') { s[i] = 0; break; }
        if (strlen(s) <= w) return;
        for (i = 0; s[i]; i++) if (s[i] == ' ' && s[i + 1] == '(') { s[i] = 0; break; }
        if (strlen(s) <= w) return;
    }
    if (w) { s[w - 1] = '.'; s[w] = 0; }
}

/* title screen (moved here from world.c to make room in bank 3) */
void text_mode_b(void) BANKED;


/* ------------------------------------------------------------ coin screen (moved here from world.c) */
static void hnum(char *b, uint16_t v) { char t[6]; uint8_t k = 5; t[5] = 0; do { t[--k] = '0' + v % 10; v /= 10; } while (v); strcpy(b, t + k); }
/* "17 + 3" right-aligned before the coin glyph */
static void coin_line(uint8_t old, uint8_t gain) {
    char b[12]; uint8_t l;
    hnum(b, old);
    if (gain) { strcat(b, " + "); l = strlen(b); hnum(b + l, gain); }      /* "+ 0" is not shown */
    l = strlen(b);
    put(7, 8, "          ", 0);
    put(17 - l, 8, b, 0);
}
/* the level title, abbreviated to the screen width */
static void title_line(const Level *lv) {
    char b[48]; uint8_t i;
    for (i = 0; i < 47 && lv->title[i]; i++) b[i] = lv->title[i];
    b[i] = 0; fit_title(b, 20); put(0, 2, b, 0);
}
/* "Steps 12 (par: 9)" on one line */
static void steps_line(const Level *lv, uint8_t steps) {
    char b[21]; uint8_t n;
    strcpy(b, "Steps "); hnum(b + 6, steps); n = strlen(b);
    strcpy(b + n, " (par: "); hnum(b + n + 7, lv->par); strcat(b, ")");
    put(1, 4, b, 0);
}
/* "Style 2/3" plus, when something was missed, a tip naming the first missed feature */
static void style_lines(const Level *lv, uint8_t nreq, uint8_t nok, uint32_t miss) {
    char b[21];
    put(1, 5, "Style", 0);
    if (!nreq) { put(14, 5, "-", 0); return; }
    hnum(b, nok); strcat(b, "/"); hnum(b + strlen(b), nreq); put(14, 5, b, 0);
    if (!miss) return;
    /* "Style tip:" and the first missed feature on rows 11-12, a blank row above (after Total) and below */
    for (uint8_t t = 0; t < 32; t++) {
        if (!((miss >> t) & 1)) continue;
        put(1, 11, "Style tip:", 0);
        b[0] = 0;
        if (t < NCORE_TAC) strcpy(b, tactic_names[t]);
        else if (t == 23) strcpy(b, "rw with \x02");
        else if (t == 24) strcpy(b, "work at a hyp");
        else if (t == 25) strcpy(b, "generalizing");
        else if (t == 26) strcpy(b, "no shop tactics");
        else { LevelStyle ls; level_style((uint8_t)(lv - levels), &ls); strncpy(b, lemmas[ls.keylem[t - 28]].name, 18); b[18] = 0; }
        put(2, 12, b, 0);
        return;
    }
}
void coin_screen_b(uint8_t lvl, uint8_t steps, uint8_t first, uint8_t world_clear, uint8_t coins, uint8_t old,
                   uint16_t total, uint8_t nreq, uint8_t nok, uint32_t miss) BANKED {
    const Level *lv = &levels[lvl];
    uint8_t shop = (last_feat & F_SHOP) != 0;
    uint8_t perfect = steps <= lv->par && !miss && !shop;
    text_mode();
    jingle(JG_CLEAR);
    cls(); bar(0); put(3, 0, "LEVEL CLEAR!", INV);
    title_line(lv);
    frame(0, 3, 19, 10);
    steps_line(lv, steps);
    style_lines(lv, nreq, nok, miss);
    put(1, 6, "Difficulty", 0);
    for (uint8_t i = 0; i < lv->diff; i++) putc_at(14 + i, 6, C_STAR);
    put(1, 8, "Coins", 0); putc_at(18, 8, C_COIN);
    if (shop) put(1, 7, "No bonus (shop)", 0);
    else if (steps < lv->par) { char bb[21]; strcpy(bb, "Under par! +"); hnum(bb + 12, 5 * (lv->par - steps)); put(1, 7, bb, 0); }
    if (first) {
        uint8_t r = lv->thm[0] ? 2 : 0, t;
        for (t = 0; t < NTACTICS; t++)
            if (tactic_intro_level(t) == lvl && !tactic_hidden[t] && t != TAC_RFL) r += strlen(tactic_names[t]) > 14 ? 2 : 1;
        r = r > 3 ? 13 : 14;      /* rows 14-15, or from row 13 when it takes three rows */
        if (lv->thm[0]) { put(1, r++, "New theorem:", 0); put(strlen(lv->thm) > 18 ? 0 : 2, r++, lv->thm, 0); }
        for (t = 0; t < NTACTICS && r < 16; t++)
            if (tactic_intro_level(t) == lvl && !tactic_hidden[t] && t != TAC_RFL) {
                uint8_t l = strlen(tactic_names[t]);
                if (l > 14) { put(1, r++, "New tactic:", 0); put(2, r++, tactic_names[t], 0); }
                else { put(1, r, l > 7 ? "New:" : "New tactic:", 0); put(l > 7 ? 6 : 13, r, tactic_names[t], 0); r++; }
            }
    }
    flush();
    while (jingle_busy()) wait_vbl_done();
    /* earlier best + what this run adds on top; then one bling per coin, each moving a coin across
       (9 + 3, 10 + 2, 11 + 1, 12) */
    {
        uint8_t gain = coins > old ? coins - old : 0, c = old;
        coin_line(c, gain); set_bkg_tiles(0, 8, 20, 1, &scr[8][0]);
        for (uint8_t j = 0; j < 12; j++) wait_vbl_done();
        while (gain) {
            c++; gain--;
            coin_line(c, gain); set_bkg_tiles(0, 8, 20, 1, &scr[8][0]);
            sfx(SFX_BLING);
            for (uint8_t j = 0; j < 4; j++) wait_vbl_done();
        }
    }
    if (perfect) { put(6, 11, "PERFECT!", INV); flush(); jingle(JG_PERFECT); }
    put(1, 9, "Total", 0); put_num(13, 9, total, 0); putc_at(18, 9, C_COIN);
    if (world_clear) { bar(16); put(4, 16, "WORLD CLEAR!", INV); }
    bar(17); put(1, 17, text_len(lv->concl) ? "A:map  SEL:read" : "A:map", INV);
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
            cls(); bar(0); put(3, 0, "LEVEL CLEAR!", INV); title_line(lv);
            frame(0, 3, 19, 10);
            steps_line(lv, steps); style_lines(lv, nreq, nok, miss);
            put(1, 6, "Difficulty", 0);
            for (uint8_t i = 0; i < lv->diff; i++) putc_at(14 + i, 6, C_STAR);
            put(1, 8, "Coins", 0); coin_line(coins > old ? coins : old, 0); putc_at(18, 8, C_COIN);
            put(1, 9, "Total", 0); put_num(13, 9, total, 0); putc_at(18, 9, C_COIN);
            bar(17); put(1, 17, "A:map  SEL:read", INV); flush();
        }
    }
}


/* style: features of a successful proof step (moved here from main.c to make room in its bank) */
#include "elab.h"
static void smark(uint8_t n, uint16_t *m) {
    TNode *t = &TT->tn[n];
    if (n >= MAXTN || (*m & (1U << n))) return;
    *m |= 1U << n;
    if (t->kind == TK_HYP || t->kind == TK_LEM) for (uint8_t i = 0; i < t->nargs; i++) smark(t->arg[i], m);
}
uint32_t style_features(uint8_t t, uint8_t ct, uint8_t rev, uint8_t loc, uint8_t gen, uint8_t k, uint8_t lvl) BANKED {
    uint32_t f = ct < NCORE_TAC ? 1UL << ct : F_SHOP;     /* shop tactics never count for style */
    uint8_t i, j;
    if (t == TAC_REPEAT) f |= 1UL << TAC_REPEAT;
    if ((ct == TAC_RW || ct == TAC_NTH) && rev) f |= F_REV;
    if ((ct == TAC_RW || ct == TAC_NTH || ct == TAC_APPLY || ct == TAC_SYMM) && loc) f |= F_AT;
    if (ct == TAC_INDUCTION && gen) f |= F_GEN;
    if (ct == TAC_RW || ct == TAC_NTH || ct == TAC_EXACT || ct == TAC_APPLY || (ct == TAC_HAVE && k)) {
        LevelStyle ls;
        uint16_t m = 0;
        level_style(lvl, &ls);
        smark(0, &m);
        for (i = 0; i < MAXTN; i++)
            if ((m & (1U << i)) && TT->tn[i].kind == TK_LEM)
                for (j = 0; j < 4; j++) if (ls.keylem[j] == TT->tn[i].ref) f |= F_KEY0 << j;
    }
    return f;
}

/* walking into the locked door */

/* moved here from world.c */

/* moved here (bank 0 is full); s must be in RAM or bank 0 */
/* render wrapped text from buf into rows y0..y1; returns chars consumed */
uint16_t wrap_buf(const char *s, uint16_t n, uint8_t y0, uint8_t y1) BANKED {
    uint8_t x = 0, y = y0;
    uint16_t i = 0;
    while (i < n && s[i]) {
        uint8_t c = (uint8_t)s[i];
        if (c == C_PARA) { i++; if (x || y > y0) { y += 2; x = 0; } if (y > y1) return i; continue; }
        if (c == C_NL) { i++; y++; x = 0; if (y > y1) return i; continue; }
        if (c == ' ') { i++; if (x > 0 && x < 20) x++; continue; }
        uint8_t wl = 0;
        while (i + wl < n && s[i + wl] && s[i + wl] != ' ' && (uint8_t)s[i + wl] != C_PARA && (uint8_t)s[i + wl] != C_NL) wl++;
        if (i + wl >= n && s[i + wl] && n == 419) {   /* 419: the pager buffer size - 1 */
            /* word may continue beyond buffer: stop here */
            if (wl < 20) return i;
        }
        if (x > 0 && x + wl > 20) { y++; x = 0; }
        if (y > y1) return i;
        {
            /* a word longer than the line is broken after an '_' or ',' where possible */
            uint8_t brk = 255;
            for (uint8_t k = 0; k < wl; k++) {
                if (k == brk || x >= 20) { y++; x = 0; brk = 255; if (y > y1) return i + k; }
                if (brk == 255 && wl - k > 20 - x) {
                    for (uint8_t q = k + 20 - x - 1; q > k; q--)
                        if (s[i + q] == '_' || s[i + q] == ',') { brk = q + 1; break; }
                    if (brk == 255) brk = 254;
                }
                scr[y][x++] = (uint8_t)s[i + k];
            }
        }
        i += wl;
    }
    return i;
}

