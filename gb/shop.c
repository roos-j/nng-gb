#pragma bank 14
/* Save files, the tactic shop in the house, and the shop tactics
   (constructor, exfalso, norm_num, push_neg, ring). exact? and apply? live in main.c. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "engine.h"
#include "save.h"

void show_text_id(uint16_t id, const char *title, const char *footer) BANKED;

/* ------------------------------------------------------------ save files */
#define SRAM ((uint8_t *)0xA000)
Save sv;
uint8_t cur_slot;
static uint8_t *slot_addr(uint8_t s) { return SRAM + 16 + (uint16_t)s * 256; }

/* older layouts are converted on load:
   NGB2: 79 levels;  NGB3: 98 levels (the Temple of Primes had two levels where it now has one
   strong-induction level: old 96 (exists_prime_factor) becomes 95, old 97 becomes 96) */
uint8_t slot_read(uint8_t s, Save *out) BANKED {
    uint8_t *r, n_old, i, j, ok = 1;
    ENABLE_RAM; SWITCH_RAM(0);
    r = slot_addr(s);
    if (r[0] != 'N' || r[1] != 'G' || r[2] != 'B') ok = 0;
    else if (r[3] == '4') memcpy(out, r, sizeof(Save));
    else if (r[3] == '3' || r[3] == '2') {
        n_old = r[3] == '3' ? 98 : 79;
        memcpy(out, r, 13);
        memset(out->done, 0, 2 * NLEVELS);
        for (i = 0; i < n_old; i++) {
            j = i;
            if (n_old == 98) { if (i == 95) continue; if (i > 95) j = i - 1; }
            if (j < NLEVELS) { out->done[j] = r[13 + i]; out->coins[j] = r[13 + n_old + i]; }
        }
        memcpy(&out->revealed, r + 13 + 2 * (uint16_t)n_old, 8);
        out->shop = 0;
        out->magic[3] = '4';
    } else ok = 0;
    DISABLE_RAM;
    if (ok && out == &sv) shop_owned = sv.shop;
    return ok;
}
void slot_write_to(uint8_t s, const Save *in) BANKED {
    ENABLE_RAM; SWITCH_RAM(0);
    memcpy(slot_addr(s), in, sizeof(Save));
    DISABLE_RAM;
}
void slot_write(void) BANKED { slot_write_to(cur_slot, &sv); shop_owned = sv.shop; }
void slot_erase(uint8_t s) BANKED {
    ENABLE_RAM; SWITCH_RAM(0);
    memset(slot_addr(s), 0, sizeof(Save));
    DISABLE_RAM;
}

/* ------------------------------------------------------------ the shop */
/* worlds (by index): 0 Tutorial 1 Addition 2 Multiplication 3 Power 4 Implication 5 Adv. Addition
   6 Inequality 7 Adv. Multiplication 8 Algorithm. A tactic is for sale once the worlds whose lessons
   it would make trivial are complete. */
