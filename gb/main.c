#pragma bank 2
/* Natural Number Game - Game Boy Edition: UI */
#include <gb/gb.h>
#include <gb/hardware.h>
#include <string.h>
#include <stdint.h>
#include "engine.h"
#include "data.h"
#include "save.h"
#include "common.h"
#include "elab.h"
#include "npc.h"
#include "draft.h"
uint8_t cheat(uint8_t lvl) BANKED;      /* screens.c */

uint16_t text_copy(uint16_t id, uint16_t off, char *dst, uint16_t max);
uint16_t text_len(uint16_t id);
uint16_t blob_copy(uint16_t id, uint8_t *dst, uint16_t max);

/* The mode memory is the first data of this module: everything after it up to the sandbox globals
   (this module's data, the level engine, the world map, ...) doubles as the sandbox stack. */
#include "modemem.h"
#include "view.h"
ModeMem MM;
uint8_t cur_level;

/* ------------------------------------------------------------ save data in SRAM */
static uint8_t vl_ok;     /* the proof view lines match the state */
/* ------------------------------------------------------------ text pages */
#define tbuf ((char *)MM.p.vlines)   /* 420 chars; the proof lines and map buffer are rebuilt after a text page */
/* show a text id with paging. returns 1 if SELECT pressed (when allowed), 2: read to the end and A, 0 otherwise */
static uint8_t text_pages(uint16_t id, const char *title, const char *footer, uint8_t allow_sel) {
    /* DOWN (or A) shows the next page, UP the previous one */
    uint16_t off = 0, total = text_len(id), prev[16], cfrom = 0;
    uint8_t np = 0, who = narrator, pre, crow = 0, face = 0, newface = 0, two = !(opts & OPT_PLAIN), small = opts & OPT_SMALL;
    if (!total) return 0;
    vl_ok = 0;
    while (1) {
        uint16_t n, used;
        cls(); header(title);
        if (two && !small) { vw_want = 3; vw_a = vw_n = 0; }          /* grey letters among the others (view.c) */
        pre = 0;
        if (who != 255) {                /* the portrait and the name */
            if (!off) { npc_name(tbuf, who); strcat(tbuf, ": "); pre = strlen(tbuf); }      /* (only on the first page) */
            wrap_in = 6;
        }
        if (opts & OPT_SMALL) {
            n = pre + text_copy(id, off, tbuf + pre, PAGE_MAX - pre);
            used = vw_page(tbuf, n, who, 0) - pre;
        } else {
            uint16_t p;
            n = pre + text_copy(id, off, tbuf + pre, 419 - pre);
            for (p = 0; p < n && tbuf[p] != C_CODE; p++) ;
            used = wrap_buf(tbuf, p, 2, 16) - pre;
            crow = 0;
            if (p < n && used + pre == p) {     /* a listing of real Lean code: in the small font, under the text or on a page of its own */
                uint16_t u = 0;
                for (crow = 16; crow > 2 && !memcmp(scr[crow], scr[17], 20); crow--) ;
                crow = p ? crow + 2 : 3;
                if (who != 255 && crow < 6) crow = 6;             /* below the portrait */
                if (crow < 14) {                    /* with grey letters above it a listing has six rows, on a page of its own all of them */
                    vw_plain = two && p ? 3 : 0;
                    u = vw_code(tbuf + p, n - p, crow, off + n - pre < total, 0);
                    if (p && p + u < n && tbuf[p + u] == C_CODE && (crow > 8 || two)) u = 0;       /* rather begin it on the next page */
                    if (!u) { memset(scr[crow], ' ', (17 - crow) * 20); vw_want = two ? 3 : 0; vw_a = vw_n = 0; }
                }
                if (u) { cfrom = p; used += u; } else crow = 0;
            }
        }
        wrap_in = 0;
        uint8_t more = off + used < total;
        bar(17);
        put(1, 17, more ? (allow_sel ? "A:more  SEL:hint" : "A:more  B:back") : footer, INV);
        if (np) putc_at(18, 17, C_UP | INV);
        if (more) putc_at(19, 17, C_DOWN | INV);
        if (opts & OPT_SMALL) vw_page(tbuf, pre + used, who, narrator != 255 ? 2 : 1);
        else {                               /* (the portrait is in other tiles while there is small text) */
            newface = face != (crow != 0) + 1;
            if (newface && face && who != 255) face_hide();
            face = (crow != 0) + 1;
            if (crow) { vw_plain = two && cfrom ? 3 : 0; vw_code(tbuf + cfrom, pre + used - cfrom, crow, 0, 1); }
        }
        if (who == 255) flush();
        else {
            uint8_t k = opts & OPT_SMALL ? page_key : type_page(who, newface);
            narrator = 255;
            if (k & J_B) { sfx(SFX_BACK); return 0; }
            if ((k & J_SELECT) && allow_sel) { sfx(SFX_MOVE); return 1; }
        }
        wait_release();
        while (1) {
            uint8_t k = getkey();
            if (k & (J_A | J_START | J_DOWN)) {
                if (!more) { if (k & J_DOWN) continue; return k & J_A ? 2 : 0; }
                sfx(SFX_PAGE); break;
            }
            if ((k & J_UP) && np) { sfx(SFX_PAGE); off = prev[--np]; goto again; }
            if (k & J_B) { sfx(SFX_BACK); return 0; }
            if ((k & J_SELECT) && allow_sel) { sfx(SFX_MOVE); return 1; }
        }
        if (np == 16) { memmove(prev, prev + 1, 30); np--; }      /* long texts: UP goes back at most 16 pages */
        prev[np++] = off;
        off += used;
        while (off < total) {
            text_copy(id, off, tbuf, 1);
            if (tbuf[0] == ' ' || (uint8_t)tbuf[0] == C_PARA || (uint8_t)tbuf[0] == C_NL) off++; else break;
        }
    again:;
    }
}
uint8_t page_text(uint16_t id, const char *title, const char *footer, uint8_t allow_sel) {
    uint8_t who = narrator, r = text_pages(id, title, footer, allow_sel);
    if (who != 255) { narrator = 255; face_hide(); }
    return r;
}
uint8_t show_text_b(uint16_t id, const char *title, const char *footer) BANKED { return page_text(id, title, footer, 0); }   /* via show_text_id (common.c) */


#define pb (MM.p.pb)
extern uint8_t pbl, pr_metaq;
void render_expr(const uint8_t *e) BANKED;       /* builder.c: into pb, pbl characters */

static const char *msg;

void level_header(void) {
    const Level *lv = &levels[cur_level];
    header("");
    if (st.ng > 1) {
        put(1, 0, "Goal 1/", INV); putc_at(8, 0, ('0' + st.ng) | INV);
    } else {
        /* just the level name, abbreviated once per level (fit_title is slow for long titles) */
        static char t[20]; static uint8_t tl = 0xFF;
        if (tl != cur_level) {
            char b[48]; uint8_t i;
            for (i = 0; i < 47 && lv->title[i]; i++) b[i] = lv->title[i];
            b[i] = 0;
            fit_title(b, 19);
            strcpy(t, b);
            tl = cur_level;
        }
        put(1, 0, t, INV);
    }
}

