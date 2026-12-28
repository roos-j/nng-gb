#pragma bank 56
/* simp, as in Lean: simp.py is its twin, and was compared with real Lean on thousands of random goals. It rewrites with the theorems the
   original marks with @[simp] (add_zero, zero_add) and those that are given, from the innermost parts outwards, everywhere (under
   quantifiers too), until nothing changes; and it knows the usual rules of logic. A theorem or hypothesis works as
       ... a = b   a becomes b (reversed: b becomes a)      ... P   P becomes True      ... a <> b, not P   the statement becomes False
       P and Q     both
   Bought simp packs mark more theorems (simpacks.h).
   Its premises must simplify to True. One that only swaps things (add_comm) is used where the result is smaller in Lean's order. */
#include <gb/gb.h>
#include <string.h>
#include "engine.h"
#include "data.h"
#include "msgs.h"
#include "simp.h"
#include "simpacks.h"

#define EL (ML + 8)
#define MAXR 40
#define NPOOL 1000
#define MAXSTEPS 300
#define DEPTHS 3
typedef struct { const uint8_t *pre, *l, *r; uint8_t npre, x, y, head; } Rule;    /* the premises, the left side, the right side (in the pool); the head of the left one. x, y: the first letters that change places */
typedef struct {
    Rule r[MAXR];
    uint8_t e[DEPTHS][EL];                  /* what is simplified: the statement, a premise of a rule, a premise for that */
    uint8_t c[DEPTHS][EL], co[EL];          /* 1: this part has been simplified already; the same for out */
    const uint8_t *b[DEPTHS][26];           /* what the capital letters of a rule stand for */
    uint8_t i[DEPTHS], n[DEPTHS], k[DEPTHS], p[DEPTHS];
    const uint8_t *q[DEPTHS];
    uint8_t out[EL], w[EL], pr[EL], old[EL];
    uint8_t pool[NPOOL];
} Simp;
__at (0xA900) Simp simp_work;               /* the workspace of elab.c, in cartridge RAM bank 0 */
#ifdef __SDCC
typedef char simp_fits[sizeof(Simp) <= WG_ADDR - 0xA900 ? 1 : -1];
#endif
#define S (&simp_work)
#define G (&st.g[0])

static uint8_t nr, on, bad;                 /* rules; length of out; the reason to give up (1 too long, 2 no end) */
static uint16_t np, steps;
extern uint8_t cur_level;

static uint8_t same(const uint8_t *a, const uint8_t *b) { uint8_t l = tlen(a); return tlen(b) == l && !memcmp(a, b, l); }
static uint8_t has(const uint8_t *e, uint8_t c) { uint8_t l = tlen(e); while (l--) if (*e++ == c) return 1; return 0; }
#define QUANT(t) ((t) == T_EX || (t) == T_ALL)