static const uint16_t shop_price[NSHOP] = {40, 40, 80, 100, 200, 250, 200};
static const uint16_t shop_needs[NSHOP] = {
    0x010,      /* constructor: Implication */
    0x010,      /* exfalso: Implication */
    0x111,      /* norm_num: Tutorial, Implication, Algorithm */
    0x140,      /* push_neg: Inequality, Algorithm */
    0x1AF,      /* ring: Tutorial, Addition, Multiplication, Power, Adv. Addition, Adv. Mult., Algorithm */
    0x1FF,      /* exact?: all of the original game */
    0x1FF,      /* apply?: all of the original game */
};
static const char *const shop_blurb[NSHOP] = {
    "Splits a goal P \x10 Q into two goals.",
    "Turns any goal into False.",
    "Computes with numbers and decides =, \x0c, \x0d between them.",
    "Pushes \x14 inwards: \x14\x11 becomes \x12\x14, and so on.",
    "Proves equations of + and * by multiplying out.",
    "Finds a hypothesis or theorem that closes the goal.",
    "Finds a theorem you can apply to the goal.",
};
static uint8_t world_complete(uint8_t w) {
    for (uint8_t i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) if (!sv.done[i]) return 0;
    return 1;
}
/* the first world still to finish before tactic k is for sale, 255 if none */
static uint8_t shop_lock(uint8_t k) {
    for (uint8_t w = 0; w < 9; w++) if (((shop_needs[k] >> w) & 1) && !world_complete(w)) return w;
    return 255;
}
static uint16_t shop_wallet(void) {
    uint16_t c = 0;
    for (uint8_t i = 0; i < NLEVELS; i++) c += sv.coins[i];
    return c > sv.spent ? c - sv.spent : 0;
}
static char sbuf2[64];
static void wrap_here(const char *s, uint8_t y0, uint8_t y1) {
    strcpy(sbuf2, s);
    wrap_buf(sbuf2, strlen(sbuf2), y0, y1);
}
uint8_t shop_screen(void) BANKED {
    uint8_t cur = 0, dirty = 1, i, k, ask = 0, note = 0;
    wait_release();
    while (1) {
        if (dirty) {
            uint8_t t = NCORE_TAC + cur, lk = shop_lock(cur), own = (sv.shop >> cur) & 1;
            cls(); bar(0);
            putc_at(0, 0, C_LTRI | INV);
            put(2, 0, "Tactic shop", INV);
            putc_at(14, 0, C_COIN | INV); put_num(15, 0, shop_wallet(), INV);
            putc_at(19, 0, C_RTRI | INV);
            for (i = 0; i < NSHOP; i++) {
                uint8_t sel = i == cur, inv = sel ? INV : 0, y = 2 + i;
                if (sel) { bar(y); putc_at(0, y, C_RTRI | INV); }
                put(1, y, tactic_names[NCORE_TAC + i], inv);
                if ((sv.shop >> i) & 1) putc_at(18, y, C_CHECK | inv);
                else if (shop_lock(i) != 255) putc_at(18, y, C_LOCK | inv);
                else { putc_at(14, y, C_COIN | inv); put_num(15, y, shop_price[i], inv); }
            }
            hline(10);
            if (ask) {
                strcpy(sbuf2, "Buy "); strcat(sbuf2, tactic_names[t]); strcat(sbuf2, "?");
                wrap_buf(sbuf2, strlen(sbuf2), 11, 12);
                put(0, 14, "A:yes  B:no", 0);
            } else {
                wrap_here(shop_blurb[cur], 11, 13);
                if (note == 1) put(0, 15, "Not enough coins.", 0);
                else if (note == 2) put(0, 15, "Bought! Enjoy.", 0);
                else if (own) put(0, 15, "Yours: use it anywhere.", 0);
                else if (lk != 255) {
                    strcpy(sbuf2, "Locked: finish "); strcat(sbuf2, worlds[lk].mname); strcat(sbuf2, " first.");
                    wrap_buf(sbuf2, strlen(sbuf2), 14, 15);
                }
                put(0, 17, own || lk != 255 ? "SEL:doc B:out" : "A:buy SEL:doc B:out", 0);
            }
            flush(); dirty = 0;
        }
        k = getkey();
        if (!k) continue;
        dirty = 1;
        if (ask) {
            if (k & J_A) {
                ask = 0;
                if (shop_wallet() < shop_price[cur]) { note = 1; sfx(SFX_ERR); }
                else {
                    sv.spent += shop_price[cur]; sv.shop |= 1 << cur; slot_write();
                    note = 2; jingle(JG_UNLOCK);
                }
            } else if (k & J_B) { ask = 0; sfx(SFX_BACK); }
            wait_release();
            continue;
        }
        note = 0;
        if (k & J_UP) { cur = cur ? cur - 1 : NSHOP - 1; sfx(SFX_MOVE); }
        if (k & J_DOWN) { cur = cur + 1 < NSHOP ? cur + 1 : 0; sfx(SFX_MOVE); }
        if (k & J_LEFT) { sfx(SFX_MOVE); return 2; }
        if (k & J_RIGHT) { sfx(SFX_MOVE); return 1; }
        if (k & J_B) { sfx(SFX_BACK); return 0; }
        if (k & J_SELECT) {
            static char back[8];
            strcpy(back, "A: back");
            sfx(SFX_MOVE);
            show_text_id(tactic_docs[NCORE_TAC + cur], tactic_names[NCORE_TAC + cur], back);
            wait_release();
        }
        if ((k & J_A) && !((sv.shop >> cur) & 1)) {
            if (shop_lock(cur) != 255) sfx(SFX_ERR);
            else { ask = 1; sfx(SFX_MOVE); }
        }
        wait_release();
    }
}

