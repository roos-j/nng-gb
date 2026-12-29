#pragma bank 10
/* Lean-faithful term elaboration and the term-taking tactics (mirrors lean.py). */
#include <gb/gb.h>
#include <string.h>
#include "engine.h"
#include "data.h"
#include "elab.h"
#include "msgs.h"

__at (0xA900) ElabState es_work;
#define ES (&es_work)

static uint8_t lenient;
#define BIT(m) (1UL << (m))
#define MV(t) ((t) - 'A')
#define ISBV(t) (ISVAR(t) || ((t) >= BTOK && (t) < BTOK + 5))
#define ISBIND(p) ((p) == T_EX || (p) == T_ALL)

/* ------------------------------------------------------------ metavariables */
static void m_reset(void) {
    memset(ES->msub, 255, 26); ES->mptr = 0; ES->mnext = 0; ES->natmask = 0; ES->nholes = 0; ES->tsp = 0;
}
static uint8_t fresh(void) {
    if (ES->mnext >= 26) { err_msg = M_TOOMANY; return 0; }
    return 'A' + ES->mnext++;
}
static uint8_t fresh_nat(void) {
    uint8_t m = fresh();
    if (m) ES->natmask |= BIT(MV(m));
    return m;
}
static const uint8_t *mval(uint8_t m) { uint8_t o = ES->msub[MV(m)]; return o == 255 ? 0 : ES->mpool + o; }

/* instantiate e into out[n..]; returns new n, 255 on overflow */
static uint8_t inst(const uint8_t *e, uint8_t *out, uint8_t n) {
    uint8_t l = tlen(e), i;
    for (i = 0; i < l; i++) {
        uint8_t t = e[i];
        const uint8_t *v;
        if (ISMETA(t) && (v = mval(t))) { n = inst(v, out, n); if (n == 255) return 255; }
        else { if (n >= ML + 6) return 255; out[n++] = t; }
    }
    return n;
}
/* does w occur in e once its metavariables are filled in? */
static uint8_t deep_has(const uint8_t *e, uint8_t w) {
    uint8_t l = tlen(e), i;
    const uint8_t *v;
    for (i = 0; i < l; i++) if (e[i] == w || (ISMETA(e[i]) && (v = mval(e[i])) && deep_has(v, w))) return 1;
    return 0;
}
static uint8_t in_pool(uint8_t w) { const uint8_t *p = ES->mpool; for (uint8_t k = ES->mptr; k; k--) if (*p++ == w) return 1; return 0; }
/* a quantifier must not capture a variable of a value that is filled in below it: it gets another letter */
static void apart(uint8_t *e) {
    uint8_t l = tlen(e), i, j, w, c, end;
    const uint8_t *v;
    if (!ES->mptr) return;
    for (i = 0; i < l; i++) {
        if (!ISBIND(e[i])) continue;
        w = e[++i];
        if (!ISVAR(w) || !in_pool(w)) continue;           /* (a theorem's own quantifiers never do) */
        i--; end = i + tlen(e + i);
        for (j = i + 2; j < end; j++) if (ISMETA(e[j]) && (v = mval(e[j])) && deep_has(v, w)) break;
        if (j == end) continue;
        for (c = 'a'; c < 'z'; c++) {
            for (j = 0; j < l && e[j] != c; j++) ;
            if (j == l && !in_pool(c)) break;
        }
        for (j = i + 1; j < end; j++) if (e[j] == w) e[j] = c;
    }
}
/* (e may get other letters for its quantifiers) */
static uint8_t inst_to(const uint8_t *e, uint8_t *out) {
    uint8_t n;
    apart((uint8_t *)e);
    n = inst(e, out, 0);
    if (n == 255 || n > ML) { err_msg = M_LONG; return 0; }
    return 1;
}
/* instantiate in place (through w[0]) */
static uint8_t inst_self(uint8_t *e) {
    if (!inst_to(e, ES->w[0])) return 0;
    memcpy(e, ES->w[0], tlen(ES->w[0]));
    return 1;
}
static uint8_t has_meta(const uint8_t *e) {
    uint8_t l = tlen(e);
    for (uint8_t i = 0; i < l; i++) if (ISMETA(e[i])) return 1;
    return 0;
}
static uint8_t occurs_tok(const uint8_t *e, uint8_t t) {
    uint8_t l = tlen(e);
    for (uint8_t i = 0; i < l; i++) if (e[i] == t) return 1;
    return 0;
}
/* instantiated e must be closed */
static uint8_t closed_ok(const uint8_t *e) {
    if (!inst_to(e, ES->w[1])) return 0;
    if (has_meta(ES->w[1])) { err_msg = M_PLACE; return 0; }
    return 1;
}

