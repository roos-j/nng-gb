#pragma bank 1
/* Proof engine: mirrors eng.py */
#include <string.h>
#include <gb/gb.h>
#include "engine.h"
#include "msgs.h"
#include "data.h"

/* State st lives in MM (modemem.h) */
const char *err_msg;
extern uint8_t cur_level;

static uint8_t same(const uint8_t *a, const uint8_t *b) {
    uint8_t l = tlen(a);
    return l == tlen(b) && memcmp(a, b, l) == 0;
}
uint8_t eq_bytes(const uint8_t *a, const uint8_t *b) BANKED { return same(a, b); }

/* ------------------------------------------------------------ helpers */
#define tmp (MM.p.etmp[0])
#define ibuf (MM.p.etmp[1])
#define mbuf (MM.p.etmp[3])

static uint8_t set_expr(uint8_t *dst, const uint8_t *src, uint8_t n) {
    if (n > ML) { err_msg = M1; return 0; }
    memcpy(dst, src, n);
    if (n < ML) dst[n] = 0;
    return 1;
}

static uint8_t free_letter(const uint8_t *a, uint8_t la, const uint8_t *b, uint8_t lb) {   /* one that is in neither */
    uint8_t c, i;
    for (c = 'a'; c < 'z'; c++) {
        for (i = 0; i < la && a[i] != c; i++) ;
        if (i < la) continue;
        for (i = 0; i < lb && b[i] != c; i++) ;
        if (i == lb) break;
    }
    return c;
}
/* Before the term in[0..inl) is replaced by r[0..rl) in e: a quantifier around it whose variable occurs in r gets
   another letter, otherwise it would capture that variable. */
void avoid_capture(uint8_t *e, const uint8_t *in, uint8_t inl, const uint8_t *r, uint8_t rl) BANKED {
    uint8_t l = tlen(e), i, j, w, c, end;
    for (i = 0; i < l; i++) {
        if (e[i] != T_EX && e[i] != T_ALL) continue;
        w = e[i + 1];
        for (j = 0; j < rl && r[j] != w; j++) ;
        if (j == rl || (inl == 1 && in[0] == w)) continue;
        end = i + tlen(e + i);
        for (j = i + 2; j + inl <= end && memcmp(e + j, in, inl); j++) ;
        if (j + inl > end) continue;
        c = free_letter(e, l, r, rl);
        for (j = i + 1; j < end; j++) if (e[j] == w) e[j] = c;
    }
}

/* substitute free var v by rep (rl bytes) in e (in place). returns 0 if too long */
static uint8_t subst(uint8_t *e, uint8_t v, const uint8_t *rep, uint8_t rl) {
    avoid_capture(e, &v, 1, rep, rl);
    uint8_t l = tlen(e), n = 0, i, t;
    uint8_t shadow_end = 0;   /* position until which v is shadowed */
    uint8_t sh = 0;
    for (i = 0; i < l; i++) {
        if (sh && i >= shadow_end) sh = 0;
        t = e[i];
        if ((t == T_EX || t == T_ALL) && e[i + 1] == v && !sh) {
            sh = 1; shadow_end = i + tlen(e + i);
        }
        if (t == v && !sh && !(i > 0 && (e[i - 1] == T_EX || e[i - 1] == T_ALL))) {
            if (n + rl > ML) { err_msg = M1; return 0; }
            memcpy(tmp + n, rep, rl); n += rl;
        } else {
            if (n >= ML) { err_msg = M1; return 0; }
            tmp[n++] = t;
        }
    }
    return set_expr(e, tmp, n);
}

/* free occurrence of var v (respects binders) */
static uint8_t occurs(const uint8_t *e, uint8_t v) {
    uint8_t l = tlen(e), i, sh = 0, shadow_end = 0;
    for (i = 0; i < l; i++) {
        if (sh && i >= shadow_end) sh = 0;
        if ((e[i] == T_EX || e[i] == T_ALL) && e[i + 1] == v && !sh) { sh = 1; shadow_end = i + tlen(e + i); }
        if (e[i] == v && !sh && !(i > 0 && (e[i - 1] == T_EX || e[i - 1] == T_ALL))) return 1;
    }
    return 0;
}

static Goal *G(void) { return &st.g[0]; }
/* a whole Goal is too big for the stack: tactics copy goals into the (then idle) map/editor scratch area */
#define GSCR ((Goal *)(MM.p.scratch + 640))   /* after the term tree and editor buffers */

