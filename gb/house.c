#pragma bank 9
/* The library's lists of tactics and theorems, name entry, the level-clear screen, text wrapping. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "npc.h"
#include "modemem.h"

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
/* "(a b : N) : statement" on screen rows r0 to r1, in proportional text */
static void put_statement(uint8_t i, uint8_t r0, uint8_t r1) {
    uint8_t n = 0, k, nv = lemmas[i].nvars;
    if (nv) {
        rbuf[n++] = '(';
        for (k = 0; k < nv; k++) { if (k) rbuf[n++] = ' '; rbuf[n++] = 'a' + k; }
        rbuf[n++] = ' '; rbuf[n++] = ':'; rbuf[n++] = ' '; rbuf[n++] = C_NAT; rbuf[n++] = ')';
        rbuf[n++] = ' '; rbuf[n++] = ':'; rbuf[n++] = ' ';
    }
    n += render_to(lemmas[i].stmt, rbuf + n, sizeof(rbuf) - n);
    vw_begin(r0, r1 - r0 + 1); vw_wrap(0, vw_last, rbuf, n); vw_end();
}
static void lemma_detail(uint8_t i) {
    uint8_t k;
    cls(); header(lemmas[i].name);
    put_statement(i, 2, 9);
    keys(17, lemmas[i].doc != 0xFFFF ? "SEL:doc  B:back" : "B:back");
    flush();
    wait_release();
    while (1) {
        k = getkey();
        if ((k & J_SELECT) && lemmas[i].doc != 0xFFFF) { show_text_id(lemmas[i].doc, lemmas[i].name, "A:back"); return; }
        if (k & (J_B | J_A)) { sfx(SFX_BACK); return; }
    }
}
void house_list(uint8_t tab) BANKED {
    uint8_t cur = 0, top = 0, n, total, dirty = 1, i, k, rows;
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
            keys(17, "\x07\x03:tab A:show B:out");
            flush(); dirty = 0;
        }
        k = getkey();
        if (k & J_UP) { if (cur) cur--; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { if (cur + 1 < n) cur++; sfx(SFX_MOVE); dirty = 1; }
        if (k & (J_LEFT | J_RIGHT)) { tab ^= 1; cur = 0; top = 0; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_B) { sfx(SFX_BACK); return; }
        if ((k & J_A) && n) {
            sfx(SFX_MOVE);
            if (tab == 0) show_text_id(tactic_docs[items[cur]], tactic_names[items[cur]], "A:back");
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
            keys(16, "A:add  B:delete");
            keys(17, "START:done");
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
static uint8_t CL;      /* the row with the coins: 6, or 5 without a style line */
static void coin_line(uint8_t old, uint8_t gain) {
    char b[12]; uint8_t l;
    hnum(b, old);
    if (gain) { strcat(b, " + "); l = strlen(b); hnum(b + l, gain); }      /* "+ 0" is not shown */
    l = strlen(b);
    put(7, CL, "          ", 0);
    put(17 - l, CL, b, 0);
}
/* the level title, abbreviated to the screen width */
static void title_line(const Level *lv) {
    char b[48]; uint8_t i;
    for (i = 0; i < 47 && lv->title[i]; i++) b[i] = lv->title[i];
    b[i] = 0; fit_title(b, 20); put(0, 2, b, 0);
}
/* the one line below the box that says why this was not more, or that it could not be more */
static void remark(const Level *lv, uint8_t perfect, uint32_t miss) {
    char b[21];
    if (perfect) return;                       /* PERFECT! follows after the coins */
    if (last_feat & F_SHOP) { put(0, 9, "Automation from", 0); put(0, 10, "the shop: half coins", 0); return; }
    for (uint8_t t = 0; t < 32; t++) {
        if (!((miss >> t) & 1)) continue;
        put(1, 9, t == 27 ? "For full style:" : "For full style, use", 0);
        b[0] = 0;
        if (t == 27) {
            static const char *const rule[] = {"no induction", "only rw with \x02", "leave h as it is", "no simp", "add_zero c first"};
            LevelStyle ls; level_style((uint8_t)(lv - levels), &ls);
            strcpy(b, rule[ls.rule - 1]);
        } else if (t < NCORE_TAC) strcpy(b, tactic_names[t]);
        else if (t == 23) strcpy(b, "rw with \x02");
        else if (t == 24) strcpy(b, "rw or apply at");
        else if (t == 25) strcpy(b, "generalizing");
        else { LevelStyle ls; level_style((uint8_t)(lv - levels), &ls); strncpy(b, lemmas[ls.keylem[t - 28]].name, 18); b[18] = 0; }
        put(2, 10, b, 0);
        return;
    }
}
/* the results come one after the other; a button skips to the end of the counting */
static uint8_t skip;
static void pause(uint8_t n) { while (n-- && !skip) if (getkey() & (J_A | J_B | J_START)) skip = 1; }
static void show_row(uint8_t y) { set_bkg_tiles(0, y, 20, 1, &scr[y][0]); }
/* a line and what it is worth: 1 fair, 2 good, 3 excellent */
static void show_line(uint8_t y, uint8_t worth) {
    show_row(y);
    if (!skip) sfx(SFX_FAIR + worth - 1);
    pause(30);
}
static void show_new(uint8_t y0, uint8_t y1) {
    for (; y0 <= y1; y0++) show_row(y0);
    sfx(SFX_NEW); skip = SKIP; pause(36);
}
/* a new theorem or tactic, in the next row or, if the name is long, in the next two */
static uint8_t new_line(uint8_t r, const char *name) {
    uint8_t l = strlen(name), r0 = r;
    put(1, r, "New:", 0);
    if (l > 14) { r++; put(l > 18 ? 0 : 2, r, name, 0); } else put(6, r, name, 0);
    show_new(r0, r);
    return r + 1;
}
void coin_screen_b(uint8_t lvl, uint8_t steps, uint8_t first, uint8_t coins, uint8_t old, uint8_t nreq, uint8_t nok, uint32_t miss) BANKED {
    const Level *lv = &levels[lvl];
    uint8_t shop = (last_feat & F_SHOP) != 0;
    uint8_t perfect = steps <= lv->par && !miss && !shop;
    char b[21];
    text_mode();
    music_stop(); jingle(JG_CLEAR);
    cls(); bar(0); put(3, 0, "LEVEL CLEAR!", INV);
    title_line(lv);
    CL = nreq && !shop ? 6 : 5;
    frame(0, 3, 19, CL + 1);
    keys(17, "A:skip");
    flush();
    wait_release();
    skip = SKIP;
    while (jingle_busy() && !skip) pause(1);
    put(1, 4, "Steps", 0);
    hnum(b, steps); strcat(b, " (par "); hnum(b + strlen(b), lv->par); strcat(b, ")"); put(19 - strlen(b), 4, b, 0);
    show_line(4, shop || steps > lv->par ? 1 : steps == lv->par ? 2 : 3);
    if (CL == 6) {
        put(1, 5, "Style", 0); hnum(b, nok); strcat(b, "/"); hnum(b + strlen(b), nreq); put(19 - strlen(b), 5, b, 0);
        show_line(5, nok == nreq ? 3 : nok * 2 >= nreq ? 2 : 1);
    }
    /* earlier best + what this run adds on top; then one bling per coin, each moving a coin across
       (9 + 3, 10 + 2, 11 + 1, 12) */
    {
        uint8_t gain = coins > old ? coins - old : 0, c = old;
        put(1, CL, "Coins", 0); putc_at(18, CL, C_COIN);
        coin_line(c, gain); show_row(CL);
        pause(16);
        while (gain) {
            if (skip) { c += gain; gain = 0; }
            else { c++; gain--; }
            coin_line(c, gain); show_row(CL);
            sfx(gain ? SFX_BLING : SFX_COIN);
            pause(4);
        }
    }
    skip = SKIP;
    remark(lv, perfect, miss); show_row(9); show_row(10);
    if (perfect) {
        put(6, 9, "PERFECT!", INV); show_row(9); jingle(JG_PERFECT);
        while (jingle_busy() && !skip) pause(1);
    }
    if (first) {
        uint8_t r = lv->thm[0] ? 2 : 0, t;
        for (t = 0; t < NTACTICS; t++)
            if (tactic_intro_level(t) == lvl && !tactic_hidden[t] && t != TAC_RFL) r += strlen(tactic_names[t]) > 14 ? 2 : 1;
        r = r > 3 ? 12 : 13;
        if (lv->thm[0]) { r = new_line(r, lv->thm); }
        for (t = 0; t < NTACTICS && r < 16; t++)
            if (tactic_intro_level(t) == lvl && !tactic_hidden[t] && t != TAC_RFL) {
                r = new_line(r, tactic_names[t]);
            }
    }
    music(M_LVL + lv->world);
    keys(17, text_len(lv->concl) ? "A:map  SEL:read" : "A:map");
    flush();
    wait_release();
    while (1) {
        uint8_t k = getkey();
        if (k & (J_A | J_START | J_B)) { sfx(SFX_OK); break; }
        if ((k & J_SELECT) && text_len(lv->concl)) {
            memcpy(MM.p.scratch, scr, sizeof(scr));            /* come back to exactly this screen */
            narrate(lv->world, NL_DONE);
            show_text_id(lv->concl, lv->title, "A:back");
            memcpy(scr, MM.p.scratch, sizeof(scr));
            vw_want = 0; flush(); wait_release();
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
    uint32_t f = ct < NCORE_TAC ? 1UL << ct : (SHOP_AUTO >> (ct - NCORE_TAC)) & 1 ? F_SHOP : 0;     /* F_SHOP: automation, no style marks */
    uint8_t i, j;
    LevelStyle ls;
    level_style(lvl, &ls);
    if (ct == TAC_CLAUDE && lvl == FLT_LEVEL) f = 0;                  /* the only way there is: a perfect proof */
    if (t == TAC_REPEAT) f |= 1UL << TAC_REPEAT;
    if (ct == TAC_RWA) { ct = TAC_RW; f |= 1UL << TAC_RW; }           /* rwa counts as rw */
    if ((ct == TAC_RW || ct == TAC_NTH) && rev) f |= F_REV;
    if ((ct == TAC_RW || ct == TAC_NTH || ct == TAC_APPLY || ct == TAC_SYMM || ct == TAC_SIMP) && loc) f |= F_AT;
    if (ct == TAC_INDUCTION && gen) f |= F_GEN;
    if (ct == TAC_RW || ct == TAC_NTH || ct == TAC_EXACT || ct == TAC_APPLY || (ct == TAC_HAVE && k)) {
        uint16_t m = 0;
        smark(0, &m);
        for (i = 0; i < MAXTN; i++)
            if ((m & (1U << i)) && TT->tn[i].kind == TK_LEM)
                for (j = 0; j < 4; j++) if (ls.keylem[j] == TT->tn[i].ref) f |= F_KEY0 << j;
    }
    if (ct == TAC_SIMP) for (i = 1; i <= cf.term[0]; i++) for (j = 0; j < 4; j++) if (ls.keylem[j] == cf.term[i]) f |= F_KEY0 << j;
    switch (ls.rule) {
        case R_NOIND: if (ct == TAC_INDUCTION || ct == TAC_STRONG) f |= F_RULE; break;
        case R_ALLREV: if ((ct == TAC_RW || ct == TAC_NTH) && !rev) f |= F_RULE; break;
        case R_GOAL: if (loc && (f & F_AT)) f |= F_RULE; break;
        case R_BYHAND: if (ct == TAC_SIMP || ct == TAC_SIMP_ADD) f |= F_RULE; break;
        case R_FIRST:
            if (ct == TAC_RW && !rev && (f & F_KEY0) && !(st.feat & F_KEY0) && TT->tn[0].nargs) {
                TNode *a = &TT->tn[TT->tn[0].arg[0]];
                if (a->kind == TK_NAT && TT->numpool[a->ref] == 'c') f |= F_RULE;
            }
    }
    return f;
}

/* walking into the locked door */

/* moved here from world.c */

/* moved here (bank 0 is full); s must be in RAM or bank 0 */
/* render wrapped text from buf into rows y0..y1; returns chars consumed */
#define X0 (y < wrap_in ? 5 : 0)
uint16_t wrap_buf(const char *s, uint16_t n, uint8_t y0, uint8_t y1) BANKED {
    uint8_t x, y = y0;
    x = X0;
    uint16_t i = 0;
    while (i < n && s[i]) {
        uint8_t c = (uint8_t)s[i];
        if (c == C_PARA) { i++; if (x > X0 || y > y0) { y += 2; x = X0; } if (y > y1) return i; continue; }
        if (c == C_NL) { i++; y++; x = X0; if (y > y1) return i; continue; }
        if (c == ' ') { i++; if (x > X0 && x < 20) x++; continue; }
        uint8_t wl = 0;
        while (i + wl < n && s[i + wl] && s[i + wl] != ' ' && (uint8_t)s[i + wl] != C_PARA && (uint8_t)s[i + wl] != C_NL) wl++;
        if (i + wl >= n && s[i + wl] && n == 419) {   /* 419: the pager buffer size - 1 */
            /* word may continue beyond buffer: stop here */
            if (wl < 20) return i;
        }
        if (x > X0 && x + wl > 20) { y++; x = X0; }
        if (y > y1) return i;
        {
            /* a word longer than the line is broken after an '_' or ',' where possible */
            uint8_t brk = 255;
            for (uint8_t k = 0; k < wl; k++) {
                if (k == brk || x >= 20) { y++; x = X0; brk = 255; if (y > y1) return i + k; }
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