static uint8_t *talloc(uint8_t n) {
    uint8_t *p;
    if ((uint16_t)ES->tsp + n > sizeof(ES->tstack)) return 0;
    p = ES->tstack + ES->tsp; ES->tsp += n; return p;
}

/* one definitional unfolding step of the head of e, or 0 */
static const uint8_t *unfold(const uint8_t *e) {
    uint8_t t = e[0], *o;
    if (ISNUM(t)) {
        if (!(o = talloc(3))) return 0;
        o[0] = T_SUCC; num_put(o + 1, num_val(e) - 1); return o;
    }
    if (t == T_NE) {
        uint8_t l = tlen(e);
        if (!(o = talloc(l + 2))) return 0;
        o[0] = T_IMP; memcpy(o + 1, e, l); o[1] = T_EQ; o[l + 1] = T_FALSE; return o;
    }
    if (t == T_LE) {
        uint8_t a = tlen(e + 1), b = tlen(e + 1 + a), bv = 'c', n = 0;
        while (occurs_tok(e + 1, bv) || occurs_tok(e + 1 + a, bv)) bv++;
        if (!(o = talloc(a + b + 6))) return 0;
        o[n++] = T_EX; o[n++] = bv; o[n++] = T_EQ;
        memcpy(o + n, e + 1 + a, b); n += b; o[n++] = T_ADD; memcpy(o + n, e + 1, a); n += a; o[n++] = bv;
        return o;
    }
    if (t == T_LT) {
        uint8_t l = tlen(e);
        if (!(o = talloc(l + 1))) return 0;
        o[0] = T_LE; o[1] = T_SUCC; memcpy(o + 2, e + 1, l - 1); return o;
    }
    if (t == T_DVD) {
        uint8_t a = tlen(e + 1), b = tlen(e + 1 + a), bv = 'c', n = 0;
        while (occurs_tok(e + 1, bv) || occurs_tok(e + 1 + a, bv)) bv++;
        if (!(o = talloc(a + b + 6))) return 0;
        o[n++] = T_EX; o[n++] = bv; o[n++] = T_EQ;
        memcpy(o + n, e + 1 + a, b); n += b; o[n++] = T_MUL; memcpy(o + n, e + 1, a); n += a; o[n++] = bv;
        return o;
    }
    if (t == T_PRIME) {
        /* prime p := 2 ≤ p ∧ ∀ a, a ∣ p → a = 1 ∨ a = p */
        const uint8_t *p = e + 1;
        uint8_t l = tlen(p), bv = 'a', n = 0;
        while (occurs_tok(p, bv)) bv++;
        if (!(o = talloc(13 + 3 * l))) return 0;
        o[n++] = T_AND; o[n++] = T_LE; o[n++] = NUM0 + 2; memcpy(o + n, p, l); n += l;
        o[n++] = T_ALL; o[n++] = bv; o[n++] = T_IMP; o[n++] = T_DVD; o[n++] = bv; memcpy(o + n, p, l); n += l;
        o[n++] = T_OR; o[n++] = T_EQ; o[n++] = bv; o[n++] = NUM0 + 1; o[n++] = T_EQ; o[n++] = bv; memcpy(o + n, p, l);
        return o;
    }
    if (t == T_PRED) {
        uint8_t x = e[1];
        if (x == T_SUCC) return e + 2;
        if (!(o = talloc(2))) return 0;
        if (ISNUM(x)) { num_put(o, num_val(e + 1) - 1); return o; }
        if (x == T_ZERO) { o[0] = (uint8_t)(NUM0 + 7); return o; }
        return 0;
    }
    if (t == T_ISZERO) {
        uint8_t x = e[1];
        if (!(o = talloc(1))) return 0;
        if (x == T_ZERO) { o[0] = T_TRUE; return o; }
        if (x == T_SUCC || ISNUM(x)) { o[0] = T_FALSE; return o; }
    }
    return 0;
}

/* ------------------------------------------------------------ unification */
/* A value filled in for a metavariable comes from outside of all quantifiers: while U looks at one, the letters of that
   side are free ones, whatever the quantifiers around it are called. */
