#pragma bank 14
/* Save files, the tactic shop in the house, and the shop tactics
   (exfalso, norm_num, push_neg, ring). exact? and apply? live in main.c. */
#include <gb/gb.h>
#include <string.h>
#include "common.h"
#include "data.h"
#include "engine.h"
#include "save.h"
#include "elab.h"
#include "modemem.h"
#include "view.h"


/* ------------------------------------------------------------ save files */
#define SRAM ((uint8_t *)0xA000)
Save sv;
uint8_t cur_slot;
static uint8_t *slot_addr(uint8_t s) { return SRAM + 16 + (uint16_t)s * 256; }
static uint8_t *slot_ext(uint8_t s) { return SRAM + 0x310 + (uint16_t)s * EXT_STRIDE; }
uint16_t wallet_of(const Save *s) BANKED {
    int16_t c = (s->met & MET_DOG ? DOG_COINS : 0) + START_COINS;
    for (uint8_t i = 0; i < NLEVELS; i++) { c += s->coins[i]; if (s->done[i] == 2) c += PERFECT_COINS; }
    c -= s->spent;                    /* (spent may be below zero after a conversion) */
    return c > 0 ? c : 0;
}

/* worlds (by index): 0 Tutorial 1 Addition 2 Multiplication 3 Power 4 Implication 5 Adv. Addition
   6 Inequality 7 Adv. Multiplication 8 Algorithm. A tactic is for sale once the worlds whose lessons
   it would make trivial are complete. */
static const uint16_t shop_price[NSHOP] = {40, 160, 100, 400, 500, 400, 999, 20, 40, 80, 40};   /* automation (norm_num, ring, exact?, apply?) costs double */
/* the order of the list */
static const uint8_t shop_order[NSHOP] = {7, 10, 0, 8, 1, 9, 2, 3, 4, 5, 6};
/* the tactics come on sale in batches, in this order as one goes through the worlds */
static const uint8_t shop_batch[NSHOP] = {0, 1, 2, 3, 3, 3, 4, 0, 0, 2, 0};
static const uint16_t shop_needs[NSHOP] = {
    0x010,      /* exfalso: Implication */
    0x11F,      /* norm_num (simp lemmas like add_zero, mul_one, pow_one): Tutorial, Addition, Multiplication, Power, Implication, Algorithm */
    0x140,      /* push_neg: Inequality, Algorithm */
    0x1AF,      /* ring: Tutorial, Addition, Multiplication, Power, Adv. Addition, Adv. Mult., Algorithm */
    0x1FF,      /* exact?: all of the original game */
    0x1FF,      /* apply?: all of the original game */
    0x7FF,      /* claude: every level except Fermat's Last Theorem (see shop_lock) */
    0x010,      /* assumption: Implication */
    0x010,      /* contradiction: Implication */
    0x040,      /* obtain: Inequality */
    0x010,      /* rwa: Implication */
};

/* older layouts are converted on load (levels and hints: oldsave.h):
   NGB2: 79 levels;  NGB3: 98 levels (the Temple of Primes had two levels where NGB4 has one
   strong-induction level: 96 (exists_prime_factor) became 95, 97 became 96);  NGB4 to NGB7: 97 levels
   NGB6: without shop2;  NGB4, NGB5: also without the second part (bought hints, best steps)
   Up to NGB7 "constructor" was for sale: the first bit of the shop. It is taught in a level now, and its price comes back */