/* ------------------------------------------------------------ definitions (mirror eng.py) */
/* first letter from start (wrapping) not occurring in e */
static uint8_t pick_bv(const uint8_t *e, uint8_t start) {
    uint8_t c = start;
    for (uint8_t k = 0; k < 26; k++) { if (!occurs(e, c)) return c; c = (c == 'z') ? 'a' : c + 1; }
    return start;
}
/* a ≤ b / a < b / a ∣ b (e points at the relation) -> ∃ c, b = a + c / ∃ c, b = S a + c / ∃ c, b = a * c ; returns length, 0 if too long */
static uint8_t unfold_rel(const uint8_t *e, uint8_t *o) {
    uint8_t a = tlen(e + 1), b = tlen(e + 1 + a), bv = pick_bv(e, 'c'), n = 0;
    if (6 + a + b > ML) return 0;
    o[n++] = T_EX; o[n++] = bv; o[n++] = T_EQ;
    memcpy(o + n, e + 1 + a, b); n += b; o[n++] = e[0] == T_DVD ? T_MUL : T_ADD;
    if (e[0] == T_LT) o[n++] = T_SUCC;
    memcpy(o + n, e + 1, a); n += a; o[n++] = bv;
    return n;
}
/* prime p (e points at T_PRIME) -> 2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p; 0 if longer than lim */
static uint8_t unfold_prime(const uint8_t *e, uint8_t *o, uint8_t lim) {
    const uint8_t *p = e + 1;
    uint8_t l = tlen(p), bv = pick_bv(p, 'a'), n = 0;
    if (13 + 3 * (uint16_t)l > lim) return 0;
    o[n++] = T_AND; o[n++] = T_LE; o[n++] = NUM0 + 2; memcpy(o + n, p, l); n += l;
    o[n++] = T_ALL; o[n++] = bv; o[n++] = T_IMP; o[n++] = T_DVD; o[n++] = bv; memcpy(o + n, p, l); n += l;
    o[n++] = T_OR; o[n++] = T_EQ; o[n++] = bv; o[n++] = NUM0 + 1; o[n++] = T_EQ; o[n++] = bv; memcpy(o + n, p, l); n += l;
    return n;
}

static uint8_t taken(uint8_t c) {
    Goal *g = G();
    for (uint8_t i = 0; i < g->nv; i++) if (g->v[i] == c) return 1;
    for (uint8_t i = 0; i < g->nh; i++) if (occurs(g->h[i].e, c)) return 1;
    return occurs(g->t, c);
}
static char fresh_var(char start) {
    char c = start;
    for (uint8_t k = 0; k < 26; k++) {
        if (!taken(c)) return c;
        c = (c == 'z') ? 'a' : c + 1;
    }
    return 0;
}
static uint8_t hyp_exists(Goal *g, const char *n) {
    for (uint8_t i = 0; i < g->nh; i++) if (strcmp(g->h[i].name, n) == 0) return 1;
    return 0;
}
/* fresh hyp name: base if free (when allow_base), else base+digit from 2 */
static void fresh_hyp(Goal *g, const char *base, char *out, uint8_t allow_base) {
    uint8_t bl2 = strlen(base);
    if (bl2 > 2) bl2 = 2;
    memcpy(out, base, bl2); out[bl2] = 0;
    if (allow_base && !hyp_exists(g, out)) return;
    for (char d = '2'; d <= '9'; d++) {
        out[bl2] = d; out[bl2 + 1] = 0;
        if (!hyp_exists(g, out)) return;
    }
    if (bl2 == 1) { out[1] = '1'; out[2] = '0'; out[3] = 0; }          /* (there are 10 at most) */
}
void new_name(char *out) BANKED { fresh_hyp(G(), "h", out, 0); }

void close_goal(void) BANKED {
    if (--st.ng) {
        ENABLE_RAM; SWITCH_RAM(0);
        memcpy(&st.g[0], WG(1), GOAL_LEN(WG(1)));
        for (uint8_t i = 1; i < st.ng; i++) memcpy(WG(i), WG(i + 1), GOAL_LEN(WG(i + 1)));
    }
}
static uint8_t insert_goal_after_first(void) {
    /* duplicates goal 0 into slot 1 */
    if (st.ng >= MAXG) { err_msg = M3; return 0; }
    ENABLE_RAM; SWITCH_RAM(0);
    for (uint8_t i = st.ng; i > 1; i--) memcpy(WG(i), WG(i - 1), GOAL_LEN(WG(i - 1)));
    memcpy(WG(1), &st.g[0], GOAL_LEN(&st.g[0]));
    st.ng++;
    return 1;
}