static uint8_t outA, outB;
static uint8_t bound_in(uint8_t v, const uint8_t *env) {
    if (env == ES->envA ? outA : outB) return 0;
    for (uint8_t k = ES->nenv; k; k--) if (env[k - 1] == v) return k;       /* the innermost one counts */
    return 0;
}
static uint8_t assign(uint8_t m, const uint8_t *val, const uint8_t *env) {
    uint8_t *buf = ES->buf, n, i;
    n = inst(val, buf, 0);
    if (n == 255 || n > ML) return 0;
    for (i = 0; i < n; i++) {
        if (buf[i] == m) return 0;                                  /* occurs check */
        if (ISBV(buf[i]) && bound_in(buf[i], env)) return 0;       /* would capture a bound variable */
    }
    if (!is_term_head(buf[0])) return 0;
    if ((uint16_t)ES->mptr + n > sizeof(ES->mpool)) return 0;
    memcpy(ES->mpool + ES->mptr, buf, n);
    ES->msub[MV(m)] = ES->mptr; ES->mptr += n;
    return 1;
}
static uint8_t U(const uint8_t *a, const uint8_t *b, uint8_t unf) {
    const uint8_t *v;
    uint8_t ta, tb, k, r;
    if (ISMETA(*a) && (v = mval(*a))) { k = outA; outA = 1; r = U(v, b, unf); outA = k; return r; }
    if (ISMETA(*b) && (v = mval(*b))) { k = outB; outB = 1; r = U(a, v, unf); outB = k; return r; }
    ta = *a; tb = *b;
    if (ISMETA(ta) || ISMETA(tb)) {
        if (ta == tb) return 1;
        if (ISMETA(ta)) return assign(ta, b, ES->envB);
        return assign(tb, a, ES->envA);
    }
    if (ISNUM(ta) && ISNUM(tb)) return ta == tb && (ta < NUMB || a[1] == b[1]);          /* (not by counting down) */
    if (ISBV(ta) && ISBV(tb)) {
        uint8_t ia = bound_in(ta, ES->envA), ib = bound_in(tb, ES->envB);
        if (ia || ib) return ia && ia == ib;
        return ta == tb;
    }
    if (ta == tb && !ISVAR(ta)) {
        if (ISBIND(ta)) {
            if (ES->nenv >= 8) return 0;
            ES->envA[ES->nenv] = a[1]; ES->envB[ES->nenv] = b[1]; ES->nenv++;
            r = U(a + 2, b + 2, unf);
            ES->nenv--;
            return r;
        }
        k = arity(ta); a++; b++;
        while (k--) {
            if (!U(a, b, unf)) return 0;
            a += tlen(a); b += tlen(b);
        }
        return 1;
    }
    if (!unf) return 0;
    {
        uint8_t sp = ES->tsp;
        const uint8_t *u = unfold(a);
        if (u && U(u, b, unf)) return 1;
        ES->tsp = sp;
        u = unfold(b);
        if (u && U(a, u, unf)) return 1;
        ES->tsp = sp;
    }
    return 0;
}
static uint8_t unify(const uint8_t *a, const uint8_t *b, uint8_t unf) {
    uint8_t s_p = ES->mptr, s_n = ES->mnext, s_t = ES->tsp;
    memcpy(ES->sm, ES->msub, 26);
    ES->nenv = 0; outA = outB = 0;
    if (U(a, b, unf)) { ES->tsp = s_t; return 1; }
    memcpy(ES->msub, ES->sm, 26); ES->mptr = s_p; ES->mnext = s_n; ES->tsp = s_t;
    return 0;
}

/* ------------------------------------------------------------ types */
static void bsub(uint8_t *e, uint8_t v, uint8_t m) {
    uint8_t l = tlen(e);
    for (uint8_t i = 0; i < l; i++) {
        if (ISBIND(e[i]) && e[i + 1] == v) { i += tlen(e + i) - 1; continue; }      /* the same letter again, further in */
        if (e[i] == v) e[i] = m;
    }
}
static void lemma_type(uint8_t li, uint8_t *out) {
    const Lemma *L = &lemmas[li];
    uint8_t n = 0, k, l = tlen(L->stmt);
    for (k = 0; k < L->nvars; k++) { out[n++] = T_ALL; out[n++] = BTOK + k; }
    for (k = 0; k < l; k++) {
        uint8_t t = L->stmt[k];
        out[n++] = (ISMETA(t) && t - 'A' < L->nvars) ? BTOK + (t - 'A') : t;
    }
}
/* binder view of ty: 1 = ∀ nat, 2 = premise (copied to prem, rest of type to rest), 0 = none */
static uint8_t peel(const uint8_t *ty, uint8_t *prem, uint8_t *rest) {
    uint8_t l = tlen(ty);
    if (ty[0] == T_ALL) return 1;
    if (ty[0] == T_IMP) {
        uint8_t a = tlen(ty + 1);
        memcpy(prem, ty + 1, a);
        memcpy(rest, ty + 1 + a, l - 1 - a);
        return 2;
    }
    if (ty[0] == T_NE) {
        memcpy(prem, ty, l); prem[0] = T_EQ;
        rest[0] = T_FALSE;
        return 2;
    }
    return 0;
}
static void past_nat(uint8_t *ty, uint8_t m) {
    uint8_t v = ty[1], l = tlen(ty);
    memmove(ty, ty + 2, l - 2);
    bsub(ty, v, m);
}