#include "oldsave.h"
#define OLD_PRICE 40
#define OLD_EXT (OLD_HB + OLD_LEVELS)
static void convert(uint8_t s, const uint8_t *r, Save *out) {
    uint8_t v = r[3] - '0', n_old = v == 3 ? 98 : v == 2 ? 79 : 97, i, j, k;
    const uint8_t *d = r + 13, *c = d + n_old, *t = c + n_old;
    memcpy(out, r, 13);
    memcpy(&out->revealed, t, 6);                         /* revealed, last_world, last_level, met */
    if (v > 4) memcpy(&out->spent, t + 6, 2);             /* before, worlds were bought: only the shop tactics stay paid for */
    if (v > 3) {
        uint16_t b = t[8];
        if (v == 7) b |= (uint16_t)t[9] << 8;
        if (v > 4 && (b & 1)) out->spent -= OLD_PRICE;
        b >>= 1;
        out->shop = b; out->shop2 = b >> 8;
        if (v == 4) for (k = 0; k < NSHOP; k++, b >>= 1) if (b & 1) out->spent += shop_price[k];
    }
    for (i = 0; i < n_old; i++) {
        j = i;
        if (v == 3) { if (i == 95) continue; if (i > 95) j--; }
        k = old_level[j];
        if (k != 255) { out->done[k] = d[i]; out->coins[k] = c[i]; }
        else out->spent -= c[i] + (d[i] == 2 ? PERFECT_COINS : 0);            /* the level is gone, its coins are not */
    }
    if (out->done[FLT_LEVEL]) {                           /* claude's proof was not perfect before */
        out->done[FLT_LEVEL] = 2; out->coins[FLT_LEVEL] = 10 * levels[FLT_LEVEL].diff;
    }
    if (out->last_world < 11) {
        k = old_level[old_first[out->last_world] + out->last_level];
        i = worlds[out->last_world].first;
        out->last_level = k == 255 || k < i ? 0 : k - i;
    }
    if (v > 5) {
        const uint8_t *e = SRAM + 0x310 + (uint16_t)s * OLD_EXT;
        for (i = 0; i < OLD_HINTS; i++) if ((e[i >> 3] >> (i & 7)) & 1) { k = old_hint[i]; if (k != 255) out->hints[k >> 3] |= 1 << (k & 7); }
        e += OLD_HB;
        for (i = 0; i < OLD_LEVELS; i++) if (old_level[i] != 255) out->best[old_level[i]] = e[i];
        if (out->best[FLT_LEVEL]) out->best[FLT_LEVEL] &= ~BEST_SHOP;
    }
}
uint8_t slot_read(uint8_t s, Save *out) BANKED {
    uint8_t *r, ok = 1;
    ENABLE_RAM; SWITCH_RAM(0);
    r = slot_addr(s);
    memset(out, 0, sizeof(Save));
    if (r[0] != 'N' || r[1] != 'G' || r[2] != 'B' || r[3] < '2' || r[3] > '8') ok = 0;
    else if (r[3] == '8') { memcpy(out, r, SAVE_MAIN); memcpy(out->best, slot_ext(s), SAVE_EXT); }
    else convert(s, r, out);
    DISABLE_RAM;
    out->magic[3] = '8';
    if (ok && out == &sv) shop_owned = SHOP_BITS(&sv);
    return ok;
}
void slot_write_to(uint8_t s, const Save *in) BANKED {
    ENABLE_RAM; SWITCH_RAM(0);
    memcpy(slot_ext(s), in->best, SAVE_EXT);          /* first: the main part's version byte makes it count */
    memcpy(slot_addr(s), in, SAVE_MAIN);
    DISABLE_RAM;
}
void slot_write(void) BANKED { slot_write_to(cur_slot, &sv); shop_owned = SHOP_BITS(&sv); }
void slot_erase(uint8_t s) BANKED {
    ENABLE_RAM; SWITCH_RAM(0);
    memset(slot_addr(s), 0, SAVE_MAIN);
    DISABLE_RAM;
}