uint8_t goal_sorted_vars(char *out) BANKED {
    Goal *g = G(); uint8_t n = 0;
    for (char c = 'a'; c <= 'z'; c++)
        for (uint8_t i = 0; i < g->nv; i++) if (g->v[i] == c) { out[n++] = c; break; }
    return n;
}

/* ------------------------------------------------------------ rules */
uint8_t lemma_away(uint8_t i) BANKED;            /* house.c */
uint8_t nrules, nshown;
uint8_t rule_is_lemma[MAXH + NLEMMAS];
uint8_t rule_idx[MAXH + NLEMMAS];
void build_rules(void) BANKED {
    Goal *g = G();
    nrules = 0;
    for (uint8_t i = 0; i < g->nh; i++) { rule_is_lemma[nrules] = 0; rule_idx[nrules] = i; nrules++; }
    {   /* first those that are equipped; the others are collected from the end of the table and follow */
        uint8_t any = lemma_away(255), m = MAXH + NLEMMAS, k, t;
        for (uint8_t i = 0; i < NLEMMAS; i++) {
            if (!lemma_available(i, cur_level)) continue;
            if (any && lemma_away(i)) { rule_idx[--m] = i; continue; }
            rule_is_lemma[nrules] = 1; rule_idx[nrules] = i; nrules++;
        }
        nshown = nrules;
        for (t = MAXH + NLEMMAS, k = m; k < --t; k++) { uint8_t x = rule_idx[k]; rule_idx[k] = rule_idx[t]; rule_idx[t] = x; }
        for (; m < MAXH + NLEMMAS; m++) { rule_is_lemma[nrules] = 1; rule_idx[nrules] = rule_idx[m]; nrules++; }
    }
}
const char *rule_name(uint8_t ri) BANKED {
    if (rule_is_lemma[ri]) return lemmas[rule_idx[ri]].name;
    return G()->h[rule_idx[ri]].name;
}
const uint8_t *rule_stmt(uint8_t ri) BANKED {
    if (rule_is_lemma[ri]) return lemmas[rule_idx[ri]].stmt;
    return G()->h[rule_idx[ri]].e;
}
static uint8_t *loc_expr(uint8_t loc) { return loc == 0 ? G()->t : G()->h[loc - 1].e; }

/* ------------------------------------------------------------ simple tactics */
uint8_t t_rfl(void) BANKED {
    uint8_t *t = G()->t;
    if (t[0] == T_EQ && same(t + 1, t + 1 + tlen(t + 1))) { close_goal(); return E_OK; }
    err_msg = M6; return E_FAIL;
}
uint8_t t_xyzzy(void) BANKED { close_goal(); return E_OK; }

uint8_t t_intro(void) BANKED {
    Goal *g = G();
    uint8_t *t = g->t;
    if (t[0] == T_ALL) {                 /* a new variable, with the quantifier's own letter if that is free */
        uint8_t v = t[1], l = tlen(t) - 2, c;
        if (g->nv >= MAXV) { err_msg = M18; return E_FULL; }
        memcpy(mbuf, t + 2, l);
        set_expr(t, mbuf, l);
        t[0] = T_FALSE;                  /* (for a moment: the goal itself does not count) */
        c = taken(v) ? fresh_var(v) : v;
        t[0] = mbuf[0];
        if (!subst(t, v, &c, 1)) return E_LONG;
        g->v[g->nv++] = c;
        return E_OK;
    }
    if (g->nh >= MAXH) { err_msg = M12; return E_FULL; }
    Hyp *h = &g->h[g->nh];
    if (t[0] == T_IMP) {
        uint8_t a = tlen(t + 1), l = tlen(t);
        fresh_hyp(g, "h", h->name, 1);
        set_expr(h->e, t + 1, a);
        memcpy(tmp, t + 1 + a, l - 1 - a);
        set_expr(t, tmp, l - 1 - a);
    } else if (t[0] == T_NE) {
        uint8_t l = tlen(t);
        fresh_hyp(g, "h", h->name, 1);
        set_expr(h->e, t, l); h->e[0] = T_EQ;
        t[0] = T_FALSE; t[1] = 0;
    } else { err_msg = M13; return E_FAIL; }
    g->nh++;
    return E_OK;
}

/* everything in front of the goal. As in Lean, "not P" and "a is not b" are left as they are: only intro opens them. If there is no room for
   all of it the caller takes the step back */