/* ------------------------------------------------------------ rules */
static void mk(uint8_t npre, uint8_t prl, uint8_t nb, const uint8_t *l, const uint8_t *r) {
    static const uint8_t f[1] = {T_FALSE}, t[1] = {T_TRUE};
    uint8_t *p = S->pool + np, ll = tlen(l), rl, i, c;
    Rule *R = &S->r[nr];
    if (r == 0) r = t; else if (r == S->pr) r = f;
    rl = tlen(r);
    if (nr >= MAXR || np + prl + ll + rl > NPOOL) { bad = 1; return; }
    for (i = 0; i < nb; i++) if (!has(l, 'Z' - i)) return;             /* something the left side does not determine: no rule */
    for (i = 0; i < rl; i++) if (ISMETA(r[i]) && !has(l, r[i])) return;
    for (i = 0; i < prl; i++) if (ISMETA(S->pr[i]) && !has(l, S->pr[i])) return;
    memcpy(p, S->pr, prl); memcpy(p + prl, l, ll); memcpy(p + prl + ll, r, rl);
    if (p[prl] == T_NE) p[prl] = T_EQ;
    R->pre = p; R->l = p + prl; R->r = p + prl + ll; R->npre = npre; R->x = 0; R->head = p[prl];
    if (ll == rl) {                          /* the same but for the letters, which only change places? */
        uint8_t m[26];
        memset(m, 0, 26);
        for (i = 0; i < ll; i++) {
            if (!ISMETA(l[i]) || !ISMETA(r[i])) { if (l[i] != r[i]) break; continue; }
            if (!m[l[i] - 'A']) { for (c = 0; c < 26; c++) if (m[c] == r[i]) break; if (c < 26) break; m[l[i] - 'A'] = r[i]; }
            else if (m[l[i] - 'A'] != r[i]) break;
        }
        if (i == ll) for (i = 0; i < ll; i++) if (l[i] != r[i]) { R->x = l[i]; R->y = r[i]; break; }
    }
    np += prl + ll + rl; nr++;
}
/* s: a statement with capital letters (it is changed) */
static void rules(uint8_t *s, uint8_t rev, uint8_t npre, uint8_t prl, uint8_t nb) {
    uint8_t a, i, l, v;
    while (1) {
        if (*s == T_ALL) {
            v = s[1]; s += 2; l = tlen(s);
            for (i = 0; i < l; i++) {
                if (QUANT(s[i]) && s[i + 1] == v) { i += tlen(s + i) - 1; continue; }
                if (s[i] == v) s[i] = 'Z' - nb;
            }
            nb++; continue;
        }
        if (*s != T_IMP) break;
        s++; a = tlen(s);
        if (s[a] == T_FALSE) { if (!rev && *s != T_NE) mk(npre, prl, nb, s, S->pr); return; }        /* (not a <> b: no use) */
        if (prl + a > EL) { bad = 1; return; }
        memcpy(S->pr + prl, s, a); prl += a; npre++; s += a;
    }
    a = tlen(s + 1);
    if (*s == T_AND) { rules(s + 1, rev, npre, prl, nb); rules(s + 1 + a, rev, npre, prl, nb); return; }
    if (*s == T_EQ) { if (rev) mk(npre, prl, nb, s + 1 + a, s + 1); else mk(npre, prl, nb, s + 1, s + 1 + a); return; }
    if (!rev) mk(npre, prl, nb, s, *s == T_NE ? S->pr : 0);
}

/* ------------------------------------------------------------ Lean's order (Lean.Meta.acLt): variables as they came, bound ones later, then terms */
static uint8_t dep;                         /* the depth that is being worked on */
static uint8_t ord(uint8_t v) {
    uint8_t i, r = 0, *e = S->e[dep];
    for (i = 0; i < G->nv; i++) if (G->v[i] == v) return i;
    for (i = 0; i < S->i[dep]; i++) if (QUANT(e[i]) && e[i + 1] == v) r = 100 + i;
    return r;
}
static uint8_t head(uint8_t t) {
    switch (t) { case T_ADD: return 1; case T_MUL: return 2; case T_POW: return 3; case T_FACT: return 4; case T_PRED: return 5; case T_SUCC: return 6; }
    return 9;
}
static uint8_t lt(const uint8_t *a, const uint8_t *b) {
    uint8_t ta = *a, tb = *b, n, m;
    const uint8_t *p;
    if (ISVAR(ta)) return ISVAR(tb) ? ord(ta) < ord(tb) : 1;
    if (ISVAR(tb)) return 0;
    n = head(ta); m = head(tb);
    if (n == 9 && m == 9) return (ta == T_ZERO ? 0 : ta - NUM0) < (tb == T_ZERO ? 0 : tb - NUM0);
    if (n == m && same(a, b)) return 0;
    for (p = b + 1, m = arity(tb); m; m--) { if (!lt(p, a)) return 1; p += tlen(p); }
    for (p = a + 1, m = arity(ta); m; m--) { if (!lt(p, b)) return 0; p += tlen(p); }
    m = head(tb);
    if (n != m) return n < m;
    for (m = arity(ta), a++, b++; m; m--) {
        if (lt(a, b)) return 1;
        if (lt(b, a)) return 0;
        a += tlen(a); b += tlen(b);
    }
    return 0;
}

