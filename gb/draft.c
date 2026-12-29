#pragma bank 10
/* Drafts: the steps of unfinished proofs, for all three files, in bank 1 of the cartridge RAM (8 KB; a step takes about nine bytes). Coming back, the
   steps are made again. Each has a check sum of the state after it: if a step does something else now (simp knows more theorems, say), the draft ends before it.

   The bank: 'D' 'R', DRAFT_SIG (gen.py: other levels or theorems, other drafts), where the free part begins; then the drafts, the oldest first:
   length (2 bytes), file, level, steps. The proof that is being made grows in the free part: only draft_leave makes a draft of it, so when the Game Boy is
   switched off there is what was there before. While drafts move the first letter is missing: whatever is interrupted then, no half of a draft is ever read. */
#include <gb/gb.h>
#include <string.h>
#include "engine.h"
#include "data.h"
#include "elab.h"
#include "save.h"
#include "draft.h"
#define DR ((uint8_t *)0xA000)
#define USED (*(uint16_t *)0xA004)
#define FIRST 6
#define SIZE 0x2000
#define MOST 240                                 /* no step takes more */
#define LEN(p) (*(uint16_t *)(DR + (p)))
#define ON ENABLE_RAM; SWITCH_RAM(DRAFT_BANK)
extern uint8_t cur_level;
uint8_t how;
static uint16_t wa, wl;                          /* the proof that is being made: where, how long (with its head) */
static uint16_t rd, rd_end, pos;                 /* what is still to be made again; the place in a step */
static uint8_t wr, sum, lost;                    /* lost: so many steps found no room */

static void fresh(void) { DR[0] = 'D'; DR[1] = 'R'; *(uint16_t *)(DR + 2) = DRAFT_SIG; USED = FIRST; }
/* the first draft of level lvl (255: any) of file slot (255: any), from p on; 0: none */
static uint16_t find(uint16_t p, uint8_t slot, uint8_t lvl) {
    if (DR[0] != 'D' || DR[1] != 'R' || *(uint16_t *)(DR + 2) != DRAFT_SIG || USED < FIRST || USED > SIZE) fresh();
    while (p < USED) {
        if (LEN(p) < 4 || LEN(p) > USED - p) { fresh(); return 0; }
        if ((slot == 255 || DR[p + 2] == slot) && (lvl == 255 || DR[p + 3] == lvl)) return p;
        p += LEN(p);
    }
    return 0;
}
static void take_out(uint16_t p) {
    uint16_t l = LEN(p), end = wl ? wa + wl : USED;
    DR[0] = 0;
    memmove(DR + p, DR + p + l, end - p - l);
    USED -= l; wa -= l;
    if (rd > p + l) { rd -= l; rd_end -= l; } else if (rd > p) rd = rd_end = 0;
    DR[0] = 'D';
}

/* a step, written or read (wr) */
static void io(void *v, uint8_t n) {
    if (wr) memcpy(DR + pos, v, n); else memcpy(v, DR + pos, n);
    pos += n;
}
static void expr(uint8_t *e) {
    uint8_t n = wr ? tlen(e) : 0;
    io(&n, 1); io(e, n);
    if (!wr && n < ML) e[n] = 0;
}
/* the term from node i on (TT->ntn and numptr are not always set, so only what can be reached counts); read, it returns the node's new number */
static uint8_t node(uint8_t i) {
    uint8_t b, k, n; TNode *t;
    if (!wr) { if (TT->ntn >= MAXTN) return 0; i = TT->ntn++; }
    t = &TT->tn[i];
    b = t->kind; if (b == TK_HYP || b == TK_LEM) b |= t->nargs << 4;
    io(&b, 1);
    if (!wr) { t->kind = b & 15; t->nargs = b >> 4; if (t->nargs > MAXARG) t->nargs = 0; }
    b &= 15;
    if (b == TK_NAT) {
        if (!wr) t->ref = TT->numptr;
        n = tlen(TT->numpool + t->ref);
        io(&n, 1);
        if (n > sizeof(TT->numpool) - t->ref) n = 0;
        io(TT->numpool + t->ref, n); TT->numptr = t->ref + n;
    } else if (b != TK_HOLE) {
        n = b = t->nargs;
        io(&t->ref, 1);
        if (b != 0 && (t->kind == TK_HYP || t->kind == TK_LEM)) for (k = 0; k < n; k++) { b = node(t->arg[k]); if (!wr) t->arg[k] = b; }
    }
    return i;
}
static void tree(void) {
    if (!wr) TT->ntn = TT->numptr = 0;
    node(0);
}
/* the simp packs that the step knew */
static void packs(void) {
    uint8_t b = shop_owned >> 8;
    io(&b, 1);
    shop_owned = (uint8_t)shop_owned | (uint16_t)b << 8;
}
static uint8_t step(uint8_t tt) {
    uint8_t b = cf.t | how << 6;
    io(&b, 1); cf.t = b & 63; how = b >> 6;
    io(&tt, 1); io(&sum, 1);
    switch (cf.t) {
    case TAC_RW: case TAC_RWA: case TAC_NTH: case TAC_APPLY: case TAC_EXACT: case TAC_SPECIALIZE:
        b = cf.loc | (cf.rev ? 0x80 : 0);
        io(&b, 1); cf.loc = b & 0x7F; cf.rev = b >> 7;
        if (!wr) cf.nth = 0;
        if (cf.t == TAC_NTH) io(&cf.nth, 1);
        tree(); break;
    case TAC_SIMP: io(&cf.nth, 1); io(cf.term, 1); io(cf.term + 1, cf.term[0]);       /* fall through */
    case TAC_SIMP_ADD: case TAC_SIMP_ALL: packs();                                    /* fall through */
    case TAC_SYMM: case TAC_NORM_NUM: io(&cf.loc, 1); break;
    case TAC_INDUCTION: io(&cf.gen, 1);                                               /* fall through */
    case TAC_STRONG: io(&cf.v, 1); break;
    case TAC_HAVE: io(&cf.k, 1); if (cf.k) { tree(); break; }                         /* fall through */
    case TAC_USE: case TAC_BY_CASES: expr(cf.term); break;
    case TAC_CASES: case TAC_CONTRAPOSE: case TAC_OBTAIN: case TAC_CLEAR: io(&cf.k, 1);
    }
    return tt;
}
static uint8_t csum(void) {
    Goal *g = &st.g[0];
    uint8_t s = st.ng, i, j, n; const uint8_t *e;
    for (i = 0; i < g->nv; i++) s = (uint8_t)(s << 1 | s >> 7) ^ g->v[i];
    for (i = 0; i <= g->nh; i++) {
        e = i ? g->h[i - 1].e : g->t; n = tlen(e);
        for (j = 0; j < n; j++) s = (uint8_t)(s << 1 | s >> 7) ^ e[j];
    }
    return s;
}