uint8_t t_intros(void) BANKED {
    uint8_t n = 0, r, *t;
    while (t = G()->t, t[0] == T_ALL || (t[0] == T_IMP && t[1 + tlen(t + 1)] != T_FALSE)) {
        r = t_intro();
        if (r != E_OK) return r;
        n = 1;
    }
    if (n) return E_OK;
    err_msg = M13; return E_FAIL;
}

uint8_t t_symm(uint8_t loc) BANKED {
    uint8_t *e = loc_expr(loc);
    if (e[0] != T_EQ && e[0] != T_NE) { err_msg = M14; return E_FAIL; }
    uint8_t a = tlen(e + 1), b = tlen(e + 1 + a);
    tmp[0] = e[0];
    memcpy(tmp + 1, e + 1 + a, b); memcpy(tmp + 1 + b, e + 1, a);
    set_expr(e, tmp, 1 + a + b);
    return E_OK;
}

uint8_t t_left(uint8_t right) BANKED {
    uint8_t *t = G()->t;
    if (t[0] != T_OR) { err_msg = M15; return E_FAIL; }
    uint8_t a = tlen(t + 1), l = tlen(t);
    if (right) { memcpy(tmp, t + 1 + a, l - 1 - a); set_expr(t, tmp, l - 1 - a); }
    else { memcpy(tmp, t + 1, a); set_expr(t, tmp, a); }
    return E_OK;
}

static uint8_t negate(uint8_t *e) {
    if (e[0] == T_EQ) { e[0] = T_NE; return 1; }
    if (e[0] == T_NE) { e[0] = T_EQ; return 1; }
    err_msg = M16; return 0;
}
uint8_t t_contrapose(uint8_t hi) BANKED {
    Goal *g = G();
    uint8_t *h = g->h[hi].e;
    if (!((h[0] == T_EQ || h[0] == T_NE) && (g->t[0] == T_EQ || g->t[0] == T_NE))) {
        err_msg = M16; return E_FAIL;
    }
    memcpy(mbuf, h, ML); memcpy(h, g->t, ML); memcpy(g->t, mbuf, ML);
    negate(h); negate(g->t);
    return E_OK;
}

uint8_t t_use(const uint8_t *term) BANKED {
    uint8_t *t = G()->t;
    uint8_t tl = tlen(term), n;
    if (t[0] == T_LE || t[0] == T_LT || t[0] == T_DVD) {
        uint8_t a = tlen(t + 1), b = tlen(t + 1 + a);
        if (3 + a + b + tl > ML) { err_msg = M1; return E_LONG; }
        tmp[0] = T_EQ; memcpy(tmp + 1, t + 1 + a, b);
        n = 1 + b; tmp[n++] = t[0] == T_DVD ? T_MUL : T_ADD; if (t[0] == T_LT) tmp[n++] = T_SUCC;
        memcpy(tmp + n, t + 1, a); n += a;
        memcpy(tmp + n, term, tl); n += tl;
        return set_expr(t, tmp, n) ? E_OK : E_LONG;
    }
    if (t[0] == T_EX) {
        uint8_t v = t[1], l = tlen(t);
        memcpy(mbuf, t + 2, l - 2);
        if (!subst(mbuf, v, term, tl)) return E_LONG;
        return set_expr(t, mbuf, tlen(mbuf)) ? E_OK : E_LONG;
    }
    err_msg = M17; return E_FAIL;
}

uint8_t t_have_prop(const uint8_t *p) BANKED {
    if (!insert_goal_after_first()) return E_FULL;
    Goal *g1 = WG(1);
    if (g1->nh >= MAXH) { close_goal(); err_msg = M12; return E_FULL; }
    Hyp *h = &g1->h[g1->nh];
    fresh_hyp(g1, "h", h->name, 0);
    set_expr(h->e, p, tlen(p));
    g1->nh++;
    set_expr(st.g[0].t, p, tlen(p));
    return E_OK;
}

/* by_cases h : P  ->  goal with h : P, then goal with h : P → False */
uint8_t t_by_cases(const uint8_t *p) BANKED {
    uint8_t l = tlen(p);
    Goal *g = G();
    if (g->nh >= MAXH) { err_msg = M12; return E_FULL; }
    if (l + 2 > ML) { err_msg = M1; return E_LONG; }
    if (!insert_goal_after_first()) return E_FULL;
    Hyp *h0 = &st.g[0].h[st.g[0].nh], *h1 = &WG(1)->h[WG(1)->nh];
    fresh_hyp(&st.g[0], "h", h0->name, 0);
    memcpy(h1->name, h0->name, 4);
    set_expr(h0->e, p, l);
    tmp[0] = T_IMP; memcpy(tmp + 1, p, l); tmp[l + 1] = T_FALSE;
    set_expr(h1->e, tmp, l + 2);
    st.g[0].nh++; WG(1)->nh++;
    return E_OK;
}