/* ------------------------------------------------------------ matching: the capital letters of p against e */
static uint8_t match(const uint8_t *p, const uint8_t *e) {
    static uint8_t bp[4], be[4];
    const uint8_t **b = S->b[dep];
    uint8_t n, nq = 0, x, y, l, j, k;
    n = tlen(p);
    memset(b, 0, 5 * sizeof(*b)); memset(b + 21, 0, 5 * sizeof(*b));              /* A to E (a theorem's), Z to V (of a hypothesis) */
    if (*p == T_EQ && *e == T_NE) { p++; e++; n--; }
    while (n) {
        x = *p; y = *e;
        if (ISMETA(x)) {
            if (!is_term_head(y)) return 0;
            for (j = 0; j < nq; j++) if (has(e, be[j])) return 0;
            l = tlen(e);
            if (b[x - 'A']) { if (!same(b[x - 'A'], e)) return 0; }
            else b[x - 'A'] = e;
            p++; n--; e += l; continue;
        }
        if (QUANT(x) && x == y) {
            if (nq == 4) return 0;
            bp[nq] = p[1]; be[nq++] = e[1]; p += 2; e += 2; n -= 2; continue;
        }
        if (nq && (ISVAR(x) || ISVAR(y))) {
            for (j = nq; j; j--) if (bp[j - 1] == x) break;
            for (k = nq; k; k--) if (be[k - 1] == y) break;
            if (j != k || (!j && x != y)) return 0;
        } else if (x != y) return 0;
        p++; e++; n--;
    }
    return 1;
}
static uint8_t emit(uint8_t t) { if (on >= EL) { bad = 1; return 0; } S->co[on] = 0; S->out[on++] = t; return 1; }
/* (every part of e has been simplified: we come from the inside) */
static void emit_e(const uint8_t *e) { uint8_t l = tlen(e); if (on + l > EL) { bad = 1; return; } memcpy(S->out + on, e, l); memset(S->co + on, 1, l); on += l; }
static void emit_not(const uint8_t *p) {
    if (*p == T_EQ) { emit(T_NE); emit_e(p + 1); emit_e(p + 1 + tlen(p + 1)); }
    else { emit(T_IMP); emit_e(p); emit(T_FALSE); }
}
/* a part of a rule, its letters filled in */
static void fill(const uint8_t *p) {
    uint8_t l = tlen(p);
    on = 0;
    for (; l; l--, p++) if (ISMETA(*p)) emit_e(S->b[dep][*p - 'A']); else emit(*p);
}