/* elaborate node at depth d, applying at most `upto` args; type left in tb[d] */
static uint8_t elab_node(uint8_t node, uint8_t d, uint8_t upto) {
    TNode *t = &TT->tn[node];
    uint8_t *ty, *prem, *rest, i, k;
    if (d >= 4) { err_msg = M_LONG; return 0; }
    ty = ES->tb[d]; prem = ES->pcopy[d]; rest = ES->rest[d];
    if (t->kind == TK_HYP) { uint8_t *h = st.g[0].h[t->ref].e; memcpy(ty, h, tlen(h)); }
    else if (t->kind == TK_LEM) lemma_type(t->ref, ty);
    else { err_msg = M_PLACE; return 0; }
    for (i = 0; i < t->nargs && i < upto; i++) {
        TNode *a = &TT->tn[t->arg[i]];
        if (!inst_self(ty)) return 0;
        k = peel(ty, prem, rest);
        if (k == 0) { err_msg = M_FUNEXP; return 0; }
        if (k == 1) {
            uint8_t m = fresh_nat(); if (!m) return 0;
            past_nat(ty, m);
            if (a->kind == TK_NAT) {
                uint8_t *src = TT->numpool + a->ref, l = tlen(src), j;
                for (j = 0; j < l; j++) {
                    if (src[j] == HOLE_TOK) { uint8_t h = fresh_nat(); if (!h) return 0; prem[j] = h; }
                    else prem[j] = src[j];
                }
                ES->nenv = 0; outA = outB = 0;
                if (!assign(m, prem, ES->envA)) { err_msg = M_LONG; return 0; }
            } else if (a->kind != TK_HOLE && !lenient) { err_msg = M_APPMIS; return 0; }
        } else {
            memcpy(ty, rest, tlen(rest));
            if (a->kind == TK_HOLE) {
                if (ES->nholes >= 4) { err_msg = M_TOOMANY; return 0; }
                memcpy(ES->holes[ES->nholes++], prem, tlen(prem));
            } else if (a->kind == TK_NAT) { err_msg = M_APPMIS; return 0; }
            else {
                if (!elab_node(t->arg[i], d + 1, 255)) { if (!lenient) return 0; }
                else if (!unify(prem, ES->tb[d + 1], 1) && !lenient) { err_msg = M_APPMIS; return 0; }
            }
        }
    }
    return inst_self(ty);
}

static uint8_t nat_unassigned(void) {
    for (uint8_t m = 0; m < 26; m++) if ((ES->natmask & BIT(m)) && ES->msub[m] == 255) return 1;
    return 0;
}
static uint8_t holes_closed(void) {
    for (uint8_t i = 0; i < ES->nholes; i++) if (!closed_ok(ES->holes[i])) return 0;
    return 1;
}

/* ------------------------------------------------------------ goal helpers */
#define G (&st.g[0])
static uint8_t add_goal_at(uint8_t pos, const uint8_t *target) {
    uint8_t l;
    Goal *q;
    if (st.ng >= MAXG) { err_msg = M_TOOMANYG; return 0; }
    for (uint8_t i = st.ng; i > pos; i--) { Goal *f = i > 1 ? WG(i - 1) : &st.g[0]; memcpy(WG(i), f, GOAL_LEN(f)); }
    q = pos ? WG(pos) : &st.g[0];
    memcpy(q, &ES->base, GOAL_LEN(&ES->base));
    l = tlen(target); memcpy(q->t, target, l); if (l < ML) q->t[l] = 0;
    st.ng++;
    return 1;
}
/* a theorem's own quantifiers (BTOK) that are left over get ordinary letters: the ones they are shown with, if free */
static void unbtok(uint8_t *e, uint8_t l) {
    uint8_t t, c, i;
    for (t = BTOK; t < BTOK + 5; t++) {
        if (!occurs_tok(e, t)) continue;
        for (c = 'a' + (t - BTOK); occurs_tok(e, c); c = c == 'z' ? 'a' : c + 1) ;
        for (i = 0; i < l; i++) if (e[i] == t) e[i] = c;
    }
}
/* write instantiated, closed src into dst */
static uint8_t set_e(uint8_t *dst, const uint8_t *src) {
    uint8_t n;
    if (!closed_ok(src)) return 0;
    n = tlen(ES->w[1]);
    unbtok(ES->w[1], n);
    memcpy(dst, ES->w[1], n); if (n < ML) dst[n] = 0;
    return 1;
}
/* new goals: holes first, then the list in lst[0..n) */
static uint8_t push_goals(uint8_t pos, uint8_t n) {
    uint8_t i;
    if (st.ng + ES->nholes + n > MAXG) { err_msg = M_TOOMANYG; return 0; }
    for (i = 0; i < ES->nholes; i++) { if (!set_e(ES->tmp, ES->holes[i]) || !add_goal_at(pos++, ES->tmp)) return 0; }
    for (i = 0; i < n; i++) { if (!set_e(ES->tmp, ES->lst[i]) || !add_goal_at(pos++, ES->tmp)) return 0; }
    return 1;
}