/* ------------------------------------------------------------ induction & cases */
uint8_t t_induction(char v, char gen) BANKED {
    Goal *g = G();
    uint8_t i, n, rev[MAXH], nrev = 0, keep[MAXH], nkeep = 0;
    char d, hd[4];
    if (st.ng >= MAXG) { err_msg = M3; return E_FULL; }
    d = fresh_var('d');
    hd[0] = 'h'; hd[1] = d; hd[2] = 0;
    for (i = 0; i < g->nh; i++) {
        if (occurs(g->h[i].e, v) || (gen && occurs(g->h[i].e, gen))) rev[nrev++] = i;
        else keep[nkeep++] = i;
    }
    if (nkeep + nrev + 1 > MAXH) { err_msg = M12; return E_FULL; }
    /* motive */
    n = 0;
    if (gen) { mbuf[n++] = T_ALL; mbuf[n++] = gen; }
    for (i = 0; i < nrev; i++) {
        uint8_t l = tlen(g->h[rev[i]].e);
        if (n + 1 + l > ML) { err_msg = M1; return E_LONG; }
        mbuf[n++] = T_IMP; memcpy(mbuf + n, g->h[rev[i]].e, l); n += l;
    }
    {
        uint8_t l = tlen(g->t);
        if (n + l > ML) { err_msg = M1; return E_LONG; }
        memcpy(mbuf + n, g->t, l); n += l;
    }
    Goal *oldp = GSCR; memcpy(oldp, g, GOAL_LEN(g));
#define old (*oldp)
    if (!insert_goal_after_first()) return E_FULL;
    Goal *b = &st.g[0], *s = WG(1);
    uint8_t zero = T_ZERO, sv[2]; sv[0] = T_SUCC; sv[1] = d;
    uint8_t dd[1]; dd[0] = d;
    /* base */
    b->nh = 0;
    for (i = 0; i < nkeep; i++) memcpy(&b->h[b->nh++], &old.h[keep[i]], sizeof(Hyp));
    for (i = 0; i < nrev; i++) {
        memcpy(&b->h[b->nh], &old.h[rev[i]], sizeof(Hyp));
        if (!subst(b->h[b->nh].e, v, &zero, 1)) goto fail;
        b->nh++;
    }
    if (!subst(b->t, v, &zero, 1)) goto fail;
    n = 0;
    for (i = 0; i < old.nv; i++) if (old.v[i] != v) b->v[n++] = old.v[i];
    b->nv = n;
    /* step */
    s->nh = 0;
    for (i = 0; i < nkeep; i++) memcpy(&s->h[s->nh++], &old.h[keep[i]], sizeof(Hyp));
    memcpy(s->h[s->nh].name, hd, 4);
    if (!set_expr(s->h[s->nh].e, mbuf, tlen(mbuf))) goto fail;
    if (!subst(s->h[s->nh].e, v, dd, 1)) goto fail;
    s->nh++;
    for (i = 0; i < nrev; i++) {
        memcpy(&s->h[s->nh], &old.h[rev[i]], sizeof(Hyp));
        if (!subst(s->h[s->nh].e, v, sv, 2)) goto fail;
        s->nh++;
    }
    if (!subst(s->t, v, sv, 2)) goto fail;
    for (i = 0; i < old.nv; i++) if (old.v[i] == v) s->v[i] = d;
    return E_OK;
fail:
    close_goal(); memcpy(&st.g[0], &old, GOAL_LEN(&old));
    return E_LONG;
}

