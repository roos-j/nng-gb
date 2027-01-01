#pragma bank 46
/* simp and simp_add (port of src/reference/sandbox/auto.py): rewrites everywhere outside of binders with theorems of the Prelude and those that are given, from the inside
   outwards, and puts the proof together from Eq.trans and congr */
#include <string.h>
#include "sb.h"
#include "sb_auto.h"
#include "sbstatic.h"
#include "sbenv.h"

enum { R_EQ, R_IFF, R_PROP, R_NEG };
typedef struct {
    E e, t;                       /* the theorem and its statement */
    E l, r, ty;                   /* its sides (the one that is looked for, what comes in its place) with the variables open, and their type; l NONE: through the unifier */
    uint8_t n, kind, rev;         /* so many premises and variables; what the statement is */
    uint8_t htag; uint16_t hid;   /* the head of the side that is looked for */
    uint8_t sw; uint16_t swp;     /* a theorem that only swaps things: the way to the first pair that changes places (sw steps, bit 1: the argument), or 0 */
} Rule;
#define MAXR 26
static Rule *R;
static uint8_t nR;
static uint16_t steps, G;
static E pf;                      /* the second result of go and match */
static E A2(E f, E a, E b) { return mk_app(mk_app(f, a), b); }
static E A4(E f, E a, E b, E c, E d) { return A2(A2(f, a, b), c, d); }
/* the level of a type; for numbers and propositions without asking */
static E lvl(E ty) {
    SbNode n;
    sb_rd(ty, &n);
    if ((TAG(n) == T_CONST && (n.a == N_MyNat || n.a == N_Nat)) || TAG(n) == T_SORT && lv_is_zero(n.a)) return lv_succ(lv_zero());
    return el_sort_level(ty);
}
static E lv2(E a, E b) { return mk_lcons(lvl(a), mk_lcons(lvl(b), NIL)); }

/* ---------------------------------------------------------------- rules */
static uint8_t map_[12];
/* is y x with variables in other places? p: the way so far, 1 bit for each step */
static uint8_t walk(E x, E y, uint16_t p, uint8_t len, Rule *r) {
    SbNode a, b;
    sb_rd(x, &a); sb_rd(y, &b);
    if (TAG(a) == T_BVAR && TAG(b) == T_BVAR) {
        if (a.a >= 12) return 0;
        if (map_[a.a] == 255) map_[a.a] = b.a; else if (map_[a.a] != b.a) return 0;
        if (a.a != b.a && !r->sw) { r->sw = len; r->swp = p; }
        return 1;
    }
    if (TAG(a) == T_APP && TAG(b) == T_APP && len < 15) return walk(a.a, b.a, p, len + 1, r) && walk(a.b, b.b, p | (1U << len), len + 1, r);
    return expr_eq(x, y);
}
static E sub_at(E e, const Rule *r) {
    SbNode n;
    for (uint8_t i = 0; i < r->sw; i++) { sb_rd(e, &n); e = (r->swp >> i) & 1 ? n.b : n.a; }
    return e;
}
static void add_rule(E e, uint8_t rev) {
    Rule *r = R + nR;
    SbNode p, h;
    E b, l, rh = NONE, a[4];
    uint8_t na, i, j;
    r->ty = mk_sort(lv_zero());
    if (nR == MAXR) sb_fail("simp: too many theorems");
    r->e = e; r->t = b = meta_inst(meta_infer(e)); r->n = 0; r->rev = rev; r->sw = 0; r->swp = 0; r->kind = R_PROP;
    for (;;) {
        sb_rd(b, &p);
        if (TAG(p) != T_PI) break;
        sb_rd(p.b, &h);
        if (TAG(h) == T_CONST && h.a == N_False) { r->kind = R_NEG; break; }
        r->n++; b = p.b;
    }
    l = b;
    if (r->kind == R_NEG) l = p.a;
    else {
        sb_rd(app_fn(b), &h);
        na = app_args(b, a, 4);
        if (TAG(h) == T_CONST && (h.a == N_Eq || h.a == N_Iff) && na >= 2) {
            r->kind = h.a == N_Eq ? R_EQ : R_IFF;
            l = a[na - 2]; rh = a[na - 1];
            if (na == 3) r->ty = a[0];
            if (rev) { E x = l; l = rh; rh = x; }
        } else if (rev) sb_fail("simp: an equation is needed after \xe2\x86\x90");
        else if (TAG(h) == T_CONST && h.a == N_Not) { r->kind = R_NEG; l = a[0]; }
        else if (TAG(h) == T_CONST && h.a == N_Ne) { r->kind = R_NEG; l = NONE; r->htag = T_CONST; r->hid = N_Eq; }
    }
    if (l != NONE) { sb_rd(app_fn(l), &h); r->htag = TAG(h); r->hid = h.a; }
    r->l = sb_hasmv(e) ? NONE : l; r->r = rh;
    if (rh != NONE) {
        memset(map_, 255, 12);
        if (!walk(l, rh, 0, 0, r)) r->sw = 0;
        for (i = 0; i < 12; i++) for (j = 0; j < i; j++) if (map_[i] != 255 && map_[i] == map_[j]) r->sw = 0;
    }
    nR++;
}