/* ------------------------------------------------------------ the shop */
static const char *const shop_blurb[NSHOP] = {
    "Turns any goal into False.",
    "Simplifies with simp lemmas and computes with numbers.",
    "Pushes \x14 inwards: \x14\x11 becomes \x12\x14, and so on.",
    "Proves equations of + and * by multiplying out.",
    "Finds a hypothesis or theorem that closes the goal.",
    "Finds a theorem you can apply to the goal.",
    "Claude proves any provable goal.",
    "Finds the hypothesis that is the goal.",
    "Proves anything if two hypotheses clash.",
    "Takes hypotheses apart in one step.",
    "Rewrites, then closes the goal with a hypothesis.",
};
static uint8_t world_complete(uint8_t w) {
    for (uint8_t i = worlds[w].first; i < worlds[w].first + worlds[w].count; i++) if (!sv.done[i] && i != FLT_LEVEL) return 0;
    return 1;
}
/* a world still to finish before tactic k is for sale, 255 if none (254: claude, levels left) */
static uint8_t shop_lock(uint8_t k) {
    uint8_t w;
    if (k == TAC_CLAUDE - NCORE_TAC) {
        for (w = 0; w < NLEVELS; w++) if (!sv.done[w] && w != FLT_LEVEL) return 254;
        return 255;
    }
    for (w = 9; w-- > 0;) if (((shop_needs[k] >> w) & 1) && !world_complete(w)) return w;
    return 255;
}
/* how many tactics are for sale (or sold) */
uint8_t shop_open(void) BANKED { uint8_t k, n = 0; for (k = 0; k < NSHOP; k++) n += shop_lock(k) == 255; return n; }
/* the list: what is for sale or sold, and the first batch that is not */
static uint8_t shown, shop_list[NSHOP];
static void shop_fill(void) {
    uint8_t i, k, b = 255;
    shown = 0;
    for (i = 0; i < NSHOP; i++) {
        k = shop_order[i];
        if (shop_lock(k) != 255) {
            if (b == 255) b = shop_batch[k];
            if (shop_batch[k] != b) continue;
        }
        shop_list[shown++] = k;
    }
}
#define shop_wallet() wallet_of(&sv)
static char sbuf2[64];
static void wrap_here(const char *s, uint8_t y0, uint8_t y1) {
    strcpy(sbuf2, s);
    wrap_buf(sbuf2, strlen(sbuf2), y0, y1);
}
#include "npc.h"
#define ROWS 8                                  /* the list shows so many at a time */
#define OWNED(k) ((uint8_t)(shop_owned >> (k)) & 1)
uint8_t shop_screen(void) BANKED {
    uint8_t cur = 0, top = 0, dirty = 1, i, k, greet = 1;
    shop_fill();
    wait_release();
    while (1) {
        if (dirty) {
            if (cur < top) top = cur;
            if (cur >= top + ROWS) top = cur - ROWS + 1;
            cls(); bar(0);
            put(1, 0, "Tactic shop", INV);
            putc_at(14, 0, C_COIN | INV); put_num(15, 0, shop_wallet(), INV);
            frame(0, 1, 19, 10);
            for (i = 0; i < ROWS && i < shown; i++) {
                uint8_t t = shop_list[top + i], sel = top + i == cur, inv = sel ? INV : 0, y = 2 + i;
                if (sel) { for (k = 1; k < 19; k++) scr[y][k] = ' ' | INV; putc_at(1, y, C_RTRI | INV); }
                put(2, y, tactic_names[NCORE_TAC + t], inv);
                if (OWNED(t)) putc_at(18, y, C_CHECK | inv);
                else if (shop_lock(t) != 255) putc_at(18, y, C_LOCK | inv);
                else { putc_at(15, y, C_COIN | inv); put_num(16, y, shop_price[t], inv); }
            }
            if (top) putc_at(18, 1, C_UP);
            if (top + ROWS < shown) putc_at(18, 10, C_DOWN);
            k = shop_list[cur];
            if (greet) {
                greet = 0; flush();
                keeper_say(shop_owned == (1U << NSHOP) - 1 ? KS_ALL : sv.met & MET_ALFONS ? KS_AGAIN : KS_FIRST, 0, 0);
                if (!(sv.met & MET_ALFONS)) { sv.met |= MET_ALFONS; slot_write(); }
                continue;
            }
            if (shop_lock(k) != 255 && !OWNED(k)) {               /* not for sale yet: only its name is known */
                put(9, 13, "?", 0);
                keys(17, "A:ask  B:out");
            } else {
                wrap_here(shop_blurb[k], 11, 13);
                keys(17, OWNED(k) ? "SEL:doc  B:out" : "A:buy SEL:doc B:out");
            }
            flush(); dirty = 0;
        }
        k = getkey();
        if (!k) continue;
        dirty = 1;
        if (k & J_UP) { cur = cur ? cur - 1 : shown - 1; sfx(SFX_MOVE); }
        if (k & J_DOWN) { cur = cur + 1 < shown ? cur + 1 : 0; sfx(SFX_MOVE); }
        if (k & J_B) { sfx(SFX_BACK); return 0; }
        if (k & (J_SELECT | J_A)) {
            uint8_t t = shop_list[cur], own = OWNED(t), lk = !own && shop_lock(t) != 255;
            if (k & J_SELECT) {
                static char back[8];
                if (lk) sfx(SFX_ERR);
                else {
                    strcpy(back, "A:back");
                    sfx(SFX_MOVE);
                    show_text_id(tactic_docs[NCORE_TAC + t], tactic_names[NCORE_TAC + t], back);
                }
            } else if (lk) { sfx(SFX_MOVE); keeper_say(KS_TEASE + t, 0, 0); }
            else if (!own) {
                sfx(SFX_MOVE);
                strcpy(sbuf2, tactic_names[NCORE_TAC + t]); strcat(sbuf2, "? That is ");
                i = strlen(sbuf2); if (shop_price[t] >= 100) sbuf2[i++] = '0' + shop_price[t] / 100;
                sbuf2[i++] = '0' + shop_price[t] / 10 % 10; sbuf2[i++] = '0' + shop_price[t] % 10;
                strcpy(sbuf2 + i, " coins. Do you want it?");
                if (keeper_say(0, sbuf2, shop_price[t])) {
                    sv.spent += shop_price[t];
                    if (t < 8) sv.shop |= 1 << t; else sv.shop2 |= 1 << (t - 8);
                    slot_write();
                    put(15, 0, "     ", INV); put_num(15, 0, shop_wallet(), INV);
                    put(15, 2 + cur - top, "   \x04", INV);
                    jingle(JG_UNLOCK);
                    keeper_say(KS_SOLD + t, 0, 0);
                }
            }
        }
        wait_release();
    }
}

/* ------------------------------------------------------------ shop tactics */
static char ebuf[40];
static uint8_t fail(const char *m) { strcpy(ebuf, m); err_msg = ebuf; return E_FAIL; }

/* undo snapshots in cartridge RAM banks 1-3 */
#define UNDO_N 16
#define PER_BANK 6
static uint8_t undo_top, undo_cnt;

static uint8_t *undo_slot(uint8_t i) {
    SWITCH_RAM(1 + i / PER_BANK);
    return SRAM + (uint16_t)(i % PER_BANK) * sizeof(State);
}
void undo_reset(void) BANKED { undo_top = 0; undo_cnt = 0; }
void push_undo(void) BANKED {
    ENABLE_RAM; memcpy(undo_slot(undo_top), &st, sizeof(State)); DISABLE_RAM;
    undo_top = (undo_top + 1) % UNDO_N;
    if (undo_cnt < UNDO_N) undo_cnt++;
}
uint8_t pop_undo(void) BANKED {
    if (!undo_cnt) return 0;
    undo_top = (undo_top + UNDO_N - 1) % UNDO_N; undo_cnt--;
    ENABLE_RAM; memcpy(&st, undo_slot(undo_top), sizeof(State)); DISABLE_RAM;
    return 1;
}
static void peek_undo(void) {   /* back to the last pushed snapshot, keeping it */
    ENABLE_RAM; memcpy(&st, undo_slot((undo_top + UNDO_N - 1) % UNDO_N), sizeof(State)); DISABLE_RAM;
}
void drop_undo(void) BANKED {   /* discard the last pushed snapshot (tactic failed) */
    if (!undo_cnt) return;
    undo_top = (undo_top + UNDO_N - 1) % UNDO_N; undo_cnt--;
}