#undef old
/* strong_induction v: ih : ∀ m, succ m ≤ v → (hyps mentioning v →) goal[m]; the goal stays */
uint8_t t_strong(char v) BANKED {
    Goal *g = G();
    uint8_t i, n = 0, l, bv = 'm', k;
    if (g->nh >= MAXH) { err_msg = M12; return E_FULL; }
    for (i = 0; i < g->nh; i++) if (occurs(g->h[i].e, v)) {
        l = tlen(g->h[i].e);
        if (n + 1 + l > ML) { err_msg = M1; return E_LONG; }
        mbuf[n++] = T_IMP; memcpy(mbuf + n, g->h[i].e, l); n += l;
    }
    l = tlen(g->t);
    if (n + l > ML) { err_msg = M1; return E_LONG; }
    memcpy(mbuf + n, g->t, l); n += l;
    /* a bound variable that appears nowhere in the motive */
    for (k = 0; k < 26; k++) {
        for (i = 0; i < n && mbuf[i] != bv; i++) ;
        if (bv != v && i == n) break;
        bv = bv == 'z' ? 'a' : bv + 1;
    }
    {
        uint8_t b1[1]; b1[0] = bv;
        if (!subst(mbuf, v, b1, 1)) return E_LONG;
    }
    n = tlen(mbuf);
    if (n + 6 > ML) { err_msg = M1; return E_LONG; }
    {
        Hyp *h = &g->h[g->nh];
        uint8_t *e = h->e;
        e[0] = T_ALL; e[1] = bv; e[2] = T_IMP; e[3] = T_LT; e[4] = bv; e[5] = v;
        memcpy(e + 6, mbuf, n); if (n + 6 < ML) e[n + 6] = 0;
        fresh_hyp(g, "ih", h->name, 1);
        g->nh++;
    }
    return E_OK;
}
static uint8_t and_name_clash(Goal *g, uint8_t t) {
    for (uint8_t i = 0; i < g->nh; i++) {
        if (i == t || i == t + 1) continue;
        if (!strcmp(g->h[i].name, g->h[t].name) || !strcmp(g->h[i].name, g->h[t + 1].name)) return 1;
    }
    return 0;
}

uint8_t t_cases(uint8_t target) BANKED {
    Goal *g = G();
    uint8_t i;
    if (target >= g->nh) {
        /* variable */
        char vars[MAXV]; goal_sorted_vars(vars);
        char v = vars[target - g->nh];
        char d = fresh_var('d');
        uint8_t zero = T_ZERO, sv[2]; sv[0] = T_SUCC; sv[1] = d;
        if (!insert_goal_after_first()) return E_FULL;
        Goal *a = &st.g[0], *b = WG(1);
        for (i = 0; i < a->nh; i++) {
            if (!subst(a->h[i].e, v, &zero, 1) || !subst(b->h[i].e, v, sv, 2)) goto fail2;
        }
        if (!subst(a->t, v, &zero, 1) || !subst(b->t, v, sv, 2)) goto fail2;
        uint8_t n = 0;
        for (i = 0; i < b->nv; i++) { if (b->v[i] == v) b->v[i] = d; }
        for (i = 0; i < a->nv; i++) if (a->v[i] != v) a->v[n++] = a->v[i];
        a->nv = n;
        return E_OK;
    fail2:
        close_goal(); err_msg = M1; return E_LONG;
    }
    Hyp *h = &g->h[target];
    uint8_t *p = h->e;
    if (p[0] == T_FALSE) { close_goal(); return E_OK; }
    if (p[0] == T_OR) {
        uint8_t a = tlen(p + 1), l = tlen(p);
        if (!insert_goal_after_first()) return E_FULL;
        uint8_t *p0 = st.g[0].h[target].e, *p1 = WG(1)->h[target].e;
        memcpy(tmp, p + 1, a); set_expr(p0, tmp, a);
        memcpy(tmp, p + 1 + a, l - 1 - a); set_expr(p1, tmp, l - 1 - a);
        return E_OK;
    }
    if (p[0] == T_LE || p[0] == T_LT || p[0] == T_DVD) {
        if (!unfold_rel(p, mbuf)) { err_msg = M1; return E_LONG; }
        p = mbuf;
    }
    if (p[0] == T_PRIME) {
        if (!unfold_prime(p, mbuf, ML)) { err_msg = M1; return E_LONG; }
        p = mbuf;
    }
    if (p[0] == T_EX) {
        char bv = p[1], c;
        uint8_t save0 = h->e[0];
        if (g->nv >= MAXV) { err_msg = M18; return E_FULL; }
        h->e[0] = T_FALSE;            /* exclude this hypothesis from 'taken' */
        c = taken(bv) ? fresh_var(bv) : bv;
        h->e[0] = save0;
        uint8_t l = tlen(p), cc[1]; cc[0] = c;
        memcpy(ibuf, p + 2, l - 2);
        if (!subst(ibuf, bv, cc, 1)) return E_LONG;
        set_expr(h->e, ibuf, tlen(ibuf));
        char base[3], nn[4]; base[0] = 'h'; base[1] = c; base[2] = 0;
        h->name[0] = 0;   /* so its old name doesn't block */
        fresh_hyp(g, base, nn, 1);
        memcpy(h->name, nn, 4);
        g->v[g->nv++] = c;
        return E_OK;
    }
    if (p[0] == T_AND) {
        if (g->nh >= MAXH) { err_msg = M12; return E_FULL; }
        uint8_t a = tlen(p + 1), l = tlen(p);
        for (i = g->nh; i > target + 1; i--) memcpy(&g->h[i], &g->h[i - 1], sizeof(Hyp));
        g->nh++;
        Hyp *h2 = &g->h[target + 1];
        memcpy(h2->name, h->name, 4);
        uint8_t nl = strlen(h->name); if (nl > 2) nl = 2;
        h->name[nl] = 'l'; h->name[nl + 1] = 0; h2->name[nl] = 'r'; h2->name[nl + 1] = 0;
        if (and_name_clash(g, target)) {
            /* nested ∧: the usual names are taken, fall back to fresh ones (eng.py does the same) */
            char n1[4], n2[4];
            h->name[0] = h2->name[0] = 0;
            fresh_hyp(g, "h", n1, 1); memcpy(h->name, n1, 4);
            fresh_hyp(g, "h", n2, 1); memcpy(h2->name, n2, 4);
        }
        memcpy(tmp, p + 1 + a, l - 1 - a); set_expr(h2->e, tmp, l - 1 - a);
        memcpy(tmp, p + 1, a); set_expr(h->e, tmp, a);
        return E_OK;
    }
    err_msg = M19; return E_FAIL;
}