uint8_t draft_begin(uint8_t lvl) BANKED {
    uint16_t p;
    ON;
    p = find(FIRST, cur_slot, lvl);
    rd = rd_end = 0;
    if (p) { rd = p + 4; rd_end = p + LEN(p); }
    wa = USED; wl = 4; lost = 0;
    DISABLE_RAM;
    return p != 0;
}
uint8_t draft_next(void) BANKED {
    uint8_t t = 255;
    shop_owned = SHOP_BITS(&sv);
    if (rd >= rd_end) return t;
    ON;
    wr = 0; pos = rd; t = step(0); rd = pos + 1;
    DISABLE_RAM;
    return t;
}
uint8_t draft_redo(void) BANKED {
    uint8_t n = st.ng - 1;
    if (x_apply(0) != E_OK) return E_FAIL;
    if (how == 2) while (st.ng > n) if (x_trivial() != E_OK) return E_FAIL;
    return E_OK;
}
uint8_t draft_same(uint8_t r) BANKED {
    if (r == E_OK && st.ng && csum() == sum) return 1;
    rd = rd_end; shop_owned = SHOP_BITS(&sv);
    return 0;
}
void draft_add(uint8_t tt) BANKED {
    uint16_t p;
    if (!st.ng) return;                          /* proved */
    ON;
    while (!lost && wa + wl + MOST > SIZE) {     /* full: the oldest draft goes, this level's own one last */
        p = find(FIRST, 255, 255);
        if (p && DR[p + 2] == cur_slot && DR[p + 3] == cur_level && p + LEN(p) < USED) p += LEN(p);
        if (!p) lost = 1; else take_out(p);
    }
    if (lost) { if (lost < 255) lost++; }
    else {
        sum = csum(); wr = 1; pos = wa + wl;
        step(tt);
        DR[pos] = pos + 1 - wa - wl;             /* the last byte: the length, to go back */
        wl = pos + 1 - wa;
    }
    DISABLE_RAM;
}
void draft_pop(void) BANKED {
    if (lost > 1) { if (--lost == 1) lost = 0; return; }
    if (wl <= 4) return;
    ON; wl -= DR[wa + wl - 1]; DISABLE_RAM;
}
void draft_restart(void) BANKED { wl = 4; lost = 0; }
void draft_leave(void) BANKED {
    uint16_t p;
    ON;
    p = find(FIRST, cur_slot, cur_level);
    if (p) take_out(p);
    if (wl > 4) {
        LEN(wa) = wl; DR[wa + 2] = cur_slot; DR[wa + 3] = cur_level;
        CRITICAL { USED = wa + wl; }
    }
    wl = 0;
    DISABLE_RAM;
}
void draft_drop(uint8_t slot, uint8_t lvl) BANKED {
    uint16_t p;
    ON;
    wl = 0;
    while ((p = find(FIRST, slot, lvl))) take_out(p);
    DISABLE_RAM;
}
uint8_t draft_has(uint8_t lvl) BANKED {
    uint8_t r;
    ON; r = find(FIRST, cur_slot, lvl) != 0; DISABLE_RAM;
    return r;
}