/* exact? / apply?: try every hypothesis and available theorem with apply (number inputs are found by
   unification); exact? then has to close the new goals from the hypotheses. The state before each try
   is the undo snapshot pushed for this step. */
static char found_msg[32];
const char *info_msg;
/* the head of a statement after its binders and premises */
static uint8_t final_head(const uint8_t *e) {
    while (1) {
        if (e[0] == T_ALL) e += 2;
        else if (e[0] == T_IMP) e += 1 + tlen(e + 1);
        else return e[0];
    }
}
uint8_t x_search(uint8_t exact) BANKED {
    uint8_t ri, n, i, ng0 = st.ng, tl = tlen(st.g[0].t), old[ML], gh = st.g[0].t[0], rh;
    memcpy(old, st.g[0].t, tl);
    put(0, 15, "searching...", 0); flush();
    build_rules();
    for (ri = 0; ri < nrules; ri++) {
        /* quick filter: an equation only comes from an equation, and an equation proves nothing else
           (an implication or ∀ goal can match a partly applied statement, so it is never filtered) */
        rh = final_head(rule_is_lemma[ri] ? lemmas[rule_idx[ri]].stmt : st.g[0].h[rule_idx[ri]].e);
        if (gh != T_IMP && gh != T_ALL && ((gh == T_EQ) != (rh == T_EQ))) continue;
        strcpy(found_msg, exact ? "Found: exact " : "Found: apply ");
        strncat(found_msg, rule_name(ri), 18);
        TT->ntn = 1; TT->tn[0].kind = rule_is_lemma[ri] ? TK_LEM : TK_HYP; TT->tn[0].ref = rule_idx[ri]; TT->tn[0].nargs = 0;
        if (x_apply(0) == E_OK) {
            n = st.ng + 1 - ng0;
            if (exact) {
                for (i = 0; i < n; i++) if (x_trivial() != E_OK) break;
                if (i == n) { info_msg = found_msg; return E_OK; }
            } else if (!(n == 1 && tlen(st.g[0].t) == tl && !memcmp(st.g[0].t, old, tl))) { info_msg = found_msg; return E_OK; }
            peek_undo();
        } else if (st.ng != ng0 || tlen(st.g[0].t) != tl || memcmp(st.g[0].t, old, tl)) peek_undo();   /* a failed apply leaves the state alone, normally */
    }
    return fail(exact ? "exact? found nothing" : "apply? found nothing");
}


#define G0 (&st.g[0])
static uint8_t *loc_expr(uint8_t loc) { return loc ? G0->h[loc - 1].e : G0->t; }
static void put_e(uint8_t *dst, const uint8_t *src, uint8_t n) { memcpy(dst, src, n); if (n < ML) dst[n] = 0; }

/* claude: the whole level, in one step */
uint8_t t_claude(void) BANKED { st.ng = 0; return E_OK; }

uint8_t t_exfalso(void) BANKED {
    G0->t[0] = T_FALSE; G0->t[1] = 0;
    return E_OK;
}

/* value of a closed term (0xFFFF if it has variables, is not arithmetic or is too big) */
static uint16_t cv(const uint8_t *t) {
    uint8_t x = *t; uint16_t u, w; uint32_t r;
    if (x == T_ZERO) return 0;
    if (ISNUM(x)) return x - NUM0;
    if (x == T_SUCC || x == T_PRED || x == T_FACT) {
        u = cv(t + 1);
        if (u == 0xFFFF) return u;
        if (x == T_SUCC) return u < 60000 ? u + 1 : 0xFFFF;
        if (x == T_PRED) return u ? u - 1 : 0;
        if (u > 8) return 0xFFFF;
        for (w = 1; u; u--) w *= u;
        return w;
    }
    if (x == T_ADD || x == T_MUL || x == T_POW) {
        u = cv(t + 1); w = cv(t + 1 + tlen(t + 1));
        if (u == 0xFFFF || w == 0xFFFF) return 0xFFFF;
        if (x == T_ADD) r = (uint32_t)u + w; else if (x == T_MUL) r = (uint32_t)u * w;
        else { r = 1; while (w-- && r <= 60000) r *= u; }
        return r > 60000 ? 0xFFFF : (uint16_t)r;
    }
    return 0xFFFF;
}

static uint8_t ob[ML + 8], on, changed, nfail;
static uint8_t X(uint8_t r) { (void)r; return 1; }   /* a rule fired (overflow is caught by nfail) */
static uint8_t emit(uint8_t t) { if (on >= ML) { nfail = 1; return 0; } ob[on++] = t; return 1; }
static uint8_t emit_e(const uint8_t *e) {
    uint8_t l = tlen(e);
    if (on + l > ML) { nfail = 1; return 0; }
    memcpy(ob + on, e, l); on += l;
    return 1;
}

/* norm_num, as in Mathlib: simp with its default lemmas plus numeral evaluation.
   Each pass rebuilds the expression bottom-up, rewriting a node once its parts are done;
   passes repeat until nothing changes. */