/* ------------------------------------------------------------ tactics */
static uint8_t do_exact(void) {
    if (!elab_node(0, 0, 255)) return E_FAIL;
    if (ES->nholes) { err_msg = M_PLACE; return E_FAIL; }
    if (!unify(ES->tb[0], G->t, 1)) { err_msg = M_TYPEMIS; return E_FAIL; }
    if (nat_unassigned()) { err_msg = M_PLACE; return E_FAIL; }
    close_goal();
    return E_OK;
}

static uint8_t do_have(void) {
    Goal *g = G;
    Hyp *h;
    char nm[4];
    if (g->nh >= MAXH) { err_msg = M_TOOMANYH; return E_FULL; }
    if (!elab_node(0, 0, 255)) return E_FAIL;
    if (ES->nholes || nat_unassigned()) { err_msg = M_PLACE; return E_FAIL; }
    h = &g->h[g->nh];
    if (!set_e(h->e, ES->tb[0])) return E_FAIL;
    new_name(nm);
    memcpy(h->name, nm, 4);
    g->nh++;
    return E_OK;
}

/* a hypothesis with inputs takes the place of the hypothesis */
static uint8_t do_specialize(void) {
    if (!TT->tn[0].nargs) { err_msg = M_PLACE; return E_FAIL; }
    if (!elab_node(0, 0, 255)) return E_FAIL;
    if (ES->nholes || nat_unassigned()) { err_msg = M_PLACE; return E_FAIL; }
    return set_e(G->h[TT->tn[0].ref].e, ES->tb[0]) ? E_OK : E_FAIL;
}
/* apply ... at h (Mathlib): introduce binders until a premise unifies with h */
static uint8_t do_apply_at(uint8_t loc) {
    uint8_t *ty = ES->tb[0], *prem = ES->pcopy[0], *rest = ES->rest[0], *h, k, ne = 0, i;
    if (!elab_node(0, 0, 255)) return E_FAIL;
    h = G->h[loc - 1].e;
    while (1) {
        if (!inst_self(ty)) return E_FAIL;
        k = peel(ty, prem, rest);
        if (!k) { err_msg = M_NOARG; return E_FAIL; }
        if (k == 1) { uint8_t m = fresh_nat(); if (!m) return E_FAIL; past_nat(ty, m); continue; }
        memcpy(ty, rest, tlen(rest));
        if (unify(prem, h, 1)) break;
        if (ne >= 3) { err_msg = M_TOOMANYG; return E_FAIL; }
        memcpy(ES->lst[ne++], prem, tlen(prem));
    }
    if (!holes_closed()) return E_FAIL;
    for (i = 0; i < ne; i++) if (!closed_ok(ES->lst[i])) return E_FAIL;
    if (!closed_ok(ty)) return E_FAIL;
    memcpy(&ES->base, G, sizeof(Goal));
    if (!set_e(ES->base.h[loc - 1].e, ty)) return E_FAIL;
    if (st.ng + ES->nholes + ne > MAXG) { err_msg = M_TOOMANYG; return E_FULL; }
    memcpy(ES->tmp, G->h[loc - 1].e, ML);
    memcpy(G, &ES->base, sizeof(Goal));
    memcpy(ES->base.h[loc - 1].e, ES->tmp, ML);       /* the side goals keep h as it was: the new one rests on them */
    if (!push_goals(1, ne)) return E_FAIL;
    return E_OK;
}

