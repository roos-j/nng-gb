#pragma bank 9
/* The library's lists of tactics and theorems, name entry, the level-clear screen, text wrapping. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "save.h"
#include "npc.h"
#include "modemem.h"

uint8_t render_to(const uint8_t *e, uint8_t *out, uint8_t max) BANKED;
void text_mode_b(void) BANKED;
#define text_mode text_mode_b
uint16_t text_len(uint16_t id);
extern uint32_t last_feat;

static uint8_t items[NLEMMAS + NWORLDS];
static uint8_t rbuf[132];

/* ------------------------------------------------------------ what is equipped: the lists in a level show only that, and "More..." the rest */
extern uint8_t cur_level;
static uint8_t *away_byte(uint8_t k) { return sv.away + (k >> 3); }
uint8_t is_away(uint8_t k) BANKED { return (*away_byte(k) >> (k & 7)) & 1; }
void flip_away(uint8_t k) BANKED { *away_byte(k) ^= 1 << (k & 7); }
/* On the world map: for every world that is complete and has just been left for the first time so, put away the theorems that needed it last. It happens once, and without a word; the library can undo it */
#include "retire.h"
#include "defs.h"
uint16_t retire(void) BANKED {
    uint16_t done = 0, now;
    uint8_t w, i;
    for (w = 0; w < NWORLDS; w++) {
        for (i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) if (!sv.done[i] && i != FLT_LEVEL) break;
        if (i == worlds[w].first + worlds[w].count) done |= 1U << w;
        else sv.fresh |= 1U << w;               /* (a new version of the game has added a level) */
    }
    now = done & sv.fresh;
    if (!now) return 0;
    for (i = 0; i < NLEMMAS; i++) if ((lem_need[i] & now) && !(lem_need[i] & ~done)) *away_byte(i) |= 1 << (i & 7);
    sv.fresh &= ~now;
    slot_write();
    return now;
}
uint8_t lemma_away(uint8_t i) BANKED {
    uint8_t w;
    if (i == 255) { for (w = 0; w < AWAY_SMALL >> 3; w++) if (*away_byte(w << 3)) return 1; return *away_byte(AWAY_SMALL) & ((1 << (AWAY_SMALL & 7)) - 1); }
    w = levels[lemmas[i].intro].world;
    if (w == levels[cur_level].world) return 0;
    return is_away(AWAY_WORLD(w)) | is_away(i);
}
/* is this level open? (as on the maps) */
static uint8_t reached(uint8_t l) {
    uint8_t w = levels[l].world, i;
    if (!l || done_flags[l]) return 1;
    if (l != worlds[w].first) return done_flags[l - 1] != 0;
    for (i = 0; i < NLEVELS; i++) if (!done_flags[i] && i != FLT_LEVEL && ((worlds[w].prereq >> levels[i].world) & 1)) return 0;
    return 1;
}
/* a theorem that a level proves is there once it is proved; one that comes for free when its level opens */
static uint8_t lemma_there(uint8_t i) {
    uint8_t l = lemmas[i].intro;
    if (l == 255) return 0;
    return lemmas[i].strict ? done_flags[l] != 0 : reached(l);
}
/* the rows of a list. Theorems: a world (0x80 + its number), then its theorems if it is equipped */
static uint8_t has_n[NWORLDS], on_n[NWORLDS];       /* its theorems that are there, and those of them that are equipped */
static uint8_t nlib;
static uint8_t collect(uint8_t tab, uint8_t *total) {
    uint8_t n = 0, i, t = 0, w, last = 255;
    nlib = 0;
    if (tab == 0) {
        for (i = 0; i < NTACTICS; i++) if (!TACTIC_HIDDEN(i)) { t++; if (tactic_unlocked(i)) items[n++] = i; }
        nlib = n;
    } else if (tab == 1) {
        memset(has_n, 0, NWORLDS); memset(on_n, 0, NWORLDS);
        for (i = NLEMMAS; i-- > 0;) {      /* in game order */
            t++;
            if (!lemma_there(i)) continue;
            nlib++;
            w = levels[lemmas[i].intro].world;
            if (w != last) { last = w; items[n++] = 0x80 | w; }
            has_n[w]++; if (!is_away(i)) on_n[w]++;
            if (!is_away(AWAY_WORLD(w))) items[n++] = i;
        }
    } else {
        for (i = 0; i < NDEFS; i++) { t++; if (reached(defs[i].intro)) items[n++] = i; }
        nlib = n;
    }
    *total = t;
    return n;
}
/* a/b, ending at column x */
static void put_count(uint8_t x, uint8_t y, uint8_t a, uint8_t b, uint8_t inv) {
    char s[6]; uint8_t k = 6;
    s[--k] = 0;
    s[--k] = '0' + b % 10; if (b >= 10) s[--k] = '0' + b / 10;
    s[--k] = '/';
    s[--k] = '0' + a % 10;
    if (a >= 10) putc_at(x - (5 - k), y, ('0' + a / 10) | inv);
    put(x + 1 - (5 - k), y, s + k, inv);
}
/* "(a b : N) : statement" on screen rows r0 to r1, in proportional text */
static void put_statement(uint8_t i, uint8_t r0, uint8_t r1) {
    extern uint8_t pr_off;                /* builder.c: what the letters begin with, after render_to */
    uint8_t n = 0, k, nv = lemmas[i].nvars, len = render_to(lemmas[i].stmt, rbuf + 32, sizeof(rbuf) - 32);
    if (nv) {
        rbuf[n++] = '(';
        for (k = 0; k < nv; k++) { if (k) rbuf[n++] = ' '; rbuf[n++] = 'a' + pr_off + k; }
        rbuf[n++] = ' '; rbuf[n++] = ':'; rbuf[n++] = ' '; rbuf[n++] = C_NAT; rbuf[n++] = ')';
        rbuf[n++] = ' '; rbuf[n++] = ':'; rbuf[n++] = ' ';
    }
    memmove(rbuf + n, rbuf + 32, len); n += len;
    vw_plain = 1; vw_begin(r0, r1 - r0 + 1); vw_wrap(0, vw_last, rbuf, n); vw_end();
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
        if (k & (J_B | J_A | J_START)) { sfx(SFX_BACK); return; }
    }
}
/* The library: tactics, theorems, definitions. SELECT equips a tactic, a theorem or a whole world or puts it away; every mark is kept for
   itself, so a world that comes back has its theorems as they were. A world that is put away is folded up. In a level it is the same screen. */