/* ---------------------------------------------------------------- Lean's order for swapping theorems (lt in simp.py) */
static uint8_t head_no(E e) {
    SbNode h;
    sb_rd(app_fn(e), &h);
    if (TAG(h) == T_CONST) switch (h.a) {
    case N_MyNat_add: case N_Nat_add: return 1;
    case N_MyNat_mul: case N_Nat_mul: return 2;
    case N_MyNat_pow: case N_Nat_pow: return 3;
    case N_MyNat_fact: return 4;
    case N_MyNat_pred: return 5;
    case N_MyNat_succ: case N_Nat_succ: return 6;
    }
    return 9;
}
static uint8_t ctx_no(E f) {              /* the later in the context, the smaller: compare the other way round */
    E l = meta_mctx(G); SbNode c; uint8_t i = 1;
    for (; l != NIL; l = c.b, i++) { sb_rd(l, &c); if (c.a == f) return i; }
    return 0;
}
static uint8_t less(E a, E b) {
    E x[2], y[2];
    uint8_t ha, hb, nx, ny, i;
    if (sb_tag(a) == T_FVAR) return sb_tag(b) == T_FVAR ? ctx_no(a) > ctx_no(b) : 1;
    if (sb_tag(b) == T_FVAR || expr_eq(a, b)) return 0;
    ha = head_no(a); hb = head_no(b);
    nx = ha == 9 ? 0 : app_args(a, x, 2); ny = hb == 9 ? 0 : app_args(b, y, 2);
    for (i = 0; i < ny; i++) if (!less(y[i], a)) return 1;
    for (i = 0; i < nx; i++) if (!less(x[i], b)) return 0;
    if (ha != hb) return ha < hb;
    if (ha == 9) {
        E p, q, m = au_value(a, &p), n = au_value(b, &q);
        SbNode k, l;
        if (m == NONE || n == NONE) return 0;
        sb_rd(m, &k); sb_rd(n, &l);
        return SMALL(k) && SMALL(l) && k.a < l.a;
    }
    for (i = 0; i < nx && i < ny; i++) { if (less(x[i], y[i])) return 1; if (less(y[i], x[i])) return 0; }
    return 0;
}