/* count binders of a type */
static uint8_t nbinders(const uint8_t *ty0) {
    uint8_t *tmp = ES->tmp, *prem = ES->pcopy[1], *rest = ES->rest[1], k, n = 0;
    memcpy(tmp, ty0, tlen(ty0));
    while ((k = peel(tmp, prem, rest))) {
        if (k == 1) { memmove(tmp, tmp + 2, tlen(tmp) - 2); }
        else memcpy(tmp, rest, tlen(rest));
        n++;
    }
    return n;
}

static uint8_t do_apply(void) {
    uint8_t *ty0 = ES->ty0, *ty = ES->tb[1], *prem = ES->pcopy[0], *rest = ES->rest[0];
    uint8_t nb, tc, i, j, k, np, s_p, s_n, s_h;
    uint32_t s_nat;
    if (!elab_node(0, 0, 255)) return E_FAIL;
    memcpy(ty0, ES->tb[0], tlen(ES->tb[0]));
    memcpy(&ES->base, G, sizeof(Goal));
    nb = nbinders(ty0);
    tc = nbinders(G->t);              /* (all of them: the goal may be word for word what the theorem says) */
    memcpy(ES->sm2, ES->msub, 26); s_p = ES->mptr; s_n = ES->mnext; s_h = ES->nholes; s_nat = ES->natmask;
    for (i = nb > tc ? nb - tc : 0; i <= nb; i++) {
        memcpy(ES->msub, ES->sm2, 26); ES->mptr = s_p; ES->mnext = s_n; ES->nholes = s_h; ES->natmask = s_nat;
        memcpy(ty, ty0, tlen(ty0));
        np = 0;
        for (j = 0; j < i; j++) {
            if (!inst_self(ty)) return E_FAIL;
            k = peel(ty, prem, rest);
            if (k == 1) { uint8_t m = fresh_nat(); if (!m) return E_FAIL; past_nat(ty, m); }
            else {
                if (np >= 3) break;
                memcpy(ES->lst[np++], prem, tlen(prem));
                memcpy(ty, rest, tlen(rest));
            }
        }
        if (j < i) continue;
        if (!unify(ty, G->t, 1)) continue;
        if (!holes_closed()) return E_FAIL;
        for (j = 0; j < np; j++) if (!closed_ok(ES->lst[j])) return E_FAIL;
        if (st.ng - 1 + ES->nholes + np > MAXG) { err_msg = M_TOOMANYG; return E_FULL; }
        close_goal();
        if (!push_goals(0, np)) return E_FAIL;
        return E_OK;
    }
    err_msg = M_APPLYF; return E_FAIL;
}