void house_list(uint8_t tab) BANKED {
    static const char *const head[] = {"Tactics", "Theorems", "Definitions"};
    uint8_t cur = 0, top = 0, n = 0, total, dirty = 2, i, k, rows, changed = 0;
    text_mode(); wait_release();
    while (1) {
        if (dirty) {
            if (dirty == 2) n = collect(tab, &total);
            rows = 14;                     /* a theorem's statement needs the last four */
            if (tab == 1) for (i = 0; i < n; i++) if (!(items[i] & 0x80)) { rows = 10; break; }
            cls(); bar(0);
            putc_at(0, 0, C_LTRI | INV);
            put(2, 0, head[tab], INV);
            if (tab != 2) put_count(17, 0, nlib, total, INV);
            putc_at(19, 0, C_RTRI | INV);
            if (!n) put(1, 3, tab == 1 ? "none proved yet" : "none yet", 0);
            if (cur >= n) cur = n ? n - 1 : 0;
            if (cur < top) top = cur;
            if (cur >= top + rows) top = cur - rows + 1;
            if (n <= rows) top = 0;
            for (i = 0; i < rows && top + i < n; i++) {
                uint8_t it = items[top + i], inv = 0, y = 2 + i, x = 2;
                const char *nm;
                if (top + i == cur) { inv = INV; bar(y); putc_at(0, y, C_RTRI | INV); }
                if (tab == 1 && it & 0x80) {
                    it &= 0x7F; k = AWAY_WORLD(it);
                    put(1, y, it == 2 ? "Mult." : worlds[it].mname, inv); put_count(19, y, on_n[it], has_n[it], inv);
                    x = 1;
                } else {
                    nm = tab == 0 ? tactic_names[it] : tab == 1 ? lemmas[it].name : defs[it].name;
                    if (tab == 2 || strlen(nm) > 18) x = 1;          /* (one name is that long) */
                    put(x, y, nm, inv);
                    k = tab == 0 ? AWAY_TAC(it) : it;
                }
                if (tab != 2) putc_at(x - 1, y, (is_away(k) ? C_BOX : C_BOXED) | inv);
            }
            k = tab == 1 && n && (items[cur] & 0x80);
            if (tab == 1 && n && !k) { hline(12); put_statement(items[cur], 13, 16); }
            keys(17, k ? "A:on/off  B:out" : tab == 2 || !n ? "A:read  B:out" : "A:read SEL:on/off B:out");
            flush(); dirty = 0;
        }
        k = getkey();
        if (k & J_UP) { if (cur) cur--; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { if (cur + 1 < n) cur++; sfx(SFX_MOVE); dirty = 1; }
        if (k & (J_LEFT | J_RIGHT)) { tab = k & J_RIGHT ? (tab == 2 ? 0 : tab + 1) : tab ? tab - 1 : 2; cur = 0; top = 0; sfx(SFX_MOVE); dirty = 2; }
        if (k & J_B) { sfx(SFX_BACK); if (changed) slot_write(); return; }
        if (!n || !(k & (J_A | J_START | J_SELECT))) continue;
        i = items[cur];
        if (tab == 1 && i & 0x80) i = AWAY_WORLD(i & 0x7F);
        else if (k & (J_A | J_START)) {
            sfx(SFX_MOVE);
            if (tab == 0) show_text_id(TACTIC_DOC(i), tactic_names[i], "A:back");
            else if (tab == 2) { strcpy((char *)rbuf, defs[i].name); show_text_id(defs[i].doc, (char *)rbuf, "A:back"); }
            else lemma_detail(i);
            wait_release(); dirty = 1; continue;
        } else if (tab == 0) i = AWAY_TAC(i);
        else if (tab == 2) { sfx(SFX_ERR); continue; }
        flip_away(i);
        sfx(SFX_MOVE); changed = 1; dirty = 2;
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


/* style: features of a successful proof step (moved here from main.c to make room in its bank) */
#include "elab.h"
static void smark(uint8_t n, uint16_t *m) {
    TNode *t = &TT->tn[n];
    if (n >= MAXTN || (*m & (1U << n))) return;
    *m |= 1U << n;
    if (t->kind == TK_HYP || t->kind == TK_LEM) for (uint8_t i = 0; i < t->nargs; i++) smark(t->arg[i], m);
}
uint32_t style_features(uint8_t t, uint8_t ct, uint8_t rev, uint8_t loc, uint8_t gen, uint8_t k, uint8_t lvl) BANKED {
    uint32_t f = ct == TAC_RFL ? 0 : ct == TAC_SPECIALIZE ? 1 : ct < NCORE_TAC ? 1UL << ct : 0;
    uint8_t i, j;
    LevelStyle ls;
    level_style(lvl, &ls);
    /* F_SHOP: automation, no style marks */
    j = levels[lvl].world;
    if (ct == TAC_CLAUDE) f = lvl == FLT_LEVEL ? 0 : F_SHOP;          /* the only way there is: a perfect proof */
    else if (ct == TAC_SIMP || ct == TAC_SIMP_ADD || ct == TAC_DECIDE || ct == TAC_TAUTO || ct == TAC_TRIVIAL) { if (PRE_ALGO(j)) f = F_SHOP; }
    else if (ct == TAC_RING || ct == TAC_SIMP_ALL || ct == TAC_NORM_NUM) { if (PRE_DIV(j) || (ct == TAC_NORM_NUM && NO_NORM(lvl))) f = F_SHOP; }
    if (f == F_SHOP && (!st.blame || ct == TAC_CLAUDE)) st.blame = ct;
    if (ct == TAC_EXACTQ || ct == TAC_APPLYQ) { ct = ct == TAC_EXACTQ ? TAC_EXACT : TAC_APPLY; f = 1UL << ct; }      /* what it found is in TT */
    if (t == TAC_REPEAT || t == TAC_RRW) f |= 1UL << TAC_REPEAT;
    if (ct == TAC_INTROS) f = 1UL << TAC_INTRO;
    if (ct == TAC_RWA) { ct = TAC_RW; f |= 1UL << TAC_RW; }           /* rwa counts as rw */
    if ((ct == TAC_RW || ct == TAC_NTH) && rev) f |= F_REV;
    if ((ct == TAC_RW || ct == TAC_NTH || ct == TAC_APPLY || ct == TAC_SYMM || ct == TAC_SIMP) && loc) f |= F_AT;
    if (ct == TAC_INDUCTION && gen) f |= F_GEN;
    if (ct == TAC_RW || ct == TAC_NTH || ct == TAC_EXACT || ct == TAC_APPLY || ct == TAC_SPECIALIZE || (ct == TAC_HAVE && k)) {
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
                        if ((s[i + q] & 0x7F) == '_' || (s[i + q] & 0x7F) == ',') { brk = q + 1; break; }
                    if (brk == 255) brk = 254;
                }
                scr[y][x++] = (uint8_t)s[i + k];
            }
        }
        i += wl;
    }
    return i;
}