/* vl_ok: vlines match the state (cleared by every step, undo, restart and text page) */
void draw_proof(void) {
    cls();
    level_header();
    if (!vl_ok) { build_state_view(); vl_ok = 1; }
    draw_state_area();
    view_rule();
}

void show_hints(void) BANKED;        /* hints.c */
void house_list(uint8_t tab) BANKED; /* house.c: the library */
uint8_t hints_here(void) BANKED;

/* ------------------------------------------------------------ generic list chooser (bottom area) */
/* items via callback; returns index or 255 */
typedef void (*item_fn)(uint8_t i, char *out);
static uint8_t in_editor;
static void (*preview)(uint8_t cur);                    /* makes the state that the proof view shows for a row, or 0 */
static void (*side_fn)(uint8_t cur, uint8_t left);       /* what left and right do with a row, or 0 */
static void (*doc_fn)(uint8_t cur);                     /* SELECT: the help page of a row, or 0 */
uint8_t choose_bottom(const char *title, uint8_t n, item_fn fn, uint8_t start) {
    uint8_t cur = start < n ? start : 0, top = 0, dirty = 2;
    char buf[21];
    wait_release();
    while (1) {
        if (dirty) {
            if (preview) { preview(cur); dirty = 2; }
            if (dirty == 2 && !in_editor) draw_proof();     /* (over the term editor, that stays) */  /* the proof once; cursor moves redraw only the list */
            memset(scr[13], ' ', 5 * 20);
            view_rule();
            put(0, 13, title, INV);
            if (doc_fn) put(15, 13, "SEL:doc", INV);
            if (cur < top) top = cur;
            if (cur >= top + 4) top = cur - 3;
            for (uint8_t i = 0; i < 4 && top + i < n; i++) {
                fn(top + i, buf);
                if (top + i == cur) { bar(14 + i); putc_at(0, 14 + i, C_RTRI | INV); }
                put(buf[0] != C_LTRI, 14 + i, buf, top + i == cur ? INV : 0);
            }
            if (top > 0) putc_at(19, 14, C_UP);
            if (top + 4 < n) putc_at(19, 17, C_DOWN);
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { cur = cur ? cur - 1 : n - 1; sfx(SFX_MOVE); dirty = 1; }
        if (k & J_DOWN) { cur = cur + 1 < n ? cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        if (side_fn && (k & (J_LEFT | J_RIGHT))) { side_fn(cur, k & J_LEFT); sfx(SFX_MOVE); dirty = 1; }
        if (doc_fn && (k & J_SELECT)) { doc_fn(cur); dirty = 2; }
        if (k & J_B) { sfx(SFX_MOVE); return 255; }
        if (k & J_A) { sfx(SFX_MOVE); return cur; }
    }
}

/* ------------------------------------------------------------ tactic list */
static uint8_t tac_avail[NTACTICS];
static uint8_t ntac, tshown;            /* the first tshown are in the list, the rest is put away in the library and comes with "More..." */
static const char more_txt[] = "More...";
#include "tacrows.h"
/* A row of the list holds the variants of a tactic; they are together in tac_avail, and the first one is shown. Left and right turn them round, and so
   they stay until the level ends. What is put away is not in the rows, but comes behind them one by one */
static uint8_t tac_all;                /* also what is put away */
static uint8_t row_end(uint8_t i) {
    uint8_t r = tac_row[tac_avail[i++]];
    if (i <= tshown) while (i < tshown && tac_row[tac_avail[i]] == r) i++;
    return i;
}
static uint8_t row_at(uint8_t r) { uint8_t i = 0; while (r--) i = row_end(i); return i; }
static void turn(uint8_t r, uint8_t back) {
    uint8_t i = row_at(r), e, t;
    if (i >= tshown) return;
    e = row_end(i) - 1;
    if (back) { t = tac_avail[e]; for (; e > i; e--) tac_avail[e] = tac_avail[e - 1]; }
    else { t = tac_avail[i]; for (; i < e; i++) tac_avail[i] = tac_avail[i + 1]; }
    tac_avail[i] = t;
}
void build_tactics(void) {
    uint8_t i, j, t;
    ntac = 0;
    for (uint8_t p = 0; p < 2; p++) {
        for (j = 0; j < NTACTICS; j++) {
            i = tac_order[j];
            if (tactic_available(i, cur_level) && !TACTIC_HIDDEN(i) && is_away(AWAY_TAC(i)) == p) tac_avail[ntac++] = i;
        }
        if (!p) tshown = ntac;
    }
    /* a level that brings a tactic begins with it */
    for (j = 0; j < NTACTICS; j++) {
        t = tac_order[NTACTICS - 1 - j];
        if (tactic_intro_level(t) != cur_level) continue;
        for (i = 0; i < tshown && tac_avail[i] != t; i++) ;
        if (i == tshown) continue;
        for (t = 0; row_at(t + 1) <= i; t++) ;
        for (i -= row_at(t); i--;) turn(t, 0);
    }
}
static void tac_item(uint8_t r, char *out) {
    uint8_t i = row_at(r), v;
    if (i == tshown && !tac_all) { strcpy(out, " More..."); return; }
    v = row_end(i) - i > 1;
    out[0] = v ? C_LTRI : ' '; out[1] = 0;
    if (v) strcat(out, " ");
    strcat(out, tactic_names[tac_avail[i]]);
    if (v) { i = strlen(out); out[i] = ' '; out[i + 1] = C_RTRI; out[i + 2] = 0; }
}
static void tac_doc(uint8_t r) {
    uint8_t i = row_at(r);
    if (i == tshown && !tac_all) { sfx(SFX_ERR); return; }
    i = tac_avail[i];
    sfx(SFX_MOVE); show_text_id(TACTIC_DOC(i), tactic_names[i], "A:back"); wait_release();
}
/* the index in tac_avail */
static uint8_t choose_tactic(const char *title, uint8_t start) {
    uint8_t k = 0, n, i;
    for (tac_all = tshown == ntac || start >= tshown; row_at(k) < start && row_at(k) < ntac; k++) ;
    while (1) {
        for (n = i = 0; i < (tac_all ? ntac : tshown); n++) i = row_end(i);
        side_fn = turn; doc_fn = tac_doc;
        k = choose_bottom(title, n + !tac_all, tac_item, k);
        side_fn = 0; doc_fn = 0;
        if (k == 255) {
            if (!tac_all || tshown == ntac) return 255;
            tac_all = 0;                                      /* back to the short list */
            for (k = 0; row_at(k) < tshown; k++) ;
            continue;
        }
        i = row_at(k);
        if (i < tshown || tac_all) return i;
        tac_all = 1; sfx(SFX_MOVE);
    }
}

/* ------------------------------------------------------------ location chooser */
static void loc_item(uint8_t i, char *out) {
    if (i == 0) { out[0] = C_TURN; strcpy(out + 1, " goal"); }
    else { strcpy(out, "at "); strcat(out, st.g[0].h[i - 1].name); }
}
uint8_t choose_loc(void) {
    if (st.g[0].nh == 0) return 0;
    return choose_bottom("where?", st.g[0].nh + 1, loc_item, 0);
}
static void hyp_item(uint8_t i, char *out) { strcpy(out, st.g[0].h[i].name); }

/* ------------------------------------------------------------ rule chooser (full screen) */
static uint8_t rw_cur, rw_top;
/* what rw can do grows with the Tutorial: each of these comes with the level that explains it */
static uint8_t knows(uint8_t lvl) { return cur_level >= lvl || done_flags[lvl]; }
/* head/argument chooser. with_hole: item 0 is "_" (returns 254). A takes it as it is, START (returns 0x80 | index) adds inputs,
   which flags & CH_ARGS allows; CH_FLIP: SELECT turns the direction */
#include "simp.h"
#define CH_FLIP 1
#define TURN J_UP                /* (with SELECT: it was only tapped) */
#define CH_ARGS 2
/* for simp: START adds a theorem to cf.term or takes it out again, SELECT turns it (a bit of cf.nth), A runs it with what is there */
#define CH_MULTI 4
static uint8_t given(uint8_t ri) {           /* its place in cf.term, 0: not there */
    uint8_t c = rule_idx[ri] | (rule_is_lemma[ri] ? 0 : 0x80), i;
    for (i = cf.term[0]; i && cf.term[i] != c; i--) ;
    return i;
}
static const uint8_t hole_stmt[1] = {0};
static const char no_rules[] = "no theorems yet";
uint8_t choose_rule(const char *verb, uint8_t flags, uint8_t *rev, uint8_t with_hole) {
    uint8_t dirty = 1, n, i, args = 0, all, ismore;            /* all: also what is put away */
    const uint8_t can_flip = flags & CH_FLIP, multi = flags & CH_MULTI;
    if (multi) cf.term[0] = cf.nth = 0;
    build_rules();
    if (!nrules && !with_hole) {             /* nothing there yet: the first levels, with a tactic from later on */
        if (multi) return 0;
        err_msg = no_rules; return 255;
    }
    all = nshown == nrules;
    n = with_hole + (all ? nrules : nshown + 1);
    if (rw_cur >= n) { rw_cur = 0; rw_top = 0; }
    wait_release();
    while (1) {
        ismore = !all && rw_cur == n - 1;
        if (dirty) {
            uint8_t ri = rw_cur - with_hole, ishole = with_hole && rw_cur == 0;
            const char *nm = ishole ? "_" : ismore ? "" : rule_name(ri);
            cls(); bar(0);
            uint8_t x = 1;
            put(x, 0, verb, INV); x += strlen(verb);
            putc_at(x++, 0, ' ' | INV);
            if (can_flip) putc_at(x++, 0, '[' | INV);
            if (can_flip && *rev) { putc_at(x++, 0, C_LARR | INV); putc_at(x++, 0, ' ' | INV); }
            if (multi) { putc_at(19, 0, ('0' + cf.term[0]) | INV); nm = ""; }        /* how many are chosen */
            put(x, 0, nm, INV);
            x += strlen(nm);
            if (can_flip && x < 20) putc_at(x, 0, ']' | INV);
            if (rw_cur < rw_top) rw_top = rw_cur;
            if (rw_cur >= rw_top + 10) rw_top = rw_cur - 9;
            for (i = 0; i < 10 && rw_top + i < n; i++) {
                uint8_t it = rw_top + i;
                const char *lab = (with_hole && it == 0) ? "_ (placeholder)" : !all && it == n - 1 ? more_txt : rule_name(it - with_hole);
                if (it == rw_cur) { bar(1 + i); putc_at(0, 1 + i, C_RTRI | INV); }
                if (multi) {
                    uint8_t p = !all && it == n - 1 ? 0 : given(it);
                    if (p) putc_at(1, 1 + i, ((cf.nth >> (p - 1)) & 1 ? C_LARR : C_CHECK) | (it == rw_cur ? INV : 0));
                    put(2, 1 + i, lab, it == rw_cur ? INV : 0); continue;
                }
                put(1, 1 + i, lab, it == rw_cur ? INV : 0);
            }
            if (rw_top > 0) putc_at(19, 1, C_UP);
            if (rw_top + 10 < n) putc_at(19, 10, C_DOWN);
            hline(11);
            args = 0;
            if (!ishole && !ismore) {
                const uint8_t *e = rule_stmt(ri);
                args = (flags & CH_ARGS) && (*e == T_IMP || *e == T_ALL || *e == T_NE || (rule_is_lemma[ri] && lemmas[rule_idx[ri]].nvars));
                render_expr(e);
                vw_begin(12, 4); vw_wrap(0, vw_last, pb, pbl); vw_end();
            }
            keys(16, with_hole ? "A:ok" : args ? "A:run  START:inputs" : "A:run");
            keys(17, can_flip || multi ? "B:back SEL:\x02 hold:doc" : "B:back SEL:doc");
            if (multi) keys(16, !ismore && given(ri) ? "A:run  START:remove" : "A:run  START:add");
            if (ismore) { keys(16, "A:more"); keys(17, "B:back"); }
            flush(); dirty = 0;
        }
        uint8_t k = getkey();
        if (k & J_UP) { rw_cur = rw_cur ? rw_cur - 1 : n - 1; sfx(SFX_MOVE); dirty = 1; k &= ~TURN; }
        if (k & J_DOWN) { rw_cur = rw_cur + 1 < n ? rw_cur + 1 : 0; sfx(SFX_MOVE); dirty = 1; }
        /* left and right: to the first or last row in sight, then to the end of the list, then on into what is put away */
        if (k & (J_LEFT | J_RIGHT)) {
            i = rw_top + 9 < n ? rw_top + 9 : n - 1;
            if (k & J_LEFT) rw_cur = rw_cur > rw_top ? rw_top : 0;
            else if (rw_cur < i) rw_cur = i;
            else if (rw_cur < n - 1) rw_cur = n - 1;
            else if (ismore) { all = 1; n = with_hole + nrules; }
            sfx(SFX_MOVE); dirty = 1; continue;
        }
        if (k & J_SELECT) {                                   /* held: the documentation */
            for (i = 24; i && (can_flip || multi) && (key_down() & J_SELECT); i--) wait_vbl_done();
            if ((can_flip || multi) && i) k = J_SELECT | TURN;
        }
        if (ismore && (k & (J_A | J_START | J_SELECT))) {
            if (k & (J_A | J_START)) { all = 1; n = with_hole + nrules; dirty = 1; sfx(SFX_MOVE); } else sfx(SFX_ERR);
            continue;
        }
        if (multi && (k & (J_START | TURN))) {
            uint8_t p = given(rw_cur), q;
            dirty = 1;
            if (p && !(k & J_START)) cf.nth ^= 1 << (p - 1);
            else if (p) {                                             /* out; the others move up */
                q = (1 << (p - 1)) - 1;
                cf.nth = (cf.nth & q) | ((cf.nth >> 1) & ~q);
                for (q = p; q < cf.term[0]; q++) cf.term[q] = cf.term[q + 1];
                cf.term[0]--;
            } else if (cf.term[0] == MAXSIMP) { sfx(SFX_ERR); continue; }
            else {
                q = ++cf.term[0];
                cf.term[q] = rule_idx[rw_cur] | (rule_is_lemma[rw_cur] ? 0 : 0x80);
                if (!(k & J_START)) cf.nth |= 1 << (q - 1);
            }
            sfx(SFX_MOVE); continue;
        }
        if (multi && (k & J_A)) { sfx(SFX_MOVE); return 0; }
        if (k & TURN) { *rev ^= 1; sfx(SFX_MOVE); dirty = 1; continue; }
        if (k & J_SELECT) {
            uint8_t ri = rw_cur - with_hole;
            if (!(with_hole && rw_cur == 0) && rule_is_lemma[ri] && lemmas[rule_idx[ri]].doc != 0xFFFF) {
                show_text_id(lemmas[rule_idx[ri]].doc, lemmas[rule_idx[ri]].name, "A:back");
                wait_release();
            } else sfx(SFX_ERR);
            dirty = 1;
        }
        if (k & J_B) { sfx(SFX_MOVE); return 255; }
        if (k & J_A) { sfx(SFX_MOVE); return (with_hole && rw_cur == 0) ? 254 : rw_cur - with_hole; }
        if ((k & J_START) && !with_hole) { if (args) { sfx(SFX_MOVE); return 0x80 | rw_cur; } sfx(SFX_ERR); }
    }
}

#include "builder.h"

/* ------------------------------------------------------------ term editor (Lean application terms) */
#define TBIT(n) (1U << (n))
static void tmark(uint8_t n, uint16_t *m) {
    TNode *t = &TT->tn[n];
    *m |= TBIT(n);
    if (t->kind == TK_HYP || t->kind == TK_LEM) for (uint8_t i = 0; i < t->nargs; i++) tmark(t->arg[i], m);
}
static uint8_t node_alloc(void) {
    uint16_t m = 0;
    tmark(0, &m);
    for (uint8_t i = 1; i < MAXTN; i++) if (!(m & TBIT(i))) { TT->tn[i].kind = TK_HOLE; TT->tn[i].nargs = 0; return i; }
    return 255;
}
/* store a number term for node n (repacks the pool) */
static uint8_t store_num(uint8_t n, const uint8_t *e) {
    uint8_t tmp[96], tp = 0, l = tlen(e), i;
    uint16_t m = 0;
    TT->tn[n].kind = TK_HOLE;
    tmark(0, &m);
    for (i = 0; i < MAXTN; i++) if ((m & TBIT(i)) && TT->tn[i].kind == TK_NAT) {
        uint8_t *src = TT->numpool + TT->tn[i].ref, sl = tlen(src);
        memcpy(tmp + tp, src, sl); TT->tn[i].ref = tp; tp += sl;
    }
    memcpy(TT->numpool, tmp, tp);
    if (tp + l > sizeof(TT->numpool)) return 0;
    memcpy(TT->numpool + tp, e, l);
    TT->tn[n].kind = TK_NAT; TT->tn[n].ref = tp;
    return 1;
}

/* cursor positions: (node, slot); slot == nargs is the "new input" box */
#define MAXPOS 24
/* editor buffers live in the shared scratch area after the term tree (saves stack room) */
typedef struct {
    uint8_t pos_n[MAXPOS], pos_s[MAXPOS];
    uint8_t more[MAXTN];
    uint8_t rb[128];
    uint8_t slot_ty[ML + 8], res[ML + 8];
    uint8_t num[ML];
} EdBuf;
#define EB ((EdBuf *)(MM.p.scratch + sizeof(TermTree)))
#define pos_n (EB->pos_n)
#define pos_s (EB->pos_s)
#define more (EB->more)
#define rb (EB->rb)
#define ed_slot_ty (EB->slot_ty)
#define ed_res (EB->res)
static uint8_t npos, ed_node, ed_slot, rbl, ed_kind, ed_ok;

static void collect(uint8_t n) {
    TNode *t = &TT->tn[n];
    uint8_t k;
    for (uint8_t i = 0; i < t->nargs; i++) {
        if (npos < MAXPOS) { pos_n[npos] = n; pos_s[npos] = i; npos++; }
        k = TT->tn[t->arg[i]].kind;
        if (k == TK_HYP || k == TK_LEM) collect(t->arg[i]);
    }
    elab_preview(n, t->nargs, &k, ed_slot_ty, ed_res);
    more[n] = k != 0;
    if (more[n] && npos < MAXPOS) { pos_n[npos] = n; pos_s[npos] = t->nargs; npos++; }
}
static void rch(uint8_t c) { if (rbl < 128) rb[rbl++] = c; }
static void rstr(const char *s) { while (*s) rch(*s++); }
static void rnode(uint8_t n) {
    TNode *t = &TT->tn[n];
    rstr(t->kind == TK_HYP ? st.g[0].h[t->ref].name : lemmas[t->ref].name);
    for (uint8_t i = 0; i <= t->nargs; i++) {
        uint8_t st0, sel = (n == ed_node && i == ed_slot);
        if (i == t->nargs) {
            if (sel) { rch(' '); rch(C_HOLE | INV); }
            break;
        }
        TNode *a = &TT->tn[t->arg[i]];
        rch(' '); st0 = rbl;
        if (a->kind == TK_HOLE) rch('_');
        else if (a->kind == TK_NAT) {
            const uint8_t *e = TT->numpool + a->ref;
            uint8_t par = tlen(e) > 1;
            render_expr(e);
            if (par) rch('(');
            for (uint8_t j = 0; j < pbl; j++) rch(pb[j]);
            if (par) rch(')');
        } else {
            uint8_t par = a->nargs > 0 || (ed_node == t->arg[i] && ed_slot == 0);
            if (par) rch('(');
            rnode(t->arg[i]);
            if (par) rch(')');
        }
        if (sel) for (uint8_t j = st0; j < rbl; j++) rb[j] |= INV;
    }
}
/* a label and then a message, or the expression e when there is none; uses rb */
static uint8_t labelled(uint8_t row, uint8_t last, const char *label, const char *text, const uint8_t *e) {
    rbl = 0; rstr(label);
    if (text) rstr(text);
    else { render_expr(e); for (uint8_t i = 0; i < pbl; i++) rch(pb[i]); }
    return vw_wrap(row, last, rb, rbl);
}
/* parent of node n (and arg index) */
static uint8_t parent_of(uint8_t n, uint8_t *idx) {
    uint16_t m = 0;
    tmark(0, &m);
    for (uint8_t p = 0; p < MAXTN; p++) if (m & TBIT(p)) {
        TNode *t = &TT->tn[p];
        if (t->kind != TK_HYP && t->kind != TK_LEM) continue;
        for (uint8_t i = 0; i < t->nargs; i++) if (t->arg[i] == n) { *idx = i; return p; }
    }
    return 255;
}

/* edit TT (root already set). Returns 1 to run, 0 cancelled. */
static void input_item(uint8_t i, char *out);
uint8_t term_editor(const char *verb) {
    uint8_t dirty = 1, cur = 0, i, k = 0, built = 0, first = 1;      /* first: the first input is asked for at once */
    ed_node = 0; ed_slot = 0;
    wait_release();
    while (1) {
        if (dirty) {
            npos = 0; collect(0);
            cur = 0;
            for (i = 0; i < npos; i++) if (pos_n[i] == ed_node && pos_s[i] == ed_slot) cur = i;
            if (npos) { ed_node = pos_n[cur]; ed_slot = pos_s[cur]; }
            ed_ok = elab_preview(ed_node, ed_slot, &ed_kind, ed_slot_ty, ed_res);
            /* result of the whole term */
            { uint8_t kk, tmp[ML + 8]; ed_ok = elab_preview(0, 0, &kk, tmp, ed_res); }
            dirty = 0;
            cls(); header(verb);
            pr_metaq = 1;
            rbl = 0; rnode(0);
            vw_begin(1, 12);
            i = vw_wrap(0, vw_last - 7, rb, rbl);
            memset(rb, C_HLINE, 20); vw_put(i, 0, rb, 20);
            i = labelled(i + 1, vw_last - 3, "input: ", npos ? (ed_kind == 1 ? "a number" : ed_kind == 2 ? 0 : "") : "none", ed_slot_ty);
            i = labelled(i, vw_last, "proves: ", ed_ok ? 0 : err_msg ? err_msg : "?", ed_res);
            view_ctx(i, (k & (J_UP | J_DOWN)) | built);
            built = CTX_BUILT;
            vw_end();
            pr_metaq = 0;
            keys(16, "A:run  START:input");
            keys(17, "\x07\x03:move B:del SEL:doc");
            if (!first) flush();
        }
        k = first ? J_START : getkey();
        first = 0;
        if (!k) continue;
        if (k & J_LEFT) { if (npos) { cur = cur ? cur - 1 : npos - 1; ed_node = pos_n[cur]; ed_slot = pos_s[cur]; } sfx(SFX_MOVE); dirty = 1; }
        if (k & J_RIGHT) { if (npos) { cur = cur + 1 < npos ? cur + 1 : 0; ed_node = pos_n[cur]; ed_slot = pos_s[cur]; } sfx(SFX_MOVE); dirty = 1; }
        if (k & (J_UP | J_DOWN)) dirty = 1;
        if (k & J_A) { sfx(SFX_MOVE); return 1; }
        if (k & J_SELECT) {
            TNode *t = &TT->tn[ed_node];
            if (t->kind == TK_LEM && lemmas[t->ref].doc != 0xFFFF) { show_text_id(lemmas[t->ref].doc, lemmas[t->ref].name, "A:back"); wait_release(); }
            else sfx(SFX_ERR);
            dirty = 1; built = 0;
        }
        if (k & J_START) {
            TNode *t = &TT->tn[ed_node];
            uint8_t n, kind = ed_kind;
            dirty = 1; built = 0;
            if (!npos || !kind) { sfx(SFX_ERR); continue; }
            if (ed_slot == t->nargs) {
                if (t->nargs >= MAXARG || (n = node_alloc()) == 255) { sfx(SFX_ERR); continue; }
            } else n = t->arg[ed_slot];
            {   /* a number or a theorem to be chosen next, the hypotheses, and _; the term and the context are still in view. What is
                   chosen is put in as it is, even if it does not fit: Lean says so when the step is run */
                uint8_t c;
                in_editor = 1; c = choose_bottom("input", st.g[0].nh + 2, input_item, kind == 2 && st.g[0].nh); in_editor = 0;
                if (c == 255) continue;
                if (c) {
                    TT->tn[n].kind = c > st.g[0].nh ? TK_HOLE : TK_HYP; TT->tn[n].ref = c - 1; TT->tn[n].nargs = 0;
                    goto put_in;
                }
            }
            if (kind == 1) {
                uint8_t *num = EB->num;
                if (!term_builder(TB_NUM, num)) continue;
                if (num[0] == HOLE_TOK) TT->tn[n].kind = TK_HOLE;
                else if (!store_num(n, num)) { sfx(SFX_ERR); continue; }
            } else {
                uint8_t rev = 0, ri = choose_rule("input", 0, &rev, 1);
                if (ri == 255) continue;
                if (ri == 254) { TT->tn[n].kind = TK_HOLE; TT->tn[n].nargs = 0; }
                else {
                    TT->tn[n].kind = rule_is_lemma[ri] ? TK_LEM : TK_HYP;
                    TT->tn[n].ref = rule_idx[ri]; TT->tn[n].nargs = 0;
                }
            }
        put_in:
            if (ed_slot == t->nargs) { t->arg[t->nargs++] = n; }
            /* move on to the next position */
            npos = 0; collect(0);
            for (i = 0; i < npos; i++) if (pos_n[i] == ed_node && pos_s[i] == ed_slot) break;
            if (i + 1 < npos) { ed_node = pos_n[i + 1]; ed_slot = pos_s[i + 1]; }
        }
        if (k & J_B) {
            TNode *t = &TT->tn[ed_node];
            dirty = 1; sfx(SFX_BACK);
            if (ed_slot < t->nargs) { t->nargs = ed_slot; continue; }      /* drop this input and the ones after it */
            if (t->nargs) { t->nargs--; ed_slot = t->nargs; continue; }
            if (ed_node == 0) return 0;
            { uint8_t idx, p = parent_of(ed_node, &idx); if (p != 255) { TT->tn[p].nargs = idx; ed_node = p; ed_slot = idx; } }
        }
    }
}

static void input_item(uint8_t i, char *out) {
    if (i == 0) strcpy(out, ed_kind == 2 ? "a theorem..." : "a number...");
    else if (i > st.g[0].nh) strcpy(out, "_ (placeholder)");
    else strcpy(out, st.g[0].h[i - 1].name);
}
static uint8_t open_editor(const char *vb);
/* choose the head and edit; returns 1 to run */
static uint8_t get_term(const char *verb, uint8_t can_flip, uint8_t *rev) {
    uint8_t ri = choose_rule(verb, can_flip, rev, 0), go = 1;
    if (ri == 255) return 0;
    if (ri & 0x80) { ri &= 0x7F; go = 0; }
    TT->tn[0].kind = rule_is_lemma[ri] ? TK_LEM : TK_HYP;
    TT->tn[0].ref = rule_idx[ri]; TT->tn[0].nargs = 0;
    if (go) return 1;
    {
        char vb[16];
        strcpy(vb, verb);
        if (*rev) { uint8_t l = strlen(vb); vb[l] = ' '; vb[l + 1] = C_LARR; vb[l + 2] = 0; }
        return open_editor(vb);
    }
}
/* (apart, so that its buffer is off the stack before the editor starts) */
static uint8_t no_inputs(void) {
    uint8_t kk, tmp[ML + 8];
    elab_preview(0, 0, &kk, tmp, ed_res);
    return !kk;
}
static uint8_t open_editor(const char *vb) {
    if (no_inputs()) return 1;                     /* a head that takes no inputs needs no editor */
    return term_editor(vb);
}

/* ------------------------------------------------------------ tactic runner */
static uint8_t last_tac;
void report(uint8_t r) {
    if (r == E_OK) { msg = 0; }
    else if (r == E_CANCEL) { msg = 0; sfx(SFX_BACK); }
    else { sfx(SFX_ERR); msg = err_msg ? err_msg : "failed"; }
}

static char ilist[MAXV + 1];
static uint8_t nilist;
static void char_item(uint8_t i, char *out) { out[0] = ilist[i]; out[1] = 0; }
static void gen_item(uint8_t i, char *out) {
    if (i == 0) strcpy(out, "(none)");
    else { out[0] = ilist[i - 1]; out[1] = 0; }
}
static void cases_item(uint8_t i, char *out) {
    Goal *g = &st.g[0];
    if (i < g->nh) { strcpy(out, g->h[i].name); }
    else { out[0] = ilist[i - g->nh]; out[1] = 0; }
}
static const char *const have_opts[2] = {"a new fact (:)", "a lemma (:=)"};
static void have_item(uint8_t i, char *out) { strcpy(out, have_opts[i]); }

/* a tactic is configured once (UI), then executed; repeat re-executes the same configuration */
TacCfg cf;
uint8_t rw_rev;                /* the last direction of rw, until the level ends (not static: the tests read it) */
static void nth_item(uint8_t i, char *out) { out[0] = '1' + i; out[1] = 0; }

static uint8_t rrw;                      /* rw is configured for "repeat rw" */
static uint8_t configure(uint8_t t) {
    const char *name = tactic_names[rrw ? TAC_RRW : t];
    uint8_t k;
    cf.t = t; cf.loc = 0; cf.rev = 0;
    switch (t) {
    case TAC_RW: case TAC_NTH: case TAC_RWA:
        if (t == TAC_NTH) {
            k = choose_bottom("nth_rewrite n: n=?", 9, nth_item, 0);
            if (k == 255) return 0;
            cf.nth = k + 1;
        } else cf.nth = 0;
        cf.rev = rw_rev;
        if (!get_term(name, (knows(RW_REV_LEVEL) ? CH_FLIP : 0) | (knows(RW_ARG_LEVEL) ? CH_ARGS : 0), &cf.rev)) return 0;
        rw_rev = cf.rev;
        if (knows(RW_AT_LEVEL) && (cf.loc = choose_loc()) == 255) return 0;
        return 1;
    case TAC_EXACT:
        return get_term(name, CH_ARGS, &cf.rev);
    case TAC_APPLY:
        if (!get_term(name, CH_ARGS, &cf.rev)) return 0;
        return (cf.loc = choose_loc()) != 255;
    case TAC_SYMM:
        return (cf.loc = choose_loc()) != 255;
    case TAC_INDUCTION: {
        nilist = goal_sorted_vars(ilist);
        if (!nilist) { err_msg = "no variables"; return 2; }
        k = choose_bottom("induction on?", nilist, char_item, 0);
        if (k == 255) return 0;
        cf.v = ilist[k]; cf.gen = 0;
        if (cur_level != GEN_LEVEL && !done_flags[GEN_LEVEL]) return 1;        /* "generalizing" comes with the level that needs it */
        {
            uint8_t j = 0;
            char all[MAXV]; uint8_t na = goal_sorted_vars(all);
            for (uint8_t i = 0; i < na; i++) if (all[i] != cf.v) ilist[j++] = all[i];
            nilist = j;
        }
        k = choose_bottom("generalizing?", nilist + 1, gen_item, 0);
        if (k == 255) return 0;
        if (k) cf.gen = ilist[k - 1];
        return 1;
    }
    case TAC_CASES:
        nilist = goal_sorted_vars(ilist);
        if (!nilist && !st.g[0].nh) { err_msg = "no variables"; return 2; }
        k = choose_bottom("cases on?", st.g[0].nh + nilist, cases_item, 0);
        if (k == 255) return 0;
        cf.k = k; return 1;
    case TAC_USE:
        return term_builder(TB_USE, cf.term);
    case TAC_CONTRAPOSE:
        if (!st.g[0].nh) { err_msg = "no hypothesis"; return 2; }
        k = choose_bottom("contrapose which?", st.g[0].nh, hyp_item, 0);
        if (k == 255) return 0;
        cf.k = k; return 1;
    case TAC_HAVE:
        k = choose_bottom("have", 2, have_item, 0);
        if (k == 255) return 0;
        cf.k = k;
        if (k == 0) return term_builder(TB_HAVE, cf.term);
        {
            char vb[12];
            strcpy(vb, "have "); new_name(vb + 5); strcat(vb, " :=");
            return get_term(vb, CH_ARGS, &cf.rev);
        }
    case TAC_BY_CASES:
        return term_builder(TB_CASES, cf.term);
    case TAC_STRONG:
        nilist = goal_sorted_vars(ilist);
        if (!nilist) { err_msg = "no variables"; return 2; }
        k = choose_bottom("strong_induction on?", nilist, char_item, 0);
        if (k == 255) return 0;
        cf.v = ilist[k]; return 1;
    case TAC_OBTAIN:
        if (!st.g[0].nh) { err_msg = "no hypothesis"; return 2; }
        k = choose_bottom("obtain from?", st.g[0].nh, hyp_item, 0);
        if (k == 255) return 0;
        cf.k = k + 1; return 1;
    case TAC_CLEAR:
        if (!st.g[0].nh) { err_msg = "no hypothesis"; return 2; }
        k = choose_bottom("clear which?", st.g[0].nh, hyp_item, 0);
        if (k == 255) return 0;
        cf.k = k + 1; return 1;
    case TAC_SPECIALIZE:
        if (!st.g[0].nh) { err_msg = "no hypothesis"; return 2; }
        k = choose_bottom("specialize which?", st.g[0].nh, hyp_item, 0);
        if (k == 255) return 0;
        TT->tn[0].kind = TK_HYP; TT->tn[0].ref = k; TT->tn[0].nargs = 0;
        k = open_editor(name);
        if (k == 1 && !TT->tn[0].nargs) { err_msg = "it takes no input"; return 2; }
        return k;
    case TAC_SIMP: if (choose_rule(name, CH_MULTI, &cf.rev, 0) == 255) return 0;       /* fall through */
    case TAC_NORM_NUM:
        return (cf.loc = choose_loc()) != 255;
    default: return 1;
    }
}

extern const char *info_msg;
/* exact? and apply? (shop.c): what they have found, one after the other, with the state that it leads to; the player takes one or none */
uint8_t x_search(uint8_t exact) BANKED;
uint8_t x_try(uint8_t i, uint8_t run) BANKED;
const char *x_found(uint8_t i) BANKED;
static void found_item(uint8_t i, char *out) { strncpy(out, x_found(i), 19); out[19] = 0; }
static void found_show(uint8_t i) { x_try(i, cf.t == TAC_APPLYQ); vl_ok = 0; view_scroll = AUTO_SCROLL; }
/* (a function of its own: in search the compiler loses the address of cf behind the two strings) */
static void picked(uint8_t exact) { cf.t = exact ? TAC_EXACT : TAC_APPLY; cf.loc = 0; how = 3 - exact; }
static uint8_t search(void) {
    uint8_t exact = cf.t == TAC_EXACTQ, n = x_search(exact), k;
    if (!n) return E_FAIL;
    preview = found_show;
    k = choose_bottom(exact ? "Try exact: A:ok B:no" : "Try apply: A:ok B:no", n, found_item, 0);
    preview = 0; vl_ok = 0;
    x_try(k, 0);                              /* the state as it was */
    if (k == 255) return E_CANCEL;
    picked(exact);
    step_text(0);
    return x_try(k, 1);
}

/* the current term as text (for the step log in shop.c) */
uint8_t term_text(uint8_t *out, uint8_t max) BANKED {
    rbl = 0; ed_node = 255; rnode(0);
    if (rbl < max) max = rbl;
    memcpy(out, rb, max);
    return max;
}

static uint8_t execute_(void) {
    err_msg = 0;
    switch (cf.t) {
    case TAC_RFL: return t_rfl();
    case TAC_INTRO: return t_intro();
    case TAC_LEFT: return t_left(0);
    case TAC_RIGHT: return t_left(1);
    case TAC_TAUTO: return t_tauto();
    case TAC_TRIVIAL: return x_trivial();
    case TAC_DECIDE: return x_decide();
    case TAC_SIMP: return t_simp(cf.loc);
    case TAC_SIMP_ADD: return t_simp_add();
    case TAC_XYZZY: return t_xyzzy();
    case TAC_RW: case TAC_NTH: return x_rw(cf.rev, cf.loc, cf.nth);
    case TAC_RWA: {       /* rw, then assumption; both or nothing */
        uint8_t r = x_rw(cf.rev, cf.loc, 0);
        if (r != E_OK) return r;
        r = x_assumption();
        if (r != E_OK) { pop_undo(); push_undo(); }
        return r;
    }
    case TAC_EXACT: return x_exact();
    case TAC_APPLY: return x_apply(cf.loc);
    case TAC_SYMM: return t_symm(cf.loc);
    case TAC_INDUCTION: return t_induction(cf.v, cf.gen);
    case TAC_CASES: return t_cases(cf.k);
    case TAC_USE: return t_use(cf.term);
    case TAC_CONTRAPOSE: return t_contrapose(cf.k);
    case TAC_HAVE: return cf.k == 0 ? t_have_prop(cf.term) : x_have();
    case TAC_BY_CASES: return t_by_cases(cf.term);
    case TAC_STRONG: return t_strong(cf.v);
    case TAC_CONSTRUCTOR: return t_constructor();
    case TAC_EXFALSO: return t_exfalso();
    case TAC_NORM_NUM: return t_norm_num(cf.loc);
    case TAC_INTROS: case TAC_SIMP_ALL: {
        uint8_t r;
        if (cf.t == TAC_INTROS) { r = t_intros(); goto whole; }
        memset(scr[14], ' ', 80); put(0, 14, "Simplifying...", 0); flush();
        r = t_simp_all();
    whole:
        if (r != E_OK) { pop_undo(); push_undo(); }
        return r;
    }
    case TAC_SPECIALIZE: return x_specialize();
    case TAC_CLEAR: return t_clear(cf.k - 1);
    case TAC_RING: return t_ring();
    case TAC_EXACTQ: case TAC_APPLYQ:         /* up to two seconds */
        memset(scr[14], ' ', 80); put(0, 14, "Searching...", 0); flush();
        return search();
    case TAC_CLAUDE: return t_claude();
    case TAC_ASSUMPTION: return x_assumption();
    case TAC_CONTRADICTION: return x_contradiction();
    case TAC_OBTAIN: return t_obtain(cf.k);
    }
    return E_FAIL;
}

static uint8_t execute(void) { uint8_t r = execute_(); DISABLE_RAM; return r; }     /* (WG in engine.h) */

/* style: features of a successful step (which tactic, ←, at h, generalizing, the level's key theorems) */
uint32_t last_feat;
uint8_t last_blame;
uint32_t style_features(uint8_t t, uint8_t ct, uint8_t rev, uint8_t loc, uint8_t gen, uint8_t k, uint8_t lvl) BANKED;   /* house.c */
#define step_features(tt_) style_features(tt_, cf.t, cf.rev, cf.loc, (uint8_t)cf.gen, cf.k, cur_level)

/* repeat t: run t until it fails (on the goals it creates); never fails itself */
static uint8_t again(void) {
    uint8_t n = 0, others = st.ng - 1;
    how = 1;
    while (n < 30 && st.ng > others) {
        push_undo();
        if (execute() != E_OK) { pop_undo(); break; }
        drop_undo();
        n++;
    }
    err_msg = 0;
    return E_OK;
}
/* run tactic t (index in tactic_names) */
uint8_t run_tactic(uint8_t t) {
    uint8_t c;
    err_msg = 0; how = 0;
    if (t == TAC_REPEAT || t == TAC_RRW) {
        uint8_t k;
        if (t == TAC_REPEAT) {
            k = choose_tactic("repeat which?", 0);
            if (k == 255) return E_CANCEL;
            if ((t = tac_avail[k]) == TAC_REPEAT) { err_msg = "it repeats already"; return E_FAIL; }
        }
        if (t == TAC_EXACTQ || t == TAC_APPLYQ || t == TAC_CLEAR || t == TAC_SPECIALIZE) return run_tactic(t);      /* (what they find is chosen once, and the other two change what they were told) */
        rrw = t == TAC_RRW;
        c = configure(rrw ? TAC_RW : t);
        rrw = 0;
        if (c != 1) return c == 0 && err_msg != no_rules ? E_CANCEL : E_FAIL;
        step_text(1);
        return again();
    }
    c = configure(t);
    if (c != 1) return c == 0 && err_msg != no_rules ? E_CANCEL : E_FAIL;
    step_text(0);
    return execute();
}

/* ------------------------------------------------------------ proof screen */
static uint8_t tac_cur;
static const char *const pause_items[] = {"Resume", "Library", "Restart level", "Back to map", "Save and leave"};
uint8_t proof_steps;           /* lines of the log */
static void pause_item(uint8_t i, char *out) { strcpy(out, pause_items[i == 3 && proof_steps ? 4 : i]); }

void start_level_state(void) {
    const Level *lv = &levels[cur_level];
    const uint8_t *hp = lv->hyps;
    const char *hn = lv->hnames;
    memset(&st, 0, sizeof(st));
    st.ng = 1;
    Goal *g = &st.g[0];
    memcpy(g->t, lv->goal, tlen(lv->goal));
    g->nv = lv->nvars;
    memcpy(g->v, lv->vars, lv->nvars);
    g->nh = lv->nh;
    for (uint8_t i = 0; i < lv->nh; i++) {
        uint8_t j = 0;
        while (*hn && *hn != ' ') g->h[i].name[j++] = *hn++;
        if (*hn == ' ') hn++;
        memcpy(g->h[i].e, hp, tlen(hp)); hp += tlen(hp);
    }
    undo_reset(); msg = 0; tac_cur = 0; rw_cur = 0; rw_top = 0; rw_rev = 0; view_scroll = AUTO_SCROLL;
}

static uint8_t free_steps;     /* so many of them are clear, which is no step */
uint8_t log_free(void) BANKED; /* shop.c */

/* help screen: level description, SELECT for hints */
static void help_screen(uint8_t map) {      /* map: from outside */
    const Level *lv = &levels[cur_level];
    uint8_t sel, any = !map && hints_here();
    const char *foot = any ? "B:back  SEL:hint" : "B:back";
    if (text_len(lv->intro)) { narrate(lv->world); sel = page_text(lv->intro, lv->title, foot, any); }
    else {
        char b[48];
        cls(); header(lv->title);
        npc_name(b, lv->world); strcat(b, ":"); put(5, 2, b, 0);
        put(0, 7, "Prove:", 0);
        render_expr(lv->goal); wrap_buf((char *)pb, pbl, 9, 15);
        keys(17, foot);
        flush(); face_show(lv->world, 2); wait_release();
        sel = 0;
        while (1) {
            uint8_t k = getkey();
            if (k & (J_A | J_B)) { sfx(SFX_BACK); break; }
            if ((k & J_SELECT) && any) { sel = 1; break; }
        }
        face_hide();
    }
    if (sel == 1) show_hints();
}
void help_b(uint8_t li) BANKED { cur_level = li; help_screen(1); }

static const uint8_t konami[10] = {J_UP, J_UP, J_DOWN, J_DOWN, J_LEFT, J_RIGHT, J_LEFT, J_RIGHT, J_B, J_A};
static uint8_t kpos;

void enter_white(void) BANKED; void enter_proof(void) BANKED;     /* rows.c */
/* tactic tt was successful; ng0: how many goals there were */
static void took(uint8_t tt, uint8_t ng0) {
    if (tt != TAC_XYZZY) st.feat |= step_features(tt);
    log_step(tt == TAC_XYZZY, ng0);
    if (proof_steps < 255) { proof_steps++; if (cf.t == TAC_CLEAR) free_steps++; }
    draft_add(tt);
}
/* the steps of the draft, made again (nothing is seen of it) */
static void resume(void) {
    uint8_t tt, ng0, r;
    if (!draft_begin(cur_level)) return;
    msg = "Draft loaded.";
    while ((tt = draft_next()) != 255) {
        ng0 = st.ng; push_undo();
        if (tt != TAC_XYZZY) step_text(how == 1);
        r = tt == TAC_XYZZY ? t_xyzzy() : how == 1 ? again() : how ? draft_redo() : execute();
        if (!draft_same(r)) { pop_undo(); msg = "The draft works only up to here."; break; }
        took(tt, ng0);
    }
    err_msg = 0; info_msg = 0;
}
/* returns 0 = quit to map, 1 = solved */
uint8_t play_level(uint8_t lvl) BANKED {
    uint8_t dirty = 1;
    cur_level = lvl;
    start_level_state();
    build_tactics();
   
    proof_steps = free_steps = 0; kpos = 0; vl_ok = 0;
    enter_white();
    resume();
    while (1) {
        if (st.ng == 0) { last_feat = st.feat; last_blame = st.blame; proof_steps -= free_steps; return 1; }
        if (dirty == 2) { draw_state_area(); view_rule(); flush(); dirty = 0; }     /* scrolling: the lines are already built */
        if (dirty) {
            draw_proof();
            /* a message may take two lines */
            if (msg) {
                char *mbuf2 = (char *)MM.p.abuf;
                uint8_t ml;
                strncpy(mbuf2, msg, 47); mbuf2[47] = 0; ml = strlen(mbuf2);      /* RAM copy for the banked wrapper */
                wrap_buf(mbuf2, ml, 14, 15);
            }
            keys(16, "A:tactic B:undo"); keys(17, "SEL:help START:menu");
            { uint8_t n = proof_steps - free_steps; put(16, 16, "step", INV); put_num(n > 99 ? 17 : n > 9 ? 18 : 19, 17, n, INV); }
            flush(); dirty = 0;
            enter_proof();                                  /* (only once) */
        }
        uint8_t k = getkey();
        if (!k) continue;
        dirty = 1;
        /* secret spell */
        if (k == konami[kpos]) kpos++; else kpos = (k == J_UP) ? 1 : 0;
        if (kpos == 10) {
            kpos = 0; vl_ok = 0;
            if (tactic_available(TAC_XYZZY, cur_level) && cur_level != FLT_LEVEL) {   /* only claude proves FLT */
                push_undo(); t_xyzzy(); sfx(SFX_MAGIC); cf.t = TAC_XYZZY; how = 0; took(TAC_XYZZY, st.ng + 1);
                msg = "xyzzy!";
                continue;
            }
        }
        if (k & J_A) {
            msg = 0;
            uint8_t c = choose_tactic("tactic:", tac_cur);
            vl_ok = 0;
            if (c != 255) {
                uint8_t ng0 = st.ng;
                tac_cur = c;
                push_undo();
                uint8_t r = run_tactic(tac_avail[c]);
                if (r != E_OK) { drop_undo(); report(r); }
                else {
                    msg = info_msg; info_msg = 0;
                    took(tac_avail[c], ng0);
                    sfx(st.ng < ng0 ? SFX_GOAL : SFX_OK);
                }
               
                vl_ok = 0;                 /* the choosers may have built the lines from the state before the step */
                if (r == E_OK) view_scroll = AUTO_SCROLL;
            } else { sfx(SFX_BACK); if (cheat(cur_level)) return 1; }
            wait_release();
        } else if (k & J_B) {
            vl_ok = 0;
            if (pop_undo()) { msg = "Undone."; sfx(SFX_UNDO); draft_pop(); if (proof_steps) { if (free_steps && log_free()) free_steps--; proof_steps--; } view_scroll = AUTO_SCROLL; }
            else { msg = "Nothing to undo"; sfx(SFX_ERR); }
        } else if (k & J_SELECT) {
            sfx(SFX_MOVE); help_screen(0); wait_release();
        } else if (k & (J_UP | J_DOWN | J_LEFT | J_RIGHT)) { view_keys(k); dirty = 2; }
        else if (k & J_START) {
            sfx(SFX_MOVE);
            uint8_t c = choose_bottom("menu", 4, pause_item, 0);
            if (c == 1) { house_list(0); build_tactics(); tac_cur = 0; vl_ok = 0; }
            else if (c == 2) { start_level_state(); proof_steps = free_steps = 0; vl_ok = 0; draft_restart(); msg = "Restarted."; }
            else if (c == 3) { draft_leave(); return 0; }
            wait_release();
        }
    }
}