/* ------------------------------------------------------------ shop tactics */
static char ebuf[40];
static uint8_t fail(const char *m) { strcpy(ebuf, m); err_msg = ebuf; return E_FAIL; }
#define G0 (&st.g[0])
static uint8_t *loc_expr(uint8_t loc) { return loc ? G0->h[loc - 1].e : G0->t; }
static void put_e(uint8_t *dst, const uint8_t *src, uint8_t n) { memcpy(dst, src, n); if (n < ML) dst[n] = 0; }

uint8_t t_constructor(void) BANKED {
    uint8_t *t = G0->t, a, b, i;
    if (t[0] == T_TRUE) { close_goal(); return E_OK; }
    if (t[0] != T_AND) return fail("constructor: the goal is not an \x10");
    if (st.ng >= MAXG) return fail("too many goals");
    for (i = st.ng; i > 1; i--) memcpy(&st.g[i], &st.g[i - 1], sizeof(Goal));
    memcpy(&st.g[1], &st.g[0], sizeof(Goal));
    st.ng++;
    a = tlen(t + 1); b = tlen(t + 1 + a);
    put_e(st.g[1].t, st.g[0].t + 1 + a, b);
    memmove(st.g[0].t, st.g[0].t + 1, a); if (a < ML) st.g[0].t[a] = 0;
    return E_OK;
}

uint8_t t_exfalso(void) BANKED {
    G0->t[0] = T_FALSE; G0->t[1] = 0;
    return E_OK;
}

/* value of a closed term (0xFFFF if it has variables or is not arithmetic) */
static uint16_t cv(const uint8_t *t) {
    uint8_t x = *t; uint16_t u, w; uint32_t r;
    if (x == T_ZERO) return 0;
    if (ISNUM(x)) return x - NUM0;
    if (x == T_SUCC) { u = cv(t + 1); return u == 0xFFFF ? u : u + 1; }
    if (x == T_ADD || x == T_MUL || x == T_POW) {
        u = cv(t + 1); w = cv(t + 1 + tlen(t + 1));
        if (u == 0xFFFF || w == 0xFFFF) return 0xFFFF;
        if (x == T_ADD) r = (uint32_t)u + w; else if (x == T_MUL) r = (uint32_t)u * w;
        else { r = 1; while (w-- && r <= 60000) r *= u; }
        return r > 60000 ? 60000 : (uint16_t)r;
    }
    return 0xFFFF;
}

static uint8_t ob[ML + 8], on, changed;
static uint8_t emit(uint8_t t) { if (on >= ML) return 0; ob[on++] = t; return 1; }
static uint8_t emit_e(const uint8_t *e) {
    uint8_t l = tlen(e);
    if (on + l > ML) return 0;
    memcpy(ob + on, e, l); on += l;
    return 1;
}