/* obtain: hypothesis k - 1 is taken apart down to where nothing is an "exists" or an "and" any more. Only the
   hypothesis itself is unfolded (<= and |), not what comes out of it. */
uint8_t t_clear(uint8_t k) BANKED {
    Goal *g = G();
    for (g->nh--; k < g->nh; k++) memcpy(&g->h[k], &g->h[k + 1], sizeof(Hyp));
    return E_OK;
}
uint8_t t_obtain(uint8_t k) BANKED {
    Goal *g = G();
    uint8_t i, h, some = 0;
    uint16_t whole = 1 << (k - 1), parts = 0, b;
    for (i = 0; i < g->nh; ) {
        h = g->h[i].e[0]; b = 1U << i;
        if (((whole | parts) & b) && (h == T_EX || h == T_AND || ((whole & b) && (h == T_LE || h == T_LT || h == T_DVD || h == T_PRIME)))) {
            uint8_t n = g->nh;
            if (t_cases(i) != E_OK) { if (some) break; return E_FAIL; }
            some = 1; whole &= ~b; parts |= b;
            if (g->nh > n) {                 /* an "and": its second half is the next hypothesis, the others have moved up */
                uint16_t low = (b << 1) - 1;
                whole = (whole & low) | (whole & ~low) << 1;
                parts = (parts & low) | (parts & ~low) << 1 | b << 1;
            }
            i = 0; continue;
        }
        i++;
    }
    if (!some) { err_msg = M19; return E_FAIL; }
    err_msg = 0;
    return E_OK;
}

/* ------------------------------------------------------------ decide / simp / tauto */
static uint16_t cval(const uint8_t *t) {
    uint8_t x = *t;
    uint16_t u, w; uint32_t r;
    if (x == T_ZERO) return 0;
    if (ISNUM(x)) return num_val(t);
    if (x == T_SUCC) { u = cval(t + 1); return u == 0xFFFF ? u : u + 1; }
    if (x == T_PRED) { u = cval(t + 1); return u == 0xFFFF ? u : (u ? u - 1 : 0); }
    if (x == T_ADD || x == T_MUL || x == T_POW) {
        u = cval(t + 1); w = cval(t + 1 + tlen(t + 1));
        if (u == 0xFFFF || w == 0xFFFF) return 0xFFFF;
        if (x == T_ADD) r = (uint32_t)u + w;
        else if (x == T_MUL) r = (uint32_t)u * w;
        else { r = 1; while (w-- && r <= 60000) r *= u; }
        return r > 60000 ? 0xFFFF : (uint16_t)r;
    }
    return 0xFFFF;
}

/* tauto */
#define MAXAT 10
#define atoms (MM.p.atoms)
static uint8_t nat;
#define forced (MM.p.forced)
static uint16_t aval;