static uint8_t nt[ML + 8], wk[ML + 8];
#define NUM(v) ((v) ? NUM0 + (v) : T_ZERO)
static uint8_t same(const uint8_t *p, const uint8_t *q) { uint8_t l = tlen(p); return tlen(q) == l && !memcmp(p, q, l); }
static uint8_t has_tok(const uint8_t *p, uint8_t c) { uint8_t l = tlen(p), i; for (i = 0; i < l; i++) if (p[i] == c) return 1; return 0; }
static uint8_t is0(const uint8_t *p) { return p[0] == T_ZERO; }
static uint8_t is1(const uint8_t *p) { return p[0] == NUM0 + 1; }
static uint8_t is_prime(uint16_t n) {
    uint16_t d;
    if (n < 2) return 0;
    for (d = 2; d * d <= n; d++) if (n % d == 0) return 0;
    return 1;
}
static uint8_t emit_not(const uint8_t *p) { return emit(T_IMP) && emit_e(p) && emit(T_FALSE); }
/* P with x replaced by the term a (P inside binders that rebind x is left alone) */
static uint8_t emit_sub(const uint8_t *p, uint8_t x, const uint8_t *a) {
    uint8_t t = p[0], k, n;
    if (t == x) return emit_e(a);
    if (t == T_EX || t == T_ALL) {
        if (p[1] == x) return emit_e(p);
        return emit(t) && emit(p[1]) && emit_sub(p + 2, x, a);
    }
    if (!emit(t)) return 0;
    n = arity(t); p++;
    for (k = 0; k < n; k++) { if (!emit_sub(p, x, a)) return 0; p += tlen(p); }
    return 1;
}
/* no binder in P captures a variable of a */
static uint8_t sub_ok(const uint8_t *p, const uint8_t *a) {
    uint8_t l = tlen(p), i;
    for (i = 0; i + 1 < l; i++) if ((p[i] == T_EX || p[i] == T_ALL) && has_tok(a, p[i + 1])) return 0;
    return 1;
}
/* side = core + k, with k a numeral (core 0 when the side is a numeral) */
static const uint8_t *offs(const uint8_t *p, uint16_t *k) {
    uint16_t v = cv(p);
    if (v != 0xFFFF) { *k = v; return 0; }
    if (p[0] == T_ADD) { const uint8_t *q = p + 1 + tlen(p + 1); v = cv(q); if (v != 0xFFFF) { *k = v; return p + 1; } }
    *k = 0; return p;
}
static uint8_t emit_offs(const uint8_t *core, uint16_t k) {
    if (k > 127) { nfail = 1; return 0; }
    if (!core) return emit(NUM(k));
    if (!k) return emit_e(core);
    return emit(T_ADD) && emit_e(core) && emit(NUM(k));
}
/* rewrite the node just built at ob[start..on]: 1 if a lemma fired (the result replaces it) */
static uint8_t rw_node(uint8_t start) {
    uint8_t *n = nt, t, x;
    const uint8_t *A, *B = 0;
    uint16_t v, va, vb;
    memcpy(nt, ob + start, on - start);
    t = n[0]; A = n + 1;
    if (arity(t) == 2) B = A + tlen(A);
    on = start;
    /* numerals: closed terms are computed */
    if (t != T_ZERO && !ISNUM(t) && !ISVAR(t) && is_term_head(t)) {
        v = cv(n);
        if (v != 0xFFFF && v <= 127) return X(emit(NUM(v)));
    }
    switch (t) {
    case T_SUCC: return X(emit(T_ADD) && emit_e(A) && emit(NUM0 + 1));               /* Nat.succ_eq_add_one */
    case T_PRED:
        if (A[0] == T_ADD && is1(A + 1 + tlen(A + 1))) return X(emit_e(A + 1));     /* Nat.pred_succ */
        break;
    case T_ADD:
        if (is0(B)) return X(emit_e(A));                                             /* add_zero */
        if (is0(A)) return X(emit_e(B));                                             /* zero_add */
        break;
    case T_MUL:
        if (is1(B)) return X(emit_e(A));                                             /* mul_one */
        if (is1(A)) return X(emit_e(B));                                             /* one_mul */
        if (is0(A) || is0(B)) return X(emit(T_ZERO));                                /* mul_zero, zero_mul */
        break;
    case T_POW:
        if (is0(B)) return X(emit(NUM0 + 1));                                        /* pow_zero */
        if (is1(B)) return X(emit_e(A));                                             /* pow_one */
        if (is1(A)) return X(emit(NUM0 + 1));                                        /* one_pow */
        break;
    case T_NE: return X(emit(T_IMP) && emit(T_EQ) && emit_e(A) && emit_e(B) && emit(T_FALSE));   /* ne_eq */
    case T_PRIME:
        v = cv(A);
        if (v != 0xFFFF) return X(emit(is_prime(v) ? T_TRUE : T_FALSE));             /* Nat.Prime n */
        break;
    case T_ISZERO:
        v = cv(A);
        if (v != 0xFFFF) return X(emit(v ? T_FALSE : T_TRUE));
        break;
    case T_LT: return X(emit(T_LE) && emit(T_ADD) && emit_e(A) && emit(NUM0 + 1) && emit_e(B));       /* a < b is a + 1 <= b */
    case T_EQ: case T_LE: case T_DVD:
        va = cv(A); vb = cv(B);
        if (va != 0xFFFF && vb != 0xFFFF)                                         /* decide numerals */
            return X(emit(t == T_EQ ? (va == vb ? T_TRUE : T_FALSE) : t == T_LE ? (va <= vb ? T_TRUE : T_FALSE)
                        : ((va ? vb % va == 0 : vb == 0) ? T_TRUE : T_FALSE)));
        if (same(A, B)) return X(emit(T_TRUE));                                      /* eq_self, le_refl, dvd_refl */
        if (t == T_DVD) {
            if (is1(A) || is0(B)) return X(emit(T_TRUE));                            /* one_dvd, dvd_zero */
            if (is1(B)) return X(emit(T_EQ) && emit_e(A) && emit(NUM0 + 1));        /* Nat.dvd_one */
            if (is0(A)) return X(emit(T_EQ) && emit_e(B) && emit(T_ZERO));          /* zero_dvd_iff */
            if (B[0] == T_MUL && (same(A, B + 1) || same(A, B + 1 + tlen(B + 1)))) return X(emit(T_TRUE));   /* dvd_mul_right/left */
            break;
        }
        if (t == T_LE) {
            if (is0(A)) return X(emit(T_TRUE));                                      /* zero_le */
            if (is0(B)) return X(emit(T_EQ) && emit_e(A) && emit(T_ZERO));          /* Nat.le_zero */
            if (B[0] == T_ADD && (same(A, B + 1) || same(A, B + 1 + tlen(B + 1)))) return X(emit(T_TRUE));   /* le_add_right */
        }
        {   /* cancel numerals and equal summands (add_left_inj, add_le_add_iff_right, Nat.reduceEqDiff, ...) */
            uint16_t ka, kb, m;
            const uint8_t *ca = offs(A, &ka), *cb = offs(B, &kb);
            if (ka && kb) {
                m = ka < kb ? ka : kb;
                return X(emit(t) && emit_offs(ca, ka - m) && emit_offs(cb, kb - m));
            }
            if (A[0] == T_ADD && B[0] == T_ADD) {
                const uint8_t *a1 = A + 1, *a2 = a1 + tlen(a1), *b1 = B + 1, *b2 = b1 + tlen(b1);
                if (same(a2, b2)) return X(emit(t) && emit_e(a1) && emit_e(b1));
                if (same(a1, b1)) return X(emit(t) && emit_e(a2) && emit_e(b2));
            }
        }
        if (t == T_LE) break;
        /* t == T_EQ */
        if (A[0] == T_ADD && same(A + 1 + tlen(A + 1), B)) return X(emit(T_EQ) && emit_e(A + 1) && emit(T_ZERO));   /* add_left_eq_self */
        if (A[0] == T_ADD && same(A + 1, B)) return X(emit(T_EQ) && emit_e(A + 1 + tlen(A + 1)) && emit(T_ZERO));    /* add_right_eq_self */
        if (B[0] == T_ADD && same(B + 1 + tlen(B + 1), A)) return X(emit(T_EQ) && emit_e(B + 1) && emit(T_ZERO));   /* self_eq_add_left */
        if (B[0] == T_ADD && same(B + 1, A)) return X(emit(T_EQ) && emit_e(B + 1 + tlen(B + 1)) && emit(T_ZERO));    /* self_eq_add_right */
        {
            const uint8_t *s = is0(B) ? A : is0(A) ? B : 0;
            if (s && (s[0] == T_ADD || s[0] == T_MUL)) {                          /* add_eq_zero, mul_eq_zero */
                const uint8_t *s1 = s + 1, *s2 = s1 + tlen(s1);
                return X(emit(s[0] == T_ADD ? T_AND : T_OR) && emit(T_EQ) && emit_e(s1) && emit(T_ZERO)
                       && emit(T_EQ) && emit_e(s2) && emit(T_ZERO));
            }
        }
        if (A[0] == T_MUL && B[0] == T_MUL) {                                     /* mul_eq_mul_right_iff / left */
            const uint8_t *a1 = A + 1, *a2 = a1 + tlen(a1), *b1 = B + 1, *b2 = b1 + tlen(b1);
            if (same(a2, b2)) return X(emit(T_OR) && emit(T_EQ) && emit_e(a1) && emit_e(b1) && emit(T_EQ) && emit_e(a2) && emit(T_ZERO));
            if (same(a1, b1)) return X(emit(T_OR) && emit(T_EQ) && emit_e(a2) && emit_e(b2) && emit(T_EQ) && emit_e(a1) && emit(T_ZERO));
        }
        break;
    case T_AND:
        if (A[0] == T_TRUE) return X(emit_e(B));                                     /* true_and */
        if (B[0] == T_TRUE || same(A, B)) return X(emit_e(A));                       /* and_true, and_self */
        if (A[0] == T_FALSE || B[0] == T_FALSE) return X(emit(T_FALSE));             /* false_and, and_false */
        break;
    case T_OR:
        if (A[0] == T_TRUE || B[0] == T_TRUE) return X(emit(T_TRUE));                /* true_or, or_true */
        if (A[0] == T_FALSE) return X(emit_e(B));                                    /* false_or */
        if (B[0] == T_FALSE || same(A, B)) return X(emit_e(A));                      /* or_false, or_self */
        break;
    case T_IMP:
        if (A[0] == T_FALSE || B[0] == T_TRUE || same(A, B)) return X(emit(T_TRUE)); /* false_implies, implies_true, imp_self */
        if (A[0] == T_TRUE) return X(emit_e(B));                                     /* true_implies */
        if (B[0] != T_FALSE) break;
        /* ¬ A */
        {
            const uint8_t *a1 = A + 1, *a2 = arity(A[0]) == 2 ? a1 + tlen(a1) : 0;
            switch (A[0]) {
            case T_IMP:
                if (a2[0] == T_FALSE) return X(emit_e(a1));                          /* not_not */
                return X(emit(T_AND) && emit_e(a1) && emit_not(a2));                 /* not_imp */
            case T_LE: return X(emit(T_LE) && emit(T_ADD) && emit_e(a2) && emit(NUM0 + 1) && emit_e(a1));   /* not_le */
            case T_AND: return X(emit(T_IMP) && emit_e(a1) && emit_not(a2));        /* not_and */
            case T_OR: return X(emit(T_AND) && emit_not(a1) && emit_not(a2));       /* not_or */
            case T_EX: return X(emit(T_ALL) && emit(A[1]) && emit_not(A + 2));     /* not_exists */
            case T_ALL: return X(emit(T_EX) && emit(A[1]) && emit_not(A + 2));     /* not_forall */
            }
        }
        break;
    case T_EX: case T_ALL:
        x = n[1]; A = n + 2;
        if (A[0] == T_TRUE || A[0] == T_FALSE || !has_tok(A, x)) return X(emit_e(A));   /* exists_const, forall_const */
        if (t == T_EX && A[0] == T_EQ) {                                          /* exists_eq, exists_eq' */
            const uint8_t *a1 = A + 1, *a2 = a1 + tlen(a1);
            if ((a1[0] == x && !has_tok(a2, x)) || (a2[0] == x && !has_tok(a1, x))) return X(emit(T_TRUE));
        }
        {   /* exists_eq_left/right: ∃ x, x = a ∧ P x;  forall_eq: ∀ x, x = a → P x */
            const uint8_t *a1 = A + 1, *a2 = a1 + tlen(a1), *eq = 0, *p = 0;
            if (t == T_EX && A[0] == T_AND) {
                if (a1[0] == T_EQ) { eq = a1; p = a2; } else if (a2[0] == T_EQ) { eq = a2; p = a1; }
            }
            if (t == T_ALL && A[0] == T_IMP && a1[0] == T_EQ) { eq = a1; p = a2; }
            if (eq) {
                const uint8_t *e1 = eq + 1, *e2 = e1 + tlen(e1), *val = 0;
                if (e1[0] == x && !has_tok(e2, x)) val = e2;
                else if (e2[0] == x && !has_tok(e1, x)) val = e1;
                if (val && sub_ok(p, val)) return X(emit_sub(p, x, val));
            }
        }
        break;
    }
    emit_e(n);       /* no lemma: the node stays */
    return 0;
}
static void norm(const uint8_t *e) {
    uint8_t start = on, t = e[0], k, a;
    if (nfail) return;
    if (!emit(t)) return;
    if (t == T_EX || t == T_ALL) { if (!emit(e[1])) return; norm(e + 2); }
    else { a = arity(t); e++; for (k = 0; k < a; k++) { norm(e); e += tlen(e); } }
    if (nfail) return;
    if (rw_node(start)) changed = 1;
}
uint8_t t_norm_num(uint8_t loc) BANKED {
    uint8_t *e = loc_expr(loc), pass, any = 0;
    memcpy(wk, e, tlen(e));
    for (pass = 0; pass < 16; pass++) {
        on = 0; changed = 0; nfail = 0;
        norm(wk);
        if (nfail) return fail("too long");
        if (!changed) break;
        any = 1; memcpy(wk, ob, on);
    }
    if (loc) {
        if (wk[0] == T_FALSE) { close_goal(); return E_OK; }      /* a false hypothesis proves anything */
        if (wk[0] == T_TRUE) {                                     /* a true hypothesis says nothing: removed */
            Goal *g = G0; uint8_t i;
            for (i = loc - 1; i + 1 < g->nh; i++) g->h[i] = g->h[i + 1];
            g->nh--;
            return E_OK;
        }
    } else {
        if (wk[0] == T_TRUE) { close_goal(); return E_OK; }
        if (wk[0] == T_FALSE) return fail("the goal is false");
    }
    if (!any) return fail("nothing to compute");
    put_e(e, wk, tlen(wk));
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
    case T_LE: return emit(T_LT) && emit_e(b) && emit_e(a);
    case T_LT: return emit(T_LE) && emit_e(b) && emit_e(a);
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
    if (!pn(e)) return fail("too long");
    if (!changed) return fail("no \x14 to push");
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
    if (t[0] != T_EQ) return fail("goal is not =");
    psp = 0; natoms = 0; rbad = 0;
    l = palloc(); r = palloc();
    peval(t + 1, l); peval(t + 1 + tlen(t + 1), r);
    if (rbad == 2) return fail("too many variables");
    if (rbad) return fail("too big for ring");
    if (l->n != r->n) return fail("the sides differ");
    for (i = 0; i < l->n; i++) {
        for (j = 0; j < r->n; j++) if (!memcmp(&l->m[i], &r->m[j], sizeof(Mono))) break;
        if (j == r->n) return fail("the sides differ");
    }
    close_goal();
    return E_OK;
}

