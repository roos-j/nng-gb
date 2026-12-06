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

/* ------------------------------------------------------------ matching */
static const uint8_t *bp[26];
static uint8_t bl[26];
static uint32_t bmask;
static uint8_t pb_p[8], pb_t[8], npb;
static uint8_t tb[8], ntb;

#define BIT(m) (1UL << (m))

static uint8_t contains_any(const uint8_t *t, uint8_t l, const uint8_t *set, uint8_t n) {
    for (uint8_t i = 0; i < l; i++)
        if (ISVAR(t[i])) for (uint8_t j = 0; j < n; j++) if (t[i] == set[j]) return 1;
    return 0;
}

static uint8_t match(const uint8_t *p, const uint8_t *t) {
    uint8_t tok = *p, i, l, m, r, a;
    if (ISVAR(tok) || ISMETA(tok)) {
        for (i = npb; i--;) if (pb_p[i] == tok) return *t == pb_t[i];
        if (ISMETA(tok)) {
            if (!is_term_head(*t)) return 0;
            l = tlen(t);
            if (ntb && contains_any(t, l, tb, ntb)) return 0;
            m = tok - 'A';
            if (bmask & BIT(m)) return bl[m] == l && memcmp(bp[m], t, l) == 0;
            bmask |= BIT(m); bp[m] = t; bl[m] = l;
            return 1;
        }
        return *t == tok;
    }
    if (tok != *t) return 0;
    if (tok == T_EX || tok == T_ALL) {
        if (npb >= 8 || ntb >= 8) return 0;
        pb_p[npb] = p[1]; pb_t[npb] = t[1]; npb++; tb[ntb++] = t[1];
        r = match(p + 2, t + 2);
        npb--; ntb--;
        return r;
    }
    a = arity(tok); p++; t++;
    if (a >= 1) {
        if (!match(p, t)) return 0;
        if (a == 2) return match(p + tlen(p), t + tlen(t));
    }
    return 1;
}
static void bind_reset(void) { bmask = 0; npb = 0; ntb = 0; }

/* bind backup for exact */
static const uint8_t *sbp[26]; static uint8_t sbl[26]; static uint32_t sbmask;
static void bind_save(void) { memcpy(sbp, bp, sizeof(bp)); memcpy(sbl, bl, sizeof(bl)); sbmask = bmask; }
static void bind_restore(void) { memcpy(bp, sbp, sizeof(bp)); memcpy(bl, sbl, sizeof(bl)); bmask = sbmask; }

/* instantiate pattern p into out at n. returns new n or 255 */
static uint8_t inst(const uint8_t *p, uint8_t *out, uint8_t n) {
    uint8_t l = tlen(p), i, t, m;
    for (i = 0; i < l; i++) {
        t = p[i];
        if (ISMETA(t)) {
            m = t - 'A';
            if (!(bmask & BIT(m))) { err_msg = M0; return 255; }
            if (n + bl[m] > ML) { err_msg = M1; return 255; }
            memcpy(out + n, bp[m], bl[m]); n += bl[m];
        } else {
            if (n >= ML) { err_msg = M1; return 255; }
            out[n++] = t;
        }
    }
    return n;
}

/* prompt for unbound metas appearing in p */
#define pbuf (MM.p.pbuf)
static uint8_t npbuf;
static uint8_t ask_unbound(const uint8_t *p) {
    uint8_t l = tlen(p), i, t, m;
    for (i = 0; i < l; i++) {
        t = p[i];
        if (ISMETA(t)) {
            m = t - 'A';
            if (!(bmask & BIT(m))) {
                if (npbuf >= 3) { err_msg = M2; return 0; }
                if (!ui_ask_term(t, pbuf[npbuf])) { err_msg = 0; return 0; }
                bp[m] = pbuf[npbuf]; bl[m] = tlen(pbuf[npbuf]); bmask |= BIT(m);
                npbuf++;
            }
        }
    }
    return 1;
}

/* ------------------------------------------------------------ helpers */
#define tmp (MM.p.etmp[0])
#define ibuf (MM.p.etmp[1])
#define sbuf (MM.p.etmp[2])
#define mbuf (MM.p.etmp[3])
#define rbuf (MM.p.etmp[4])
#define nebuf (MM.p.etmp[5])
static const uint8_t falsebuf[1] = {T_FALSE};