/* ------------------------------------------------------------ logic */
static uint8_t is_not(const uint8_t *a, const uint8_t *b) {        /* b is "not a" */
    if (*a == T_EQ) return *b == T_NE && !memcmp(a + 1, b + 1, tlen(a) - 1) && tlen(a) == tlen(b);
    return *b == T_IMP && same(b + 1, a) && b[1 + tlen(a)] == T_FALSE;
}
/* p is v = a or a = v, without v in a: a */
static const uint8_t *defines(const uint8_t *p, uint8_t v) {
    const uint8_t *r = p + 1 + tlen(p + 1);
    if (p[1] == v && !has(r, v)) return r;
    if (*r == v && !has(p + 1, v)) return p + 1;
    return 0;
}
/* p with a for v */
static uint8_t put_in(const uint8_t *p, uint8_t v, const uint8_t *a) {
    uint8_t l = tlen(p), i, *w = S->w;
    memcpy(w, p, l);
    avoid_capture(w, &v, 1, a, tlen(a));
    for (i = 0; i < l; i++) if (w[i] == v) emit_e(a); else emit(w[i]);
    return 1;
}
#define ONE(t) { emit(t); return 1; }
#define IT(p) { emit_e(p); return 1; }
/* a letter that no variable has and that is not in e */
static uint8_t letter(const uint8_t *e) {
    uint8_t c, j;
    for (c = 'a'; c < 'z'; c++) {
        for (j = 0; j < G->nv; j++) if (G->v[j] == c) break;
        if (j == G->nv && !has(e, c)) break;
    }
    return c;
}
/* one step of logic at the head of e, into out; 0 if there is none */
static uint8_t logic(const uint8_t *e) {
    uint8_t t = *e, v, w;
    const uint8_t *l = e + 1, *r, *a;
    on = 0;
    if (QUANT(t)) {
        v = e[1]; l = e + 2;
        if (!has(l, v)) IT(l);
        if (t == T_EX) {
            if (*l == T_EQ) { if (defines(l, v)) ONE(T_TRUE); return 0; }
            if (*l != T_AND && *l != T_OR) return 0;
            t = *l++; r = l + tlen(l);
            if (t == T_OR) { if ((*l == T_EQ && defines(l, v)) || (*r == T_EQ && defines(r, v))) ONE(T_TRUE); return 0; }
            if (*l == T_EQ && (a = defines(l, v))) return put_in(r, v, a);
            if (*r == T_EQ && (a = defines(r, v))) return put_in(l, v, a);
            if (!has(l, v)) { emit(T_AND); emit_e(l); emit(T_EX); emit(v); IT(r); }
            if (!has(r, v)) { emit(T_AND); emit(T_EX); emit(v); emit_e(l); IT(r); }
            return 0;
        }
        if (*l == T_NE) { if (defines(l, v)) ONE(T_FALSE); return 0; }
        if (*l == T_IMP && l[1] == T_EQ && (a = defines(l + 1, v))) return put_in(l + 1 + tlen(l + 1), v, a);
        return 0;
    }
    if (arity(t) != 2 || is_term_head(t)) return 0;
    r = l + tlen(l);
    switch (t) {
    case T_EQ: case T_NE:
        if (same(l, r)) ONE(t == T_EQ ? T_TRUE : T_FALSE);
        if (*l == T_SUCC && *r == T_SUCC) { emit(t); emit_e(l + 1); IT(r + 1); }
        if (t == T_EQ) {
            if (*l == T_TRUE) IT(r);
            if (*l == T_FALSE) { emit(T_IMP); emit_e(r); ONE(T_FALSE); }
            if (*r == T_TRUE) IT(l);
            if (*r == T_FALSE) { emit(T_IMP); emit_e(l); ONE(T_FALSE); }
        }
        return 0;
    case T_AND: case T_OR:
        v = t == T_AND ? T_TRUE : T_FALSE;
        if (*l == v) IT(r);
        if (*r == v) IT(l);
        v = t == T_AND ? T_FALSE : T_TRUE;
        if (*l == v || *r == v) ONE(v);
        if (same(l, r)) IT(l);
        if (is_not(l, r) || is_not(r, l)) ONE(v);
        return 0;
    case T_IMP:
        if (*l == T_FALSE || *r == T_TRUE || same(l, r)) ONE(T_TRUE);
        if (*l == T_TRUE) IT(r);
        a = l + 1 + tlen(l + 1);                     /* the second part of l */
        if (*r == T_FALSE) switch (*l) {
            case T_NE: emit(T_EQ); emit_e(l + 1); IT(a);
            case T_IMP: if (*a == T_FALSE) IT(l + 1); emit(T_AND); emit_e(l + 1); emit_not(a); return 1;
            case T_OR: emit(T_AND); emit_not(l + 1); emit_not(a); return 1;
            case T_AND: emit(T_IMP); emit_e(l + 1); emit_not(a); return 1;
            case T_EX: case T_ALL: emit(*l == T_EX ? T_ALL : T_EX); emit(l[1]); emit_not(l + 2); return 1;
        }
        if (is_not(l, r) || is_not(r, l)) IT(r);
        if (*l == T_EX) {
            v = l[1];
            w = v;
            if (has(r, v)) w = letter(S->e[dep]);                /* the letter is taken there */
            emit(T_ALL); emit(w); emit(T_IMP);
            for (a = l + 2; a < r; a++) emit(*a == v ? w : *a);
            IT(r);
        }
        if (*l == T_AND) { emit(T_IMP); emit_e(l + 1); emit(T_IMP); emit_e(a); IT(r); }
    }
    return 0;
}