/* ------------------------------------------------------------ step log */
/* the steps of the current proof as Lean-like text, in cartridge RAM bank 0 (SL_N entries of SL_W chars) */
extern uint8_t proof_steps;
static char stepbuf[SL_W];
static uint8_t sbl;
static void sadd(const char *p) { while (*p && sbl < SL_W - 1) stepbuf[sbl++] = *p++; stepbuf[sbl] = 0; }
static void saddb(const uint8_t *p, uint8_t n) { while (n-- && sbl < SL_W - 1) stepbuf[sbl++] = *p++ & ~INV; stepbuf[sbl] = 0; }
static void sterm(void) { uint8_t b[SL_W]; saddb(b, term_text(b, SL_W)); }
static void sexpr(const uint8_t *e) { uint8_t b[SL_W]; saddb(b, render_to(e, b, SL_W)); }
void step_text(uint8_t repeat) BANKED {
    char b[4];
    uint8_t t = cf.t;
    sbl = 0;
    if (repeat) sadd("repeat ");
    sadd(tactic_names[t]);
    b[0] = ' '; b[2] = 0;
    switch (t) {
    case TAC_NTH: b[1] = '0' + cf.nth; sadd(b);   /* fall through */
    case TAC_RW: case TAC_RWA: sadd(" ["); if (cf.rev) { b[0] = C_LARR; b[1] = ' '; sadd(b); } sterm(); sadd("]"); break;
    case TAC_EXACT: case TAC_APPLY: sadd(" "); sterm(); break;
    case TAC_SIMP: {
        uint8_t i, n = cf.term[0], k;
        for (i = 1; i <= n; i++) {
            const char *nm = (k = cf.term[i]) & 0x80 ? G0->h[k & 0x7F].name : lemmas[k].name;
            sadd(i == 1 ? " [" : ", ");
            if (sbl + strlen(nm) > SL_W - 12) { sadd("..."); break; }
            if ((cf.nth >> (i - 1)) & 1) { b[0] = C_LARR; b[1] = ' '; sadd(b); }
            sadd(nm);
        }
        if (n) sadd("]");
        break;
    }
    case TAC_INDUCTION: case TAC_STRONG:
        b[1] = cf.v; sadd(b);
        if (t == TAC_INDUCTION && cf.gen) { sadd(" generalizing"); b[1] = cf.gen; sadd(b); }
        break;
    case TAC_CASES:
        sadd(" ");
        if (cf.k < G0->nh) sadd(G0->h[cf.k].name);
        else { char vs[MAXV]; goal_sorted_vars(vs); b[1] = vs[cf.k - G0->nh]; sadd(b + 1); }
        break;
    case TAC_OBTAIN: sadd(" "); sadd(cf.k ? G0->h[cf.k - 1].name : "all"); break;
    case TAC_CONTRAPOSE: sadd(" at "); sadd(G0->h[cf.k].name); break;
    case TAC_USE: sadd(" "); sexpr(cf.term); break;
    case TAC_HAVE: case TAC_BY_CASES:
        if (t == TAC_HAVE && cf.k) { sadd(" := "); sterm(); }
        else { sadd(" h : "); sexpr(cf.term); }
        break;
    }
    if (cf.loc && (t == TAC_RW || t == TAC_SIMP || t == TAC_RWA || t == TAC_NTH || t == TAC_APPLY || t == TAC_SYMM || t == TAC_NORM_NUM || t == TAC_PUSH_NEG)) {
        sadd(" at "); sadd(G0->h[cf.loc - 1].name);
    }
}
void log_step(uint8_t xyzzy) BANKED {
    char *p;
    if (xyzzy) { sbl = 0; sadd("xyzzy"); }
    ENABLE_RAM; SWITCH_RAM(0);
    p = SLOG + (uint16_t)(proof_steps % SL_N) * SL_W;
    memcpy(p, stepbuf, SL_W);
    DISABLE_RAM;
}
/* the level map's bottom line (world.c) */
#include "npc.h"
static uint8_t num2(char *b, uint8_t v) {
    uint8_t n = 0;
    if (v >= 100) b[n++] = '0' + v / 100;
    if (v >= 10) b[n++] = '0' + v / 10 % 10;
    b[n++] = '0' + v % 10;
    return n;
}
void lm_hud_b(uint8_t lm_world, uint8_t k) BANKED {
    char a[48], b[40];
    uint8_t li, n = 0;
    const char *t;
    if (k == 0) {
        for (t = worlds[lm_world].name; *t; ) b[n++] = *t++;
        b[n] = 0;
        hud(b, "\tA:talk B:map SEL:info"); return;
    }
    li = worlds[lm_world].first + k - 1;
    t = levels[li].title;
    if (k >= 10) a[n++] = '0' + k / 10;
    a[n++] = '0' + k % 10; a[n++] = ' ';
    while (*t && n < 47) a[n++] = *t++;
    a[n] = 0;
    n = 0;
    if (sv.done[li]) {
        uint8_t c = sv.coins[li];
        b[n++] = sv.done[li] == 2 ? C_CHECK2 : C_CHECK; b[n++] = ' ';
        b[n++] = C_COIN;
        if (c >= 100) b[n++] = '0' + c / 100;
        if (c >= 10) b[n++] = '0' + c / 10 % 10;
        b[n++] = '0' + c % 10; b[n++] = ' ';
        c = sv.best[li] & ~BEST_SHOP;                       /* the best number of steps and par */
        if (c) n += num2(b + n, c); else b[n++] = '-';
        b[n++] = '/'; n += num2(b + n, levels[li].par);
    }
    strcpy(b + n, n ? "\tA:play" : "\tA:play B:map");
    hud(a, b);
}