/* rw / nth_rewrite (nth = 0 for rw): Lean kabstract semantics */
static uint8_t do_rw(uint8_t rev, uint8_t loc, uint8_t nth) {
    Goal *g = G;
    uint8_t *ty = ES->tb[0], *prem = ES->pcopy[0], *rest = ES->rest[0];
    uint8_t *lhs = ES->lhs, *rhs = ES->rhs, *li = ES->li, *ri = ES->ri, *out = ES->out;
    uint8_t k, ns = 0, a, b, *e, l, i, cnt = 0, pos = 255, ll, rl, n = 0, q;
    uint8_t sv[8], se[8], nsc = 0, s_m[26], s_p, s_n;
    if (!elab_node(0, 0, 255)) return E_FAIL;
    while (1) {
        if (!inst_self(ty)) return E_FAIL;
        k = peel(ty, prem, rest);
        if (!k) break;
        if (k == 1) { uint8_t m = fresh_nat(); if (!m) return E_FAIL; past_nat(ty, m); continue; }
        if (ns >= 3) { err_msg = M_TOOMANYG; return E_FAIL; }
        memcpy(ES->lst[ns++], prem, tlen(prem));
        memcpy(ty, rest, tlen(rest));
    }
    if (ty[0] != T_EQ) { err_msg = M_EQEXP; return E_FAIL; }
    a = tlen(ty + 1); b = tlen(ty + 1 + a);
    if (rev) { memcpy(lhs, ty + 1 + a, b); memcpy(rhs, ty + 1, a); }
    else { memcpy(lhs, ty + 1, a); memcpy(rhs, ty + 1 + a, b); }
    if (ISMETA(lhs[0])) { err_msg = M_MOTIVE; return E_FAIL; }
    e = loc ? g->h[loc - 1].e : g->t; l = tlen(e);
    /* find the first (or nth) instance, pre-order, skipping terms with bound variables */
    for (i = 0; i < l; i++) {
        while (nsc && i >= se[nsc - 1]) nsc--;
        if (!(i > 0 && ISBIND(e[i - 1])) && e[i] == lhs[0]) {
            uint8_t sl = tlen(e + i), j, cap = 0;
            for (j = 0; j < sl && !cap; j++) for (q = 0; q < nsc; q++) if (e[i + j] == sv[q]) cap = 1;
            if (!cap) {
                memcpy(s_m, ES->msub, 26); s_p = ES->mptr; s_n = ES->mnext;
                if (unify(lhs, e + i, 0)) {
                    cnt++;
                    if (!nth || cnt == nth) { pos = i; break; }
                    memcpy(ES->msub, s_m, 26); ES->mptr = s_p; ES->mnext = s_n;
                }
            }
        }
        if (ISBIND(e[i]) && nsc < 8) { sv[nsc] = e[i + 1]; se[nsc] = i + tlen(e + i); nsc++; }
    }
    if (pos == 255) { err_msg = M_NOINST; return E_FAIL; }
    if (!inst_to(lhs, li) || !inst_to(rhs, ri)) return E_FAIL;
    if (has_meta(ri)) { err_msg = M_PLACE; return E_FAIL; }
    if (!holes_closed()) return E_FAIL;
    for (q = 0; q < ns; q++) if (!closed_ok(ES->lst[q])) return E_FAIL;
    ll = tlen(li); rl = tlen(ri);
    avoid_capture(e, li, ll, ri, rl);
    if (nth) {
        uint8_t sl = tlen(e + pos);
        if ((uint16_t)pos + rl + (l - pos - sl) > ML) { err_msg = M_LONG; return E_LONG; }
        memcpy(out, e, pos); n = pos; memcpy(out + n, ri, rl); n += rl;
        memcpy(out + n, e + pos + sl, l - pos - sl); n += l - pos - sl;
    } else {
        nsc = 0; i = 0;
        while (i < l) {
            uint8_t cap = 0;
            while (nsc && i >= se[nsc - 1]) nsc--;
            if (!(i > 0 && ISBIND(e[i - 1])) && tlen(e + i) == ll && memcmp(e + i, li, ll) == 0) {
                for (uint8_t j = 0; j < ll && !cap; j++) for (q = 0; q < nsc; q++) if (li[j] == sv[q]) cap = 1;
                if (!cap) {
                    if (n + rl > ML) { err_msg = M_LONG; return E_LONG; }
                    memcpy(out + n, ri, rl); n += rl; i += ll; continue;
                }
            }
            if (ISBIND(e[i]) && nsc < 8) { sv[nsc] = e[i + 1]; se[nsc] = i + tlen(e + i); nsc++; }
            if (n >= ML) { err_msg = M_LONG; return E_LONG; }
            out[n++] = e[i++];
        }
    }
    if (st.ng + ES->nholes + ns > MAXG) { err_msg = M_TOOMANYG; return E_FULL; }
    memcpy(&ES->base, g, sizeof(Goal));               /* (before the change, for the side goals) */
    memcpy(e, out, n); if (n < ML) e[n] = 0;
    if (!push_goals(1, ns)) return E_FAIL;
    return E_OK;
}