/* norm_num: every closed arithmetic subterm becomes its value */
static uint8_t fold(const uint8_t *e) {
    uint8_t t = e[0], a, k;
    if (t != T_ZERO && !ISNUM(t) && !ISVAR(t) && is_term_head(t)) {
        uint16_t v = cv(e);
        if (v != 0xFFFF && v <= 127) { changed = 1; return emit(v ? NUM0 + v : T_ZERO); }
    }
    if (!emit(t)) return 0;
    if (t == T_EX || t == T_ALL) return emit(e[1]) && fold(e + 2);
    a = arity(t); e++;
    for (k = 0; k < a; k++) { if (!fold(e)) return 0; e += tlen(e); }
    return 1;
}
/* 1 true, 0 false, 2 unknown */
static uint8_t truth(const uint8_t *p) {
    uint16_t a, b;
    if (p[0] == T_TRUE) return 1;
    if (p[0] == T_FALSE) return 0;
    if (p[0] != T_EQ && p[0] != T_NE && p[0] != T_LE) return 2;
    a = cv(p + 1); b = cv(p + 1 + tlen(p + 1));
    if (a == 0xFFFF || b == 0xFFFF) return 2;
    if (p[0] == T_EQ) return a == b;
    if (p[0] == T_NE) return a != b;
    return a <= b;
}
uint8_t t_norm_num(uint8_t loc) BANKED {
    uint8_t *e = loc_expr(loc), tv;
    on = 0; changed = 0;
    if (!fold(e)) return fail("norm_num: too long");
    tv = truth(ob);
    if ((ob[0] == T_EQ || ob[0] == T_LE) && tv == 2) {
        uint8_t la = tlen(ob + 1);
        if (tlen(ob + 1 + la) == la && !memcmp(ob + 1, ob + 1 + la, la)) tv = 1;
    }
    if (loc) {
        if (tv == 0) { close_goal(); return E_OK; }      /* a false hypothesis proves anything */
        if (tv == 1) return fail("norm_num: that is just true");
    } else {
        if (tv == 1) { close_goal(); return E_OK; }
        if (tv == 0) return fail("norm_num: the goal is false");
    }
    if (!changed) return fail("norm_num made no progress");
    put_e(e, ob, on);
    return E_OK;
}

/* push_neg */
static uint8_t pn(const uint8_t *e);
static uint8_t ng(const uint8_t *e) {      /* writes ¬e with the negation pushed in */
    const uint8_t *a = e + 1, *b = e + 1 + tlen(e + 1);
    uint8_t c0 = changed;
    changed = 1;
    switch (e[0]) {
    case T_EX: return emit(T_ALL) && emit(e[1]) && ng(e + 2);
    case T_ALL: return emit(T_EX) && emit(e[1]) && ng(e + 2);
    case T_AND: return emit(T_IMP) && pn(a) && ng(b);
    case T_OR: return emit(T_AND) && ng(a) && ng(b);
    case T_IMP: if (b[0] == T_FALSE) return pn(a);
                return emit(T_AND) && pn(a) && ng(b);
    case T_EQ: return emit(T_NE) && emit_e(a) && emit_e(b);
    case T_NE: return emit(T_EQ) && emit_e(a) && emit_e(b);
    case T_LE: return emit(T_LE) && emit(T_SUCC) && emit_e(b) && emit_e(a);
    case T_FALSE: return emit(T_TRUE);
    case T_TRUE: return emit(T_FALSE);
    }
    changed = c0;   /* an atom (like prime p): ¬ stays in front */
    return emit(T_IMP) && emit_e(e) && emit(T_FALSE);
}
static uint8_t pn(const uint8_t *e) {
    const uint8_t *a = e + 1, *b = e + 1 + tlen(e + 1);
    switch (e[0]) {
    case T_IMP:
        if (b[0] == T_FALSE) return ng(a);
        /* fall through */
    case T_AND: case T_OR:
        return emit(e[0]) && pn(a) && pn(b);
    case T_EX: case T_ALL:
        return emit(e[0]) && emit(e[1]) && pn(e + 2);
    }
    return emit_e(e);
}
uint8_t t_push_neg(uint8_t loc) BANKED {
    uint8_t *e = loc_expr(loc);
    on = 0; changed = 0;
    if (!pn(e)) return fail("push_neg: too long");
    if (!changed) return fail("push_neg: no \x14 to push");
    put_e(e, ob, on);
    return E_OK;
}