/* ------------------------------------------------------------ simplifying */
static void norm(void);
/* a rule at s, into out */
static uint8_t rewrite(const uint8_t *s) {
    uint8_t ne = *s == T_NE, h = ne ? T_EQ : *s, j;
    const uint8_t *l;
    S->k[dep] = 0;
    for (; S->k[dep] < nr; S->k[dep]++) {
        Rule *R = &S->r[S->k[dep]];
        if (R->head != h && !ISMETA(R->head)) continue;
        if (!match(R->l, s)) continue;
        if (R->x && !lt(S->b[dep][R->y - 'A'], S->b[dep][R->x - 'A'])) continue;
        if (R->npre) {
            if (dep + 1 >= DEPTHS) continue;
            S->p[dep] = R->npre; S->q[dep] = R->pre;
            while (S->p[dep]) {
                l = S->q[dep];
                if (has(l, T_EX) || has(l, T_ALL)) break;
                fill(l);
                if (bad) return 0;
                dep++;
                memcpy(S->e[dep], S->out, on); memcpy(S->c[dep], S->co, on);
                norm();
                j = S->e[dep][0];
                dep--;
                if (bad) return 0;
                if (j != T_TRUE) break;
                S->q[dep] += tlen(S->q[dep]); S->p[dep]--;
            }
            if (S->p[dep]) continue;
            R = &S->r[S->k[dep]];
        }
        l = R->r;
        if (ne) {
            if (*l != T_FALSE && *l != T_TRUE) return 0;
            on = 0; emit(*l == T_FALSE ? T_TRUE : T_FALSE); return 1;
        }
        fill(l);
        if (on == tlen(s) && !memcmp(S->out, s, on)) continue;
        return 1;
    }
    return 0;
}
/* S->e[dep], from right to left: so every part comes after what it is made of; after a change, the new part again */
static void norm(void) {
    uint8_t *e = S->e[dep], *s, *c = S->c[dep], l, n, t;
    S->i[dep] = S->n[dep] = tlen(e);
    while (S->i[dep]) {
        S->i[dep]--;
        n = S->i[dep];
        if (c[n]) continue;
        s = e + n; t = *s;
        if (n && QUANT(e[n - 1])) continue;
        if (!is_term_head(t) && logic(s)) ;                  /* (logic says nothing about numbers) */
        else if (!rewrite(s)) { if (bad) return; c[n] = 1; continue; }
        if (++steps > MAXSTEPS) bad = 2;
        if (bad) return;
        l = tlen(s); n = S->n[dep] - n - l;                  /* what follows it */
        if (S->i[dep] + on + n > ML) { bad = 1; return; }
        memmove(s + on, s + l, n); memcpy(s, S->out, on);
        s = c + S->i[dep]; memmove(s + on, s + l, n); memcpy(s, S->co, on);
        S->i[dep] += on; S->n[dep] = S->i[dep] + n;
    }
}
/* a quantifier gets a letter that no variable and no quantifier around it has */
static void apart(uint8_t *e) {
    uint8_t l = tlen(e), i, j, c, v, end;
    for (i = 0; i < l; i++) {
        if (!QUANT(e[i])) continue;
        v = e[i + 1];
        for (j = 0; j < G->nv; j++) if (G->v[j] == v) break;
        if (j == G->nv) {
            for (j = 0; j < i; j++) if (QUANT(e[j]) && e[j + 1] == v && j + tlen(e + j) > i) break;
            if (j == i) continue;
        }
        c = letter(e);
        end = i + tlen(e + i);
        for (j = i + 1; j < end; j++) if (e[j] == v) e[j] = c;
    }
}