/* ---------------------------------------------------------------- one rewrite at the top of e: the new term (its proof in pf), or NONE */
static E bound[12];
/* is e p with something in the places of its variables? */
static uint8_t fits(E p, E e) {
    SbNode a, b;
    if (p == e) return 1;
    sb_rd(p, &a);
    if (TAG(a) == T_BVAR) {
        if (a.a >= 12) return 0;
        if (bound[a.a] == NONE) { bound[a.a] = e; return 1; }
        return expr_eq(bound[a.a], e);
    }
    if (TAG(a) != T_APP) return expr_eq(p, e);
    sb_rd(e, &b);
    return TAG(b) == T_APP && fits(a.b, b.b) && fits(a.a, b.a);
}
static E match2(const Rule *r, E e) {
    E args[12], p, nw, x, l;
    uint8_t i;
    memset(bound, 0, sizeof bound);
    if (r->n > 12 || !fits(r->l, e)) return NONE;
    for (i = 0; i < r->n; i++) { if (bound[i] == NONE) return NONE; args[r->n - 1 - i] = bound[i]; }
    p = apps(r->e, r->n, args);
    if (r->kind == R_PROP) { pf = A2(au_c(N_eq_true), e, p); return au_c(N_True); }
    if (r->kind == R_NEG) { pf = A2(au_c(N_eq_false), e, p); return au_c(N_False); }
    nw = inst(r->r, r->n, args, 0);
    if (expr_eq(nw, e) || (r->sw && !less(sub_at(nw, r), sub_at(e, r)))) return NONE;
    l = e; x = nw;
    if (r->rev) { l = nw; x = e; }
    if (r->kind == R_IFF) p = mk_app(A2(au_c(N_propext), l, x), p);
    if (r->rev) p = A4(mk_const(N_Eq_symm, mk_lcons(lvl(r->ty), NIL)), r->ty, l, x, p);
    pf = p;
    return nw;
}
static E match1(const Rule *r, E e) {
    uint16_t s0 = meta_save(), n0 = meta_nmv;
    E p = r->e, t = r->t, a[4], l, nw = NONE;
    SbNode q, f;
    uint8_t i, na;
    volatile uint8_t ok = 0;
    for (i = 0; i < r->n; i++) {
        E x;
        sb_rd(t, &q);
        x = meta_new(q.a, meta_mctx(G), MK_NATURAL, 0xFFFF);
        p = mk_app(p, x); t = inst1(q.b, x);
    }
    t = meta_inst(t);
    if (r->kind == R_NEG) { View v; au_view(t, &v); l = v.a; nw = au_c(N_False); }
    else if (r->kind == R_PROP) { l = t; nw = au_c(N_True); }
    else {
        sb_rd(app_fn(t), &f);
        na = app_args(t, a, 4);
        if (r->kind == R_IFF) { a[2] = a[1]; a[1] = a[0]; a[0] = mk_sort(lv_zero()); }
        l = r->rev ? a[2] : a[1]; nw = r->rev ? a[1] : a[2];
    }
    meta_reducible_only++;
    SB_CATCH_BEGIN
        ok = meta_unify(e, l);
    SB_CATCH_ELSE
        ok = 0;
    SB_CATCH_END
    meta_reducible_only--;
    if (ok) {
        nw = meta_inst(nw); p = meta_inst(p);
        if (meta_has_mvar(p) || expr_eq(nw, e) || (r->sw && !less(sub_at(nw, r), sub_at(e, r)))) ok = 0;
    }
    if (ok) {
        if (r->kind == R_PROP) p = A2(au_c(N_eq_true), e, p);
        else if (r->kind == R_NEG) p = A2(au_c(N_eq_false), e, p);
        else {
            E lv = f.b;
            a[0] = meta_inst(a[0]); a[1] = meta_inst(a[1]); a[2] = meta_inst(a[2]);
            if (r->kind == R_IFF) { p = mk_app(A2(au_c(N_propext), a[1], a[2]), p); lv = mk_lcons(lv_succ(lv_zero()), NIL); }
            if (r->rev) p = A4(mk_const(N_Eq_symm, lv), a[0], a[1], a[2], p);
        }
        pf = meta_inst(p);
    }
    meta_restore(s0); meta_nmv = n0;      /* (the variables are filled in by now) */
    return ok ? nw : NONE;
}
static E trans(E t, E a, E b, E c, E p, E q) {
    if (p == NONE) return q;
    if (q == NONE) return p;
    return A2(A4(mk_const(N_Eq_trans, mk_lcons(lvl(t), NIL)), t, a, b, c), p, q);
}
static E go(E e, E ty);
/* the parts of an application: from the head on, function by function. old is what cur was; returns cur, a proof of old = cur in pf */
static E parts(E e, E *ft) {
    SbNode n, p;
    E cur, cp, a, a2, q;
    sb_rd(e, &n);
    if (TAG(n) != T_APP) { *ft = meta_infer(e); pf = NONE; return e; }
    cur = parts(n.a, ft); cp = pf;
    a = a2 = n.b;
    sb_rd(*ft, &p);
    if (TAG(p) != T_PI) { *ft = meta_whnf(*ft); sb_rd(*ft, &p); }
    pf = NONE;
    if (!has_loose_bvar(p.b, 0) && sb_tag(a) != T_SORT) a2 = go(a, p.a);
    q = pf;
    if (cp == NONE && q != NONE) cp = A4(A2(mk_const(N_congrArg, lv2(p.a, p.b)), p.a, p.b), a, a2, cur, q);
    else if (cp != NONE) {
        if (q == NONE) q = A2(mk_const(N_Eq_refl, mk_lcons(lvl(p.a), NIL)), p.a, a);
        cp = A2(A4(A2(mk_const(N_congr, lv2(p.a, p.b)), p.a, p.b), n.a, cur, a, a2), cp, q);
    }
    *ft = inst1(p.b, a2);
    pf = cp;
    return mk_app(cur, a2);
}
/* e : ty -> what it becomes */
static E go(E e, E ty) {
    E nw = e, p = NONE, ft, y, z, q;
    uint8_t i;
    SbNode h;
    if (++steps > 1500) sb_fail("simp: too many steps");
    if (sb_tag(e) == T_APP) { nw = parts(e, &ft); p = pf; }
    sb_rd(app_fn(nw), &h);
    for (i = 0; i < nR; i++) {
        if (R[i].htag != TAG(h) || ((TAG(h) == T_CONST || TAG(h) == T_FVAR) && R[i].hid != h.a)) continue;
        y = R[i].l != NONE ? match2(R + i, nw) : match1(R + i, nw);
        if (y == NONE) continue;
        p = trans(ty, e, nw, y, p, pf);
        z = go(y, ty); q = pf;
        pf = trans(ty, e, y, z, p, q);
        return z;
    }
    pf = p;
    return nw;
}