/* ring: both sides of an equation as polynomials over atoms (variables and other blocks) */
#define NAT_ATOMS 4
#define MAXMON 16
typedef struct { uint16_t c; uint8_t x[NAT_ATOMS]; } Mono;
typedef struct { uint8_t n; Mono m[MAXMON]; } Poly;
#define NPOLY 12
#define POOL ((Poly *)MM.p.scratch)        /* the term tree is idle: ring takes no term */
static uint8_t psp, natoms, rbad;
static const uint8_t *atom_p[NAT_ATOMS];
static Poly *palloc(void) { if (psp >= NPOLY) { rbad = 1; return POOL; } POOL[psp].n = 0; return &POOL[psp++]; }
static void add_mono(Poly *p, const Mono *m) {
    uint8_t i;
    for (i = 0; i < p->n; i++) if (!memcmp(p->m[i].x, m->x, NAT_ATOMS)) {
        if ((uint32_t)p->m[i].c + m->c > 60000) { rbad = 1; return; }
        p->m[i].c += m->c; return;
    }
    if (p->n >= MAXMON) { rbad = 1; return; }
    p->m[p->n++] = *m;
}
static void pmul(const Poly *a, const Poly *b, Poly *out) {
    uint8_t i, j, k; Mono m;
    out->n = 0;
    for (i = 0; i < a->n; i++) for (j = 0; j < b->n; j++) {
        uint32_t c = (uint32_t)a->m[i].c * b->m[j].c;
        if (c > 60000) { rbad = 1; return; }
        m.c = (uint16_t)c;
        for (k = 0; k < NAT_ATOMS; k++) m.x[k] = a->m[i].x[k] + b->m[j].x[k];
        add_mono(out, &m);
    }
}
static void pconst(Poly *p, uint16_t c) {
    Mono m; memset(&m, 0, sizeof(m)); m.c = c;
    if (c) add_mono(p, &m);
}
static void peval(const uint8_t *e, Poly *dst) {
    uint8_t t = e[0], k;
    const uint8_t *b = e + 1 + (arity(t) == 2 ? tlen(e + 1) : 0);
    if (rbad) return;
    if (t == T_ZERO) return;
    if (ISNUM(t)) { pconst(dst, t - NUM0); return; }
    if (t == T_SUCC) { peval(e + 1, dst); pconst(dst, 1); return; }
    if (t == T_ADD) {
        Poly *q = palloc();
        peval(e + 1, dst); peval(b, q);
        for (k = 0; k < q->n && !rbad; k++) add_mono(dst, &q->m[k]);
        psp--; return;
    }
    if (t == T_MUL) {
        Poly *p1 = palloc(), *p2 = palloc();
        peval(e + 1, p1); peval(b, p2);
        if (!rbad) { Poly *r = palloc(); pmul(p1, p2, r); for (k = 0; k < r->n && !rbad; k++) add_mono(dst, &r->m[k]); psp--; }
        psp -= 2; return;
    }
    if (t == T_POW) {
        uint16_t n = cv(b);
        if (n != 0xFFFF && n <= 12) {
            Poly *base = palloc(), *acc = palloc(), *tmp = palloc();
            peval(e + 1, base);
            pconst(acc, 1);
            while (n-- && !rbad) { pmul(acc, base, tmp); *acc = *tmp; }
            for (k = 0; k < acc->n && !rbad; k++) add_mono(dst, &acc->m[k]);
            psp -= 3; return;
        }
    }
    /* an atom */
    {
        uint8_t l = tlen(e); Mono m;
        for (k = 0; k < natoms; k++) if (tlen(atom_p[k]) == l && !memcmp(atom_p[k], e, l)) break;
        if (k == natoms) { if (natoms >= NAT_ATOMS) { rbad = 2; return; } atom_p[natoms++] = e; }
        memset(&m, 0, sizeof(m)); m.c = 1; m.x[k] = 1;
        add_mono(dst, &m);
    }
}
uint8_t t_ring(void) BANKED {
    uint8_t *t = G0->t, i, j;
    Poly *l, *r;
    if (t[0] != T_EQ) return fail("ring: the goal is not an =");
    psp = 0; natoms = 0; rbad = 0;
    l = palloc(); r = palloc();
    peval(t + 1, l); peval(t + 1 + tlen(t + 1), r);
    if (rbad == 2) return fail("ring: too many variables");
    if (rbad) return fail("ring: too big for me");
    if (l->n != r->n) return fail("ring failed: sides differ");
    for (i = 0; i < l->n; i++) {
        for (j = 0; j < r->n; j++) if (!memcmp(&l->m[i], &r->m[j], sizeof(Mono))) break;
        if (j == r->n) return fail("ring failed: sides differ");
    }
    close_goal();
    return E_OK;
}