static uint8_t set_expr(uint8_t *dst, const uint8_t *src, uint8_t n) {
    if (n > ML) { err_msg = M1; return 0; }
    memcpy(dst, src, n);
    if (n < ML) dst[n] = 0;
    return 1;
}

/* substitute free var v by rep (rl bytes) in e (in place). returns 0 if too long */
static uint8_t subst(uint8_t *e, uint8_t v, const uint8_t *rep, uint8_t rl) {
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
/* a ≤ b / a ∣ b (e points at the relation) -> ∃ c, b = a + c / ∃ c, b = a * c ; returns length, 0 if too long */
static uint8_t unfold_rel(const uint8_t *e, uint8_t *o) {
    uint8_t a = tlen(e + 1), b = tlen(e + 1 + a), bv = pick_bv(e, 'c'), n = 0;
    if (5 + a + b > ML) return 0;
    o[n++] = T_EX; o[n++] = bv; o[n++] = T_EQ;
    memcpy(o + n, e + 1 + a, b); n += b; o[n++] = e[0] == T_LE ? T_ADD : T_MUL;
    memcpy(o + n, e + 1, a); n += a; o[n++] = bv;
    return n;
}
/* prime p (e points at T_PRIME) -> 2 ≤ p ∧ ((∃ a, a ∣ p ∧ 2 ≤ a ∧ S a ≤ p) → False); 0 if longer than lim */
static uint8_t unfold_prime(const uint8_t *e, uint8_t *o, uint8_t lim) {
    const uint8_t *p = e + 1;
    uint8_t l = tlen(p), bv = pick_bv(p, 'a'), n = 0;
    if (17 + 3 * (uint16_t)l > lim) return 0;
    o[n++] = T_AND; o[n++] = T_LE; o[n++] = NUM0 + 2; memcpy(o + n, p, l); n += l;
    o[n++] = T_IMP; o[n++] = T_EX; o[n++] = bv; o[n++] = T_AND; o[n++] = T_DVD; o[n++] = bv;
    memcpy(o + n, p, l); n += l;
    o[n++] = T_AND; o[n++] = T_LE; o[n++] = NUM0 + 2; o[n++] = bv;
    o[n++] = T_LE; o[n++] = T_SUCC; o[n++] = bv; memcpy(o + n, p, l); n += l;
    o[n++] = T_FALSE;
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
}

void close_goal(void) BANKED {
    for (uint8_t i = 1; i < st.ng; i++) memcpy(&st.g[i - 1], &st.g[i], sizeof(Goal));
    st.ng--;
}
static uint8_t insert_goal_after_first(void) {
    /* duplicates goal 0 into slot 1 */
    if (st.ng >= MAXG) { err_msg = M3; return 0; }
    for (uint8_t i = st.ng; i > 1; i--) memcpy(&st.g[i], &st.g[i - 1], sizeof(Goal));
    memcpy(&st.g[1], &st.g[0], sizeof(Goal));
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
uint8_t nrules;
uint8_t rule_is_lemma[MAXH + NLEMMAS];
uint8_t rule_idx[MAXH + NLEMMAS];
const uint8_t *r_prop;
static uint8_t r_nall;   /* number of ∀ stripped (hyp rules) */

void build_rules(void) BANKED {
    Goal *g = G();
    nrules = 0;
    for (uint8_t i = 0; i < g->nh; i++) { rule_is_lemma[nrules] = 0; rule_idx[nrules] = i; nrules++; }
    for (uint8_t i = 0; i < NLEMMAS; i++) {
        if (lemma_available(i, cur_level)) { rule_is_lemma[nrules] = 1; rule_idx[nrules] = i; nrules++; }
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
uint8_t rule_load(uint8_t ri) BANKED {
    const uint8_t *p = rule_stmt(ri);
    r_nall = 0;
    if (!rule_is_lemma[ri] && p[0] == T_ALL) {
        uint8_t l = tlen(p);
        memcpy(rbuf, p, l);
        while (rbuf[0] == T_ALL) {
            uint8_t v = rbuf[1], meta = 'Z' - r_nall, m2[1];
            uint8_t l2 = tlen(rbuf) - 2;
            memmove(rbuf, rbuf + 2, l2);
            m2[0] = meta;
            if (!subst(rbuf, v, m2, 1)) return 0;
            r_nall++;
        }
        r_prop = rbuf;
    } else r_prop = p;
    return 1;
}

/* premise views: view k has k premises; returns 0 if no such view */
static const uint8_t *prem[8];
static const uint8_t *concl;
static uint8_t view(uint8_t k) {
    const uint8_t *cur = r_prop;
    for (uint8_t i = 0; i < k; i++) {
        if (cur[0] == T_IMP) { prem[i] = cur + 1; cur = cur + 1 + tlen(cur + 1); }
        else if (cur[0] == T_NE) {
            uint8_t l = tlen(cur); memcpy(nebuf, cur, l); nebuf[0] = T_EQ;
            prem[i] = nebuf; cur = falsebuf;
        } else return 0;
    }
    concl = cur;
    return 1;
}

/* ------------------------------------------------------------ rw */
uint8_t occ_pos[MAXOCC];
uint8_t nocc;
static const uint8_t *r_lhs, *r_rhs;
static uint8_t r_loc;
static uint8_t scope_v[8], scope_end[8], nscope;

static uint8_t *loc_expr(uint8_t loc) { return loc == 0 ? G()->t : G()->h[loc - 1].e; }

/* walk positions with binder scope tracking; calls back via flags */
static uint8_t at_slot;
static void scope_step(const uint8_t *e, uint8_t i) {
    while (nscope && i >= scope_end[nscope - 1]) nscope--;
    at_slot = (i > 0 && (e[i - 1] == T_EX || e[i - 1] == T_ALL));
}
static void scope_push(const uint8_t *e, uint8_t i) {
    if ((e[i] == T_EX || e[i] == T_ALL) && nscope < 8) {
        scope_v[nscope] = e[i + 1]; scope_end[nscope] = i + tlen(e + i); nscope++;
    }
}
static uint8_t match_at(const uint8_t *pat, const uint8_t *e, uint8_t i) {
    bind_reset();
    memcpy(tb, scope_v, nscope); ntb = nscope;
    return match(pat, e + i);
}

uint8_t rw_prepare(uint8_t ri, uint8_t rev, uint8_t loc) BANKED {
    if (!rule_load(ri)) return E_LONG;
    if (r_prop[0] != T_EQ) { err_msg = M4; return E_FAIL; }
    r_lhs = r_prop + 1; r_rhs = r_lhs + tlen(r_lhs);
    if (rev) { const uint8_t *x = r_lhs; r_lhs = r_rhs; r_rhs = x; }
    r_loc = loc;
    uint8_t *e = loc_expr(loc);
    uint8_t l = tlen(e), i;
    nocc = 0; nscope = 0;
    for (i = 0; i < l && nocc < MAXOCC; i++) {
        scope_step(e, i);
        if (!at_slot && match_at(r_lhs, e, i)) occ_pos[nocc++] = i;
        scope_push(e, i);
    }
    if (!nocc) { err_msg = M5; return E_NOMATCH; }
    return E_OK;
}

/* positions replaced by rw (all equal copies, non-overlapping) */
static uint8_t list_copies(const uint8_t *e, const uint8_t *s, uint8_t *out) {
    uint8_t l = tlen(e), sl = tlen(s), i = 0, n = 0;
    nscope = 0;
    while (i < l) {
        scope_step(e, i);
        if (!at_slot && i + sl <= l && memcmp(e + i, s, sl) == 0 && tlen(e + i) == sl &&
            !(nscope && contains_any(s, sl, scope_v, nscope))) {
            if (n < MAXOCC) out[n++] = i;
            /* skip over subterm, but keep scope bookkeeping coarse */
            i += sl; continue;
        }
        scope_push(e, i);
        i++;
    }
    return n;
}

void rw_highlight(uint8_t k, uint8_t one, uint8_t *mask) BANKED {
    uint8_t *e = loc_expr(r_loc), cp[MAXOCC], n, i;
    memset(mask, 0, 8);
    if (one) { mask[occ_pos[k] >> 3] |= 1 << (occ_pos[k] & 7); return; }
    n = list_copies(e, e + occ_pos[k], cp);
    for (i = 0; i < n; i++) mask[cp[i] >> 3] |= 1 << (cp[i] & 7);
}

uint8_t rw_apply(uint8_t k, uint8_t one) BANKED {
    uint8_t *e = loc_expr(r_loc);
    uint8_t pos = occ_pos[k], l = tlen(e), sl = tlen(e + pos), n, i, rl;
    /* fresh bindings at pos */
    nscope = 0;
    for (i = 0; i <= pos; i++) { scope_step(e, i); if (i < pos) scope_push(e, i); }
    match_at(r_lhs, e, pos);
    npbuf = 0;
    if (!ask_unbound(r_rhs)) return E_CANCEL;
    rl = inst(r_rhs, ibuf, 0);
    if (rl == 255) return E_FAIL;
    if (one) {
        if (pos + rl + (l - pos - sl) > ML) { err_msg = M1; return E_LONG; }
        memcpy(tmp, e, pos); memcpy(tmp + pos, ibuf, rl);
        memcpy(tmp + pos + rl, e + pos + sl, l - pos - sl);
        n = pos + rl + (l - pos - sl);
    } else {
        uint8_t cp[MAXOCC], nc, c, src = 0;
        memcpy(sbuf, e + pos, sl);
        nc = list_copies(e, sbuf, cp);
        n = 0;
        for (c = 0; c < nc; c++) {
            uint8_t gap = cp[c] - src;
            if (n + gap + rl > ML) { err_msg = M1; return E_LONG; }
            memcpy(tmp + n, e + src, gap); n += gap;
            memcpy(tmp + n, ibuf, rl); n += rl;
            src = cp[c] + sl;
        }
        if (n + (l - src) > ML) { err_msg = M1; return E_LONG; }
        memcpy(tmp + n, e + src, l - src); n += l - src;
    }
    return set_expr(e, tmp, n) ? E_OK : E_LONG;
}

/* ------------------------------------------------------------ simple tactics */
uint8_t t_rfl(void) BANKED {
    uint8_t *t = G()->t;
    if (t[0] == T_EQ && same(t + 1, t + 1 + tlen(t + 1))) { close_goal(); return E_OK; }
    err_msg = M6; return E_FAIL;
}
uint8_t t_trivial(void) BANKED {
    uint8_t *t = G()->t;
    if (t[0] == T_TRUE || (t[0] == T_EQ && same(t + 1, t + 1 + tlen(t + 1)))) { close_goal(); return E_OK; }
    err_msg = M7; return E_FAIL;
}
uint8_t t_xyzzy(void) BANKED { close_goal(); return E_OK; }

uint8_t t_exact(uint8_t ri) BANKED {
    Goal *g = G();
    if (!rule_load(ri)) return E_LONG;
    for (uint8_t k = 0; view(k); k++) {
        bind_reset();
        if (!match(concl, g->t)) continue;
        uint8_t ok = 1;
        for (uint8_t p = 0; p < k && ok; p++) {
            uint8_t found = 0;
            for (uint8_t h = 0; h < g->nh; h++) {
                bind_save();
                npb = 0; ntb = 0;
                if (match(prem[p], g->h[h].e)) { found = 1; break; }
                bind_restore();
            }
            if (!found) ok = 0;
        }
        if (ok) { close_goal(); return E_OK; }
    }
    err_msg = M8; return E_FAIL;
}

uint8_t t_apply(uint8_t ri, uint8_t loc) BANKED {
    Goal *g = G();
    uint8_t k, i, n;
    if (!rule_load(ri)) return E_LONG;
    npbuf = 0;
    if (loc == 0) {
        for (k = 0; view(k); k++) {
            bind_reset();
            if (!match(concl, g->t)) continue;
            for (i = 0; i < k; i++) if (!ask_unbound(prem[i])) return E_CANCEL;
            if (st.ng - 1 + k > MAXG) { err_msg = M3; return E_FULL; }
            /* build premises into goals */
            Goal *basep = GSCR; memcpy(basep, g, sizeof(Goal));
#define base (*basep)
            uint8_t built[4][ML]; uint8_t bln[4];
            for (i = 0; i < k; i++) {
                n = inst(prem[i], built[i], 0);
                if (n == 255) return E_FAIL;
                bln[i] = n;
            }
            close_goal();
            for (i = k; i > 0; i--) {
                /* insert at front */
                for (uint8_t j = st.ng; j > 0; j--) memcpy(&st.g[j], &st.g[j - 1], sizeof(Goal));
                st.ng++;
                memcpy(&st.g[0], &base, sizeof(Goal));
                set_expr(st.g[0].t, built[i - 1], bln[i - 1]);
            }
            return E_OK;
        }
        err_msg = M9; return E_FAIL;
    }
    /* apply at hypothesis */
    Hyp *h = &g->h[loc - 1];
    if (!view(1)) { err_msg = M10; return E_FAIL; }
    bind_reset();
    if (!match(prem[0], h->e)) { err_msg = M11; return E_FAIL; }
    const uint8_t *rest = (r_prop[0] == T_IMP) ? r_prop + 1 + tlen(r_prop + 1) : falsebuf;
    if (!ask_unbound(rest)) return E_CANCEL;
    n = inst(rest, tmp, 0);
    if (n == 255) return E_FAIL;
    set_expr(h->e, tmp, n);
    return E_OK;
}

#undef base
uint8_t t_intro(void) BANKED {
    Goal *g = G();
    uint8_t *t = g->t;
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
    if (t[0] == T_LE || t[0] == T_DVD) {
        uint8_t a = tlen(t + 1), b = tlen(t + 1 + a);
        if (2 + a + b + tl > ML) { err_msg = M1; return E_LONG; }
        tmp[0] = T_EQ; memcpy(tmp + 1, t + 1 + a, b);
        n = 1 + b; tmp[n++] = t[0] == T_LE ? T_ADD : T_MUL; memcpy(tmp + n, t + 1, a); n += a;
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
    Goal *g1 = &st.g[1];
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
    Hyp *h0 = &st.g[0].h[st.g[0].nh], *h1 = &st.g[1].h[st.g[1].nh];
    fresh_hyp(&st.g[0], "h", h0->name, 0);
    memcpy(h1->name, h0->name, 4);
    set_expr(h0->e, p, l);
    tmp[0] = T_IMP; memcpy(tmp + 1, p, l); tmp[l + 1] = T_FALSE;
    set_expr(h1->e, tmp, l + 2);
    st.g[0].nh++; st.g[1].nh++;
    return E_OK;
}

uint8_t t_have_lemma(uint8_t ri) BANKED {
    Goal *g = G();
    uint8_t nv, k, n;
    if (g->nh >= MAXH) { err_msg = M12; return E_FULL; }
    if (!rule_load(ri)) return E_LONG;
    bind_reset(); npbuf = 0;
    nv = rule_is_lemma[ri] ? lemmas[rule_idx[ri]].nvars : r_nall;
    for (k = 0; k < nv; k++) {
        uint8_t meta = rule_is_lemma[ri] ? 'A' + k : 'Z' - k;
        uint8_t m1[1]; m1[0] = meta;
        if (!ask_unbound(m1)) return E_CANCEL;
    }
    n = inst(r_prop, tmp, 0);
    if (n == 255) return E_FAIL;
    Hyp *h = &g->h[g->nh];
    fresh_hyp(g, "h", h->name, 0);
    set_expr(h->e, tmp, n);
    g->nh++;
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
    Goal *oldp = GSCR; memcpy(oldp, g, sizeof(Goal));
#define old (*oldp)
    if (!insert_goal_after_first()) return E_FULL;
    Goal *b = &st.g[0], *s = &st.g[1];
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
    close_goal(); memcpy(&st.g[0], &old, sizeof(Goal));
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
    if (n + 7 > ML) { err_msg = M1; return E_LONG; }
    {
        Hyp *h = &g->h[g->nh];
        uint8_t *e = h->e;
        e[0] = T_ALL; e[1] = bv; e[2] = T_IMP; e[3] = T_LE; e[4] = T_SUCC; e[5] = bv; e[6] = v;
        memcpy(e + 7, mbuf, n); if (n + 7 < ML) e[n + 7] = 0;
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
        Goal *a = &st.g[0], *b = &st.g[1];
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
        uint8_t *p0 = st.g[0].h[target].e, *p1 = st.g[1].h[target].e;
        memcpy(tmp, p + 1, a); set_expr(p0, tmp, a);
        memcpy(tmp, p + 1 + a, l - 1 - a); set_expr(p1, tmp, l - 1 - a);
        return E_OK;
    }
    if (p[0] == T_LE || p[0] == T_DVD) {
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

/* ------------------------------------------------------------ decide / simp / tauto */
static uint16_t cval(const uint8_t *t) {
    uint8_t x = *t;
    uint16_t u, w; uint32_t r;
    if (x == T_ZERO) return 0;
    if (ISNUM(x)) return x - NUM0;
    if (x == T_SUCC) { u = cval(t + 1); return u == 0xFFFF ? u : u + 1; }
    if (x == T_PRED) { u = cval(t + 1); return u == 0xFFFF ? u : (u ? u - 1 : 0); }
    if (x == T_ADD || x == T_MUL || x == T_POW) {
        u = cval(t + 1); w = cval(t + 1 + tlen(t + 1));
        if (u == 0xFFFF || w == 0xFFFF) return 0xFFFF;
        if (x == T_ADD) r = (uint32_t)u + w;
        else if (x == T_MUL) r = (uint32_t)u * w;
        else { r = 1; while (w-- && r <= 60000) r *= u; }
        return r > 60000 ? 60000 : (uint16_t)r;
    }
    return 0xFFFF;
}

uint8_t t_decide(void) BANKED {
    uint8_t *t = G()->t;
    if (t[0] == T_EQ || t[0] == T_NE || t[0] == T_LE) {
        uint16_t a = cval(t + 1), b = cval(t + 1 + tlen(t + 1));
        if (a != 0xFFFF && b != 0xFFFF) {
            uint8_t ok = t[0] == T_EQ ? a == b : t[0] == T_NE ? a != b : a <= b;
            if (ok) { close_goal(); return E_OK; }
            err_msg = M20; return E_FAIL;
        }
    }
    err_msg = M21; return E_FAIL;
}

static const uint8_t *sm[2][12];
static uint8_t nsm[2];
static void summands(const uint8_t *e, uint8_t side) {
    if (*e == T_ADD) { summands(e + 1, side); summands(e + 1 + tlen(e + 1), side); }
    else if (nsm[side] < 12) sm[side][nsm[side]++] = e;
}
uint8_t t_simp(void) BANKED {
    uint8_t *t = G()->t;
    if (t[0] == T_EQ) {
        uint8_t used[12], i, j;
        nsm[0] = nsm[1] = 0;
        summands(t + 1, 0); summands(t + 1 + tlen(t + 1), 1);
        if (nsm[0] == nsm[1]) {
            memset(used, 0, 12);
            for (i = 0; i < nsm[0]; i++) {
                for (j = 0; j < nsm[1]; j++) if (!used[j] && same(sm[0][i], sm[1][j])) { used[j] = 1; break; }
                if (j == nsm[1]) break;
            }
            if (i == nsm[0]) { close_goal(); return E_OK; }
        }
    }
    err_msg = M22; return E_FAIL;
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
}
static int8_t atom_id(const uint8_t *p) {
    uint8_t cbuf[ML + 2];
    canon(p, cbuf);
    for (uint8_t i = 0; i < nat; i++) if (same(atoms[i], cbuf)) return i;
    return -1;
}
static uint8_t collect(const uint8_t *p);
static uint8_t ev(const uint8_t *p);
/* separate functions so that only frames that meet a 'prime' carry the unfolding buffer */
static uint8_t collect_prime(const uint8_t *p) { uint8_t ub[ML + 8]; return unfold_prime(p, ub, ML + 8) && collect(ub); }
static uint8_t ev_prime(const uint8_t *p) { uint8_t ub[ML + 8]; unfold_prime(p, ub, ML + 8); return ev(ub); }
static uint8_t collect(const uint8_t *p) {
    uint8_t t = p[0];
    if (t == T_IMP || t == T_OR || t == T_AND) return collect(p + 1) && collect(p + 1 + tlen(p + 1));
    if (t == T_PRIME) return collect_prime(p);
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
    if (t == T_PRIME) return ev_prime(p);
    {
        int8_t id = atom_id(p);
        uint8_t v = (aval >> id) & 1;
        return t == T_NE ? !v : v;
    }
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
                uint16_t x = cval(a + 1), y = cval(a + 1 + l);
                if (x != 0xFFFF && y != 0xFFFF) forced[i] = (x == y);
            }
        } else if (a[0] == T_LE) {
            uint8_t l = tlen(a + 1);
            uint16_t x = cval(a + 1), y = cval(a + 1 + l);
            if (x != 0xFFFF && y != 0xFFFF) forced[i] = (x <= y);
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