static void lemma_rules(uint8_t li, uint8_t rev) {
    const uint8_t *s = lemmas[li].stmt;
    memcpy(S->w, s, tlen(s)); rules(S->w, rev, 0, 0, 0);
}
static void base_rules(void) {
    uint8_t i, k;
    for (i = 0; i < 2; i++) { k = i ? LEM_ZERO_ADD : LEM_ADD_ZERO; if (lemma_available(k, cur_level)) lemma_rules(k, 0); }
    for (i = 0; i < PACK1 + PACK2; i++) {                    /* the simp packs: what is proved of them */
        if (!((uint8_t)(shop_owned >> 8) & (i < PACK1 ? 1 << (OWN_PACK1 - 8) : 1 << (OWN_PACK1 - 7)))) continue;
        k = pack_lemma[i];
        if (!lemma_available(k & 0x7F, cur_level)) continue;
        if (k & 0x80) {                                      /* P -> Q, which holds in both directions: P becomes Q */
            const uint8_t *s = lemmas[k & 0x7F].stmt + 1;
            mk(0, 0, 0, s, s + tlen(s));
        } else lemma_rules(k, 0);
    }
}
static void hyp_rules(uint8_t k, uint8_t rev) { const uint8_t *h = G->h[k].e; memcpy(S->w, h, tlen(h)); rules(S->w, rev, 0, 0, 0); }
static void clean(void) { nr = 0; np = 0; bad = 0; steps = 0; dep = 0; }
/* t with the rules that are there: 0: as before, 1: changed, 2: an error */
static uint8_t run(uint8_t *t) {
    uint8_t *e = S->e[0], k, l = tlen(t);
    if (bad) { err_msg = M26; return 2; }
    memcpy(e, t, l); apart(e); memcpy(S->old, e, l); memset(S->c[0], 0, EL);
    norm();
    if (bad) { err_msg = bad == 1 ? M1 : M38; return 2; }
    k = tlen(e);
    if (k == l && !memcmp(e, S->old, l)) return 0;
    memcpy(t, e, k); if (k < ML) t[k] = 0;
    return 1;
}
static uint8_t simp(uint8_t loc) {
    uint8_t *t = loc ? G->h[loc - 1].e : G->t, i, k, l;
    clean();
    for (i = cf.term[0]; i; i--) {                           /* the last one is tried first */
        k = cf.term[i]; l = (cf.nth >> (i - 1)) & 1;
        if (k & 0x80) hyp_rules(k & 0x7F, l); else lemma_rules(k, l);
    }
    base_rules();
    k = run(t);
    if (k == 2) return bad == 1 ? E_LONG : E_FAIL;
    if (*t == (loc ? T_FALSE : T_TRUE)) { close_goal(); return E_OK; }
    if (!k) { err_msg = loc ? M37 : M39; return E_FAIL; }
    return E_OK;
}
/* Lean's simp_all: every hypothesis with all the others, then the goal, again and again until nothing changes. The caller puts the state back
   when it fails */
static uint8_t simp_all(void) {
    uint8_t i, j, k, any = 0, mod = 1, rounds = 0;
    while (mod) {
        if (++rounds > 12) { err_msg = M38; return E_FAIL; }
        for (mod = 0, i = 0; i <= G->nh; i++) {
            uint8_t goal = i == G->nh, *t = goal ? G->t : G->h[i].e;
            clean();
            for (j = G->nh; j; j--) if (j - 1 != i && G->h[j - 1].e[0] != T_TRUE) hyp_rules(j - 1, 0);
            base_rules();
            k = run(t);
            if (k == 2) return E_FAIL;
            if (*t == (goal ? T_TRUE : T_FALSE)) { close_goal(); return E_OK; }
            if (k) any = mod = 1;
        }
    }
    for (i = G->nh; i; i--) if (G->h[i - 1].e[0] == T_TRUE) { t_clear(i - 1); any = 1; }
    if (!any) { err_msg = M40; return E_FAIL; }
    return E_OK;
}
uint8_t t_simp_all(void) BANKED {
    uint8_t r;
    ENABLE_RAM; SWITCH_RAM(0);
    r = simp_all();
    DISABLE_RAM;
    return r;
}
/* the theorems in cf.term: how many, then each one's number (a hypothesis: + 0x80); the bits of cf.nth: reversed */
uint8_t t_simp(uint8_t loc) BANKED {
    uint8_t r;
    ENABLE_RAM; SWITCH_RAM(0);
    r = simp(loc);
    DISABLE_RAM;
    return r;
}
/* the original's macro: simp [add_assoc, add_left_comm, add_comm] */
uint8_t t_simp_add(void) BANKED {
    cf.term[0] = 3; cf.term[1] = LEM_ADD_ASSOC; cf.term[2] = LEM_ADD_LEFT_COMM; cf.term[3] = LEM_ADD_COMM; cf.nth = 0;
    return t_simp(0);
}