static uint16_t cv(const uint8_t *t) {
    uint8_t x = *t; uint16_t u, w; uint32_t r;
    if (x == T_ZERO) return 0;
    if (ISNUM(x)) return num_val(t);
    if (x == T_SUCC) { u = cv(t + 1); return u > 60000 ? 0xFFFF : u + 1; }
    if (x == T_FACT) {
        u = cv(t + 1); if (u == 0xFFFF) return u;
        for (r = 1; u > 1 && r <= 60000; u--) r *= u;
        return r > 60000 ? 0xFFFF : (uint16_t)r;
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
static uint8_t decide_close(void) {
    uint8_t *t = G->t;
    if (t[0] == T_EQ || t[0] == T_NE) {
        uint16_t a = cv(t + 1), b = cv(t + 1 + tlen(t + 1));
        if (a != 0xFFFF && b != 0xFFFF && ((a == b) == (t[0] == T_EQ))) { close_goal(); return 1; }
    }
    return 0;
}
static uint8_t do_trivial(void) {
    uint8_t *t = G->t;
    if (t[0] == T_TRUE) { close_goal(); return E_OK; }
    if (t[0] == T_EQ) { uint8_t a = tlen(t + 1); if (tlen(t + 1 + a) == a && memcmp(t + 1, t + 1 + a, a) == 0) { close_goal(); return E_OK; } }
    for (uint8_t i = 0; i < G->nh; i++) if (unify(G->h[i].e, t, 1)) { close_goal(); return E_OK; }
    if (decide_close()) return E_OK;
    err_msg = M_TRIVF; return E_FAIL;
}

/* ------------------------------------------------------------ banked entry points */
#ifdef __SDCC
typedef char es_fits[sizeof(ElabState) <= WG_ADDR - 0xA900 ? 1 : -1];
#endif
#define ENTER ENABLE_RAM; SWITCH_RAM(0); m_reset(); lenient = 0; err_msg = 0
#define LEAVE(x) { uint8_t r_ = (x); DISABLE_RAM; return r_; }

uint8_t x_exact(void) BANKED { ENTER; LEAVE(do_exact()); }
uint8_t x_have(void) BANKED { ENTER; LEAVE(do_have()); }
uint8_t x_specialize(void) BANKED { ENTER; LEAVE(do_specialize()); }
uint8_t x_apply(uint8_t loc) BANKED { ENTER; LEAVE(loc ? do_apply_at(loc) : do_apply()); }
uint8_t x_rw(uint8_t rev, uint8_t loc, uint8_t nth) BANKED { ENTER; LEAVE(do_rw(rev, loc, nth)); }
uint8_t x_trivial(void) BANKED { ENTER; LEAVE(do_trivial()); }
/* some hypothesis is the goal */
static uint8_t do_assumption(void) {
    for (uint8_t i = 0; i < G->nh; i++) if (unify(G->h[i].e, G->t, 1)) { close_goal(); return E_OK; }
    err_msg = M34; return E_FAIL;
}
uint8_t x_assumption(void) BANKED { ENTER; LEAVE(do_assumption()); }
/* the hypotheses clash: False; P and P -> False; a = b and a <> b; a <> a; 0 = succ n; a false equation of numbers */
static uint8_t clash(void) {
    uint8_t i, j, a;
    for (i = 0; i < G->nh; i++) {
        uint8_t *p = G->h[i].e, *q;
        if (p[0] == T_FALSE) return 1;
        if (p[0] == T_EQ || p[0] == T_NE) {
            uint16_t u, v;
            a = tlen(p + 1); q = p + 1 + a;
            u = cv(p + 1); v = cv(q);
            if (u != 0xFFFF && v != 0xFFFF && (u == v) != (p[0] == T_EQ)) return 1;
            if (p[0] == T_EQ) { if ((p[1] == T_ZERO && q[0] == T_SUCC) || (p[1] == T_SUCC && q[0] == T_ZERO)) return 1; continue; }
            if (tlen(q) == a && !memcmp(p + 1, q, a)) return 1;
            for (j = 0; j < G->nh; j++) if (G->h[j].e[0] == T_EQ && !memcmp(G->h[j].e + 1, p + 1, tlen(p) - 1)) return 1;
        }
        if (p[0] == T_IMP && p[1 + tlen(p + 1)] == T_FALSE)
            for (j = 0; j < G->nh; j++) if (j != i && unify(p + 1, G->h[j].e, 1)) return 1;
    }
    return 0;
}
static uint8_t do_contradiction(void) {
    if (clash()) { close_goal(); return E_OK; }
    err_msg = M35; return E_FAIL;
}
uint8_t x_contradiction(void) BANKED { ENTER; LEAVE(do_contradiction()); }

/* the original's own decide never fails (it does nothing then); here, as in plain Lean, it does */
uint8_t x_decide(void) BANKED {
    if (decide_close()) return E_OK;
    err_msg = M21; return E_FAIL;
}

/* Editor preview: the type of the whole term and of the slot `slot` of node `node`.
   kind: 1 number input, 2 proof input, 0 no more inputs. Returns 0 on error (err_msg). */
uint8_t elab_preview(uint8_t node, uint8_t slot, uint8_t *kind, uint8_t *slot_type, uint8_t *result) BANKED {
    uint8_t ok = 0, k;
    ENTER;
    *kind = 0; slot_type[0] = 0; result[0] = 0;
    if (elab_node(node, 0, 255)) {
        k = tlen(ES->tb[0]); memcpy(result, ES->tb[0], k); unbtok(result, k);      /* the letters are those the step will have */
        ok = 1;
    }
    m_reset(); lenient = 1;
    k = elab_node(node, 0, slot);
    lenient = 0;
    if (k) {
        k = peel(ES->tb[0], ES->pcopy[3], ES->rest[4]);
        *kind = k;
        if (k == 2) { k = tlen(ES->pcopy[3]); memcpy(slot_type, ES->pcopy[3], k); unbtok(slot_type, k); }
    } else ok = 0;
    DISABLE_RAM;
    return ok;
}