static void canon(const uint8_t *p, uint8_t *out) {
    uint8_t l = tlen(p);
    memcpy(out, p, l);
    if (p[0] == T_EQ || p[0] == T_NE) {
        uint8_t a = tlen(p + 1), b = tlen(p + 1 + a);
        const uint8_t *x = p + 1, *y = p + 1 + a;
        /* order sides */
        int c = memcmp(x, y, a < b ? a : b);
        if (c > 0 || (c == 0 && a > b)) {
            out[0] = T_EQ; memcpy(out + 1, y, b); memcpy(out + 1 + b, x, a);
        } else out[0] = T_EQ;
    }
    if (p[0] == T_LT) { out[0] = T_LE; out[1] = T_SUCC; memcpy(out + 2, p + 1, l - 1); }
}
static int8_t atom_id(const uint8_t *p) {
    uint8_t cbuf[ML + 2];
    canon(p, cbuf);
    for (uint8_t i = 0; i < nat; i++) if (same(atoms[i], cbuf)) return i;
    return -1;
}
static uint8_t collect(const uint8_t *p);
static uint8_t ev(const uint8_t *p);
static uint8_t collect(const uint8_t *p) {
    uint8_t t = p[0];
    if (t == T_IMP || t == T_OR || t == T_AND) return collect(p + 1) && collect(p + 1 + tlen(p + 1));
    if (t == T_TRUE || t == T_FALSE) return 1;
    if (atom_id(p) >= 0) return 1;
    if (nat >= MAXAT) return 0;
    canon(p, atoms[nat]);
    nat++;
    return 1;
}
static uint8_t ev(const uint8_t *p) {
    uint8_t t = p[0];
    if (t == T_IMP) return !ev(p + 1) || ev(p + 1 + tlen(p + 1));
    if (t == T_OR) return ev(p + 1) || ev(p + 1 + tlen(p + 1));
    if (t == T_AND) return ev(p + 1) && ev(p + 1 + tlen(p + 1));
    if (t == T_TRUE) return 1;
    if (t == T_FALSE) return 0;
    {
        int8_t id = atom_id(p);
        uint8_t v = (aval >> id) & 1;
        return t == T_NE ? !v : v;
    }
}
/* constructor: a goal "P and Q" (or a definition that is one) becomes two */
uint8_t t_constructor(void) BANKED {
    uint8_t *t = G()->t, a, b;
    if (t[0] == T_TRUE) { close_goal(); return E_OK; }
    if (t[0] == T_PRIME) { if (!unfold_prime(t, mbuf, ML)) { err_msg = M1; return E_LONG; } }
    else if (t[0] == T_AND) memcpy(mbuf, t, ML);
    else { err_msg = M36; return E_FAIL; }
    if (!insert_goal_after_first()) return E_FULL;
    a = tlen(mbuf + 1); b = tlen(mbuf + 1 + a);
    set_expr(st.g[0].t, mbuf + 1, a); set_expr(WG(1)->t, mbuf + 1 + a, b);
    return E_OK;
}
uint8_t t_tauto(void) BANKED {
    Goal *g = G();
    uint8_t i, nf = 0, freeidx[MAXAT];
    nat = 0;
    for (i = 0; i < g->nh; i++) if (!collect(g->h[i].e)) goto many;
    if (!collect(g->t)) goto many;
    for (i = 0; i < nat; i++) {
        uint8_t *a = atoms[i];
        forced[i] = -1;
        if (a[0] == T_EQ) {
            uint8_t l = tlen(a + 1);
            if (same(a + 1, a + 1 + l)) forced[i] = 1;
            else {
                /* all it knows about numbers, as in the original: which numerals are different. It does not calculate, and it
                   knows nothing about <= */
                uint8_t j, e = tlen(a);
                for (j = 1; j < e && (ISNUM(a[j]) || ISNUML(a[j]) || a[j] == T_ZERO || a[j] == T_SUCC); j++) ;
                if (j == e) forced[i] = cval(a + 1) == cval(a + 1 + l);
            }
        }
        if (forced[i] < 0) freeidx[nf++] = i;
    }
    for (uint16_t m = 0; m < (1U << nf); m++) {
        aval = 0;
        for (i = 0; i < nat; i++) if (forced[i] == 1) aval |= 1U << i;
        for (i = 0; i < nf; i++) if ((m >> i) & 1) aval |= 1U << freeidx[i];
        uint8_t hyps_ok = 1;
        for (i = 0; i < g->nh && hyps_ok; i++) if (!ev(g->h[i].e)) hyps_ok = 0;
        if (hyps_ok && !ev(g->t)) { err_msg = M23; return E_FAIL; }
    }
    close_goal();
    return E_OK;
many:
    err_msg = M24; return E_FAIL;
}