static const uint16_t set_simp[] = {N_eq_self, N_ne_self, N_and_true, N_true_and, N_and_false, N_false_and, N_or_true, N_true_or, N_or_false, N_false_or,
    N_not_true, N_not_false, N_MyNat_add_zero, N_MyNat_zero_add, N_Nat_add_zero, N_Nat_zero_add};
static const uint16_t set_ac[] = {N_MyNat_add_assoc, N_MyNat_add_left_comm, N_MyNat_add_comm, N_Nat_add_assoc, N_Nat_add_left_comm, N_Nat_add_comm, N_eq_self};
void au_simp(Syn *t, uint8_t ac) BANKED {
    Rule rules[MAXR];
    S loc = t->y, r;
    uint8_t i;
    steps = 0;
    do {
        uint16_t g = st_main(), ng;
        E h = NONE, ty, ty2, p, goal;
        Syn c, it;
        if (loc) { syn_get(loc, &c); loc = c.y; if (c.x) { syn_get(c.x, &it); h = st_find_hyp(g, it.x); } }
        G = g; R = rules; nR = 0;
        st_set_locals(g);
        if (!ac) for (r = t->x; r;) {
            Syn rc, rule, s;
            E e;
            syn_get(r, &rc); syn_get(rc.x, &rule); syn_get(rule.x, &s);
            if (s.k != S_IDENT && s.k != S_APP && s.k != S_PAREN) sb_fail("simp: a theorem or hypothesis is needed");
            if (s.k == S_IDENT) {
                e = el_lookup_local(s.x);
                if (e == NONE) {
                    uint16_t cn = sess_resolve(s.x);
                    if (cn == 0xFFFF) e = st_elab_in(g, rule.x, NONE, 1, 0, 0);        /* (says what is wrong) */
                    else e = el_mk_const(cn);
                }
            } else e = st_elab_in(g, rule.x, NONE, 1, 0, 0);
            add_rule(e, rule.a);
            r = rc.y;
        }
        for (i = 0; i < (ac ? sizeof(set_ac) : sizeof(set_simp)) / 2; i++) {
            uint16_t cn = ac ? set_ac[i] : set_simp[i];
            if (env_kind(cn) != 0xFF) add_rule(el_mk_const(cn), 0);
        }
        goal = st_gtype(g);
        ty = h == NONE ? goal : meta_inst(lctx_type(h));
        ty2 = go(ty, mk_sort(lv_zero())); p = pf;
        if (p == NONE) sb_fail("simp made no progress");
        p = meta_inst(p);
        {
            SbNode q;
            E lz = mk_lcons(lv_zero(), NIL);
            sb_rd(ty2, &q);
            if (h == NONE) {
                if (TAG(q) == T_CONST && q.a == N_True) { st_close_with(g, A2(au_c(N_of_eq_true), ty, p)); st_replace_main(0, 0); return; }
                ng = st_new_goal(meta_mctx(g), ty2, meta_name(g));
                st_close_with(g, A4(mk_const(N_Eq_mpr, lz), ty, ty2, p, mk_mvar(ng)));
            } else {
                p = A4(mk_const(N_Eq_mp, lz), ty, ty2, p, h);
                if (TAG(q) == T_CONST && q.a == N_False) { st_close_with(g, au_false_elim(goal, p)); st_replace_main(0, 0); return; }
                ng = st_replace_hyp(g, h, ty2, p);
            }
            st_replace_main(1, &ng);
        }
    } while (loc);
}
